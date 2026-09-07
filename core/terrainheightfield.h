/**
 * @file terrainheightfield.h
 * @brief Turns a TerrainModel into a grayscale heightmap for TGA export.
 */

#ifndef TERRAINHEIGHTFIELD_H
#define TERRAINHEIGHTFIELD_H

class QImage;
class TerrainModel;

/**
 * @brief The procedural terrain generator.
 *
 * A structural port of the MATLAB `generateTGA` pipeline: blur the layer
 * coverage masks, blend a base height from each layer's target height, add
 * global and per-style noise, add slope-driven ridge noise (suppressed on the
 * passage mask and superflat layers), then clamp and lightly smooth. The exact
 * noise flavours are approximated (fast box-blur based FBM and elongated-blur
 * ridges); it is not a bit-exact match. Randomised, so each call differs.
 */
namespace TerrainHeightField {

/**
 * @brief Output raster edge for a given playable size, in pixels.
 * @param[in] mapSize Playable grid edge in game cells.
 * @return `round(256 * (mapSize / 16 + 2))`, clamped to 4096.
 */
int rasterSizeFor(int mapSize);

/**
 * @brief Generates the heightmap.
 * @param[in] terrain The terrain to render.
 * @param[in] mapSize Playable grid edge, used only for raster scaling.
 * @return A square Grayscale8 image of rasterSizeFor(mapSize).
 */
QImage generate(const TerrainModel &terrain, int mapSize);

}  // namespace TerrainHeightField

#endif // TERRAINHEIGHTFIELD_H
