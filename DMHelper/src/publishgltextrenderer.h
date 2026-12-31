#ifndef PUBLISHGLTEXTRENDERER_H
#define PUBLISHGLTEXTRENDERER_H

#include "publishglrenderer.h"
#include "publishglscene.h"
#include <QElapsedTimer>
#include <QList>
#include <QMatrix4x4>
#include <QTimer>

class PublishGLImage;
class EncounterText;
class Layer;
class QTextDocument;

// Draws a text entry on the Player's Window. The text is laid out at the width it is shown at on the Player's Window,
// in its device pixels, and drawn in horizontal strips: only the strips on screen (and the next one) are kept as
// textures, so long texts never need one huge texture. An animated text scrolls once per shown frame (driven by the
// window's frameSwapped), its position computed from the time since the last frame.
class PublishGLTextRenderer : public PublishGLRenderer
{
    Q_OBJECT
public:
    // Takes ownership of document: a copy of the editor's document (QTextDocument::clone)
    PublishGLTextRenderer(EncounterText* encounter, QTextDocument* document, QObject *parent = nullptr);
    virtual ~PublishGLTextRenderer() override;

    virtual CampaignObjectBase* getObject() override;
    virtual QColor getBackgroundColor() override;

    // DMH OpenGL renderer calls
    virtual void rendererActivated(QOpenGLWidget* glWidget) override;
    virtual void rendererDeactivated() override;
    virtual bool deleteOnDeactivation() override;
    virtual QRect getScissorRect() override;

    virtual void setBackgroundColor(const QColor& color) override;

    // Standard OpenGL calls
    virtual void initializeGL() override;
    virtual void cleanupGL() override;
    virtual void resizeGL(int w, int h) override;
    virtual void paintGL() override;

    // Replaces the shown text. Takes ownership of document (a clone of the editor's document).
    void setTextDocument(QTextDocument* document);

public slots:
    // DMH OpenGL renderer calls
    virtual void updateProjectionMatrix() override;
    virtual void setRotation(int rotation) override;

    virtual void rewind();
    virtual void play();
    virtual void stop();
    virtual void playPause(bool play);

signals:
    void playPauseChanged(bool playing);

protected slots:
    void contentChanged();
    void layerAdded(Layer* layer);
    void handleFrameSwapped();

protected:
    // Where and how big the text is drawn. Content units are the units of the GL scene: the scene (background
    // layers) size if there is one, otherwise the Player's Window's logical pixels (turned with the window).
    struct TextLayout
    {
        QSizeF area;            // the area the text is shown in, in content units
        QSizeF extents;         // the whole window, in content units
        qreal unitsPerPixel;    // content units per logical pixel of the window
        qreal pixelRatio;       // device pixels per logical pixel
        int layoutWidth;        // the text's layout width, in logical pixels
        int textWidth;          // the entry's text width, percent

        bool isValid() const;
        bool operator==(const TextLayout& other) const;
        bool operator!=(const TextLayout& other) const { return !operator==(other); }
    };

    QSizeF getRotatedSizeF();
    QSizeF getRotatedTargetSizeF();
    TextLayout computeTextLayout();
    void recreateContent(const TextLayout& layout);
    void advanceScroll();
    void paintText(QOpenGLFunctions* f);
    PublishGLImage* createStrip(int index, QOpenGLFunctions* f);
    void deleteStrips();
    void updateSceneRect();

    virtual void createShaders();
    void destroyShaders();

    EncounterText* _encounter;
    QTextDocument* _document;
    QSize _targetSize;
    QColor _color;
    PublishGLScene _scene;
    bool _initialized;
    unsigned int _shaderProgramRGB;
    int _shaderModelMatrixRGB;
    int _shaderProjectionMatrixRGB;
    unsigned int _shaderProgramRGBA;
    int _shaderModelMatrixRGBA;
    int _shaderProjectionMatrixRGBA;
    int _shaderAlphaRGBA;
    unsigned int _shaderProgramRGBColor;
    int _shaderModelMatrixRGBColor;
    int _shaderProjectionMatrixRGBColor;
    int _shaderRGBColor;
    QMatrix4x4 _projectionMatrix;
    QRect _scissorRect;

    TextLayout _layout;
    QList<PublishGLImage*> _strips;
    int _imageWidth;        // device pixels
    int _imageHeight;       // device pixels
    qreal _textHeight;      // content units

    qreal _textPos;         // how far the animated text has scrolled, in content units
    bool _playing;
    QElapsedTimer _elapsed; // time since the last scroll step (invalid: not started yet)
    QElapsedTimer _frameClock; // time since the last frame was requested
    QTimer _frameTimer;     // holds back the next frame when frames come faster than vsync (vsync off)

    bool _recreateContent;
};

#endif // PUBLISHGLTEXTRENDERER_H
