#include "publishgltransition.h"
#include "dmconstants.h"
#include "dmh_opengl.h"
#include <QEasingCurve>
#include <QDebug>

namespace
{
// Width of the soft wipe edge, as a fraction of the window width
constexpr float WIPE_SOFTNESS = 0.04f;

// Full-window quad as a triangle strip: x, y in clip space, then u, v
constexpr int QUAD_VERTEX_COUNT = 4;
constexpr int QUAD_POSITION_COMPONENTS = 2;
constexpr int QUAD_TEXCOORD_COMPONENTS = 2;
constexpr int QUAD_STRIDE_FLOATS = QUAD_POSITION_COMPONENTS + QUAD_TEXCOORD_COMPONENTS;
const GLfloat QUAD_VERTICES[QUAD_VERTEX_COUNT * QUAD_STRIDE_FLOATS] = {
    -1.0f, -1.0f,  0.0f, 0.0f,
     1.0f, -1.0f,  1.0f, 0.0f,
    -1.0f,  1.0f,  0.0f, 1.0f,
     1.0f,  1.0f,  1.0f, 1.0f
};

constexpr int SHADER_LOG_SIZE = 512;

const char* VERTEX_SHADER_SOURCE =
    "#version 410 core\n"
    "layout (location = 0) in vec2 aPos;\n"
    "layout (location = 1) in vec2 aTexCoord;\n"
    "out vec2 TexCoord;\n"
    "void main()\n"
    "{\n"
    "    gl_Position = vec4(aPos, 0.0, 1.0);\n"
    "    TexCoord = aTexCoord;\n"
    "}\0";

// mode: DMHelper::PublishTransition. The output is drawn over the incoming frame with normal alpha blending.
static_assert((DMHelper::PublishTransition_FadeThroughBlack == 2) && (DMHelper::PublishTransition_Wipe == 3),
              "The transition fragment shader's mode values must match DMHelper::PublishTransition");
const char* FRAGMENT_SHADER_SOURCE =
    "#version 410 core\n"
    "in vec2 TexCoord;\n"
    "out vec4 FragColor;\n"
    "uniform sampler2D fromTexture;\n"
    "uniform int mode;\n"
    "uniform float progress;\n"
    "uniform float softness;\n"
    "void main()\n"
    "{\n"
    "    vec3 fromColor = texture(fromTexture, TexCoord).rgb;\n"
    "    if(mode == 2)\n"
    "    {\n"
    "        // Fade through black: the old frame darkens, then the black lifts off the new one\n"
    "        if(progress < 0.5)\n"
    "            FragColor = vec4(fromColor * (1.0 - 2.0 * progress), 1.0);\n"
    "        else\n"
    "            FragColor = vec4(0.0, 0.0, 0.0, 2.0 - 2.0 * progress);\n"
    "    }\n"
    "    else if(mode == 3)\n"
    "    {\n"
    "        // Wipe from left to right with a soft edge\n"
    "        float edge = progress * (1.0 + 2.0 * softness) - softness;\n"
    "        FragColor = vec4(fromColor, smoothstep(edge - softness, edge + softness, TexCoord.x));\n"
    "    }\n"
    "    else\n"
    "    {\n"
    "        // Crossfade\n"
    "        FragColor = vec4(fromColor, 1.0 - progress);\n"
    "    }\n"
    "}\0";

GLuint compileShader(QOpenGLFunctions* f, GLenum shaderType, const char* source)
{
    GLuint shader = f->glCreateShader(shaderType);
    f->glShaderSource(shader, 1, &source, nullptr);
    f->glCompileShader(shader);

    GLint success = 0;
    f->glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if(!success)
    {
        char infoLog[SHADER_LOG_SIZE];
        f->glGetShaderInfoLog(shader, SHADER_LOG_SIZE, nullptr, infoLog);
        qDebug() << "[PublishGLTransition] ERROR: shader compilation failed: " << infoLog;
        f->glDeleteShader(shader);
        return 0;
    }

    return shader;
}
}

PublishGLTransition::PublishGLTransition() :
    _type(DMHelper::PublishTransition_None),
    _durationMs(DMHelper::PUBLISH_TRANSITION_DEFAULT_MS),
    _active(false),
    _clockStarted(false),
    _clock(),
    _fromImage(),
    _imagePending(false),
    _shaderProgram(0),
    _VAO(0),
    _VBO(0),
    _texture(0),
    _uniformMode(-1),
    _uniformProgress(-1),
    _uniformSoftness(-1)
{
}

PublishGLTransition::~PublishGLTransition()
{
    // GL objects are released by the owner's cleanupGL() while its context is current
}

void PublishGLTransition::setType(int type)
{
    _type = type;
    if(!isEnabled())
        stop();
}

int PublishGLTransition::getType() const
{
    return _type;
}

void PublishGLTransition::setDuration(int durationMs)
{
    _durationMs = qBound(DMHelper::PUBLISH_TRANSITION_MIN_MS, durationMs, DMHelper::PUBLISH_TRANSITION_MAX_MS);
}

int PublishGLTransition::getDuration() const
{
    return _durationMs;
}

bool PublishGLTransition::isEnabled() const
{
    return (_type > DMHelper::PublishTransition_None) && (_type <= DMHelper::PublishTransition_Wipe);
}

void PublishGLTransition::start(const QImage& fromImage)
{
    if((!isEnabled()) || (fromImage.isNull()))
    {
        stop();
        return;
    }

    _fromImage = fromImage;
    _imagePending = true;
    _active = true;
    _clockStarted = false;
}

void PublishGLTransition::stop()
{
    _active = false;
    _clockStarted = false;
    _fromImage = QImage();
    _imagePending = false;
}

bool PublishGLTransition::isActive() const
{
    return _active;
}

void PublishGLTransition::paintGL(QOpenGLFunctions* f, QOpenGLExtraFunctions* e, const QSize& deviceSize)
{
    if((!_active) || (!f) || (!e))
        return;

    if((_shaderProgram == 0) && (!createObjectsGL(f, e)))
    {
        stop();
        return;
    }

    if(_imagePending)
        uploadImageGL(f);

    if(!_clockStarted)
    {
        _clock.start();
        _clockStarted = true;
    }

    const float progress = getProgress();
    if(progress >= 1.0f)
    {
        // Done: the incoming frame is already in the framebuffer
        stop();
        deleteTextureGL(f);
        return;
    }

    // The renderers may leave a letterbox scissor, a partial viewport or depth testing behind
    GLint oldViewport[4];
    f->glGetIntegerv(GL_VIEWPORT, oldViewport);
    const GLboolean oldScissor = f->glIsEnabled(GL_SCISSOR_TEST);
    const GLboolean oldDepth = f->glIsEnabled(GL_DEPTH_TEST);
    f->glDisable(GL_SCISSOR_TEST);
    f->glDisable(GL_DEPTH_TEST);
    f->glViewport(0, 0, deviceSize.width(), deviceSize.height());
    f->glEnable(GL_BLEND);
    f->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    DMH_DEBUG_OPENGL_glUseProgram(_shaderProgram);
    f->glUseProgram(_shaderProgram);
    f->glUniform1i(_uniformMode, _type);
    f->glUniform1f(_uniformProgress, progress);
    f->glUniform1f(_uniformSoftness, WIPE_SOFTNESS);

    f->glActiveTexture(GL_TEXTURE0);
    f->glBindTexture(GL_TEXTURE_2D, _texture);
    e->glBindVertexArray(_VAO);
    f->glDrawArrays(GL_TRIANGLE_STRIP, 0, QUAD_VERTEX_COUNT);
    e->glBindVertexArray(0);
    f->glBindTexture(GL_TEXTURE_2D, 0);

    f->glViewport(oldViewport[0], oldViewport[1], oldViewport[2], oldViewport[3]);
    if(oldScissor)
        f->glEnable(GL_SCISSOR_TEST);
    if(oldDepth)
        f->glEnable(GL_DEPTH_TEST);
}

void PublishGLTransition::cleanupGL()
{
    stop();

    if(!QOpenGLContext::currentContext())
    {
        _shaderProgram = 0;
        _VAO = 0;
        _VBO = 0;
        _texture = 0;
        return;
    }

    QOpenGLFunctions* f = QOpenGLContext::currentContext()->functions();
    QOpenGLExtraFunctions* e = QOpenGLContext::currentContext()->extraFunctions();

    if(f)
        deleteTextureGL(f);

    if((_VAO != 0) && (e))
        e->glDeleteVertexArrays(1, &_VAO);
    _VAO = 0;

    if((_VBO != 0) && (f))
        f->glDeleteBuffers(1, &_VBO);
    _VBO = 0;

    if((_shaderProgram != 0) && (f))
    {
        DMH_DEBUG_OPENGL_glDeleteProgram(_shaderProgram);
        f->glDeleteProgram(_shaderProgram);
    }
    _shaderProgram = 0;
}

bool PublishGLTransition::createObjectsGL(QOpenGLFunctions* f, QOpenGLExtraFunctions* e)
{
    GLuint vertexShader = compileShader(f, GL_VERTEX_SHADER, VERTEX_SHADER_SOURCE);
    GLuint fragmentShader = compileShader(f, GL_FRAGMENT_SHADER, FRAGMENT_SHADER_SOURCE);
    if((vertexShader == 0) || (fragmentShader == 0))
    {
        if(vertexShader != 0)
            f->glDeleteShader(vertexShader);
        if(fragmentShader != 0)
            f->glDeleteShader(fragmentShader);
        return false;
    }

    _shaderProgram = f->glCreateProgram();
    DMH_DEBUG_OPENGL_glCreateProgram(_shaderProgram, "PublishGLTransition");
    f->glAttachShader(_shaderProgram, vertexShader);
    f->glAttachShader(_shaderProgram, fragmentShader);
    f->glLinkProgram(_shaderProgram);
    f->glDeleteShader(vertexShader);
    f->glDeleteShader(fragmentShader);

    GLint success = 0;
    f->glGetProgramiv(_shaderProgram, GL_LINK_STATUS, &success);
    if(!success)
    {
        char infoLog[SHADER_LOG_SIZE];
        f->glGetProgramInfoLog(_shaderProgram, SHADER_LOG_SIZE, nullptr, infoLog);
        qDebug() << "[PublishGLTransition] ERROR: shader program link failed: " << infoLog;
        f->glDeleteProgram(_shaderProgram);
        _shaderProgram = 0;
        return false;
    }

    f->glUseProgram(_shaderProgram);
    f->glUniform1i(f->glGetUniformLocation(_shaderProgram, "fromTexture"), 0);
    _uniformMode = f->glGetUniformLocation(_shaderProgram, "mode");
    _uniformProgress = f->glGetUniformLocation(_shaderProgram, "progress");
    _uniformSoftness = f->glGetUniformLocation(_shaderProgram, "softness");

    e->glGenVertexArrays(1, &_VAO);
    f->glGenBuffers(1, &_VBO);
    e->glBindVertexArray(_VAO);
    f->glBindBuffer(GL_ARRAY_BUFFER, _VBO);
    f->glBufferData(GL_ARRAY_BUFFER, sizeof(QUAD_VERTICES), QUAD_VERTICES, GL_STATIC_DRAW);
    f->glVertexAttribPointer(0, QUAD_POSITION_COMPONENTS, GL_FLOAT, GL_FALSE, QUAD_STRIDE_FLOATS * sizeof(GLfloat), nullptr);
    f->glEnableVertexAttribArray(0);
    f->glVertexAttribPointer(1, QUAD_TEXCOORD_COMPONENTS, GL_FLOAT, GL_FALSE, QUAD_STRIDE_FLOATS * sizeof(GLfloat),
                             reinterpret_cast<void*>(QUAD_POSITION_COMPONENTS * sizeof(GLfloat)));
    f->glEnableVertexAttribArray(1);
    e->glBindVertexArray(0);
    f->glBindBuffer(GL_ARRAY_BUFFER, 0);

    return true;
}

void PublishGLTransition::uploadImageGL(QOpenGLFunctions* f)
{
    _imagePending = false;

    if(_texture == 0)
        f->glGenTextures(1, &_texture);

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    QImage glImage = _fromImage.convertToFormat(QImage::Format_RGBA8888).flipped(Qt::Vertical);
#else
    QImage glImage = _fromImage.convertToFormat(QImage::Format_RGBA8888).mirrored(false, true);
#endif
    _fromImage = QImage();

    f->glBindTexture(GL_TEXTURE_2D, _texture);
    f->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    f->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    f->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    f->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    f->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, glImage.width(), glImage.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, glImage.constBits());
    f->glBindTexture(GL_TEXTURE_2D, 0);
}

void PublishGLTransition::deleteTextureGL(QOpenGLFunctions* f)
{
    if((_texture != 0) && (f))
        f->glDeleteTextures(1, &_texture);
    _texture = 0;
}

float PublishGLTransition::getProgress() const
{
    if((!_clockStarted) || (_durationMs <= 0))
        return 0.0f;

    const qreal linear = qMin(static_cast<qreal>(_clock.elapsed()) / static_cast<qreal>(_durationMs), 1.0);
    if(linear >= 1.0)
        return 1.0f;

    return static_cast<float>(QEasingCurve(QEasingCurve::InOutQuad).valueForProgress(linear));
}
