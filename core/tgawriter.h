/**
 * @file tgawriter.h
 * @brief Writes an uncompressed 32-bit BGRA Targa file.
 */

#ifndef TGAWRITER_H
#define TGAWRITER_H

#include <QString>

class QImage;

/**
 * @brief 32-bit Targa export, matching the MATLAB `write_tga32`.
 */
namespace TgaWriter {

/**
 * @brief Writes @p image as an uncompressed 32-bit (BGRA) Targa.
 * @param[in] path Destination file path.
 * @param[in] image Source image; any format, converted to ARGB32 with opaque
 *            alpha. Rows are written bottom-up as Targa expects.
 * @return true on success.
 */
bool write32(const QString &path, const QImage &image);

}  // namespace TgaWriter

#endif // TGAWRITER_H
