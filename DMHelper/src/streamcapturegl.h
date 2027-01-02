#ifndef STREAMCAPTUREGL_H
#define STREAMCAPTUREGL_H

#include "istreamframesource.h"
#include <QElapsedTimer>
#include <QOpenGLExtraFunctions>
#include <QSize>
#include <QString>

class QOpenGLContext;

// Captures the finished frame of a QOpenGLWidget for streaming without stalling
// rendering: a scaling, flipping blit into a capture framebuffer, then an
// asynchronous read into one of two pixel buffers guarded by fences. A read is
// collected (mapped and copied) only once its fence has signalled.
//
// Every method that touches OpenGL has "GL" in its name and must be called with
// the widget's context current. The object itself is plain data otherwise.
class StreamCaptureGL
{
public:
    enum CaptureResult
    {
        CaptureResult_Captured = 0,
        CaptureResult_RateLimited,      // too soon after the previous capture
        CaptureResult_Unsupported,      // OpenGL too old or software rendering
        CaptureResult_Inactive
    };

    StreamCaptureGL();
    ~StreamCaptureGL();

    // GUI thread, no GL: what to produce and where to send it.
    void configure(const QSize& outputSize, int framesPerSecond, IStreamFrameSink* sink);
    void setActive(bool active);
    bool isActive() const;
    QSize outputSize() const;
    QString errorMessage() const;
    bool hasPendingRead() const;
    // Milliseconds until the rate limit allows another capture (0 if allowed now).
    int msUntilNextCapture() const;

    // At the end of paintGL: sourceFbo is the widget's framebuffer, sourceSize its size in device pixels.
    CaptureResult captureGL(GLuint sourceFbo, const QSize& sourceSize);
    // Copies out a finished read, if any; never waits.
    void collectGL();
    // Frees the GL objects; only touches GL if the creating context is current.
    void cleanupGL();

private:
    bool initializeGL();
    void createTargetsGL();
    void releaseTargetsGL();

    static constexpr int PBO_COUNT = 2;

    QOpenGLContext* _context;
    QOpenGLExtraFunctions* _gl;
    bool _initialized;
    bool _supported;
    bool _active;
    QString _errorMessage;
    QSize _outputSize;
    QSize _targetSize;          // size the GL objects were created for
    int _frameIntervalMs;
    IStreamFrameSink* _sink;
    QElapsedTimer _sinceCapture;

    GLuint _captureFbo;
    GLuint _captureRenderbuffer;
    GLuint _pbo[PBO_COUNT];
    GLsync _fence[PBO_COUNT];
    qint64 _captureTimeUs[PBO_COUNT];
    int _nextPbo;
    QElapsedTimer _clock;
};

#endif // STREAMCAPTUREGL_H
