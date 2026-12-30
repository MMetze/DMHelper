#ifndef PUBLISHWINDOW_H
#define PUBLISHWINDOW_H

#include <QMainWindow>

class PublishGLFrame;
class PublishGLRenderer;
class OverlayRenderer;
class Campaign;

class PublishWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit PublishWindow(const QString& title, QWidget *parent = nullptr);

    QUuid getObjectId() const;
    PublishGLRenderer* getRenderer() const;
    OverlayRenderer* getOverlayRenderer() const;
    PublishGLFrame* getPublishFrame() const;
    // The configured background colour of the player's window
    QColor getBackgroundColor() const;

signals:
    void windowVisible(bool visible);
    void publishMouseDown(const QPointF& position);
    void publishMouseMove(const QPointF& position);
    void publishMouseRelease(const QPointF& position);
    // A viewer pinged this publish position (dev/specs/viewer-interaction.md)
    void publishPing(const QPointF& position, const QColor& colour, const QString& name);
    void frameResized(const QSize& newSize);
    void labelResized(const QSize& newSize);
    void backgroundColorChanged(const QColor& color);

public slots:
    // rotation: how far img is already turned, so the overlays turn to match it
    void setImage(QImage img, int rotation);
    void setImage(QImage img, const QColor& color, int rotation);
    void setBackgroundColor();
    void setBackgroundColor(const QColor& color);

    void setRenderer(PublishGLRenderer* renderer);
    // DMHelper::PublishTransition between published entries
    void setPublishTransition(int type, int durationMs);

protected:
    virtual void keyPressEvent(QKeyEvent * event);
    virtual void showEvent(QShowEvent *event);
    virtual void hideEvent(QHideEvent *event);

    void setBackgroundColorStyle(const QColor& color);

private:
    PublishGLFrame* _publishFrame;
    QColor _globalColor;
    bool _globalColorSet;
};

#endif // PUBLISHWINDOW_H
