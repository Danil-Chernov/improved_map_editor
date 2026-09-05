/**
 * @file mapproject.cpp
 * @brief Implementation of MapProject.
 */

#include "mapproject.h"

#include "difficultymodel.h"
#include "mapgeometry.h"

MapProject::MapProject(QObject *parent)
    : QObject(parent)
    , m_mapSize(MapGeometry::kMaxMapSize)
    , m_nextBuildingId(1)
    , m_nextSymmetryGroupId(1)
    , m_nextStartPointId(1)
    , m_difficulty(new DifficultyModel(this))
{
}

DifficultyModel *MapProject::difficulty() const
{
    return m_difficulty;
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

const QVector<StartPoint> &MapProject::startPoints() const
{
    return m_startPoints;
}

const StartPoint *MapProject::startPoint(int id) const
{
    for (const StartPoint &sp : m_startPoints) {
        if (sp.id == id) {
            return &sp;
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

    for (int i = m_startPoints.size() - 1; i >= 0; --i) {
        if (!MapGeometry::insideGrid(m_startPoints.at(i).cell, m_mapSize)) {
            m_startPoints.removeAt(i);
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

bool MapProject::occupiedByOther(const QPoint &cell, int groupId, int selfId) const
{
    for (const Building &b : m_buildings) {
        const bool inGroup = groupId >= 0 ? b.symmetryGroupId == groupId : b.id == selfId;
        if (inGroup) {
            continue;
        }
        if (b.cell == cell) {
            return true;
        }
    }
    return false;
}

bool MapProject::moveBuilding(int id, const QPoint &cell)
{
    const Building *target = building(id);
    if (!target) {
        return false;
    }

    const QPoint delta = cell - target->cell;
    if (delta.isNull()) {
        return true;
    }

    const int groupId = target->symmetryGroupId;

    for (const Building &b : m_buildings) {
        const bool inGroup = groupId >= 0 ? b.symmetryGroupId == groupId : b.id == id;
        if (!inGroup) {
            continue;
        }

        const QPoint dest = b.cell + delta;
        if (!MapGeometry::insideGrid(dest, m_mapSize) || occupiedByOther(dest, groupId, id)) {
            return false;
        }
    }

    for (Building &b : m_buildings) {
        const bool inGroup = groupId >= 0 ? b.symmetryGroupId == groupId : b.id == id;
        if (inGroup) {
            b.cell += delta;
        }
    }

    emit changed();
    return true;
}

void MapProject::clear()
{
    if (m_buildings.isEmpty()) {
        return;
    }

    m_buildings.clear();
    emit changed();
}

const StartPoint *MapProject::startPointAt(const QPoint &cell) const
{
    for (const StartPoint &sp : m_startPoints) {
        if (sp.cell == cell) {
            return &sp;
        }
    }
    return nullptr;
}

QVector<int> MapProject::addStartPoint(const QPoint &cell, int group)
{
    if (!MapGeometry::insideGrid(cell, m_mapSize) || m_startPoints.size() >= kMaxStartPoints) {
        return {};
    }

    QVector<QPoint> cells = m_symmetry.expand(cell, m_mapSize);

    for (int i = cells.size() - 1; i >= 0; --i) {
        if (startPointAt(cells.at(i)) != nullptr) {
            cells.removeAt(i);
        }
    }

    const int available = kMaxStartPoints - m_startPoints.size();
    if (cells.size() > available) {
        cells.resize(available);
    }

    if (cells.isEmpty()) {
        return {};
    }

    QVector<int> ids;
    ids.reserve(cells.size());

    for (const QPoint &c : cells) {
        StartPoint sp;
        sp.id = m_nextStartPointId++;
        sp.cell = c;
        sp.group = group;
        m_startPoints.append(sp);
        ids.append(sp.id);
    }

    emit changed();
    return ids;
}

bool MapProject::setStartPointGroup(int id, int group)
{
    for (StartPoint &sp : m_startPoints) {
        if (sp.id == id) {
            sp.group = group;
            emit changed();
            return true;
        }
    }
    return false;
}

bool MapProject::removeStartPoint(int id)
{
    for (int i = 0; i < m_startPoints.size(); ++i) {
        if (m_startPoints.at(i).id == id) {
            m_startPoints.removeAt(i);
            emit changed();
            return true;
        }
    }
    return false;
}

void MapProject::clearStartPoints()
{
    if (m_startPoints.isEmpty()) {
        return;
    }

    m_startPoints.clear();
    emit changed();
}
