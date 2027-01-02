#include "streamcapturegl.h"
#include <QOpenGLContext>
#include <QDebug>
#include <cstring>

namespace
{
constexpr int MIN_GL_MAJOR = 3;
constexpr int MIN_GL_MINOR = 2;
constexpr int MIN_GLES_MAJOR = 3;
constexpr int BYTES_PER_PIXEL = 4;
constexpr int PACK_ALIGNMENT = 4;
constexpr int MS_PER_SECOND = 1000;
constexpr int RATE_LIMIT_SLACK_MS = 2;      // accept a capture slightly early rather than skip a frame
constexpr qint64 NS_PER_US = 1000;
const char* const SOFTWARE_RENDERERS[] = { "llvmpipe", "softpipe", "GDI Generic", "Microsoft Basic Render" };
}

StreamCaptureGL::StreamCaptureGL() :
    _context(nullptr),
    _gl(nullptr),
    _initialized(false),
    _supported(false),
    _active(false),
    _errorMessage(),
    _outputSize(),
    _targetSize(),
    _frameIntervalMs(0),
    _sink(nullptr),
    _sinceCapture(),
    _captureFbo(0),
    _captureRenderbuffer(0),
    _pbo{0, 0},
    _fence{nullptr, nullptr},
    _captureTimeUs{0, 0},
    _nextPbo(0),
    _clock()
{
    _clock.start();
}

StreamCaptureGL::~StreamCaptureGL()
{
    // No GL here: the owner calls cleanupGL with the context current.
    if(_captureFbo || _pbo[0] || _pbo[1])
        qWarning() << "[StreamCaptureGL] Destroyed without cleanupGL; GL objects leak until the context is destroyed";
}

void StreamCaptureGL::configure(const QSize& outputSize, int framesPerSecond, IStreamFrameSink* sink)
{
    _outputSize = outputSize;
    _frameIntervalMs = (framesPerSecond > 0) ? (MS_PER_SECOND / framesPerSecond) : 0;
    _sink = sink;
    _sinceCapture.invalidate();
}

void StreamCaptureGL::setActive(bool active)
{
    _active = active;
}

bool StreamCaptureGL::isActive() const
{
    return _active;
}

QSize StreamCaptureGL::outputSize() const
{
    return _outputSize;
}

QString StreamCaptureGL::errorMessage() const
{
    return _errorMessage;
}

bool StreamCaptureGL::hasPendingRead() const
{
    return (_fence[0] != nullptr) || (_fence[1] != nullptr);
}

int StreamCaptureGL::msUntilNextCapture() const
{
    if(!_sinceCapture.isValid())
        return 0;
    const qint64 remaining = _frameIntervalMs - RATE_LIMIT_SLACK_MS - _sinceCapture.elapsed();
    return remaining > 0 ? static_cast<int>(remaining) : 0;
}

bool StreamCaptureGL::initializeGL()
{
    if(_initialized)
        return _supported;

    _initialized = true;
    _context = QOpenGLContext::currentContext();
    if(!_context)
    {
        _errorMessage = QStringLiteral("No OpenGL context is current.");
        return false;
    }

    const QSurfaceFormat format = _context->format();
    const bool versionOk = _context->isOpenGLES() ? (format.majorVersion() >= MIN_GLES_MAJOR)
                                                  : ((format.majorVersion() > MIN_GL_MAJOR) ||
                                                     ((format.majorVersion() == MIN_GL_MAJOR) && (format.minorVersion() >= MIN_GL_MINOR)));
    _gl = _context->extraFunctions();
    const QString renderer = QString::fromLatin1(reinterpret_cast<const char*>(_gl->glGetString(GL_RENDERER)));
    bool software = false;
    for(const char* name : SOFTWARE_RENDERERS)
        software = software || renderer.contains(QLatin1String(name), Qt::CaseInsensitive);

    if((!versionOk) || software)
    {
        _errorMessage = software ? QStringLiteral("Sharing needs hardware OpenGL; this PC is using software rendering (%1).").arg(renderer)
                                 : QStringLiteral("Sharing needs OpenGL 3.2 or later; this PC has %1.%2.").arg(format.majorVersion()).arg(format.minorVersion());
        qCritical() << "[StreamCaptureGL]" << _errorMessage;
        _supported = false;
        return false;
    }

    qInfo() << "[StreamCaptureGL] Capture ready on OpenGL" << format.majorVersion() << "." << format.minorVersion() << renderer;
    _supported = true;
    return true;
}

void StreamCaptureGL::createTargetsGL()
{
    releaseTargetsGL();

    _gl->glGenRenderbuffers(1, &_captureRenderbuffer);
    _gl->glBindRenderbuffer(GL_RENDERBUFFER, _captureRenderbuffer);
    _gl->glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, _outputSize.width(), _outputSize.height());
    _gl->glBindRenderbuffer(GL_RENDERBUFFER, 0);

    GLint previousDraw = 0;
    _gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDraw);
    _gl->glGenFramebuffers(1, &_captureFbo);
    _gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, _captureFbo);
    _gl->glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, _captureRenderbuffer);
    const GLenum status = _gl->glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER);
    _gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(previousDraw));
    if(status != GL_FRAMEBUFFER_COMPLETE)
        qCritical() << "[StreamCaptureGL] Capture framebuffer incomplete:" << Qt::hex << status;

    const GLsizeiptr bytes = static_cast<GLsizeiptr>(_outputSize.width()) * _outputSize.height() * BYTES_PER_PIXEL;
    _gl->glGenBuffers(PBO_COUNT, _pbo);
    for(int i = 0; i < PBO_COUNT; ++i)
    {
        _gl->glBindBuffer(GL_PIXEL_PACK_BUFFER, _pbo[i]);
        _gl->glBufferData(GL_PIXEL_PACK_BUFFER, bytes, nullptr, GL_STREAM_READ);
    }
    _gl->glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

    _targetSize = _outputSize;
    _nextPbo = 0;
}

void StreamCaptureGL::releaseTargetsGL()
{
    if(!_gl)
        return;

    for(int i = 0; i < PBO_COUNT; ++i)
    {
        if(_fence[i])
        {
            _gl->glDeleteSync(_fence[i]);
            _fence[i] = nullptr;
        }
    }
    if(_pbo[0] || _pbo[1])
    {
        _gl->glDeleteBuffers(PBO_COUNT, _pbo);
        _pbo[0] = 0;
        _pbo[1] = 0;
    }
    if(_captureFbo)
    {
        _gl->glDeleteFramebuffers(1, &_captureFbo);
        _captureFbo = 0;
    }
    if(_captureRenderbuffer)
    {
        _gl->glDeleteRenderbuffers(1, &_captureRenderbuffer);
        _captureRenderbuffer = 0;
    }
    _targetSize = QSize();
}

StreamCaptureGL::CaptureResult StreamCaptureGL::captureGL(GLuint sourceFbo, const QSize& sourceSize)
{
    if((!_active) || (_outputSize.isEmpty()) || (sourceSize.isEmpty()))
        return CaptureResult_Inactive;

    if(!initializeGL())
        return CaptureResult_Unsupported;

    // Collect whatever finished since the last paint first.
    collectGL();

    if(msUntilNextCapture() > 0)
        return CaptureResult_RateLimited;

    if(_targetSize != _outputSize)
        createTargetsGL();

    const int slot = _nextPbo;
    if(_fence[slot])
    {
        // The older read is still in flight (GPU far behind); drop it rather than wait.
        _gl->glDeleteSync(_fence[slot]);
        _fence[slot] = nullptr;
    }

    // Save the state the renderers rely on.
    GLint previousRead = 0, previousDraw = 0, previousPack = 0, previousAlignment = 0;
    GLfloat previousClear[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    _gl->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousRead);
    _gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDraw);
    _gl->glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &previousPack);
    _gl->glGetIntegerv(GL_PACK_ALIGNMENT, &previousAlignment);
    _gl->glGetFloatv(GL_COLOR_CLEAR_VALUE, previousClear);
    const GLboolean scissor = _gl->glIsEnabled(GL_SCISSOR_TEST);

    if(scissor)
        _gl->glDisable(GL_SCISSOR_TEST);

    // Fit the source into the output with its aspect ratio; black borders.
    const QSize fitted = sourceSize.scaled(_outputSize, Qt::KeepAspectRatio);
    const int left = (_outputSize.width() - fitted.width()) / 2;
    const int bottom = (_outputSize.height() - fitted.height()) / 2;

    _gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, _captureFbo);
    if(fitted != _outputSize)
    {
        _gl->glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        _gl->glClear(GL_COLOR_BUFFER_BIT);
    }
    _gl->glBindFramebuffer(GL_READ_FRAMEBUFFER, sourceFbo);
    // Destination Y swapped: the frame is read back top row first.
    _gl->glBlitFramebuffer(0, 0, sourceSize.width(), sourceSize.height(),
                           left, bottom + fitted.height(), left + fitted.width(), bottom,
                           GL_COLOR_BUFFER_BIT, GL_LINEAR);

    _gl->glBindFramebuffer(GL_READ_FRAMEBUFFER, _captureFbo);
    _gl->glBindBuffer(GL_PIXEL_PACK_BUFFER, _pbo[slot]);
    _gl->glPixelStorei(GL_PACK_ALIGNMENT, PACK_ALIGNMENT);
    _gl->glReadPixels(0, 0, _outputSize.width(), _outputSize.height(), GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    _fence[slot] = _gl->glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    _captureTimeUs[slot] = _clock.nsecsElapsed() / NS_PER_US;
    _nextPbo = (slot + 1) % PBO_COUNT;

    // Restore.
    _gl->glBindBuffer(GL_PIXEL_PACK_BUFFER, static_cast<GLuint>(previousPack));
    _gl->glPixelStorei(GL_PACK_ALIGNMENT, previousAlignment);
    _gl->glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(previousRead));
    _gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(previousDraw));
    _gl->glClearColor(previousClear[0], previousClear[1], previousClear[2], previousClear[3]);
    if(scissor)
        _gl->glEnable(GL_SCISSOR_TEST);

    _sinceCapture.start();
    return CaptureResult_Captured;
}

void StreamCaptureGL::collectGL()
{
    if((!_supported) || (!_gl) || (QOpenGLContext::currentContext() != _context))
        return;

    // Oldest first, so frames reach the pacer in order.
    for(int offset = 0; offset < PBO_COUNT; ++offset)
    {
        const int slot = (_nextPbo + offset) % PBO_COUNT;
        if(!_fence[slot])
            continue;

        const GLenum waitResult = _gl->glClientWaitSync(_fence[slot], 0, 0);
        if((waitResult != GL_ALREADY_SIGNALED) && (waitResult != GL_CONDITION_SATISFIED))
            continue;

        _gl->glDeleteSync(_fence[slot]);
        _fence[slot] = nullptr;

        const qsizetype bytes = static_cast<qsizetype>(_targetSize.width()) * _targetSize.height() * BYTES_PER_PIXEL;
        GLint previousPack = 0;
        _gl->glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &previousPack);
        _gl->glBindBuffer(GL_PIXEL_PACK_BUFFER, _pbo[slot]);
        const void* mapped = _gl->glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, static_cast<GLsizeiptr>(bytes), GL_MAP_READ_BIT);
        if(mapped)
        {
            std::shared_ptr<StreamFrame> frame = std::make_shared<StreamFrame>();
            frame->size = _targetSize;
            frame->stride = _targetSize.width() * BYTES_PER_PIXEL;
            frame->format = StreamPixelFormat_RGBA8;
            frame->captureTimeUs = _captureTimeUs[slot];
            frame->data.resize(bytes);
            std::memcpy(frame->data.data(), mapped, static_cast<size_t>(bytes));
            _gl->glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
            if(_sink)
                _sink->pushFrame(frame);
        }
        _gl->glBindBuffer(GL_PIXEL_PACK_BUFFER, static_cast<GLuint>(previousPack));
    }
}

void StreamCaptureGL::cleanupGL()
{
    if(_gl && (QOpenGLContext::currentContext() == _context))
        releaseTargetsGL();
    else
    {
        // The context is gone or not current: its objects die with it.
        _fence[0] = nullptr;
        _fence[1] = nullptr;
        _pbo[0] = 0;
        _pbo[1] = 0;
        _captureFbo = 0;
        _captureRenderbuffer = 0;
        _targetSize = QSize();
    }

    _context = nullptr;
    _gl = nullptr;
    _initialized = false;
    _supported = false;
}
