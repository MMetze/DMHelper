#ifndef PUBLISHGLFRAME_H
#define PUBLISHGLFRAME_H

#include "overlayrenderer.h"
#include "publishgltransition.h"
#include <QOpenGLWidget>

class PublishGLRenderer;
class PublishGLImage;
class StreamCaptureGL;
class QTimer;


class PublishGLFrame : public QOpenGLWidget
{
    Q_OBJECT
public:
    PublishGLFrame(QWidget *parent = nullptr);
    virtual ~PublishGLFrame() override;

    bool isInitialized() const;
    PublishGLRenderer* getRenderer() const;
    OverlayRenderer* getOverlayRenderer() const;

    // Share on network: an optional capture run at the end of every paint (not owned).
    void setStreamCapture(StreamCaptureGL* capture);
    StreamCaptureGL* getStreamCapture() const;
    // Size of the widget's framebuffer in device pixels.
    QSize deviceFrameSize() const;

    // A logical widget position as a 0-1 "publish position" inside the renderer's scissor
    // rect (the touch-table coordinates BattleFrame converts to the scene). False outside it.
    static bool convertWindowPosition(const QPointF& position, const QRect& scissorRect, QPointF& result);

    // A grabbed frame as the opaque picture the window shows. The Player's Window is opaque, but soft effects (lights,
    // fog edges, anti-aliased text) leave alpha below 1 in its framebuffer, and grabFramebuffer() calls the bytes
    // premultiplied: converting them later divides the colours by that alpha and shifts them (flames turn green). The
    // same bytes are read as straight alpha instead and the alpha dropped, so the colours stay exactly as drawn.
    static QImage opaqueFrame(QImage frame);

signals:
    void publishMouseDown(const QPointF& position);
    void publishMouseMove(const QPointF& position);
    void publishMouseRelease(const QPointF& position);
    // A viewer pinged this publish position (dev/specs/viewer-interaction.md); name is empty for anonymous viewers
    void publishPing(const QPointF& position, const QColor& colour, const QString& name);
    // The active renderer was set, replaced or removed
    void rendererChanged();
    void frameResized(const QSize& newSize);
    void labelResized(const QSize& newSize);
    // Emitted after each paint while a stream capture is set (StreamCaptureGL::CaptureResult).
    void streamCaptureResult(int result);

public slots:
    void cleanup();
    void updateWidget();

    // Debug: a millisecond clock drawn on the player window (and so in the stream),
    // to measure Share on network delay by photographing the TV and a phone together.
    void setDebugClockVisible(bool visible);

    // Copies out a finished capture read without waiting for the next paint.
    void collectStreamCaptureGL();
    // Frees the capture's GL objects and removes the capture.
    void releaseStreamCaptureGL();

    void setRenderer(PublishGLRenderer* renderer);
    void clearRenderer();

    void setBackgroundColor(const QColor& color);

    // Transition from one published renderer to the next (DMHelper::PublishTransition)
    void setTransition(int type, int durationMs);

    // Viewer ping at a logical widget position: emits publishPing when it is inside the picture.
    void requestPing(const QPointF& logicalPos, const QColor& colour, const QString& name = QString());

protected:
    virtual void mousePressEvent(QMouseEvent* event) override;
    virtual void mouseMoveEvent(QMouseEvent* event) override;
    virtual void mouseReleaseEvent(QMouseEvent* event) override;

    virtual void initializeGL() override;
    virtual void resizeGL(int w, int h) override;
    virtual void paintGL() override;

    bool convertMousePosition(QMouseEvent& event, const QRect& scissorRect, QPointF& result);
    void paintDebugClockGL();
    // The current frame without overlays, debug clock or stream capture
    QImage grabContentFrame();

protected slots:
    void initializeRenderer();
    void handleFrameSwapped();

private:
    bool _initialized;
    QSize _targetSize;
    PublishGLRenderer* _renderer;
    OverlayRenderer* _overlayRenderer;
    StreamCaptureGL* _streamCapture;
    QTimer* _debugClockTimer;

    bool _showOverlays;
    PublishGLTransition _transition;
};

#endif // PUBLISHGLFRAME_H
