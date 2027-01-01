#include "publishgltextrenderer.h"
#include "encountertext.h"
#include "publishglimage.h"
#include "layer.h"
#include "dmconstants.h"
#include "dmh_opengl.h"
#include <QOpenGLWidget>
#include <QOpenGLContext>
#include <QTextDocument>
#include <QTextFrame>
#include <QPainter>
#include <QImage>
#include <QThread>
#include <QtMath>
#include <cmath>

namespace
{
constexpr qreal TEXT_HALF_DIVISOR = 2.0;
constexpr int FULL_PERCENT = 100;
constexpr qreal HALF_PERCENT_DIVISOR = 200.0;
constexpr int STRIP_HEIGHT = 1024;                  // device pixels in one text strip (one texture)
constexpr int STRIP_LOOKAHEAD = 1;                  // strips kept ready beyond the visible ones
constexpr qreal SCROLL_SPEED_DIVISOR = 250.0;       // at speed 1 the text scrolls the area's height in this many seconds
constexpr qreal NANOSECONDS_PER_SECOND = 1.0e9;
constexpr qint64 MAX_SCROLL_STEP_NS = 100000000;    // a late frame scrolls at most 100 ms worth, so the text doesn't jump
constexpr qint64 MIN_FRAME_INTERVAL_MS = 4;         // at most 250 frames a second, for when the window has no vsync
constexpr qreal UNITS_COMPARE_EPSILON = 1.0e-6;
}

bool PublishGLTextRenderer::TextLayout::isValid() const
{
    return (layoutWidth > 0) && (!area.isEmpty()) && (unitsPerPixel > 0.0) && (pixelRatio > 0.0);
}

bool PublishGLTextRenderer::TextLayout::operator==(const TextLayout& other) const
{
    auto same = [](qreal a, qreal b) { return std::abs(a - b) <= UNITS_COMPARE_EPSILON * qMax(qreal(1.0), qMax(std::abs(a), std::abs(b))); };
    return same(area.width(), other.area.width()) && same(area.height(), other.area.height()) &&
           same(extents.width(), other.extents.width()) && same(extents.height(), other.extents.height()) &&
           same(unitsPerPixel, other.unitsPerPixel) && same(pixelRatio, other.pixelRatio) &&
           (layoutWidth == other.layoutWidth) && (textWidth == other.textWidth);
}

PublishGLTextRenderer::PublishGLTextRenderer(EncounterText* encounter, QTextDocument* document, QObject *parent) :
    PublishGLRenderer(parent),
    _encounter(encounter),
    _document(document),
    _targetSize(),
    _color(),
    _scene(),
    _initialized(false),
    _shaderProgramRGB(0),
    _shaderModelMatrixRGB(0),
    _shaderProjectionMatrixRGB(0),
    _shaderProgramRGBA(0),
    _shaderModelMatrixRGBA(0),
    _shaderProjectionMatrixRGBA(0),
    _shaderAlphaRGBA(0),
    _shaderProgramRGBColor(0),
    _shaderModelMatrixRGBColor(0),
    _shaderProjectionMatrixRGBColor(0),
    _shaderRGBColor(0),
    _projectionMatrix(),
    _scissorRect(),
    _layout(),
    _strips(),
    _imageWidth(0),
    _imageHeight(0),
    _textHeight(0.0),
    _textPos(0.0),
    _playing(false),
    _elapsed(),
    _frameClock(),
    _frameTimer(),
    _recreateContent(true),
    _prepareThread(nullptr),
    _preparing(),
    _prepared(),
    _pendingDocument(nullptr),
    _prepareGeneration(0)
{
    _frameTimer.setSingleShot(true);
    _frameTimer.setTimerType(Qt::PreciseTimer);
    connect(&_frameTimer, &QTimer::timeout, this, [this]() {
        if(!_playing)
            return;
        _frameClock.start();
        emit updateWidget();
    });

    if(_encounter)
    {
        connect(&_encounter->getLayerScene(), &LayerScene::layerAdded, this, &PublishGLTextRenderer::layerAdded);
        connect(&_encounter->getLayerScene(), &LayerScene::layerRemoved, this, &PublishGLRenderer::updateWidget);
        connect(&_encounter->getLayerScene(), &LayerScene::layerVisibilityChanged, this, &PublishGLRenderer::updateWidget);
        // The text is laid out again at the next frame when its width changes (computeTextLayout)
        connect(_encounter, &EncounterText::textWidthChanged, this, &PublishGLRenderer::updateWidget);
        connect(_encounter, &EncounterText::animatedChanged, this, &PublishGLRenderer::updateWidget);
    }
}

PublishGLTextRenderer::~PublishGLTextRenderer()
{
    // A job still running is waited for (one layout at most), so its document can be deleted here
    finishPreparation();
    if(_prepared)
        delete _prepared->document;
    delete _pendingDocument;

    // The strip textures are freed in cleanupGL, which the Player's Window calls before it lets the renderer go
    delete _document;
}

CampaignObjectBase* PublishGLTextRenderer::getObject()
{
    return _encounter;
}

QColor PublishGLTextRenderer::getBackgroundColor()
{
    return _color;
}

void PublishGLTextRenderer::rendererActivated(QOpenGLWidget* glWidget)
{
    PublishGLRenderer::rendererActivated(glWidget);

    // An animated text asks for the next frame as soon as one was shown, so it moves once per refresh of the screen
    if(_targetWidget)
        connect(_targetWidget, &QOpenGLWidget::frameSwapped, this, &PublishGLTextRenderer::handleFrameSwapped, Qt::UniqueConnection);
}

void PublishGLTextRenderer::rendererDeactivated()
{
    _frameTimer.stop();
    if(_targetWidget)
        disconnect(_targetWidget, &QOpenGLWidget::frameSwapped, this, &PublishGLTextRenderer::handleFrameSwapped);

    if(_encounter)
    {
        disconnect(&_encounter->getLayerScene(), &LayerScene::layerAdded, this, &PublishGLTextRenderer::layerAdded);
        disconnect(&_encounter->getLayerScene(), &LayerScene::layerRemoved, this, &PublishGLRenderer::updateWidget);
        disconnect(&_encounter->getLayerScene(), &LayerScene::layerVisibilityChanged, this, &PublishGLRenderer::updateWidget);
    }

    PublishGLRenderer::rendererDeactivated();
}

bool PublishGLTextRenderer::deleteOnDeactivation()
{
    return true;
}

QRect PublishGLTextRenderer::getScissorRect()
{
    return _scissorRect;
}

void PublishGLTextRenderer::setBackgroundColor(const QColor& color)
{
    _color = color;
    emit updateWidget();
}

void PublishGLTextRenderer::initializeGL()
{
    if((_initialized) || (!_targetWidget) || (!_targetWidget->context()) || (!_encounter))
        return;

    // Set up the rendering context, load shaders and other resources, etc.:
    QOpenGLFunctions *f = _targetWidget->context()->functions();
    if(!f)
        return;

    qDebug() << "[PublishGLTextRenderer] Initializing renderer";

    createShaders();
    _encounter->getLayerScene().playerSetShaders(_shaderProgramRGB, _shaderModelMatrixRGB, _shaderProjectionMatrixRGB, _shaderProgramRGBA, _shaderModelMatrixRGBA, _shaderProjectionMatrixRGBA, _shaderAlphaRGBA);

    f->glActiveTexture(GL_TEXTURE0); // activate the texture unit first before binding texture

    updateSceneRect();

    // Create the objects
    _encounter->getLayerScene().playerGLInitialize(this, &_scene);
    _recreateContent = true;

    QMatrix4x4 modelMatrix;
    QMatrix4x4 viewMatrix;
    viewMatrix.lookAt(QVector3D(0.f, 0.f, 500.f), QVector3D(0.f, 0.f, 0.f), QVector3D(0.f, 1.f, 0.f));

    DMH_DEBUG_OPENGL_glUseProgram(_shaderProgramRGBColor);
    f->glUseProgram(_shaderProgramRGBColor);
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBColor, f->glGetUniformLocation(_shaderProgramRGBColor, "texture1"), "texture1");
    DMH_DEBUG_OPENGL_glUniform1i(f->glGetUniformLocation(_shaderProgramRGBColor, "texture1"), 0); // set it manually
    f->glUniform1i(f->glGetUniformLocation(_shaderProgramRGBColor, "texture1"), 0); // set it manually
    DMH_DEBUG_OPENGL_glUniformMatrix4fv(_shaderModelMatrixRGBColor, 1, GL_FALSE, modelMatrix.constData(), modelMatrix);
    f->glUniformMatrix4fv(_shaderModelMatrixRGBColor, 1, GL_FALSE, modelMatrix.constData());
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBColor, f->glGetUniformLocation(_shaderProgramRGBColor, "view"), "view");
    DMH_DEBUG_OPENGL_glUniformMatrix4fv(f->glGetUniformLocation(_shaderProgramRGBColor, "view"), 1, GL_FALSE, viewMatrix.constData(), viewMatrix);
    f->glUniformMatrix4fv(f->glGetUniformLocation(_shaderProgramRGBColor, "view"), 1, GL_FALSE, viewMatrix.constData());

    DMH_DEBUG_OPENGL_glUseProgram(_shaderProgramRGBA);
    f->glUseProgram(_shaderProgramRGBA);
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBA, f->glGetUniformLocation(_shaderProgramRGBA, "texture1"), "texture1");
    DMH_DEBUG_OPENGL_glUniform1i(f->glGetUniformLocation(_shaderProgramRGBA, "texture1"), 0); // set it manually
    f->glUniform1i(f->glGetUniformLocation(_shaderProgramRGBA, "texture1"), 0); // set it manually
    DMH_DEBUG_OPENGL_glUniformMatrix4fv(_shaderModelMatrixRGBA, 1, GL_FALSE, modelMatrix.constData(), modelMatrix);
    f->glUniformMatrix4fv(_shaderModelMatrixRGBA, 1, GL_FALSE, modelMatrix.constData());
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBA, f->glGetUniformLocation(_shaderProgramRGBA, "view"), "view");
    DMH_DEBUG_OPENGL_glUniformMatrix4fv(f->glGetUniformLocation(_shaderProgramRGBA, "view"), 1, GL_FALSE, viewMatrix.constData(), viewMatrix);
    f->glUniformMatrix4fv(f->glGetUniformLocation(_shaderProgramRGBA, "view"), 1, GL_FALSE, viewMatrix.constData());

    DMH_DEBUG_OPENGL_glUseProgram(_shaderProgramRGB);
    f->glUseProgram(_shaderProgramRGB);
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGB, f->glGetUniformLocation(_shaderProgramRGB, "texture1"), "texture1");
    DMH_DEBUG_OPENGL_glUniform1i(f->glGetUniformLocation(_shaderProgramRGB, "texture1"), 0); // set it manually
    f->glUniform1i(f->glGetUniformLocation(_shaderProgramRGB, "texture1"), 0); // set it manually
    DMH_DEBUG_OPENGL_glUniformMatrix4fv(_shaderModelMatrixRGB, 1, GL_FALSE, modelMatrix.constData(), modelMatrix);
    f->glUniformMatrix4fv(_shaderModelMatrixRGB, 1, GL_FALSE, modelMatrix.constData());
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGB, f->glGetUniformLocation(_shaderProgramRGB, "view"), "view");
    DMH_DEBUG_OPENGL_glUniformMatrix4fv(f->glGetUniformLocation(_shaderProgramRGB, "view"), 1, GL_FALSE, viewMatrix.constData(), viewMatrix);
    f->glUniformMatrix4fv(f->glGetUniformLocation(_shaderProgramRGB, "view"), 1, GL_FALSE, viewMatrix.constData());

    // Projection - note, this is set later when resizing the window
    updateProjectionMatrix();

    _initialized = true;
}

void PublishGLTextRenderer::cleanupGL()
{
    _initialized = false;

    stop();

    deleteStrips();
    // A finished job's text stays the newest text; its strips are drawn again once there is a context
    adoptPreparedDocumentOnly();
    _recreateContent = true;

    if(_encounter)
        _encounter->getLayerScene().playerGLUninitialize();

    _projectionMatrix.setToIdentity();

    destroyShaders();

    PublishGLRenderer::cleanupGL();
}

void PublishGLTextRenderer::resizeGL(int w, int h)
{
    _targetSize = QSize(w, h);
    qDebug() << "[PublishGLTextRenderer] Resize w: " << w << ", h: " << h;

    _scene.setTargetSize(_targetSize);
    if(_encounter)
        _encounter->getLayerScene().playerGLResize(w, h);
    updateSceneRect();
    updateProjectionMatrix();

    emit updateWidget();
}

void PublishGLTextRenderer::paintGL()
{
    if((!_initialized) || (!_encounter) || (!_targetSize.isValid()) || (!_targetWidget) || (!_targetWidget->context()))
        return;

    if(_encounter->getLayerScene().playerGLUpdate())
        updateProjectionMatrix();

    QOpenGLFunctions *f = _targetWidget->context()->functions();
    QOpenGLExtraFunctions *e = _targetWidget->context()->extraFunctions();
    if((!f) || (!e))
        return;

    DMH_DEBUG_OPENGL_PAINTGL();

    // Laid out again whenever the text, the window, the turn, the scene or the screen's pixel ratio changed. An edited
    // text prepared by the worker thread is swapped in first (its strips are uploaded, not drawn).
    const TextLayout layout = computeTextLayout();
    if(_prepared)
        adoptPrepared(layout, f);
    if((_recreateContent) || (layout != _layout))
        recreateContent(layout);

    advanceScroll();

    // Clear the full viewport to the background color to avoid artifacts outside the scissor region
    f->glClearColor(_color.redF(), _color.greenF(), _color.blueF(), 1.0f);
    f->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if(!_scissorRect.isEmpty())
    {
        qreal pixelRatio = _targetWidget->devicePixelRatio();
        f->glEnable(GL_SCISSOR_TEST);
        f->glScissor(static_cast<GLint>(static_cast<qreal>(_scissorRect.x()) * pixelRatio),
                     static_cast<GLint>(static_cast<qreal>(_scissorRect.y()) * pixelRatio),
                     static_cast<GLsizei>(static_cast<qreal>(_scissorRect.width()) * pixelRatio),
                     static_cast<GLsizei>(static_cast<qreal>(_scissorRect.height()) * pixelRatio));
    }

    DMH_DEBUG_OPENGL_glUseProgram(_shaderProgramRGB);
    f->glUseProgram(_shaderProgramRGB);
    DMH_DEBUG_OPENGL_glUniformMatrix4fv(_shaderProjectionMatrixRGB, 1, GL_FALSE, _projectionMatrix.constData(), _projectionMatrix);
    f->glUniformMatrix4fv(_shaderProjectionMatrixRGB, 1, GL_FALSE, _projectionMatrix.constData());
    _encounter->getLayerScene().playerGLPaint(f, _shaderProgramRGB, _shaderModelMatrixRGB, _projectionMatrix.constData());
    DMH_DEBUG_OPENGL_glUseProgram(_shaderProgramRGB);
    f->glUseProgram(_shaderProgramRGB);

    paintText(f);

    if(!_scissorRect.isEmpty())
        f->glDisable(GL_SCISSOR_TEST);
}

void PublishGLTextRenderer::setTextDocument(QTextDocument* document)
{
    if(!document)
        return;

    // Shown already: prepared on the worker thread while the old text keeps moving. A text that comes while a job runs
    // waits; only the newest one is kept.
    if((_initialized) && (_layout.isValid()) && (_encounter))
    {
        if(_prepareThread)
        {
            delete _pendingDocument;
            _pendingDocument = document;
        }
        else
        {
            startPreparation(document);
        }
        return;
    }

    // Not shown yet: laid out at the next frame. An older text still on its way is out of date.
    finishPreparation();
    if(_prepared)
    {
        delete _prepared->document;
        _prepared.reset();
    }
    delete _pendingDocument;
    _pendingDocument = nullptr;

    delete _document;
    _document = document;
    _recreateContent = true;

    emit updateWidget();
}

void PublishGLTextRenderer::updateProjectionMatrix()
{
    if((_shaderProgramRGB == 0) || (!_targetSize.isValid()) || (!_targetWidget) || (!_targetWidget->context()))
        return;

    QOpenGLFunctions *f = _targetWidget->context()->functions();
    if(!f)
        return;

    QSizeF transformedTarget;
    if((!_encounter) || (_encounter->getLayerScene().sceneSize().isEmpty()))
        transformedTarget = getRotatedSizeF();
    else
        transformedTarget = getRotatedTargetSizeF().scaled(_scene.getSceneRect().size(), Qt::KeepAspectRatioByExpanding);

    _projectionMatrix.setToIdentity();
    _projectionMatrix.rotate(_rotation, 0.0, 0.0, -1.0);
    _projectionMatrix.ortho(-transformedTarget.width() / 2, transformedTarget.width() / 2, -transformedTarget.height() / 2, transformedTarget.height() / 2, 0.1f, 1000.f);

    if((!_encounter) || (_encounter->getLayerScene().sceneSize().isEmpty()))
    {
        _scissorRect = QRect();
        return;
    }

    QSizeF scissorSize = getRotatedSizeF().scaled(_targetSize, Qt::KeepAspectRatio);

    _scissorRect.setX((_targetSize.width() - scissorSize.width()) / 2.0);
    _scissorRect.setY((_targetSize.height() - scissorSize.height()) / 2.0);
    _scissorRect.setWidth(scissorSize.width());
    _scissorRect.setHeight(scissorSize.height());
}

void PublishGLTextRenderer::setRotation(int rotation)
{
    updateSceneRect();

    PublishGLRenderer::setRotation(rotation);
}

void PublishGLTextRenderer::rewind()
{
    _textPos = 0.0;
    _elapsed.invalidate();
    emit updateWidget();
}

void PublishGLTextRenderer::play()
{
    if((!_encounter) || (!_encounter->getAnimated()) || (_playing))
        return;

    _playing = true;
    // The clock starts with the first frame drawn, so the time until then isn't scrolled at once
    _elapsed.invalidate();
    _frameClock.start();
    emit playPauseChanged(true);
    emit updateWidget();
}

void PublishGLTextRenderer::stop()
{
    _frameTimer.stop();
    if(!_playing)
        return;

    _playing = false;
    _elapsed.invalidate();
    emit playPauseChanged(false);
    // Drawn once more, on whole device pixels
    emit updateWidget();
}

void PublishGLTextRenderer::playPause(bool play)
{
    if(play)
        PublishGLTextRenderer::play();
    else
        PublishGLTextRenderer::stop();
}

void PublishGLTextRenderer::contentChanged()
{
    _recreateContent = true;
    emit updateWidget();
}

void PublishGLTextRenderer::layerAdded(Layer* layer)
{
    if((!layer) || (!_initialized))
        return;

    layer->playerSetShaders(_shaderProgramRGB, _shaderModelMatrixRGB, _shaderProjectionMatrixRGB, _shaderProgramRGBA, _shaderModelMatrixRGBA, _shaderProjectionMatrixRGBA, _shaderAlphaRGBA);
    emit updateWidget();
}

void PublishGLTextRenderer::handleFrameSwapped()
{
    if(!_playing)
        return;

    // With vsync the frame has just been shown: ask for the next one. Without vsync, frames are held back a little.
    const qint64 sinceLastFrame = _frameClock.isValid() ? _frameClock.elapsed() : MIN_FRAME_INTERVAL_MS;
    if(sinceLastFrame < MIN_FRAME_INTERVAL_MS)
    {
        if(!_frameTimer.isActive())
            _frameTimer.start(static_cast<int>(MIN_FRAME_INTERVAL_MS - sinceLastFrame));
        return;
    }

    _frameClock.start();
    emit updateWidget();
}

QSizeF PublishGLTextRenderer::getRotatedSizeF()
{
    return (_rotation % 180 == 0) ? _scene.getSceneRect().size() : _scene.getSceneRect().size().transposed();
}

QSizeF PublishGLTextRenderer::getRotatedTargetSizeF()
{
    return (_rotation % 180 == 0) ? _targetSize.toSizeF() : _targetSize.transposed().toSizeF();
}

PublishGLTextRenderer::TextLayout PublishGLTextRenderer::computeTextLayout()
{
    TextLayout layout;
    const QSizeF rotatedTarget = getRotatedTargetSizeF();
    if((!_encounter) || (!_targetWidget) || (rotatedTarget.isEmpty()))
        return layout;

    // The same content space as updateProjectionMatrix: the scene if there is one (fitted into the window), the
    // turned window otherwise
    const QSizeF sceneSize = _encounter->getLayerScene().sceneSize();
    if(sceneSize.isEmpty())
    {
        layout.area = rotatedTarget;
        layout.extents = rotatedTarget;
    }
    else
    {
        layout.area = sceneSize;
        layout.extents = rotatedTarget.scaled(sceneSize, Qt::KeepAspectRatioByExpanding);
    }

    layout.unitsPerPixel = layout.extents.width() / rotatedTarget.width();
    layout.pixelRatio = _targetWidget->devicePixelRatioF();
    layout.layoutWidth = qMax(1, qRound(layout.area.width() / layout.unitsPerPixel));
    layout.textWidth = _encounter->getTextWidth();
    return layout;
}

void PublishGLTextRenderer::recreateContent(const TextLayout& layout)
{
    // Called from paintGL: the GL context is current
    deleteStrips();
    _recreateContent = false;

    const qreal oldTextHeight = _textHeight;
    _layout = layout;
    _imageWidth = 0;
    _imageHeight = 0;
    _textHeight = 0.0;

    if((!_document) || (!_layout.isValid()))
        return;

    layoutDocument(_document, _layout, _imageWidth, _imageHeight, _textHeight);
    if((_imageWidth <= 0) || (_imageHeight <= 0))
        return;

    // Edited while it scrolls: the text keeps its place relative to its length
    if((oldTextHeight > 0.0) && (!qFuzzyCompare(oldTextHeight, _textHeight)))
        _textPos *= _textHeight / oldTextHeight;

    const int stripCount = (_imageHeight + STRIP_HEIGHT - 1) / STRIP_HEIGHT;
    _strips.fill(nullptr, stripCount);
}

void PublishGLTextRenderer::advanceScroll()
{
    if((!_playing) || (!_encounter) || (!_layout.isValid()))
        return;

    // The scroll follows the time between frames, so it moves evenly whatever the screen's refresh rate
    qint64 stepNs = 0;
    if(_elapsed.isValid())
        stepNs = qMin(_elapsed.nsecsElapsed(), MAX_SCROLL_STEP_NS);
    _elapsed.start();

    const qreal speed = static_cast<qreal>(_encounter->getScrollSpeed()) * _layout.area.height() / SCROLL_SPEED_DIVISOR;
    _textPos += speed * static_cast<qreal>(stepNs) / NANOSECONDS_PER_SECOND;
}

void PublishGLTextRenderer::paintText(QOpenGLFunctions* f)
{
    if((!f) || (!_encounter) || (_strips.isEmpty()) || (!_layout.isValid()))
        return;

    const qreal stripScale = _layout.unitsPerPixel / _layout.pixelRatio;
    const qreal areaTop = _layout.area.height() / TEXT_HALF_DIVISOR;
    const qreal areaBottom = -areaTop;

    // Content position of the text's left and bottom edges. An animated text starts just below the area and moves
    // up; a still text shows its top at the top of the area.
    qreal left = -_layout.area.width() / TEXT_HALF_DIVISOR;
    qreal bottom = _encounter->getAnimated() ? (areaBottom - _textHeight + _textPos) : (areaTop - _textHeight);

    // Not moving: placed on whole device pixels, so the text is sharp
    if(!_playing)
    {
        auto snap = [stripScale](qreal value, qreal extent) {
            const qreal origin = -extent / TEXT_HALF_DIVISOR;
            return origin + std::round((value - origin) / stripScale) * stripScale;
        };
        left = snap(left, _layout.extents.width());
        bottom = snap(bottom, _layout.extents.height());
    }

    const qreal lookahead = static_cast<qreal>(STRIP_LOOKAHEAD * STRIP_HEIGHT) * stripScale;

    // The strips are premultiplied (smooth edges without dark fringes)
    f->glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    for(int i = 0; i < _strips.count(); ++i)
    {
        const int topRow = i * STRIP_HEIGHT;
        const int rows = qMin(STRIP_HEIGHT, _imageHeight - topRow);
        const qreal stripBottom = bottom + static_cast<qreal>(_imageHeight - topRow - rows) * stripScale;
        const qreal stripTop = stripBottom + static_cast<qreal>(rows) * stripScale;

        // Only the strips on screen, and the next ones to come, are kept
        if((stripTop < areaBottom - lookahead) || (stripBottom > areaTop + lookahead))
        {
            delete _strips[i];
            _strips[i] = nullptr;
            continue;
        }

        if(!_strips.at(i))
            _strips[i] = createStrip(i, f);

        PublishGLImage* strip = _strips.at(i);
        if((!strip) || (stripTop <= areaBottom) || (stripBottom >= areaTop))
            continue;

        strip->setPositionScale(static_cast<float>(left), static_cast<float>(stripBottom), static_cast<float>(stripScale));
        DMH_DEBUG_OPENGL_glUniformMatrix4fv(_shaderModelMatrixRGB, 1, GL_FALSE, strip->getMatrixData(), strip->getMatrix());
        f->glUniformMatrix4fv(_shaderModelMatrixRGB, 1, GL_FALSE, strip->getMatrixData());
        strip->paintGL(f, nullptr);
    }

    // Back to the Player's Window's blending (PublishGLFrame::initializeGL)
    f->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

PublishGLImage* PublishGLTextRenderer::createStrip(int index, QOpenGLFunctions* f)
{
    if((!_document) || (!f) || (_imageWidth <= 0))
        return nullptr;

    return createStripTexture(drawStripImage(_document, _layout, _imageWidth, _imageHeight, index), f);
}

PublishGLImage* PublishGLTextRenderer::createStripTexture(const QImage& image, QOpenGLFunctions* f)
{
    // Called from paintGL: the GL context is current
    if((image.isNull()) || (!f))
        return nullptr;

    PublishGLImage* strip = new PublishGLImage(image, GL_LINEAR, false, true);

    // Smooth sampling must not wrap around to the strip's other edge
    f->glBindTexture(GL_TEXTURE_2D, strip->getTextureID());
    f->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    f->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    return strip;
}

void PublishGLTextRenderer::layoutDocument(QTextDocument* document, const TextLayout& layout, int& imageWidth, int& imageHeight, qreal& textHeight)
{
    imageWidth = 0;
    imageHeight = 0;
    textHeight = 0.0;
    if((!document) || (!layout.isValid()))
        return;

    // The text width is a margin on both sides, as in the editor
    const qreal margin = static_cast<qreal>(layout.layoutWidth) * (FULL_PERCENT - layout.textWidth) / HALF_PERCENT_DIVISOR;
    QTextFrame* rootFrame = document->rootFrame();
    QTextFrameFormat frameFormat = rootFrame->frameFormat();
    frameFormat.setLeftMargin(margin);
    frameFormat.setRightMargin(margin);
    rootFrame->setFrameFormat(frameFormat);
    document->setTextWidth(layout.layoutWidth);

    imageWidth = qCeil(static_cast<qreal>(layout.layoutWidth) * layout.pixelRatio);
    imageHeight = qCeil(document->size().height() * layout.pixelRatio);
    if((imageWidth <= 0) || (imageHeight <= 0))
    {
        imageWidth = 0;
        imageHeight = 0;
        return;
    }

    const qreal stripScale = layout.unitsPerPixel / layout.pixelRatio;
    textHeight = static_cast<qreal>(imageHeight) * stripScale;
}

QImage PublishGLTextRenderer::drawStripImage(QTextDocument* document, const TextLayout& layout, int imageWidth, int imageHeight, int index)
{
    const int topRow = index * STRIP_HEIGHT;
    const int rows = qMin(STRIP_HEIGHT, imageHeight - topRow);
    if((!document) || (imageWidth <= 0) || (rows <= 0) || (!layout.isValid()))
        return QImage();

    // Drawn in the text's logical pixels, onto device pixels
    const qreal logicalTop = static_cast<qreal>(topRow) / layout.pixelRatio;
    const qreal logicalHeight = static_cast<qreal>(rows) / layout.pixelRatio;

    QImage stripImage(imageWidth, rows, QImage::Format_RGBA8888_Premultiplied);
    stripImage.fill(Qt::transparent);
    QPainter painter(&stripImage);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.scale(layout.pixelRatio, layout.pixelRatio);
    painter.translate(0.0, -logicalTop);
    document->drawContents(&painter, QRectF(0.0, logicalTop, static_cast<qreal>(layout.layoutWidth), logicalHeight));
    painter.end();

    return stripImage;
}

bool PublishGLTextRenderer::isStripNeeded(const TextLayout& layout, int imageHeight, qreal textHeight, qreal textPos, bool animated, int index)
{
    // The same placement as paintText (without its snapping to device pixels, which is less than a pixel)
    const int topRow = index * STRIP_HEIGHT;
    const int rows = qMin(STRIP_HEIGHT, imageHeight - topRow);
    if((rows <= 0) || (!layout.isValid()))
        return false;

    const qreal stripScale = layout.unitsPerPixel / layout.pixelRatio;
    const qreal areaTop = layout.area.height() / TEXT_HALF_DIVISOR;
    const qreal areaBottom = -areaTop;
    const qreal bottom = animated ? (areaBottom - textHeight + textPos) : (areaTop - textHeight);
    const qreal stripBottom = bottom + static_cast<qreal>(imageHeight - topRow - rows) * stripScale;
    const qreal stripTop = stripBottom + static_cast<qreal>(rows) * stripScale;
    const qreal lookahead = static_cast<qreal>(STRIP_LOOKAHEAD * STRIP_HEIGHT) * stripScale;
    return (stripTop >= areaBottom - lookahead) && (stripBottom <= areaTop + lookahead);
}

void PublishGLTextRenderer::startPreparation(QTextDocument* document)
{
    if(!document)
        return;

    std::shared_ptr<PreparedText> job = std::make_shared<PreparedText>();
    job->document = document;
    job->layout = _layout;

    // Where the text will be: its place relative to its length is kept (as in recreateContent)
    const qreal oldTextHeight = _textHeight;
    const qreal textPos = _textPos;
    const bool animated = _encounter ? _encounter->getAnimated() : false;
    QThread* rendererThread = thread();

    // The job owns the document while it runs, on its own thread (so the document's layout timers belong there), and
    // hands it back to this thread when done. It touches nothing else of the renderer.
    _prepareThread = QThread::create([job, oldTextHeight, textPos, animated, rendererThread]() {
        layoutDocument(job->document, job->layout, job->imageWidth, job->imageHeight, job->textHeight);

        qreal newPos = textPos;
        if((oldTextHeight > 0.0) && (job->textHeight > 0.0))
            newPos *= job->textHeight / oldTextHeight;

        const int stripCount = (job->imageHeight + STRIP_HEIGHT - 1) / STRIP_HEIGHT;
        for(int i = 0; i < stripCount; ++i)
        {
            if(isStripNeeded(job->layout, job->imageHeight, job->textHeight, newPos, animated, i))
                job->stripImages.insert(i, drawStripImage(job->document, job->layout, job->imageWidth, job->imageHeight, i));
        }

        job->document->moveToThread(rendererThread);
    });

    document->moveToThread(_prepareThread);
    _preparing = job;

    // The job's number tells a late signal from a job that was already waited for (finishPreparation) from this one
    const quint64 generation = ++_prepareGeneration;
    connect(_prepareThread, &QThread::finished, this, [this, generation]() {
        if(generation == _prepareGeneration)
            handlePreparationFinished();
    }, Qt::QueuedConnection);
    _prepareThread->start(QThread::LowPriority);
}

void PublishGLTextRenderer::handlePreparationFinished()
{
    if(!_prepareThread)
        return;

    _prepareThread->wait();
    delete _prepareThread;
    _prepareThread = nullptr;

    std::shared_ptr<PreparedText> job = std::move(_preparing);
    _preparing.reset();

    // A newer text came meanwhile: this one is out of date
    if(_pendingDocument)
    {
        if(job)
            delete job->document;

        QTextDocument* next = _pendingDocument;
        _pendingDocument = nullptr;
        setTextDocument(next);
        return;
    }

    if(!job)
        return;

    if(_prepared)
        delete _prepared->document;
    _prepared = job;

    // No GL context any more (the window was cleaned up meanwhile): keep the text, draw it again later
    if(!_initialized)
        adoptPreparedDocumentOnly();

    emit updateWidget();
}

void PublishGLTextRenderer::adoptPrepared(const TextLayout& layout, QOpenGLFunctions* f)
{
    // Called from paintGL: the GL context is current
    std::shared_ptr<PreparedText> job = std::move(_prepared);
    _prepared.reset();
    if(!job)
        return;

    delete _document;
    _document = job->document;
    job->document = nullptr;

    // The window, turn, scene or text width changed while the job ran: laid out again here
    if((_recreateContent) || (job->layout != layout) || (job->imageHeight <= 0))
    {
        _recreateContent = true;
        return;
    }

    deleteStrips();
    const qreal oldTextHeight = _textHeight;
    _layout = job->layout;
    _imageWidth = job->imageWidth;
    _imageHeight = job->imageHeight;
    _textHeight = job->textHeight;
    if((oldTextHeight > 0.0) && (!qFuzzyCompare(oldTextHeight, _textHeight)))
        _textPos *= _textHeight / oldTextHeight;

    const int stripCount = (_imageHeight + STRIP_HEIGHT - 1) / STRIP_HEIGHT;
    _strips.fill(nullptr, stripCount);
    for(auto it = job->stripImages.cbegin(); it != job->stripImages.cend(); ++it)
    {
        if((it.key() >= 0) && (it.key() < stripCount))
            _strips[it.key()] = createStripTexture(it.value(), f);
    }
}

void PublishGLTextRenderer::adoptPreparedDocumentOnly()
{
    // No GL here: only the document is taken, its strips are drawn again from it
    if(!_prepared)
        return;

    delete _document;
    _document = _prepared->document;
    _prepared.reset();
    _recreateContent = true;
}

void PublishGLTextRenderer::finishPreparation()
{
    if(!_prepareThread)
        return;

    // The job ends by itself (one layout and a few strips); its result is dropped, and its late signal ignored
    _prepareThread->wait();
    delete _prepareThread;
    _prepareThread = nullptr;
    ++_prepareGeneration;

    if(_preparing)
        delete _preparing->document;
    _preparing.reset();
}

void PublishGLTextRenderer::deleteStrips()
{
    // Called with the GL context current (paintGL, cleanupGL)
    qDeleteAll(_strips);
    _strips.clear();
}

void PublishGLTextRenderer::updateSceneRect()
{
    if((!_encounter) || (_encounter->getLayerScene().sceneSize().isEmpty()))
    {
        _scene.deriveSceneRectFromSize(_targetSize.toSizeF());
        qDebug() << "[PublishGLTextRenderer] scene rect updated from target size to " << _scene.getSceneRect();
    }
    else
    {
        _scene.deriveSceneRectFromSize(_encounter->getLayerScene().sceneSize());
        qDebug() << "[PublishGLTextRenderer] scene rect updated from layer scene to " << _scene.getSceneRect();
    }
}

void PublishGLTextRenderer::createShaders()
{
    int  success;
    char infoLog[512];

    // Set up the rendering context, load shaders and other resources, etc.:
    QOpenGLFunctions *f = _targetWidget->context()->functions();
    if(!f)
        return;

    const char *vertexShaderSourceRGB = "#version 410 core\n"
        "layout (location = 0) in vec3 aPos;   // the position variable has attribute position 0\n"
        "layout (location = 1) in vec3 aColor; // the color variable has attribute position 1\n"
        "layout (location = 2) in vec2 aTexCoord;\n"
        "uniform mat4 model;\n"
        "uniform mat4 view;\n"
        "uniform mat4 projection;\n"
        "out vec3 ourColor; // output a color to the fragment shader\n"
        "out vec2 TexCoord;\n"
        "void main()\n"
        "{\n"
        "   // note that we read the multiplication from right to left\n"
        "   gl_Position = projection * view * model * vec4(aPos, 1.0); // gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
        "   ourColor = aColor; // set ourColor to the input color we got from the vertex data\n"
        "   TexCoord = aTexCoord;\n"
        "}\0";

    unsigned int vertexShaderRGB;
    vertexShaderRGB = f->glCreateShader(GL_VERTEX_SHADER);
    f->glShaderSource(vertexShaderRGB, 1, &vertexShaderSourceRGB, NULL);
    f->glCompileShader(vertexShaderRGB);

    f->glGetShaderiv(vertexShaderRGB, GL_COMPILE_STATUS, &success);
    if(!success)
    {
        f->glGetShaderInfoLog(vertexShaderRGB, 512, NULL, infoLog);
        qDebug() << "[PublishGLTextRenderer] ERROR::SHADER::VERTEX::COMPILATION_FAILED: " << infoLog;
        return;
    }

    const char *fragmentShaderSourceRGB = "#version 410 core\n"
        "out vec4 FragColor;\n"
        "in vec3 ourColor;\n"
        "in vec2 TexCoord;\n"
        "uniform sampler2D texture1;\n"
        "void main()\n"
        "{\n"
        "    FragColor = texture(texture1, TexCoord);\n"
        "}\0";

    unsigned int fragmentShaderRGB;
    fragmentShaderRGB = f->glCreateShader(GL_FRAGMENT_SHADER);
    f->glShaderSource(fragmentShaderRGB, 1, &fragmentShaderSourceRGB, NULL);
    f->glCompileShader(fragmentShaderRGB);

    f->glGetShaderiv(fragmentShaderRGB, GL_COMPILE_STATUS, &success);
    if(!success)
    {
        f->glGetShaderInfoLog(fragmentShaderRGB, 512, NULL, infoLog);
        qDebug() << "[PublishGLTextRenderer] ERROR::SHADER::FRAGMENT::COMPILATION_FAILED: " << infoLog;
        return;
    }

    _shaderProgramRGB = f->glCreateProgram();
    DMH_DEBUG_OPENGL_glCreateProgram(_shaderProgramRGB, "_shaderProgramRGB");

    f->glAttachShader(_shaderProgramRGB, vertexShaderRGB);
    f->glAttachShader(_shaderProgramRGB, fragmentShaderRGB);
    f->glLinkProgram(_shaderProgramRGB);

    f->glGetProgramiv(_shaderProgramRGB, GL_LINK_STATUS, &success);
    if(!success) {
        f->glGetProgramInfoLog(_shaderProgramRGB, 512, NULL, infoLog);
        qDebug() << "[PublishGLTextRenderer] ERROR::SHADER::PROGRAM::COMPILATION_FAILED: " << infoLog;
        return;
    }

    DMH_DEBUG_OPENGL_glUseProgram(_shaderProgramRGB);
    f->glUseProgram(_shaderProgramRGB);
    f->glDeleteShader(vertexShaderRGB);
    f->glDeleteShader(fragmentShaderRGB);
    _shaderModelMatrixRGB = f->glGetUniformLocation(_shaderProgramRGB, "model");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGB, _shaderModelMatrixRGB, "model");
    _shaderProjectionMatrixRGB = f->glGetUniformLocation(_shaderProgramRGB, "projection");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGB, _shaderProjectionMatrixRGB, "projection");

    const char *vertexShaderSourceRGBA = "#version 410 core\n"
        "layout (location = 0) in vec3 aPos;   // the position variable has attribute position 0\n"
        "layout (location = 1) in vec3 aColor; // the color variable has attribute position 1\n"
        "layout (location = 2) in vec2 aTexCoord;\n"
        "uniform mat4 model;\n"
        "uniform mat4 view;\n"
        "uniform mat4 projection;\n"
        "uniform float alpha;\n"
        "out vec4 ourColor; // output a color to the fragment shader\n"
        "out vec2 TexCoord;\n"
        "void main()\n"
        "{\n"
        "   // note that we read the multiplication from right to left\n"
        "   gl_Position = projection * view * model * vec4(aPos, 1.0); // gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
        "   ourColor = vec4(aColor, alpha); // set ourColor to the input color we got from the vertex data\n"
        "   TexCoord = aTexCoord;\n"
        "}\0";

    unsigned int vertexShaderRGBA;
    vertexShaderRGBA = f->glCreateShader(GL_VERTEX_SHADER);
    f->glShaderSource(vertexShaderRGBA, 1, &vertexShaderSourceRGBA, NULL);
    f->glCompileShader(vertexShaderRGBA);

    f->glGetShaderiv(vertexShaderRGBA, GL_COMPILE_STATUS, &success);
    if(!success)
    {
        f->glGetShaderInfoLog(vertexShaderRGBA, 512, NULL, infoLog);
        qDebug() << "[PublishGLTextRenderer] ERROR::SHADER::VERTEX::COMPILATION_FAILED: " << infoLog;
        return;
    }

    const char *fragmentShaderSourceRGBA = "#version 410 core\n"
        "out vec4 FragColor;\n"
        "in vec4 ourColor;\n"
        "in vec2 TexCoord;\n"
        "uniform sampler2D texture1;\n"
        "void main()\n"
        "{\n"
        "    FragColor = texture(texture1, TexCoord) * ourColor;\n"
        "}\0";

    unsigned int fragmentShaderRGBA;
    fragmentShaderRGBA = f->glCreateShader(GL_FRAGMENT_SHADER);
    f->glShaderSource(fragmentShaderRGBA, 1, &fragmentShaderSourceRGBA, NULL);
    f->glCompileShader(fragmentShaderRGBA);

    f->glGetShaderiv(fragmentShaderRGBA, GL_COMPILE_STATUS, &success);
    if(!success)
    {
        f->glGetShaderInfoLog(fragmentShaderRGBA, 512, NULL, infoLog);
        qDebug() << "[PublishGLTextRenderer] ERROR::SHADER::FRAGMENT::COMPILATION_FAILED: " << infoLog;
        return;
    }

    _shaderProgramRGBA = f->glCreateProgram();
    DMH_DEBUG_OPENGL_glCreateProgram(_shaderProgramRGBA, "_shaderProgramRGBA");

    f->glAttachShader(_shaderProgramRGBA, vertexShaderRGBA);
    f->glAttachShader(_shaderProgramRGBA, fragmentShaderRGBA);
    f->glLinkProgram(_shaderProgramRGBA);

    f->glGetProgramiv(_shaderProgramRGBA, GL_LINK_STATUS, &success);
    if(!success) {
        f->glGetProgramInfoLog(_shaderProgramRGBA, 512, NULL, infoLog);
        qDebug() << "[PublishGLTextRenderer] ERROR::SHADER::PROGRAM::COMPILATION_FAILED: " << infoLog;
        return;
    }

    DMH_DEBUG_OPENGL_glUseProgram(_shaderProgramRGBA);
    f->glUseProgram(_shaderProgramRGBA);
    f->glDeleteShader(vertexShaderRGBA);
    f->glDeleteShader(fragmentShaderRGBA);
    _shaderModelMatrixRGBA = f->glGetUniformLocation(_shaderProgramRGBA, "model");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBColor, _shaderModelMatrixRGBA, "model");
    _shaderProjectionMatrixRGBA = f->glGetUniformLocation(_shaderProgramRGBA, "projection");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBColor, _shaderProjectionMatrixRGBA, "projection");
    _shaderAlphaRGBA = f->glGetUniformLocation(_shaderProgramRGBA, "alpha");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBA, _shaderAlphaRGBA, "alpha");

    const char *vertexShaderSourceRGBColor = "#version 410 core\n"
        "layout (location = 0) in vec3 aPos;   // the position variable has attribute position 0\n"
        "layout (location = 1) in vec3 aColor; // the color variable has attribute position 1\n"
        "layout (location = 2) in vec2 aTexCoord;\n"
        "uniform mat4 model;\n"
        "uniform mat4 view;\n"
        "uniform mat4 projection;\n"
        "uniform vec4 inColor;\n"
        "out vec4 ourColor; // output a color to the fragment shader\n"
        "out vec2 TexCoord;\n"
        "void main()\n"
        "{\n"
        "   // note that we read the multiplication from right to left\n"
        "   gl_Position = projection * view * model * vec4(aPos, 1.0); // gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
        "   ourColor = inColor; // set ourColor to the input color we got from the vertex data\n"
        "   TexCoord = aTexCoord;\n"
        "}\0";

    unsigned int vertexShaderRGBColor;
    vertexShaderRGBColor = f->glCreateShader(GL_VERTEX_SHADER);
    f->glShaderSource(vertexShaderRGBColor, 1, &vertexShaderSourceRGBColor, NULL);
    f->glCompileShader(vertexShaderRGBColor);

    f->glGetShaderiv(vertexShaderRGBColor, GL_COMPILE_STATUS, &success);
    if(!success)
    {
        f->glGetShaderInfoLog(vertexShaderRGBColor, 512, NULL, infoLog);
        qDebug() << "[PublishGLTextRenderer] ERROR::SHADER::VERTEX::COMPILATION_FAILED: " << infoLog;
        return;
    }

    const char *fragmentShaderSourceRGBColor = "#version 410 core\n"
        "out vec4 FragColor;\n"
        "in vec4 ourColor;\n"
        "in vec2 TexCoord;\n"
        "uniform sampler2D texture1;\n"
        "void main()\n"
        "{\n"
        "    FragColor = ourColor;\n"
        "}\0";

    unsigned int fragmentShaderRGBColor;
    fragmentShaderRGBColor = f->glCreateShader(GL_FRAGMENT_SHADER);
    f->glShaderSource(fragmentShaderRGBColor, 1, &fragmentShaderSourceRGBColor, NULL);
    f->glCompileShader(fragmentShaderRGBColor);

    f->glGetShaderiv(fragmentShaderRGBColor, GL_COMPILE_STATUS, &success);
    if(!success)
    {
        f->glGetShaderInfoLog(fragmentShaderRGBColor, 512, NULL, infoLog);
        qDebug() << "[PublishGLTextRenderer] ERROR::SHADER::FRAGMENT::COMPILATION_FAILED: " << infoLog;
        return;
    }

    _shaderProgramRGBColor = f->glCreateProgram();
    DMH_DEBUG_OPENGL_glCreateProgram(_shaderProgramRGBColor, "_shaderProgramRGBColor");

    f->glAttachShader(_shaderProgramRGBColor, vertexShaderRGBColor);
    f->glAttachShader(_shaderProgramRGBColor, fragmentShaderRGBColor);
    f->glLinkProgram(_shaderProgramRGBColor);

    f->glGetProgramiv(_shaderProgramRGBColor, GL_LINK_STATUS, &success);
    if(!success) {
        f->glGetProgramInfoLog(_shaderProgramRGBColor, 512, NULL, infoLog);
        qDebug() << "[PublishGLTextRenderer] ERROR::SHADER::PROGRAM::COMPILATION_FAILED: " << infoLog;
        return;
    }

    DMH_DEBUG_OPENGL_glUseProgram(_shaderProgramRGBColor);
    f->glUseProgram(_shaderProgramRGBColor);
    f->glDeleteShader(vertexShaderRGBColor);
    f->glDeleteShader(fragmentShaderRGBColor);
    _shaderModelMatrixRGBColor = f->glGetUniformLocation(_shaderProgramRGBColor, "model");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBColor, _shaderModelMatrixRGBColor, "model");
    _shaderProjectionMatrixRGBColor = f->glGetUniformLocation(_shaderProgramRGBColor, "projection");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBColor, _shaderProjectionMatrixRGBColor, "projection");
    _shaderRGBColor = f->glGetUniformLocation(_shaderProgramRGBColor, "inColor");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBColor, _shaderRGBColor, "inColor");
}

void PublishGLTextRenderer::destroyShaders()
{
    if((_targetWidget) && (_targetWidget->context()))
    {
        QOpenGLFunctions *f = _targetWidget->context()->functions();
        if(f)
        {
            if(_shaderProgramRGB > 0)
            {
                DMH_DEBUG_OPENGL_Singleton::removeProgram(_shaderProgramRGB);
                f->glDeleteProgram(_shaderProgramRGB);
            }
            if(_shaderProgramRGBA > 0)
            {
                DMH_DEBUG_OPENGL_Singleton::removeProgram(_shaderProgramRGBA);
                f->glDeleteProgram(_shaderProgramRGBA);
            }
            if(_shaderProgramRGBColor > 0)
            {
                DMH_DEBUG_OPENGL_Singleton::removeProgram(_shaderProgramRGBColor);
                f->glDeleteProgram(_shaderProgramRGBColor);
            }
        }
    }

    _shaderProgramRGB = 0;
    _shaderModelMatrixRGB = 0;
    _shaderProjectionMatrixRGB = 0;
    _shaderProgramRGBA = 0;
    _shaderModelMatrixRGBA = 0;
    _shaderProjectionMatrixRGBA = 0;
    _shaderAlphaRGBA = 0;
    _shaderProgramRGBColor = 0;
    _shaderModelMatrixRGBColor = 0;
    _shaderProjectionMatrixRGBColor = 0;
    _shaderRGBColor = 0;
}
