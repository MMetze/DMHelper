#ifndef NETWORKSHAREFRAME_H
#define NETWORKSHAREFRAME_H

#include <QFrame>

namespace Ui {
class NetworkShareFrame;
}

class NetworkShareController;
class OptionsContainer;
class QTimer;

// The Share on network panel, shown as a popup under the ribbon's Share button: state and error text, the viewer
// address (Copy, QR code), the list of viewers (Remove), Restart after an error and the first-use firewall note.
class NetworkShareFrame : public QFrame
{
    Q_OBJECT

public:
    explicit NetworkShareFrame(NetworkShareController* controller, OptionsContainer* options, QWidget *parent = nullptr);
    virtual ~NetworkShareFrame() override;

    // Shows the panel as a popup below anchor (the Share button)
    void showAt(QWidget* anchor);

    // Copies the viewer address to the clipboard (also used by the QR code dialog)
    static void copyAddress(const QString& address);

public slots:
    void setPlayerWindowVisible(bool visible);
    // Also used by the Share button's menu, with the panel closed
    void copyViewerAddress();
    void showQrCode();

protected:
    virtual void showEvent(QShowEvent* event) override;
    virtual void hideEvent(QHideEvent* event) override;

private slots:
    void updateState();
    void handleRemoveViewer();
    void handleRestart();
    void handleFirewallNoteOk();
    void pollViewers();
    void updateViewerButtons();

private:
    void clearViewers();
    static QString describeViewer(const QString& remoteAddress, const QString& userAgent);

    Ui::NetworkShareFrame *ui;
    NetworkShareController* _controller;
    OptionsContainer* _options;
    QTimer* _viewerTimer;
    bool _playerWindowVisible;
    bool _viewerPollPending;
};

#endif // NETWORKSHAREFRAME_H
