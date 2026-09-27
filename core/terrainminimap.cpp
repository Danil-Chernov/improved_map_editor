/**
 * @file terrainminimap.cpp
 * @brief Implementation of TerrainMinimap.
 */

#include "terrainminimap.h"

#include <algorithm>

#include <QColor>
#include <QPainter>

#include "terrainmodel.h"
#include "terrainstylecatalog.h"

namespace TerrainMinimap {

QImage tintedMask(const QImage &mask, const QColor &colour)
{
    const QImage src = mask.convertToFormat(QImage::Format_Grayscale8);
    QImage out(src.size(), QImage::Format_ARGB32_Premultiplied);

    const int r = colour.red();
    const int g = colour.green();
    const int b = colour.blue();
    for (int y = 0; y < src.height(); ++y) {
        const uchar *in = src.constScanLine(y);
        QRgb *dst = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < src.width(); ++x) {
            const int a = in[x];  // grey level == coverage == alpha
            dst[x] = qRgba(r * a / 255, g * a / 255, b * a / 255, a);
        }
    }
    return out;
}

QImage compose(const TerrainModel &terrain)
{
    const int size = TerrainModel::kMinimapSize;
    QImage minimap(size, size, QImage::Format_RGB32);
    minimap.fill(QColor(38, 38, 38));

    QPainter mp(&minimap);
    for (const TerrainLayer &layer : terrain.layers()) {
        mp.drawImage(0, 0, tintedMask(layer.mask, TerrainStyleCatalog::colorFor(layer.style)));
    }
    mp.setOpacity(0.35);
    mp.drawImage(0, 0, tintedMask(terrain.passMask(), QColor(77, 179, 255)));
    return minimap;
}

QImage cropToPlayable(const QImage &terrainSpace, int mapSize)
{
    const int w = terrainSpace.width();
    if (w <= 0) {
        return terrainSpace;
    }
    const double span = mapSize + 2.0 * TerrainModel::kBorderCells;
    const double frac = TerrainModel::kBorderCells / span;
    const int x0 = static_cast<int>(std::lround(w * frac));
    const int cropSize = std::max(1, w - 2 * x0);
    return terrainSpace.copy(x0, x0, cropSize, cropSize);
}

}  // namespace TerrainMinimap
