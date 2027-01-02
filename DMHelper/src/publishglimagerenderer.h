#ifndef PUBLISHGLIMAGERENDERER_H
#define PUBLISHGLIMAGERENDERER_H

#include "publishglrenderer.h"
#include "publishglscene.h"
#include <QColor>
#include <QImage>

class PublishGLBattleBackground;

class PublishGLImageRenderer : public PublishGLRenderer
{
    Q_OBJECT
public:
    // rotation: how far image is already turned. The picture is drawn as it is; the rotation is only reported
    // (getRotation) so the overlays on the Player's Window turn to match it.
    PublishGLImageRenderer(CampaignObjectBase* renderObject, const QImage& image, QColor color, int rotation = 0, QObject *parent = nullptr);
    virtual ~PublishGLImageRenderer() override;

    virtual QColor getBackgroundColor() override;

    // DMH OpenGL renderer calls
    virtual bool deleteOnDeactivation() override;
    virtual void setBackgroundColor(const QColor& color) override;

    // Standard OpenGL calls
    virtual void initializeGL() override;
    virtual void cleanupGL() override;
    virtual void resizeGL(int w, int h) override;
    virtual void paintGL() override;

    const QImage& getImage() const;
    QColor getColor() const;

public slots:
    // DMH OpenGL renderer calls
    virtual void updateProjectionMatrix() override;

    void setImage(const QImage& image);
    //void setColor(QColor color);

protected:

private:
    CampaignObjectBase* _renderObject;
    QImage _image;
    QColor _color;
    PublishGLScene _scene;
    bool _initialized;
    bool _newProjection;
    unsigned int _shaderProgram;
    PublishGLBattleBackground* _imageGLObject;
};

#endif // PUBLISHGLIMAGERENDERER_H
