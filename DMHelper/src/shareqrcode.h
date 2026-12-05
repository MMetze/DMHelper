#ifndef SHAREQRCODE_H
#define SHAREQRCODE_H

#include <QImage>
#include <QString>

// Renders text (the Share on network address) as a QR code image.
class ShareQrCode
{
public:
    static constexpr int QUIET_ZONE_MODULES = 4;    // white border required by the QR standard

    // Black modules on white, each moduleSize pixels, with the quiet zone.
    // Returns a null image if the text cannot be encoded.
    static QImage render(const QString& text, int moduleSize);

    // Number of modules per side for text, without the quiet zone (0 on failure).
    static int moduleCount(const QString& text);
};

#endif // SHAREQRCODE_H
