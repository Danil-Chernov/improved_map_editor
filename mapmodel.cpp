/**
 * @file mapmodel.cpp
 * @brief Implementation of MapModel.
 */

#include "mapmodel.h"

/** @brief Grid edge length used before the UI pushes a real value. */
static const int kDefaultMapSize = 20;

MapModel::MapModel(QObject *parent)
    : QObject(parent)
    , m_mapSize(kDefaultMapSize)
{
}

int MapModel::mapSize() const
{
    return m_mapSize;
}

const QVector<MapPoint> &MapModel::points() const
{
    return m_points;
}

void MapModel::setMapSize(int size)
{
    if (size < 1) {
        size = 1;
    }

    if (size == m_mapSize) {
        return;
    }

    m_mapSize = size;

    for (int i = m_points.size() - 1; i >= 0; --i) {
        const MapPoint &p = m_points.at(i);
        if (p.row >= m_mapSize || p.col >= m_mapSize) {
            m_points.removeAt(i);
        }
    }

    emit mapSizeChanged(m_mapSize);
    emit changed();
}

bool MapModel::togglePoint(int row, int col, int colorIndex)
{
    if (row < 0 || col < 0 || row >= m_mapSize || col >= m_mapSize) {
        return false;
    }

    for (int i = 0; i < m_points.size(); ++i) {
        const MapPoint &p = m_points.at(i);
        if (p.row == row && p.col == col) {
            m_points.removeAt(i);
            emit changed();
            return false;
        }
    }

    m_points.append(MapPoint{row, col, colorIndex});
    emit changed();
    return true;
}

void MapModel::clear()
{
    if (m_points.isEmpty()) {
        return;
    }

    m_points.clear();
    emit changed();
}
