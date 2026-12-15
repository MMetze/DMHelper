#ifndef PUBLISHGLTRANSITION_H
#define PUBLISHGLTRANSITION_H

#include <QImage>
#include <QElapsedTimer>
#include <QOpenGLFunctions>

class QOpenGLExtraFunctions;

// Player's window transition between two published entries (DMHelper::PublishTransition).
// A snapshot of the outgoing frame is drawn over the incoming renderer's frame and taken away over the duration.
// The clock starts at the first paint, so a slow renderer initialisation does not eat into the transition.
class PublishGLTransition
{
public:
    PublishGLTransition();
    ~PublishGLTransition();

    void setType(int type);
    int getType() const;
    void setDuration(int durationMs);
    int getDuration() const;
    bool isEnabled() const;

    // Starts a transition away from the given frame (no GL calls: the texture is uploaded at the next paint)
    void start(const QImage& fromImage);
    void stop();
    bool isActive() const;

    // Draws the outgoing frame over the current framebuffer contents, in device pixels
    void paintGL(QOpenGLFunctions* f, QOpenGLExtraFunctions* e, const QSize& deviceSize);
    void cleanupGL();

private:
    bool createObjectsGL(QOpenGLFunctions* f, QOpenGLExtraFunctions* e);
    void uploadImageGL(QOpenGLFunctions* f);
    void deleteTextureGL(QOpenGLFunctions* f);
    float getProgress() const;

    int _type;
    int _durationMs;
    bool _active;
    bool _clockStarted;
    QElapsedTimer _clock;
    QImage _fromImage;
    bool _imagePending;

    GLuint _shaderProgram;
    GLuint _VAO;
    GLuint _VBO;
    GLuint _texture;
    GLint _uniformMode;
    GLint _uniformProgress;
    GLint _uniformSoftness;
};

#endif // PUBLISHGLTRANSITION_H
