/**
 * @file mapgeometry.h
 * @brief Coordinate conventions shared by the map editors.
 */

#ifndef MAPGEOMETRY_H
#define MAPGEOMETRY_H

#include <QPoint>

/**
 * @brief Conversions between editor cells and Rise of Legends map coordinates.
 *
 * The editor works in integer grid cells in the range [0, mapSize]. The game
 * `.map` format stores absolute coordinates as `cell * kCoordScale`. The
 * playable area is the circle inscribed in the square grid.
 */
namespace MapGeometry {

/** @brief Multiplier from an editor cell to a game `Coord` value (192 * 4). */
constexpr int kCoordScale = 768;

/** @brief Smallest grid edge length the editors accept, in cells. */
constexpr int kMinMapSize = 20;

/** @brief Largest grid edge length the editors accept, in cells. */
constexpr int kMaxMapSize = 128;

/**
 * @brief Converts an editor cell offset to an absolute game coordinate.
 * @param[in] cell Cell offset along one axis.
 * @return The corresponding `Coord` value.
 */
constexpr long long toCoord(int cell)
{
    return static_cast<long long>(cell) * kCoordScale;
}

/**
 * @brief Clamps a requested grid size to the supported range.
 * @param[in] size Requested edge length in cells.
 * @return @p size limited to [kMinMapSize, kMaxMapSize].
 */
int clampMapSize(int size);

/**
 * @brief Tests whether a cell lies inside the inscribed playable circle.
 * @param[in] cell Cell to test.
 * @param[in] mapSize Current grid edge length in cells.
 * @return true if the cell centre is within the circle of radius mapSize / 2.
 */
bool insideCircle(const QPoint &cell, int mapSize);

/**
 * @brief Tests whether a cell lies within the square grid bounds.
 * @param[in] cell Cell to test.
 * @param[in] mapSize Current grid edge length in cells.
 * @return true if both coordinates are in [0, mapSize].
 */
bool insideGrid(const QPoint &cell, int mapSize);

}  // namespace MapGeometry

#endif // MAPGEOMETRY_H
