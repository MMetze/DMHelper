#include "shareqrcode.h"
#include "thirdparty/qrcodegen/qrcodegen.hpp"
#include <QDebug>
#include <exception>

namespace
{
// Medium error correction: robust when photographed from a TV, still small for a URL.
constexpr qrcodegen::QrCode::Ecc ERROR_CORRECTION = qrcodegen::QrCode::Ecc::MEDIUM;
const QRgb QR_DARK = qRgb(0, 0, 0);
const QRgb QR_LIGHT = qRgb(255, 255, 255);
}

int ShareQrCode::moduleCount(const QString& text)
{
    try
    {
        const qrcodegen::QrCode code = qrcodegen::QrCode::encodeText(text.toUtf8().constData(), ERROR_CORRECTION);
        return code.getSize();
    }
    catch(const std::exception& e)
    {
        qWarning() << "[ShareQrCode] Cannot encode" << text << e.what();
        return 0;
    }
}

QImage ShareQrCode::render(const QString& text, int moduleSize)
{
    if(moduleSize <= 0)
        return QImage();

    try
    {
        const qrcodegen::QrCode code = qrcodegen::QrCode::encodeText(text.toUtf8().constData(), ERROR_CORRECTION);
        const int modules = code.getSize() + (2 * QUIET_ZONE_MODULES);
        QImage image(modules * moduleSize, modules * moduleSize, QImage::Format_RGB32);
        image.fill(QR_LIGHT);
        for(int y = 0; y < code.getSize(); ++y)
        {
            for(int x = 0; x < code.getSize(); ++x)
            {
                if(!code.getModule(x, y))
                    continue;
                const int left = (x + QUIET_ZONE_MODULES) * moduleSize;
                const int top = (y + QUIET_ZONE_MODULES) * moduleSize;
                for(int py = top; py < top + moduleSize; ++py)
                {
                    QRgb* line = reinterpret_cast<QRgb*>(image.scanLine(py));
                    for(int px = left; px < left + moduleSize; ++px)
                        line[px] = QR_DARK;
                }
            }
        }
        return image;
    }
    catch(const std::exception& e)
    {
        qWarning() << "[ShareQrCode] Cannot encode" << text << e.what();
        return QImage();
    }
}
