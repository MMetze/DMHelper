#ifndef SHAREQRDIALOG_H
#define SHAREQRDIALOG_H

#include <QDialog>

namespace Ui {
class ShareQRDialog;
}

// A large QR code of the Share on network address, for players to scan with a phone camera
class ShareQrDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ShareQrDialog(const QString& address, QWidget *parent = nullptr);
    virtual ~ShareQrDialog() override;

private slots:
    void handleCopy();

private:
    Ui::ShareQRDialog *ui;
    QString _address;
};

#endif // SHAREQRDIALOG_H
