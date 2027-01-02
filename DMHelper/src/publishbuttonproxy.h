#ifndef PUBLISHBUTTONPROXY_H
#define PUBLISHBUTTONPROXY_H

#include <QObject>
#include <QColor>

class PublishButtonRibbon;

// Keeps the publish ribbons of every ribbon tab in step. Layer selection is not here: each editor pane has its own
// layer button (LayerMenuButton, bound by FrameHost).
class PublishButtonProxy : public QObject
{
    Q_OBJECT
public:
    explicit PublishButtonProxy(QObject *parent = nullptr);

    void addPublishButton(PublishButtonRibbon* publishButton);
    void removePublishButton(PublishButtonRibbon* publishButton);

    int getRotation() const;
    bool isPublishEnabled() const;
    bool isChecked() const;

public slots:
    // layered is not used by the publish controls (the panes' layer buttons follow it); it matches
    // CampaignObjectFrame::setPublishEnabled
    void setPublishEnabled(bool enabled, bool layered);
    void setChecked(bool checked);
    void setCheckable(bool checkable);
    void setRotation(int rotation);
    void setColor(const QColor& color);
    void cancelPublish();
    void setPlayersWindow(bool checked);
    void setShareState(int state); // NetworkShareState

signals:
    void shareNetworkClicked(bool checked, QWidget* anchor);
    void shareNetworkPanelRequested(QWidget* anchor);
    void shareCopyAddressRequested();
    void shareQrCodeRequested();
    void shareSetShareState(int state);

    void clicked(bool checked = false);
    void rotateCW();
    void rotateCCW();
    void rotationChanged(int rotation);
    void colorChanged(const QColor& color);
    void playersWindowClicked(bool checked);

    void sharePublishEnabled(bool enabled);
    void shareSetChecked(bool checked);
    void shareSetCheckable(bool checkable);
    void shareSetRotation(int rotation);
    void shareSetColor(const QColor& color);
    void shareCancelPublish();
    void shareSetPlayersWindow(bool checked);

protected slots:
    void internalSetRotation(int rotation);

protected slots:
    void internalSetChecked(bool checked);

protected:
    int _rotation;
    int _shareState;

    // The current publish state, applied to every publish button added later (a ribbon tab shown after the frame
    // last reported its state)
    bool _publishEnabled;
    bool _checked;
};

#endif // PUBLISHBUTTONPROXY_H
