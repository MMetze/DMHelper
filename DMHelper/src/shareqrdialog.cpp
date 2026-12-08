#include "shareqrdialog.h"
#include "ui_shareqrdialog.h"
#include "shareqrcode.h"
#include "networkshareframe.h"
#include <QPixmap>

ShareQrDialog::ShareQrDialog(const QString& address, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::ShareQRDialog),
    _address(address)
{
    ui->setupUi(this);

    connect(ui->btnCopy, &QAbstractButton::clicked, this, &ShareQrDialog::handleCopy);

    ui->lblAddress->setText(address);

    // Whole pixels per module (a sharp code scans best), as large as the label allows
    const int modules = ShareQrCode::moduleCount(address);
    // The label's size from the .ui (it is not laid out yet), less its frame
    const QSize labelSize2D = ui->lblQrCode->minimumSize().isEmpty() ? ui->lblQrCode->sizeHint() : ui->lblQrCode->minimumSize();
    const QSize labelArea = labelSize2D - QSize(2 * ui->lblQrCode->frameWidth(), 2 * ui->lblQrCode->frameWidth());
    const int labelSize = qMin(labelArea.width(), labelArea.height());
    if(modules > 0)
    {
        const int moduleSize = qMax(1, labelSize / (modules + (2 * ShareQrCode::QUIET_ZONE_MODULES)));
        const QImage code = ShareQrCode::render(address, moduleSize);
        if(!code.isNull())
            ui->lblQrCode->setPixmap(QPixmap::fromImage(code));
    }
}

ShareQrDialog::~ShareQrDialog()
{
    delete ui;
}

void ShareQrDialog::handleCopy()
{
    NetworkShareFrame::copyAddress(_address);
}
