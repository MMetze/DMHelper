#ifndef NETWORKSHAREFRAME_H
#define NETWORKSHAREFRAME_H

#include <QFrame>

namespace Ui {
class NetworkShareFrame;
}

class NetworkShareController;
class OptionsContainer;

// The Share on network panel, shown as a popup under the ribbon's Share button: state and error text, the viewer
// address (Copy, QR code), the list of viewers (Remove), Restart after an error and the first-use firewall note.
// Viewers come from the table server (dev/specs/viewer-interaction.md).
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

private slots:
    void updateState();
    void handleRemoveViewer();
    void handleForgetPlayer();
    void handleRestart();
    void handleFirewallNoteOk();
    void updateViewers();
    void updateViewerButtons();

private:
    void clearViewers();
    static QString describeViewer(const QString& address, const QString& userAgent);

    Ui::NetworkShareFrame *ui;
    NetworkShareController* _controller;
    OptionsContainer* _options;
    bool _playerWindowVisible;
};

#endif // NETWORKSHAREFRAME_H
