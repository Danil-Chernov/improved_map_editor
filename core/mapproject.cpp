/**
 * @file mapproject.cpp
 * @brief Implementation of MapProject.
 */

#include "mapproject.h"

#include "mapgeometry.h"

MapProject::MapProject(QObject *parent)
    : QObject(parent)
    , m_mapSize(MapGeometry::kMaxMapSize)
    , m_nextBuildingId(1)
    , m_nextSymmetryGroupId(1)
{
}

int MapProject::mapSize() const
{
    return m_mapSize;
}

const SymmetryModel &MapProject::symmetry() const
{
    return m_symmetry;
}

const QVector<Building> &MapProject::buildings() const
{
    return m_buildings;
}

const Building *MapProject::building(int id) const
{
    for (const Building &b : m_buildings) {
        if (b.id == id) {
            return &b;
        }
    }
    return nullptr;
}

void MapProject::setMapSize(int size)
{
    const int clamped = MapGeometry::clampMapSize(size);
    if (clamped == m_mapSize) {
        return;
    }

    m_mapSize = clamped;

    for (int i = m_buildings.size() - 1; i >= 0; --i) {
        if (!MapGeometry::insideGrid(m_buildings.at(i).cell, m_mapSize)) {
            m_buildings.removeAt(i);
        }
    }

    emit mapSizeChanged(m_mapSize);
    emit changed();
}

void MapProject::setSymmetry(const SymmetryModel &symmetry)
{
    m_symmetry = symmetry;
    emit symmetryChanged();
}

bool MapProject::occupied(const QPoint &cell) const
{
    for (const Building &b : m_buildings) {
        if (b.cell == cell) {
            return true;
        }
    }
    return false;
}

QVector<int> MapProject::addBuilding(const QPoint &cell, const QString &type, int colorIndex,
                                      const QVector<Defender> &defenders)
{
    if (!MapGeometry::insideGrid(cell, m_mapSize) || occupied(cell)) {
        return {};
    }

    QVector<QPoint> cells = m_symmetry.expand(cell, m_mapSize);

    for (int i = cells.size() - 1; i >= 0; --i) {
        if (occupied(cells.at(i))) {
            cells.removeAt(i);
        }
    }

    if (cells.isEmpty()) {
        return {};
    }

    const int groupId = cells.size() > 1 ? m_nextSymmetryGroupId++ : -1;

    QVector<int> ids;
    ids.reserve(cells.size());

    for (const QPoint &c : cells) {
        Building b;
        b.id = m_nextBuildingId++;
        b.cell = c;
        b.type = type;
        b.colorIndex = colorIndex;
        b.defenders = defenders;
        b.symmetryGroupId = groupId;
        m_buildings.append(b);
        ids.append(b.id);
    }

    emit changed();
    return ids;
}

bool MapProject::removeBuilding(int id)
{
    const Building *target = building(id);
    if (!target) {
        return false;
    }

    const int groupId = target->symmetryGroupId;
    bool removed = false;

    for (int i = m_buildings.size() - 1; i >= 0; --i) {
        const Building &b = m_buildings.at(i);
        const bool match = groupId >= 0 ? b.symmetryGroupId == groupId : b.id == id;
        if (match) {
            m_buildings.removeAt(i);
            removed = true;
        }
    }

    if (removed) {
        emit changed();
    }
    return removed;
}

bool MapProject::moveBuilding(int id, const QPoint &cell)
{
    if (!MapGeometry::insideGrid(cell, m_mapSize) || occupied(cell)) {
        return false;
    }

    for (Building &b : m_buildings) {
        if (b.id == id) {
            b.cell = cell;
            emit changed();
            return true;
        }
    }
    return false;
}

void MapProject::clear()
{
    if (m_buildings.isEmpty()) {
        return;
    }

    m_buildings.clear();
    emit changed();
}
