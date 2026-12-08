#ifndef PUBLISHBUTTONRIBBON_H
#define PUBLISHBUTTONRIBBON_H

#include "ribbonframe.h"
#include "layer.h"

namespace Ui {
class PublishButtonRibbon;
}

class PublishButtonRibbon : public RibbonFrame
{
    Q_OBJECT

public:
    explicit PublishButtonRibbon(QWidget *parent = nullptr);
    virtual ~PublishButtonRibbon();

    virtual PublishButtonRibbon* getPublishRibbon() override;

    virtual bool isChecked() const;
    virtual bool isCheckable() const;
    virtual int getRotation() const;
    virtual QColor getColor() const;

public slots:
    void setChecked(bool checked);
    void setCheckable(bool checkable);
    void setRotation(int rotation);
    void setColor(const QColor& color);
    void clickPublish();
    void cancelPublish();
    void setPlayersWindow(bool checked);
    void setLayersEnabled(bool enabled);
    void setLayers(QList<Layer*> layers, int selected);
    // NetworkShareState: the Share button is checked while starting or live, and its label and icon show the state
    void setShareState(int state);

signals:
    // Share on network: the DM clicked Share (checked = start sharing). anchor is the button, to place the share panel.
    void shareNetworkClicked(bool checked, QWidget* anchor);
    // The Share menu arrow's first entry, or a click on its label: show the share panel
    // without starting or stopping
    void shareNetworkPanelRequested(QWidget* anchor);
    // The Share menu's Copy Address and Show QR Code entries (enabled while live)
    void shareCopyAddressRequested();
    void shareQrCodeRequested();
    void clicked(bool checked = false);
    void layerSelected(int selected);
    void layersClicked();
    void rotateCW();
    void rotateCCW();
    void rotationChanged(int rotation);
    void colorChanged(const QColor& color);
    void buttonColorChanged(const QColor& color);
    void playersWindowClicked(bool checked);

protected:
    virtual void showEvent(QShowEvent *event) override;
    virtual bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void handleShareClicked(bool checked);
    void handleToggle(bool checked);
    void handleClicked(bool checked);
    void handleRotation();
    void handleColorChanged(const QColor& color);
    void selectLayerAction(QAction* action);

private:
    void setDefaults();
    void createShareMenu();

    Ui::PublishButtonRibbon *ui;
    int _shareState;
    QAction* _shareCopyAction;
    QAction* _shareQrCodeAction;
};

#endif // PUBLISHBUTTONRIBBON_H
