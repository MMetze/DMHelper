#ifndef PLAYERWINDOWFRAMESOURCE_H
#define PLAYERWINDOWFRAMESOURCE_H

#include "istreamframesource.h"
#include <QObject>
#include <QPointer>
#include <memory>

class PublishGLFrame;
class StreamCaptureGL;
class QTimer;

// IStreamFrameSource for the published player window: captures the finished
// frame of PublishGLFrame (renderer, video maps and overlays) after each paint.
class PlayerWindowFrameSource : public QObject, public IStreamFrameSource
{
    Q_OBJECT
public:
    explicit PlayerWindowFrameSource(PublishGLFrame* frame, QObject* parent = nullptr);
    virtual ~PlayerWindowFrameSource() override;

    virtual bool startCapture(const QSize& maxStreamSize, int framesPerSecond) override;
    virtual void stopCapture() override;
    virtual bool isCapturing() const override;
    virtual QSize streamSize() const override;
    virtual void setFrameSink(IStreamFrameSink* sink) override;
    virtual QString lastError() const override;

    bool isWindowVisible() const;

    // Viewer input (dev/specs/viewer-interaction.md): a point 0-1 over the stream frame,
    // letterbox bars included, as a logical position in the player window. False while not
    // capturing or for a point in the bars.
    bool streamToWindow(const QPointF& normalized, QPointF& logicalPos) const;
    // The same mapping as the capture blit (StreamCaptureGL): the window is fitted into the
    // stream with its aspect ratio kept, centred.
    static bool mapStreamToWindow(const QPointF& normalized, const QSize& streamSize, const QSize& windowDeviceSize,
                                  qreal devicePixelRatio, QPointF& logicalPos);

public slots:
    void setWindowVisible(bool visible);

signals:
    void windowVisibilityChanged(bool visible);
    // The window's aspect ratio changed for good: the stream should restart at a new size.
    void streamSizeChangeRequested();

private slots:
    void handleCaptureResult(int result);
    void handleFrameResized();
    void checkStreamSize();

private:
    QPointer<PublishGLFrame> _frame;
    std::unique_ptr<StreamCaptureGL> _capture;
    QTimer* _collectTimer;      // collects a finished read when no paint follows
    QTimer* _deferredTimer;     // repaints once after a rate-limited paint
    QTimer* _resizeTimer;       // waits for resizing to settle
    IStreamFrameSink* _sink;
    QSize _maxStreamSize;
    QSize _streamSize;
    int _framesPerSecond;
    bool _capturing;
    bool _windowVisible;
};

#endif // PLAYERWINDOWFRAMESOURCE_H
