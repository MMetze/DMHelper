#ifndef OVERLAYRENDERER_H
#define OVERLAYRENDERER_H

#include <QObject>
#include <QSize>
#include <QList>

class Overlay;
class Campaign;
class QDomElement;
class QDomDocument;
class QDir;

class OverlayRenderer : public QObject
{
    Q_OBJECT
public:
    OverlayRenderer(Campaign* campaign, QObject* parent = nullptr);
    virtual ~OverlayRenderer() override;

    void setCampaign(Campaign* camapaign);
    Campaign* getCampaign() const;

    virtual void initializeGL();
    virtual void cleanupGL();
    virtual void resizeGL(int w, int h);
    virtual void paintGL();

    // The turn of the entry on the Player's Window: the overlays sit in the top right corner of the window as the players
    // see it, turned with the map. Applied at the next paintGL.
    void setRotation(int rotation);

signals:
    void updateWindow();

private:
    Campaign* _campaign;

    QSize _targetSize;
    int _rotation;
    QSize _layoutSize; // the turned window the overlays were last laid out in
    int _shaderProgramRGB;
    int _shaderModelMatrixRGB;
    int _shaderProjectionMatrixRGB;
};

#endif // OVERLAYRENDERER_H
