/**
 * @file terrainminimap.h
 * @brief Shared terrain-image compositing used by both editor canvases.
 */

#ifndef TERRAINMINIMAP_H
#define TERRAINMINIMAP_H

#include <QImage>

class QColor;
class TerrainModel;

/**
 * @brief Turns terrain layer/passage masks into a viewable raster.
 *
 * Both `TerrainCanvas` (the terrain editor's own view) and `MapCanvas` (the
 * object editor, which shows the terrain dimmed as a background) need to
 * turn the same underlying masks into pixels; this is the one place that
 * knows how.
 */
namespace TerrainMinimap {

/**
 * @brief Turns a coverage mask into a flat colour with per-pixel alpha.
 * @param[in] mask A Grayscale8 mask; the grey level becomes the coverage.
 * @param[in] colour The fill colour.
 * @return An ARGB image, @p colour where the mask is painted and transparent
 *         where it is not.
 */
QImage tintedMask(const QImage &mask, const QColor &colour);

/**
 * @brief Composes every layer (all at equal opacity — no "active layer"
 *        highlight, which is specific to the paint UI) plus the passage
 *        overlay into one coloured minimap.
 * @param[in] terrain The terrain to render.
 * @return An RGB32 image, TerrainModel::kMinimapSize square, spanning the
 *         full playable-area-plus-border extent.
 */
QImage compose(const TerrainModel &terrain);

/**
 * @brief Crops the non-playable border ring off a terrain-space image.
 * @param[in] terrainSpace A square image spanning the full
 *            `mapSize + 2*TerrainModel::kBorderCells` terrain extent — e.g.
 *            the output of compose(), or a generated heightfield.
 * @param[in] mapSize Playable grid edge, in game cells.
 * @return The centred square fraction of @p terrainSpace that corresponds to
 *         just the playable area (no resampling beyond the crop itself).
 */
QImage cropToPlayable(const QImage &terrainSpace, int mapSize);

}  // namespace TerrainMinimap

#endif // TERRAINMINIMAP_H
