#include "layereffect.h"
#include "publishglrenderer.h"
#include "layereffectsettings.h"
#include "glslsimplexnoise.h"
#include "dmh_opengl.h"
#include <QImage>
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QMatrix4x4>
#include <QTimerEvent>

const qreal LAYEREFFECT_SPEED_FACTOR = 1.0 / 100000.0;
const qreal LAYEREFFECT_MORPH_FACTOR = 1.0 / 1000000.0;
const int LAYEREFFECT_PREVIEWSIZE = 512;
const int LAYEREFFECT_TIMERPERIOD = 30;

// Keys of the settings state (getSettingsState)
static const char* const SETTINGS_KEY_WIDTH = "width";
static const char* const SETTINGS_KEY_HEIGHT = "height";
static const char* const SETTINGS_KEY_THICKNESS = "thickness";
static const char* const SETTINGS_KEY_DIRECTION = "direction";
static const char* const SETTINGS_KEY_SPEED = "speed";
static const char* const SETTINGS_KEY_MORPH = "morph";
static const char* const SETTINGS_KEY_COLOR = "color";

const char *vertexShaderSourceRGBColor = "#version 410 core\n"
                                         "layout (location = 0) in vec3 aPos;   // the position variable has attribute position 0\n"
                                         "layout (location = 1) in vec3 aColor; // the color variable has attribute position 1\n"
                                         "layout (location = 2) in vec2 aTexCoord;\n"
                                         "uniform mat4 model;\n"
                                         "uniform mat4 view;\n"
                                         "uniform mat4 projection;\n"
                                         "//uniform float alpha;\n"
                                         "//out vec4 ourColor; // output a color to the fragment shader\n"
                                         "out vec2 TexCoord;\n"
                                         "void main()\n"
                                         "{\n"
                                         "   // note that we read the multiplication from right to left\n"
                                         "   gl_Position = projection * view * model * vec4(aPos, 1.0); // gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
                                         "   //ourColor = vec4(aColor, alpha); // set ourColor to the input color we got from the vertex data\n"
                                         "   TexCoord = aTexCoord;\n"
                                         "}\0";

// Fragment shader - simplex noise clouds (GLSL_SIMPLEX_NOISE_3D goes between the header and main)
static const char *cloudsFragmentShaderHeader = "#version 410 core\n"
    "out vec4 FragColor;\n"
    "//in vec4 ourColor;\n"
    "in vec2 TexCoord;\n"
    "uniform vec2 u_resolution;\n"
    "uniform float u_time;\n"
    "uniform float u_width;\n"
    "uniform float u_height;\n"
    "uniform float u_thickness;\n"
    "uniform vec3 u_velocity;\n"
    "uniform vec4 u_color;\n"
    "\n";

static const char *cloudsFragmentShaderMain =
    "\n"
    "void main(void) {\n"
    "    //vec4 color = vec4(vec3(0.0), 1.0);\n"
    "    //vec2 pixel = 0.3/u_resolution.xy;\n"
    "    //vec2 pixel = vec2(50.0/u_resolution.x, 150.0/u_resolution.y);\n"
    "    vec2 pixel = vec2(u_width/u_resolution.x, u_height/u_resolution.y);\n"
    "    vec2 st = TexCoord * pixel;\n"
    "    \n"
    "    //float d2 = snoise(vec2(st * 5. + u_time/5.0)) * 0.5 + 0.5;\n"
    "    //float d3 = snoise(vec3(st * 5. + u_time/10.0, u_time/10.0)) * 0.5 + 0.5;\n"
    "    //float d3 = snoise(vec3(st.x + u_time/3000.0, st.y + u_time/9000.0, u_time/30000.0)) * 0.4 + 0.6;\n"
    "    float d3 = snoise(vec3(st.x + u_time*u_velocity.x, st.y + u_time*u_velocity.y, u_time*u_velocity.z)) * (1.0 - u_thickness) + u_thickness;\n"
    "    \n"
    "    //color += mix(d2, d3, step(0.5, st.x));\n"
    "    \n"
    "    //FragColor = vec4(d3,d3,d3,d3);\n"
    "    //FragColor = d3 * u_color;\n"
    "    FragColor = vec4(u_color.rgb, d3 * u_color.a);\n"
    "}\n";

LayerEffect::LayerEffect(const QString& name, int order, QObject *parent) :
    Layer{name, order, parent},
    _graphicsItem(nullptr),
    _scene(nullptr),
    _shaderFragmentResolution(0),
    _shaderFragmentTime(0),
    _shaderFragmentWidth(0),
    _shaderFragmentHeight(0),
    _shaderFragmentThickness(0),
    _shaderFragmentVelocity(0),
    _shaderFragmentColor(0),
    _timerId(0),
    _milliseconds(0),
    _xVelocity(0.f),
    _yVelocity(0.f),
    _morphVelocity(0.f)
{
    setEffectWidth(LayerEffectSettings::defaultWidth);
    setEffectHeight(LayerEffectSettings::defaultHeight);
    setEffectThickness(LayerEffectSettings::defaultThickness);
    setEffectDirection(LayerEffectSettings::defaultDirection);
    setEffectSpeed(LayerEffectSettings::defaultSpeed);
    setEffectMorph(LayerEffectSettings::defaultMorph);
    setEffectColor(QColor(LayerEffectSettings::defaultColor));
}

LayerEffect::~LayerEffect()
{
    cleanupDM();
    cleanupPlayer();
}

void LayerEffect::inputXML(const QDomElement &element, bool isImport)
{
    setEffectWidth(element.attribute("effectWidth", QString::number(LayerEffectSettings::defaultWidth)).toInt());
    setEffectHeight(element.attribute("effectHeight", QString::number(LayerEffectSettings::defaultHeight)).toInt());
    setEffectThickness(element.attribute("effectThickness", QString::number(LayerEffectSettings::defaultThickness)).toInt());
    setEffectDirection(element.attribute("effectDirection", QString::number(LayerEffectSettings::defaultDirection)).toInt());
    setEffectSpeed(element.attribute("effectSpeed", QString::number(LayerEffectSettings::defaultSpeed)).toInt());
    setEffectMorph(element.attribute("effectMorph", QString::number(LayerEffectSettings::defaultMorph)).toInt());
    setEffectColor(QColor(element.attribute("effectColor", QColor(LayerEffectSettings::defaultColor).name())));

    Layer::inputXML(element, isImport);
}

QRectF LayerEffect::boundingRect() const
{
    return QRectF();
}

QImage LayerEffect::getLayerIcon() const
{
    return resourceIcon(QString(":/img/data/icon_clouds.png"));
}

bool LayerEffect::defaultShader() const
{
    return false;
}

bool LayerEffect::hasSettings() const
{
    return true;
}

QVariantMap LayerEffect::getSettingsState() const
{
    QVariantMap state;
    state.insert(QString::fromLatin1(SETTINGS_KEY_WIDTH), _effectWidth);
    state.insert(QString::fromLatin1(SETTINGS_KEY_HEIGHT), _effectHeight);
    state.insert(QString::fromLatin1(SETTINGS_KEY_THICKNESS), _effectThickness);
    state.insert(QString::fromLatin1(SETTINGS_KEY_DIRECTION), _effectDirection);
    state.insert(QString::fromLatin1(SETTINGS_KEY_SPEED), _effectSpeed);
    state.insert(QString::fromLatin1(SETTINGS_KEY_MORPH), _effectMorph);
    state.insert(QString::fromLatin1(SETTINGS_KEY_COLOR), _effectColor);
    return state;
}

void LayerEffect::restoreSettingsState(const QVariantMap& state)
{
    if(state.isEmpty())
        return;

    setEffectWidth(state.value(QString::fromLatin1(SETTINGS_KEY_WIDTH), _effectWidth).toInt());
    setEffectHeight(state.value(QString::fromLatin1(SETTINGS_KEY_HEIGHT), _effectHeight).toInt());
    setEffectThickness(state.value(QString::fromLatin1(SETTINGS_KEY_THICKNESS), _effectThickness).toInt());
    setEffectDirection(state.value(QString::fromLatin1(SETTINGS_KEY_DIRECTION), _effectDirection).toInt());
    setEffectSpeed(state.value(QString::fromLatin1(SETTINGS_KEY_SPEED), _effectSpeed).toInt());
    setEffectMorph(state.value(QString::fromLatin1(SETTINGS_KEY_MORPH), _effectMorph).toInt());
    setEffectColor(state.value(QString::fromLatin1(SETTINGS_KEY_COLOR), _effectColor).value<QColor>());

    // The DM's preview, as the settings dialog leaves it
    applySize(_size);
}

DMHelper::LayerType LayerEffect::getType() const
{
    return DMHelper::LayerType_Effect;
}

Layer* LayerEffect::clone() const
{
    LayerEffect* newLayer = new LayerEffect(_name, _order);

    copyBaseValues(newLayer);

    return newLayer;
}

void LayerEffect::applyOrder(int order)
{
    if(_graphicsItem)
        _graphicsItem->setZValue(order);
}

void LayerEffect::applyLayerVisibleDM(bool layerVisible)
{
    if(_graphicsItem)
        _graphicsItem->setVisible(layerVisible);
}

void LayerEffect::applyLayerVisiblePlayer(bool layerVisible)
{
    Q_UNUSED(layerVisible);
}

void LayerEffect::applyOpacity(qreal opacity)
{
    _opacityReference = opacity;

    if(_graphicsItem)
        _graphicsItem->setOpacity(opacity);
}

void LayerEffect::applyPosition(const QPoint& position)
{
    if(_graphicsItem)
        _graphicsItem->setPos(position);
}

void LayerEffect::applySize(const QSize& size)
{
    if(_graphicsItem)
    {
        QImage effectImage = LayerEffectSettings::createNoiseImage(QSize(LAYEREFFECT_PREVIEWSIZE, LAYEREFFECT_PREVIEWSIZE),
                                                                   static_cast<qreal>(_effectWidth) / 10.f,
                                                                   static_cast<qreal>(_effectHeight) / 10.f,
                                                                   _effectColor,
                                                                   static_cast<qreal>(_effectThickness) / 100.f);
        _graphicsItem->setPixmap(QPixmap::fromImage(effectImage.scaled(size)));
    }
}

void LayerEffect::dmInitialize(QGraphicsScene* scene)
{
    if(!scene)
        return;

    if(_graphicsItem)
    {
        qDebug() << "[LayerEffect] ERROR: dmInitialize called although the graphics item already exists!";
        return;
    }

    QImage effectImage = LayerEffectSettings::createNoiseImage(QSize(LAYEREFFECT_PREVIEWSIZE, LAYEREFFECT_PREVIEWSIZE),
                                                               static_cast<qreal>(_effectWidth) / 10.f,
                                                               static_cast<qreal>(_effectHeight) / 10.f,
                                                               _effectColor,
                                                               static_cast<qreal>(_effectThickness) / 100.f);
    _graphicsItem = scene->addPixmap(QPixmap::fromImage(effectImage.scaled(_size)));

    if(_graphicsItem)
    {
        _graphicsItem->setShapeMode(QGraphicsPixmapItem::BoundingRectShape);
        _graphicsItem->setPos(_position);
        _graphicsItem->setFlag(QGraphicsItem::ItemIsMovable, false);
        _graphicsItem->setFlag(QGraphicsItem::ItemIsSelectable, false);
        _graphicsItem->setZValue(getOrder());
    }

    Layer::dmInitialize(scene);
}

void LayerEffect::dmUninitialize()
{
    cleanupDM();
}

void LayerEffect::dmUpdate()
{
}

void LayerEffect::playerGLInitialize(PublishGLRenderer* renderer, PublishGLScene* scene)
{
    _scene = scene;
    Layer::playerGLInitialize(renderer, scene);

    if((_timerId == 0) && (renderer))
    {
        connect(this, &LayerEffect::update, renderer, &PublishGLRenderer::updateWidget);
        _timerId = startTimer(30);
    }
}

void LayerEffect::playerGLUninitialize()
{
    cleanupPlayer();
}

void LayerEffect::playerGLPaint(QOpenGLFunctions* functions, GLint defaultModelMatrix, const GLfloat* projectionMatrix)
{
    Q_UNUSED(defaultModelMatrix);
    Q_UNUSED(projectionMatrix);

    DMH_DEBUG_OPENGL_PAINTGL();

    if(_shaderProgramRGBA == 0)
        createShaders();

    if(_VAO == 0)
        createObjects();

    if((!QOpenGLContext::currentContext()) || (!functions))
        return;

    QOpenGLExtraFunctions *e = QOpenGLContext::currentContext()->extraFunctions();
    if(!e)
        return;

    DMH_DEBUG_OPENGL_glUseProgram(_shaderProgramRGBA);
    functions->glUseProgram(_shaderProgramRGBA);
    DMH_DEBUG_OPENGL_glUniformMatrix4fv4(_shaderProjectionMatrixRGBA, 1, GL_FALSE, projectionMatrix);
    functions->glUniformMatrix4fv(_shaderProjectionMatrixRGBA, 1, GL_FALSE, projectionMatrix);

    QMatrix4x4 modelMatrix;
    DMH_DEBUG_OPENGL_glUniformMatrix4fv(_shaderModelMatrixRGBA, 1, GL_FALSE, modelMatrix.constData(), modelMatrix);
    functions->glUniformMatrix4fv(_shaderModelMatrixRGBA, 1, GL_FALSE, modelMatrix.constData());

    DMH_DEBUG_OPENGL_glUniform2f(_shaderFragmentResolution, 20.f, 20.f);
    functions->glUniform2f(_shaderFragmentResolution, 20.f, 20.f);
    DMH_DEBUG_OPENGL_glUniform1f(_shaderFragmentTime, _milliseconds);
    functions->glUniform1f(_shaderFragmentTime, _milliseconds);
    DMH_DEBUG_OPENGL_glUniform1f(_shaderFragmentWidth, static_cast<qreal>(_effectWidth) / 10.f);
    functions->glUniform1f(_shaderFragmentWidth, static_cast<qreal>(_effectWidth) / 10.f);
    DMH_DEBUG_OPENGL_glUniform1f(_shaderFragmentHeight, static_cast<qreal>(_effectHeight) / 10.f);
    functions->glUniform1f(_shaderFragmentHeight, static_cast<qreal>(_effectHeight) / 10.f);
    DMH_DEBUG_OPENGL_glUniform1f(_shaderFragmentThickness, static_cast<qreal>(_effectThickness) / 100.f);
    functions->glUniform1f(_shaderFragmentThickness, static_cast<qreal>(_effectThickness) / 100.f);
    DMH_DEBUG_OPENGL_glUniform3f(_shaderFragmentVelocity, _xVelocity, _yVelocity, _morphVelocity);
    functions->glUniform3f(_shaderFragmentVelocity, _xVelocity, _yVelocity, _morphVelocity);
    DMH_DEBUG_OPENGL_glUniform4f(_shaderFragmentColor, _effectColor.redF(), _effectColor.greenF(), _effectColor.blueF(), _opacityReference);
    functions->glUniform4f(_shaderFragmentColor, _effectColor.redF(), _effectColor.greenF(), _effectColor.blueF(), _opacityReference);

    e->glBindVertexArray(_VAO);
    functions->glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

void LayerEffect::playerGLResize(int w, int h)
{
    Q_UNUSED(w);
    Q_UNUSED(h);

    destroyObjects();
    destroyShaders();
}

void LayerEffect::playerSetShaders(unsigned int programRGB, int modelMatrixRGB, int projectionMatrixRGB, unsigned int programRGBA, int modelMatrixRGBA, int projectionMatrixRGBA, int alphaRGBA)
{
    Q_UNUSED(programRGB);
    Q_UNUSED(modelMatrixRGB);
    Q_UNUSED(projectionMatrixRGB);
    Q_UNUSED(programRGBA);
    Q_UNUSED(modelMatrixRGBA);
    Q_UNUSED(projectionMatrixRGBA);
    Q_UNUSED(alphaRGBA);
}

bool LayerEffect::playerIsInitialized()
{
    return _scene != nullptr;
}

void LayerEffect::initialize(const QSize& sceneSize)
{
    if(getSize().isEmpty())
        setSize(sceneSize);
}

void LayerEffect::uninitialize()
{
}

void LayerEffect::editSettings()
{
    LayerEffectSettings* dlg = new LayerEffectSettings();

    connect(dlg, &LayerEffectSettings::effectWidthChanged, this, &LayerEffect::setEffectWidth);
    connect(dlg, &LayerEffectSettings::effectHeightChanged, this, &LayerEffect::setEffectHeight);
    connect(dlg, &LayerEffectSettings::effectThicknessChanged, this, &LayerEffect::setEffectThickness);
    connect(dlg, &LayerEffectSettings::effectDirectionChanged, this, &LayerEffect::setEffectDirection);
    connect(dlg, &LayerEffectSettings::effectSpeedChanged, this, &LayerEffect::setEffectSpeed);
    connect(dlg, &LayerEffectSettings::effectMorphChanged, this, &LayerEffect::setEffectMorph);
    connect(dlg, &LayerEffectSettings::effectColorChanged, this, &LayerEffect::setEffectColor);

    dlg->setEffectWidth(_effectWidth);
    dlg->setEffectHeight(_effectHeight);
    dlg->setEffectThickness(_effectThickness);
    dlg->setEffectDirection(_effectDirection);
    dlg->setEffectSpeed(_effectSpeed);
    dlg->setEffectMorph(_effectMorph);
    dlg->setEffectColor(_effectColor);

    dlg->exec();

    if(_graphicsItem)
    {
        QImage effectImage = LayerEffectSettings::createNoiseImage(QSize(LAYEREFFECT_PREVIEWSIZE, LAYEREFFECT_PREVIEWSIZE),
                                                                   static_cast<qreal>(_effectWidth) / 10.f,
                                                                   static_cast<qreal>(_effectHeight) / 10.f,
                                                                   _effectColor,
                                                                   static_cast<qreal>(_effectThickness) / 100.f);
        _graphicsItem->setPixmap(QPixmap::fromImage(effectImage.scaled(_size)));
    }

    dlg->deleteLater();
}

void LayerEffect::setEffectWidth(int width)
{
    if(_effectWidth == width)
        return;

    _effectWidth = width;
    emit dirty();
    emit update();
}

void LayerEffect::setEffectHeight(int height)
{
    if(_effectHeight == height)
        return;

    _effectHeight = height;
    emit dirty();
    emit update();
}

void LayerEffect::setEffectThickness(int thickness)
{
    if(_effectThickness == thickness)
        return;

    _effectThickness = thickness;
    emit dirty();
    emit update();
}

void LayerEffect::setEffectDirection(int direction)
{
    if(_effectDirection == direction)
        return;

    _effectDirection = direction;
    velocityChanged();
    emit dirty();
    emit update();
}

void LayerEffect::setEffectSpeed(int speed)
{
    if(_effectSpeed == speed)
        return;

    _effectSpeed = speed;
    velocityChanged();
    emit dirty();
    emit update();
}

void LayerEffect::setEffectMorph(int morph)
{
    if(_effectMorph == morph)
        return;

    _effectMorph = morph;
    velocityChanged();
    emit dirty();
    emit update();
}

void LayerEffect::setEffectColor(const QColor& color)
{
    if(_effectColor == color)
        return;

    _effectColor = color;
    emit dirty();
    emit update();
}

void LayerEffect::timerEvent(QTimerEvent *event)
{
    if((event) && (event->timerId() > 0) && (event->timerId() == _timerId))
    {
        _milliseconds += LAYEREFFECT_TIMERPERIOD;
        emit update();
    }
}

void LayerEffect::internalOutputXML(QDomDocument &doc, QDomElement &element, QDir& targetDirectory, bool isExport)
{
    if(_effectWidth != LayerEffectSettings::defaultWidth)
        element.setAttribute("effectWidth", _effectWidth);

    if(_effectHeight != LayerEffectSettings::defaultHeight)
        element.setAttribute("effectHeight", _effectHeight);

    if(_effectThickness != LayerEffectSettings::defaultThickness)
        element.setAttribute("effectThickness", _effectThickness);

    if(_effectDirection != LayerEffectSettings::defaultDirection)
        element.setAttribute("effectDirection", _effectDirection);

    if(_effectSpeed != LayerEffectSettings::defaultSpeed)
        element.setAttribute("effectSpeed", _effectSpeed);

    if(_effectMorph != LayerEffectSettings::defaultMorph)
        element.setAttribute("effectMorph", _effectMorph);

    if(_effectColor != QColor(LayerEffectSettings::defaultColor))
        element.setAttribute("effectColor", _effectColor.name());

    Layer::internalOutputXML(doc, element, targetDirectory, isExport);
}

void LayerEffect::velocityChanged()
{
    _xVelocity = -qSin(qDegreesToRadians(_effectDirection)) * _effectSpeed * LAYEREFFECT_SPEED_FACTOR;
    _yVelocity = -qCos(qDegreesToRadians(_effectDirection)) * _effectSpeed * LAYEREFFECT_SPEED_FACTOR;
    _morphVelocity = _effectMorph * LAYEREFFECT_MORPH_FACTOR;
}

void LayerEffect::cleanupDM()
{
    if(!_graphicsItem)
        return;

    if(_graphicsItem->scene())
        _graphicsItem->scene()->removeItem(_graphicsItem);

    delete _graphicsItem;
    _graphicsItem = nullptr;
}

void LayerEffect::cleanupPlayer()
{
    disconnect(this, &LayerEffect::update, nullptr, nullptr);

    if(_timerId > 0)
    {
        killTimer(_timerId);
        _timerId = 0;
    }

    destroyObjects();
    destroyShaders();

    _scene = nullptr;
}

void LayerEffect::createShaders()
{
    // Create the local shader program
    if((!QOpenGLContext::currentContext()) || (_shaderProgramRGBA != 0))
        return;

    QOpenGLFunctions *f = QOpenGLContext::currentContext()->functions();
    if(!f)
        return;

    int  success;
    char infoLog[512];

    const char * vertexSource = vertexShaderSourceRGBColor;
    unsigned int vertexShaderRGBA;
    vertexShaderRGBA = f->glCreateShader(GL_VERTEX_SHADER);
    f->glShaderSource(vertexShaderRGBA, 1, &vertexSource, NULL);
    f->glCompileShader(vertexShaderRGBA);

    f->glGetShaderiv(vertexShaderRGBA, GL_COMPILE_STATUS, &success);
    if(!success)
    {
        f->glGetShaderInfoLog(vertexShaderRGBA, 512, NULL, infoLog);
        qDebug() << "[LayerEffect] ERROR::SHADER::VERTEX::COMPILATION_FAILED: " << infoLog;
        return;
    }

    static const QByteArray fragmentShaderSource = QByteArray(cloudsFragmentShaderHeader) + GLSL_SIMPLEX_NOISE_3D + cloudsFragmentShaderMain;
    const char * fragmentSource = fragmentShaderSource.constData();
    unsigned int fragmentShaderRGBA;
    fragmentShaderRGBA = f->glCreateShader(GL_FRAGMENT_SHADER);
    f->glShaderSource(fragmentShaderRGBA, 1, &fragmentSource, NULL);
    f->glCompileShader(fragmentShaderRGBA);

    f->glGetShaderiv(fragmentShaderRGBA, GL_COMPILE_STATUS, &success);
    if(!success)
    {
        f->glGetShaderInfoLog(fragmentShaderRGBA, 512, NULL, infoLog);
        qDebug() << "[LayerEffect] ERROR::SHADER::FRAGMENT::COMPILATION_FAILED: " << infoLog;
        return;
    }

    _shaderProgramRGBA = f->glCreateProgram();
    DMH_DEBUG_OPENGL_glCreateProgram(_shaderProgramRGBA, "_shaderProgramRGBA");

    f->glAttachShader(_shaderProgramRGBA, vertexShaderRGBA);
    f->glAttachShader(_shaderProgramRGBA, fragmentShaderRGBA);
    f->glLinkProgram(_shaderProgramRGBA);

    f->glGetProgramiv(_shaderProgramRGBA, GL_LINK_STATUS, &success);
    if(!success)
    {
        f->glGetProgramInfoLog(_shaderProgramRGBA, 512, NULL, infoLog);
        qDebug() << "[LayerEffect] ERROR::SHADER::PROGRAM::COMPILATION_FAILED: " << infoLog;
        return;
    }

    DMH_DEBUG_OPENGL_glUseProgram(_shaderProgramRGBA);
    f->glUseProgram(_shaderProgramRGBA);
    f->glDeleteShader(vertexShaderRGBA);
    f->glDeleteShader(fragmentShaderRGBA);
    _shaderModelMatrixRGBA = f->glGetUniformLocation(_shaderProgramRGBA, "model");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBA, _shaderModelMatrixRGBA, "model");
    _shaderProjectionMatrixRGBA = f->glGetUniformLocation(_shaderProgramRGBA, "projection");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBA, _shaderProjectionMatrixRGBA, "projection");
    _shaderFragmentResolution = f->glGetUniformLocation(_shaderProgramRGBA, "u_resolution");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBA, _shaderFragmentResolution, "u_resolution");
    _shaderFragmentTime = f->glGetUniformLocation(_shaderProgramRGBA, "u_time");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBA, _shaderFragmentTime, "u_time");
    _shaderFragmentWidth = f->glGetUniformLocation(_shaderProgramRGBA, "u_width");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBA, _shaderFragmentWidth, "u_width");
    _shaderFragmentHeight = f->glGetUniformLocation(_shaderProgramRGBA, "u_height");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBA, _shaderFragmentHeight, "u_height");
    _shaderFragmentThickness = f->glGetUniformLocation(_shaderProgramRGBA, "u_thickness");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBA, _shaderFragmentThickness, "u_thickness");
    _shaderFragmentVelocity = f->glGetUniformLocation(_shaderProgramRGBA, "u_velocity");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBA, _shaderFragmentVelocity, "u_velocity");
    _shaderFragmentColor = f->glGetUniformLocation(_shaderProgramRGBA, "u_color");
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBA, _shaderFragmentColor, "u_color");

    qDebug() << "[LayerEffect] _shaderProgramRGBA: " << _shaderProgramRGBA << " _shaderModelMatrixRGBA: " << _shaderModelMatrixRGBA << " _shaderProjectionMatrixRGBA: " << _shaderProjectionMatrixRGBA; // << " _shaderAlphaRGBA: " << _shaderAlphaRGBA;
    qDebug() << "[LayerEffect] _shaderFragmentResolution: " << _shaderFragmentResolution << " _shaderFragmentTime: " << _shaderFragmentTime;

    QMatrix4x4 modelMatrix;
    QMatrix4x4 viewMatrix;
    viewMatrix.lookAt(QVector3D(0.f, 0.f, 500.f), QVector3D(0.f, 0.f, 0.f), QVector3D(0.f, 1.f, 0.f));

    DMH_DEBUG_OPENGL_glUniformMatrix4fv(_shaderModelMatrixRGBA, 1, GL_FALSE, modelMatrix.constData(), modelMatrix);
    f->glUniformMatrix4fv(_shaderModelMatrixRGBA, 1, GL_FALSE, modelMatrix.constData());
    DMH_DEBUG_OPENGL_Singleton::registerUniform(_shaderProgramRGBA, f->glGetUniformLocation(_shaderProgramRGBA, "view"), "view");
    DMH_DEBUG_OPENGL_glUniformMatrix4fv(f->glGetUniformLocation(_shaderProgramRGBA, "view"), 1, GL_FALSE, viewMatrix.constData(), viewMatrix);
    f->glUniformMatrix4fv(f->glGetUniformLocation(_shaderProgramRGBA, "view"), 1, GL_FALSE, viewMatrix.constData());
}

void LayerEffect::destroyShaders()
{
    if(QOpenGLContext::currentContext())
    {
        QOpenGLExtraFunctions *e = QOpenGLContext::currentContext()->extraFunctions();

        if((e) && (_shaderProgramRGBA > 0))
        {
            DMH_DEBUG_OPENGL_Singleton::removeProgram(_shaderProgramRGBA);
            e->glDeleteProgram(_shaderProgramRGBA);
        }
    }

    _shaderProgramRGBA = 0;
    _shaderModelMatrixRGBA = 0;
    _shaderProjectionMatrixRGBA = 0;
    _shaderFragmentResolution = 0;
    _shaderFragmentTime = 0;
    _shaderFragmentWidth = 0;
    _shaderFragmentHeight = 0;
    _shaderFragmentThickness = 0;
    _shaderFragmentVelocity = 0;
    _shaderFragmentColor = 0;
}

void LayerEffect::createObjects()
{
    if(!QOpenGLContext::currentContext())
        return;

    qDebug() << "[LayerEffect] Creating basic objects, size: " << _size;

    if(_size.isEmpty())
        return;

    // Set up the rendering context, load shaders and other resources, etc.:
    QOpenGLFunctions *f = QOpenGLContext::currentContext()->functions();
    QOpenGLExtraFunctions *e = QOpenGLContext::currentContext()->extraFunctions();
    if((!f) || (!e))
        return;

    float vertices[] = {
        // positions                                                   // colors           // texture coords
        (float)_size.width() / 2,  (float)_size.height() / 2, 0.0f,   1.0f, 1.0f, 1.0f,   1.0f, 1.0f,   // top right
        (float)_size.width() / 2, -(float)_size.height() / 2, 0.0f,   1.0f, 1.0f, 1.0f,   1.0f, 0.0f,   // bottom right
        -(float)_size.width() / 2, -(float)_size.height() / 2, 0.0f,   1.0f, 1.0f, 1.0f,   0.0f, 0.0f,   // bottom left
        -(float)_size.width() / 2,  (float)_size.height() / 2, 0.0f,   1.0f, 1.0f, 1.0f,   0.0f, 1.0f    // top left
    };

    unsigned int indices[] = {  // note that we start from 0!
        0, 1, 3,   // first triangle
        1, 2, 3    // second triangle
    };

    e->glGenVertexArrays(1, &_VAO);
    f->glGenBuffers(1, &_VBO);
    f->glGenBuffers(1, &_EBO);

    e->glBindVertexArray(_VAO);

    f->glBindBuffer(GL_ARRAY_BUFFER, _VBO);
    f->glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    f->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, _EBO);
    f->glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // position attribute
    f->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    f->glEnableVertexAttribArray(0);
    // color attribute
    f->glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3*sizeof(float)));
    f->glEnableVertexAttribArray(1);
    // texture attribute
    f->glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    f->glEnableVertexAttribArray(2);
}

void LayerEffect::destroyObjects()
{
    if(QOpenGLContext::currentContext())
    {
        QOpenGLFunctions *f = QOpenGLContext::currentContext()->functions();
        QOpenGLExtraFunctions *e = QOpenGLContext::currentContext()->extraFunctions();

        if((f) && (e))
        {
            if(_VAO > 0)
                e->glDeleteVertexArrays(1, &_VAO);

            if(_VBO > 0)
                f->glDeleteBuffers(1, &_VBO);

            if(_EBO > 0)
                f->glDeleteBuffers(1, &_EBO);
        }
    }

    _VAO = 0;
    _VBO = 0;
    _EBO = 0;
}
