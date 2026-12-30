#ifndef PUBLISHBUTTONRIBBON_H
#define PUBLISHBUTTONRIBBON_H

#include "ribbonframe.h"
#include <QColor>
#include <QList>

namespace Ui {
class PublishButtonRibbon;
}

class PublishButtonRibbon : public RibbonFrame
{
    Q_OBJECT

public:
    explicit PublishButtonRibbon(QWidget *parent = nullptr);
    virtual ~PublishButtonRibbon();


    virtual bool isChecked() const;
    virtual bool isCheckable() const;
    virtual int getRotation() const;
    virtual QColor getColor() const;

    // The controls of the toolbox's Player's Window group (the Publish button itself is not shown anywhere). A nullptr
    // entry is a separator line (see ControlGroupManager::addGroup).
    QList<QWidget*> getPlayersWindowControls() const;

public slots:
    void setChecked(bool checked);
    void setCheckable(bool checkable);
    void setRotation(int rotation);
    void setColor(const QColor& color);
    void clickPublish();
    void cancelPublish();
    void setPlayersWindow(bool checked);
    // Whether the current entry can be published: enables the publish buttons. The Share button stays
    // available, since sharing works whatever is (or isn't) published.
    void setPublishEnabled(bool enabled);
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
    void rotateCW();
    void rotateCCW();
    void rotationChanged(int rotation);
    void colorChanged(const QColor& color);
    void buttonColorChanged(const QColor& color);
    void playersWindowClicked(bool checked);
    void overlaysClicked();
    void transitionsClicked();

private slots:
    void handleShareClicked(bool checked);
    void handleToggle(bool checked);
    void handleClicked(bool checked);
    void handleRotation();
    void handleColorChanged(const QColor& color);

private:
    void setDefaults();
    void createShareMenu();

    Ui::PublishButtonRibbon *ui;
    int _shareState;
    QAction* _shareCopyAction;
    QAction* _shareQrCodeAction;
};

#endif // PUBLISHBUTTONRIBBON_H
