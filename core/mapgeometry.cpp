/**
 * @file mapgeometry.cpp
 * @brief Implementation of the MapGeometry helpers.
 */

#include "mapgeometry.h"

#include <algorithm>

namespace MapGeometry {

int clampMapSize(int size)
{
    return std::max(kMinMapSize, std::min(kMaxMapSize, size));
}

bool insideGrid(const QPoint &cell, int mapSize)
{
    return cell.x() >= 0 && cell.x() <= mapSize
        && cell.y() >= 0 && cell.y() <= mapSize;
}

bool insideCircle(const QPoint &cell, int mapSize)
{
    const double radius = mapSize / 2.0;
    const double dx = cell.x() - radius;
    const double dy = cell.y() - radius;
    return (dx * dx + dy * dy) <= (radius * radius);
}

}  // namespace MapGeometry
