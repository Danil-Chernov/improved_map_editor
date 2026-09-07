/**
 * @file tgawriter.cpp
 * @brief Implementation of TgaWriter.
 */

#include "tgawriter.h"

#include <QFile>
#include <QImage>

namespace TgaWriter {

bool write32(const QString &path, const QImage &image)
{
    const QImage rgba = image.convertToFormat(QImage::Format_ARGB32);
    const int width = rgba.width();
    const int height = rgba.height();
    if (width <= 0 || height <= 0 || width > 0xFFFF || height > 0xFFFF) {
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }

    unsigned char header[18] = { 0 };
    header[2] = 2;                                   // uncompressed true-colour
    header[12] = static_cast<unsigned char>(width & 0xFF);
    header[13] = static_cast<unsigned char>((width >> 8) & 0xFF);
    header[14] = static_cast<unsigned char>(height & 0xFF);
    header[15] = static_cast<unsigned char>((height >> 8) & 0xFF);
    header[16] = 32;                                 // bits per pixel
    header[17] = 8;                                  // 8 alpha bits, origin bottom-left
    if (file.write(reinterpret_cast<const char *>(header), sizeof(header)) != sizeof(header)) {
        return false;
    }

    QByteArray row;
    row.resize(width * 4);
    for (int y = height - 1; y >= 0; --y) {
        const QRgb *line = reinterpret_cast<const QRgb *>(rgba.constScanLine(y));
        char *out = row.data();
        for (int x = 0; x < width; ++x) {
            const QRgb p = line[x];
            *out++ = static_cast<char>(qBlue(p));
            *out++ = static_cast<char>(qGreen(p));
            *out++ = static_cast<char>(qRed(p));
            *out++ = static_cast<char>(0xFF);
        }
        if (file.write(row) != row.size()) {
            return false;
        }
    }
    return true;
}

}  // namespace TgaWriter
