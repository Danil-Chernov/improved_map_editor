/**
 * @file mapproject.cpp
 * @brief Implementation of MapProject.
 */

#include "mapproject.h"

#include <algorithm>

#include <QJsonArray>
#include <QJsonValue>

#include "difficultymodel.h"
#include "mapgeometry.h"
#include "terrainmodel.h"

MapProject::MapProject(QObject *parent)
    : QObject(parent)
    , m_mapSize(MapGeometry::kMaxMapSize)
    , m_nextBuildingId(1)
    , m_nextSymmetryGroupId(1)
    , m_nextStartPointId(1)
    , m_difficulty(new DifficultyModel(this))
    , m_terrain(new TerrainModel(this))
    , m_nextCityId(1)
    , m_nextBuildingSlotId(1)
    , m_nextResourceSlotId(1)
    , m_unusedStartVariants(DifficultyModel::kLevelCount, 0)
    , m_mixedGroups{ QStringLiteral("Mix_group_unique_name") }
    , m_currentMixedGroup(QStringLiteral("Mix_group_unique_name"))
    , m_nextResourcePatchId(1)
    , m_resourceGroups{ QStringLiteral("Resource") }
    , m_currentResourceGroup(QStringLiteral("Resource"))
    , m_currentResourceSize(4)
{
}

DifficultyModel *MapProject::difficulty() const
{
    return m_difficulty;
}

TerrainModel *MapProject::terrain() const
{
    return m_terrain;
}

const QImage &MapProject::lastHeightfield() const
{
    return m_lastHeightfield;
}

void MapProject::setLastHeightfield(const QImage &heightfield)
{
    m_lastHeightfield = heightfield;
    emit heightfieldChanged();
}

const QVector<City> &MapProject::cities() const
{
    return m_cities;
}

const City *MapProject::city(int id) const
{
    for (const City &c : m_cities) {
        if (c.id == id) {
            return &c;
        }
    }
    return nullptr;
}

const QVector<BuildingSlot> &MapProject::buildingSlots() const
{
    return m_buildingSlots;
}

const BuildingSlot *MapProject::buildingSlot(int id) const
{
    for (const BuildingSlot &s : m_buildingSlots) {
        if (s.id == id) {
            return &s;
        }
    }
    return nullptr;
}

const QStringList &MapProject::slotRotationTypes() const
{
    return m_slotRotationTypes;
}

const QStringList &MapProject::customBuildingTypes() const
{
    return m_customBuildingTypes;
}

const QVector<ResourceSlot> &MapProject::resourceSlots() const
{
    return m_resourceSlots;
}

const ResourceSlot *MapProject::resourceSlot(int id) const
{
    for (const ResourceSlot &s : m_resourceSlots) {
        if (s.id == id) {
            return &s;
        }
    }
    return nullptr;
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

    for (int i = m_cities.size() - 1; i >= 0; --i) {
        QVector<QPoint> &cells = m_cities[i].cells;
        for (int j = cells.size() - 1; j >= 0; --j) {
            if (!MapGeometry::insideGrid(cells.at(j), m_mapSize)) {
                cells.removeAt(j);
            }
        }
        if (cells.isEmpty()) {
            m_cities.removeAt(i);
        }
    }

    for (int i = m_buildingSlots.size() - 1; i >= 0; --i) {
        QVector<QPoint> &cells = m_buildingSlots[i].cells;
        for (int j = cells.size() - 1; j >= 0; --j) {
            if (!MapGeometry::insideGrid(cells.at(j), m_mapSize)) {
                cells.removeAt(j);
            }
        }
        if (cells.isEmpty()) {
            m_buildingSlots.removeAt(i);
        }
    }

    for (int i = m_resourceSlots.size() - 1; i >= 0; --i) {
        QVector<QPoint> &cells = m_resourceSlots[i].cells;
        for (int j = cells.size() - 1; j >= 0; --j) {
            if (!MapGeometry::insideGrid(cells.at(j), m_mapSize)) {
                cells.removeAt(j);
            }
        }
        if (cells.isEmpty()) {
            m_resourceSlots.removeAt(i);
        }
    }

    for (int i = m_resourcePatches.size() - 1; i >= 0; --i) {
        if (!MapGeometry::insideGrid(m_resourcePatches.at(i).cell, m_mapSize)) {
            m_resourcePatches.removeAt(i);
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
                                      const QVector<Defender> &defenders, const QString &name)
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
        b.name = name;
        b.mixedGroup = m_currentMixedGroup;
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

QVector<int> MapProject::addCity(const QPoint &cell)
{
    if (!MapGeometry::insideGrid(cell, m_mapSize)) {
        return {};
    }

    const QVector<QPoint> cells = m_symmetry.expand(cell, m_mapSize);
    if (cells.isEmpty()) {
        return {};
    }

    QVector<int> ids;

    if (m_symmetry.isActive()) {
        City c;
        c.id = m_nextCityId++;
        c.cells = cells;
        m_cities.append(c);
        ids.append(c.id);
    } else {
        for (const QPoint &pt : cells) {
            City c;
            c.id = m_nextCityId++;
            c.cells = { pt };
            m_cities.append(c);
            ids.append(c.id);
        }
    }

    emit changed();
    return ids;
}

bool MapProject::removeCity(int id)
{
    for (int i = 0; i < m_cities.size(); ++i) {
        if (m_cities.at(i).id == id) {
            m_cities.removeAt(i);
            emit changed();
            return true;
        }
    }
    return false;
}

bool MapProject::mergeCities(const QVector<int> &ids)
{
    if (ids.size() < 2) {
        return false;
    }

    int targetIndex = -1;
    for (int i = 0; i < m_cities.size(); ++i) {
        if (m_cities.at(i).id == ids.first()) {
            targetIndex = i;
            break;
        }
    }
    if (targetIndex < 0) {
        return false;
    }

    bool merged = false;
    for (int k = 1; k < ids.size(); ++k) {
        const int sourceId = ids.at(k);
        for (int i = m_cities.size() - 1; i >= 0; --i) {
            if (i == targetIndex || m_cities.at(i).id != sourceId) {
                continue;
            }
            for (const QPoint &pt : m_cities.at(i).cells) {
                if (!m_cities.at(targetIndex).cells.contains(pt)) {
                    m_cities[targetIndex].cells.append(pt);
                }
            }
            m_cities.removeAt(i);
            if (i < targetIndex) {
                --targetIndex;
            }
            merged = true;
            break;
        }
    }

    if (merged) {
        emit changed();
    }
    return merged;
}

bool MapProject::setCityVariants(int cityId, int level, const QVector<int> &variantIds)
{
    if (level < 0 || level >= City::kLevelCount) {
        return false;
    }

    for (City &c : m_cities) {
        if (c.id == cityId) {
            c.variantsByLevel[level] = variantIds;
            emit changed();
            return true;
        }
    }
    return false;
}

QVector<int> MapProject::addBuildingSlot(const QPoint &cell)
{
    if (!MapGeometry::insideGrid(cell, m_mapSize)) {
        return {};
    }

    const QVector<QPoint> cells = m_symmetry.expand(cell, m_mapSize);
    if (cells.isEmpty()) {
        return {};
    }

    QVector<int> ids;

    if (m_symmetry.isActive()) {
        BuildingSlot slot;
        slot.id = m_nextBuildingSlotId++;
        slot.cells = cells;
        m_buildingSlots.append(slot);
        ids.append(slot.id);
    } else {
        for (const QPoint &pt : cells) {
            BuildingSlot slot;
            slot.id = m_nextBuildingSlotId++;
            slot.cells = { pt };
            m_buildingSlots.append(slot);
            ids.append(slot.id);
        }
    }

    emit changed();
    return ids;
}

bool MapProject::removeBuildingSlot(int id)
{
    for (int i = 0; i < m_buildingSlots.size(); ++i) {
        if (m_buildingSlots.at(i).id == id) {
            m_buildingSlots.removeAt(i);
            emit changed();
            return true;
        }
    }
    return false;
}

bool MapProject::setBuildingSlotVariants(int slotId, int level, const QVector<int> &variantIds)
{
    if (level < 0 || level >= BuildingSlot::kLevelCount) {
        return false;
    }

    for (BuildingSlot &s : m_buildingSlots) {
        if (s.id == slotId) {
            s.variantsByLevel[level] = variantIds;
            emit changed();
            return true;
        }
    }
    return false;
}

void MapProject::setSlotRotationTypes(const QStringList &typeIds)
{
    if (m_slotRotationTypes == typeIds) {
        return;
    }

    m_slotRotationTypes = typeIds;
    emit changed();
}

void MapProject::addCustomBuildingType(const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || m_customBuildingTypes.contains(trimmed)) {
        return;
    }

    m_customBuildingTypes.append(trimmed);
    emit changed();
}

QVector<int> MapProject::addResourceSlot(const QPoint &cell)
{
    if (!MapGeometry::insideGrid(cell, m_mapSize)) {
        return {};
    }

    const QVector<QPoint> cells = m_symmetry.expand(cell, m_mapSize);
    if (cells.isEmpty()) {
        return {};
    }

    QVector<int> ids;

    if (m_symmetry.isActive()) {
        ResourceSlot slot;
        slot.id = m_nextResourceSlotId++;
        slot.cells = cells;
        m_resourceSlots.append(slot);
        ids.append(slot.id);
    } else {
        for (const QPoint &pt : cells) {
            ResourceSlot slot;
            slot.id = m_nextResourceSlotId++;
            slot.cells = { pt };
            m_resourceSlots.append(slot);
            ids.append(slot.id);
        }
    }

    emit changed();
    return ids;
}

bool MapProject::removeResourceSlot(int id)
{
    for (int i = 0; i < m_resourceSlots.size(); ++i) {
        if (m_resourceSlots.at(i).id == id) {
            m_resourceSlots.removeAt(i);
            emit changed();
            return true;
        }
    }
    return false;
}

int MapProject::unusedStartVariant(int level) const
{
    return (level >= 0 && level < m_unusedStartVariants.size()) ? m_unusedStartVariants.at(level) : 0;
}

const QStringList &MapProject::mixedGroups() const
{
    return m_mixedGroups;
}

const QString &MapProject::currentMixedGroup() const
{
    return m_currentMixedGroup;
}

void MapProject::setCurrentMixedGroup(const QString &name)
{
    if (name != m_currentMixedGroup && m_mixedGroups.contains(name)) {
        m_currentMixedGroup = name;
        emit changed();
    }
}

bool MapProject::createMixedGroup(const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || m_mixedGroups.contains(trimmed)) {
        return false;
    }

    m_mixedGroups.append(trimmed);
    m_currentMixedGroup = trimmed;
    emit changed();
    return true;
}

bool MapProject::renameMixedGroup(const QString &oldName, const QString &newName)
{
    const QString trimmed = newName.trimmed();
    const int index = m_mixedGroups.indexOf(oldName);
    if (index < 0 || trimmed.isEmpty()) {
        return false;
    }
    if (trimmed != oldName && m_mixedGroups.contains(trimmed)) {
        return false;
    }

    m_mixedGroups[index] = trimmed;
    for (Building &b : m_buildings) {
        if (b.mixedGroup == oldName) {
            b.mixedGroup = trimmed;
        }
    }
    if (m_currentMixedGroup == oldName) {
        m_currentMixedGroup = trimmed;
    }

    emit changed();
    return true;
}

bool MapProject::removeMixedGroup(const QString &name)
{
    if (m_mixedGroups.size() <= 1 || !m_mixedGroups.contains(name)) {
        return false;
    }

    for (int i = m_buildings.size() - 1; i >= 0; --i) {
        if (m_buildings.at(i).mixedGroup == name) {
            m_buildings.removeAt(i);
        }
    }

    m_mixedGroups.removeAll(name);
    if (m_currentMixedGroup == name) {
        m_currentMixedGroup = m_mixedGroups.first();
    }

    emit changed();
    return true;
}

bool MapProject::setBuildingMixedGroup(int buildingId, const QString &groupName)
{
    if (!m_mixedGroups.contains(groupName)) {
        return false;
    }

    for (Building &b : m_buildings) {
        if (b.id == buildingId) {
            b.mixedGroup = groupName;
            emit changed();
            return true;
        }
    }
    return false;
}

const QVector<ResourcePatch> &MapProject::resourcePatches() const
{
    return m_resourcePatches;
}

const ResourcePatch *MapProject::resourcePatch(int id) const
{
    for (const ResourcePatch &p : m_resourcePatches) {
        if (p.id == id) {
            return &p;
        }
    }
    return nullptr;
}

const QStringList &MapProject::resourceGroups() const
{
    return m_resourceGroups;
}

const QString &MapProject::currentResourceGroup() const
{
    return m_currentResourceGroup;
}

int MapProject::currentResourceSize() const
{
    return m_currentResourceSize;
}

void MapProject::setCurrentResourceGroup(const QString &name)
{
    if (name != m_currentResourceGroup && m_resourceGroups.contains(name)) {
        m_currentResourceGroup = name;
        emit changed();
    }
}

void MapProject::setCurrentResourceSize(int size)
{
    const int clamped = std::max(ResourcePatch::kMinSize, std::min(ResourcePatch::kMaxSize, size));
    if (clamped != m_currentResourceSize) {
        m_currentResourceSize = clamped;
        emit changed();
    }
}

QVector<int> MapProject::addResourcePatch(const QPoint &cell)
{
    if (!MapGeometry::insideGrid(cell, m_mapSize)) {
        return {};
    }

    const QVector<QPoint> cells = m_symmetry.expand(cell, m_mapSize);
    if (cells.isEmpty()) {
        return {};
    }

    QVector<int> ids;
    for (const QPoint &pt : cells) {
        ResourcePatch patch;
        patch.id = m_nextResourcePatchId++;
        patch.cell = pt;
        patch.size = m_currentResourceSize;
        patch.gatherers = m_currentResourceSize;
        patch.group = m_currentResourceGroup;
        m_resourcePatches.append(patch);
        ids.append(patch.id);
    }

    emit changed();
    return ids;
}

bool MapProject::removeResourcePatch(int id)
{
    for (int i = 0; i < m_resourcePatches.size(); ++i) {
        if (m_resourcePatches.at(i).id == id) {
            m_resourcePatches.removeAt(i);
            emit changed();
            return true;
        }
    }
    return false;
}

bool MapProject::createResourceGroup(const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || m_resourceGroups.contains(trimmed)) {
        return false;
    }

    m_resourceGroups.append(trimmed);
    m_currentResourceGroup = trimmed;
    emit changed();
    return true;
}

bool MapProject::renameResourceGroup(const QString &oldName, const QString &newName)
{
    const QString trimmed = newName.trimmed();
    const int index = m_resourceGroups.indexOf(oldName);
    if (index < 0 || trimmed.isEmpty()) {
        return false;
    }
    if (trimmed != oldName && m_resourceGroups.contains(trimmed)) {
        return false;
    }

    m_resourceGroups[index] = trimmed;
    for (ResourcePatch &p : m_resourcePatches) {
        if (p.group == oldName) {
            p.group = trimmed;
        }
    }
    if (m_currentResourceGroup == oldName) {
        m_currentResourceGroup = trimmed;
    }

    emit changed();
    return true;
}

bool MapProject::removeResourceGroup(const QString &name)
{
    if (m_resourceGroups.size() <= 1 || !m_resourceGroups.contains(name)) {
        return false;
    }

    for (int i = m_resourcePatches.size() - 1; i >= 0; --i) {
        if (m_resourcePatches.at(i).group == name) {
            m_resourcePatches.removeAt(i);
        }
    }

    m_resourceGroups.removeAll(name);
    if (m_currentResourceGroup == name) {
        m_currentResourceGroup = m_resourceGroups.first();
    }

    emit changed();
    return true;
}

bool MapProject::setUnusedStartVariant(int level, int variantId)
{
    if (level < 0 || level >= m_unusedStartVariants.size()) {
        return false;
    }

    if (m_unusedStartVariants.at(level) != variantId) {
        m_unusedStartVariants[level] = variantId;
        emit changed();
    }
    return true;
}

bool MapProject::setResourceSlotSizes(int slotId, const QVector<int> &sizes)
{
    QVector<int> cleaned;
    for (int size : sizes) {
        if (size >= ResourceSlot::kMinSize && size <= ResourceSlot::kMaxSize
            && !cleaned.contains(size)) {
            cleaned.append(size);
        }
    }
    std::sort(cleaned.begin(), cleaned.end());

    for (ResourceSlot &s : m_resourceSlots) {
        if (s.id == slotId) {
            s.sizes = cleaned;
            emit changed();
            return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------------------
// JSON serialisation
// ---------------------------------------------------------------------------

namespace {

QJsonObject pointToJson(const QPoint &p)
{
    return QJsonObject{ { QStringLiteral("x"), p.x() }, { QStringLiteral("y"), p.y() } };
}

QPoint pointFromJson(const QJsonObject &o)
{
    return QPoint(o.value(QStringLiteral("x")).toInt(), o.value(QStringLiteral("y")).toInt());
}

QJsonArray intVectorToJson(const QVector<int> &v)
{
    QJsonArray a;
    for (int n : v) {
        a.append(n);
    }
    return a;
}

QVector<int> intVectorFromJson(const QJsonArray &a)
{
    QVector<int> v;
    for (const QJsonValue &n : a) {
        v.append(n.toInt());
    }
    return v;
}

QJsonArray stringListToJson(const QStringList &list)
{
    QJsonArray a;
    for (const QString &s : list) {
        a.append(s);
    }
    return a;
}

QStringList stringListFromJson(const QJsonArray &a)
{
    QStringList list;
    for (const QJsonValue &v : a) {
        list.append(v.toString());
    }
    return list;
}

QJsonArray defendersToJson(const QVector<Defender> &defenders)
{
    QJsonArray a;
    for (const Defender &d : defenders) {
        a.append(QJsonObject{ { QStringLiteral("count"), d.count },
                              { QStringLiteral("unit"), d.unit } });
    }
    return a;
}

QVector<Defender> defendersFromJson(const QJsonArray &a)
{
    QVector<Defender> out;
    for (const QJsonValue &v : a) {
        const QJsonObject o = v.toObject();
        out.append({ o.value(QStringLiteral("count")).toInt(1),
                     o.value(QStringLiteral("unit")).toString(QStringLiteral("Default")) });
    }
    return out;
}

QJsonArray cellsToJson(const QVector<QPoint> &cells)
{
    QJsonArray a;
    for (const QPoint &c : cells) {
        a.append(pointToJson(c));
    }
    return a;
}

QVector<QPoint> cellsFromJson(const QJsonArray &a)
{
    QVector<QPoint> cells;
    for (const QJsonValue &v : a) {
        cells.append(pointFromJson(v.toObject()));
    }
    return cells;
}

QJsonArray variantsByLevelToJson(const QVector<QVector<int>> &byLevel)
{
    QJsonArray a;
    for (const QVector<int> &ids : byLevel) {
        a.append(intVectorToJson(ids));
    }
    return a;
}

QVector<QVector<int>> variantsByLevelFromJson(const QJsonArray &a, int levels)
{
    QVector<QVector<int>> out(levels);
    for (int i = 0; i < levels && i < a.size(); ++i) {
        out[i] = intVectorFromJson(a.at(i).toArray());
    }
    return out;
}

}  // namespace

QJsonObject MapProject::toJson() const
{
    QJsonObject root;
    root[QStringLiteral("format")] = QStringLiteral("prebuild_map_editor.project");
    root[QStringLiteral("version")] = 1;
    root[QStringLiteral("mapSize")] = m_mapSize;

    root[QStringLiteral("symmetry")] = QJsonObject{
        { QStringLiteral("mirrorX"), m_symmetry.mirrorX },
        { QStringLiteral("mirrorY"), m_symmetry.mirrorY },
        { QStringLiteral("mirrorDiag1"), m_symmetry.mirrorDiag1 },
        { QStringLiteral("mirrorDiag2"), m_symmetry.mirrorDiag2 },
        { QStringLiteral("stepMode"), m_symmetry.stepMode },
        { QStringLiteral("rotational"), m_symmetry.rotational },
        { QStringLiteral("playerCount"), m_symmetry.playerCount },
    };

    QJsonArray buildings;
    for (const Building &b : m_buildings) {
        buildings.append(QJsonObject{
            { QStringLiteral("id"), b.id },
            { QStringLiteral("cell"), pointToJson(b.cell) },
            { QStringLiteral("type"), b.type },
            { QStringLiteral("name"), b.name },
            { QStringLiteral("colorIndex"), b.colorIndex },
            { QStringLiteral("symmetryGroupId"), b.symmetryGroupId },
            { QStringLiteral("mixedGroup"), b.mixedGroup },
            { QStringLiteral("defenders"), defendersToJson(b.defenders) },
        });
    }
    root[QStringLiteral("buildings")] = buildings;
    root[QStringLiteral("nextBuildingId")] = m_nextBuildingId;
    root[QStringLiteral("nextSymmetryGroupId")] = m_nextSymmetryGroupId;

    QJsonArray startPoints;
    for (const StartPoint &sp : m_startPoints) {
        startPoints.append(QJsonObject{ { QStringLiteral("id"), sp.id },
                                        { QStringLiteral("cell"), pointToJson(sp.cell) },
                                        { QStringLiteral("group"), sp.group } });
    }
    root[QStringLiteral("startPoints")] = startPoints;
    root[QStringLiteral("nextStartPointId")] = m_nextStartPointId;

    root[QStringLiteral("difficulty")] = m_difficulty->toJson();
    root[QStringLiteral("terrain")] = m_terrain->toJson();

    QJsonArray cities;
    for (const City &c : m_cities) {
        cities.append(QJsonObject{ { QStringLiteral("id"), c.id },
                                   { QStringLiteral("cells"), cellsToJson(c.cells) },
                                   { QStringLiteral("variantsByLevel"),
                                     variantsByLevelToJson(c.variantsByLevel) } });
    }
    root[QStringLiteral("cities")] = cities;
    root[QStringLiteral("nextCityId")] = m_nextCityId;

    QJsonArray buildingSlots;
    for (const BuildingSlot &s : m_buildingSlots) {
        buildingSlots.append(QJsonObject{ { QStringLiteral("id"), s.id },
                                          { QStringLiteral("cells"), cellsToJson(s.cells) },
                                          { QStringLiteral("variantsByLevel"),
                                            variantsByLevelToJson(s.variantsByLevel) } });
    }
    root[QStringLiteral("buildingSlots")] = buildingSlots;
    root[QStringLiteral("nextBuildingSlotId")] = m_nextBuildingSlotId;
    root[QStringLiteral("slotRotationTypes")] = stringListToJson(m_slotRotationTypes);
    root[QStringLiteral("customBuildingTypes")] = stringListToJson(m_customBuildingTypes);

    QJsonArray resourceSlots;
    for (const ResourceSlot &s : m_resourceSlots) {
        resourceSlots.append(QJsonObject{ { QStringLiteral("id"), s.id },
                                          { QStringLiteral("cells"), cellsToJson(s.cells) },
                                          { QStringLiteral("sizes"), intVectorToJson(s.sizes) } });
    }
    root[QStringLiteral("resourceSlots")] = resourceSlots;
    root[QStringLiteral("nextResourceSlotId")] = m_nextResourceSlotId;

    QJsonArray resourcePatches;
    for (const ResourcePatch &p : m_resourcePatches) {
        resourcePatches.append(QJsonObject{ { QStringLiteral("id"), p.id },
                                            { QStringLiteral("cell"), pointToJson(p.cell) },
                                            { QStringLiteral("size"), p.size },
                                            { QStringLiteral("gatherers"), p.gatherers },
                                            { QStringLiteral("group"), p.group } });
    }
    root[QStringLiteral("resourcePatches")] = resourcePatches;
    root[QStringLiteral("nextResourcePatchId")] = m_nextResourcePatchId;
    root[QStringLiteral("resourceGroups")] = stringListToJson(m_resourceGroups);
    root[QStringLiteral("currentResourceGroup")] = m_currentResourceGroup;
    root[QStringLiteral("currentResourceSize")] = m_currentResourceSize;

    root[QStringLiteral("mixedGroups")] = stringListToJson(m_mixedGroups);
    root[QStringLiteral("currentMixedGroup")] = m_currentMixedGroup;
    root[QStringLiteral("unusedStartVariants")] = intVectorToJson(m_unusedStartVariants);

    return root;
}

bool MapProject::loadFrom(const QJsonObject &json)
{
    if (json.value(QStringLiteral("format")).toString()
        != QStringLiteral("prebuild_map_editor.project")) {
        return false;
    }

    m_mapSize = MapGeometry::clampMapSize(
        json.value(QStringLiteral("mapSize")).toInt(MapGeometry::kMaxMapSize));

    const QJsonObject sym = json.value(QStringLiteral("symmetry")).toObject();
    m_symmetry.mirrorX = sym.value(QStringLiteral("mirrorX")).toBool();
    m_symmetry.mirrorY = sym.value(QStringLiteral("mirrorY")).toBool();
    m_symmetry.mirrorDiag1 = sym.value(QStringLiteral("mirrorDiag1")).toBool();
    m_symmetry.mirrorDiag2 = sym.value(QStringLiteral("mirrorDiag2")).toBool();
    m_symmetry.stepMode = sym.value(QStringLiteral("stepMode")).toBool();
    m_symmetry.rotational = sym.value(QStringLiteral("rotational")).toBool();
    m_symmetry.playerCount = sym.value(QStringLiteral("playerCount")).toInt(2);

    m_buildings.clear();
    for (const QJsonValue &v : json.value(QStringLiteral("buildings")).toArray()) {
        const QJsonObject o = v.toObject();
        Building b;
        b.id = o.value(QStringLiteral("id")).toInt();
        b.cell = pointFromJson(o.value(QStringLiteral("cell")).toObject());
        b.type = o.value(QStringLiteral("type")).toString();
        b.name = o.value(QStringLiteral("name")).toString();
        b.colorIndex = o.value(QStringLiteral("colorIndex")).toInt();
        b.symmetryGroupId = o.value(QStringLiteral("symmetryGroupId")).toInt(-1);
        b.mixedGroup = o.value(QStringLiteral("mixedGroup")).toString();
        b.defenders = defendersFromJson(o.value(QStringLiteral("defenders")).toArray());
        m_buildings.append(b);
    }
    m_nextBuildingId = json.value(QStringLiteral("nextBuildingId")).toInt(m_buildings.size() + 1);
    m_nextSymmetryGroupId = json.value(QStringLiteral("nextSymmetryGroupId")).toInt(1);

    m_startPoints.clear();
    for (const QJsonValue &v : json.value(QStringLiteral("startPoints")).toArray()) {
        const QJsonObject o = v.toObject();
        StartPoint sp;
        sp.id = o.value(QStringLiteral("id")).toInt();
        sp.cell = pointFromJson(o.value(QStringLiteral("cell")).toObject());
        sp.group = o.value(QStringLiteral("group")).toInt();
        m_startPoints.append(sp);
    }
    m_nextStartPointId = json.value(QStringLiteral("nextStartPointId")).toInt(m_startPoints.size() + 1);

    m_difficulty->loadFrom(json.value(QStringLiteral("difficulty")).toObject());
    m_terrain->loadFrom(json.value(QStringLiteral("terrain")).toObject());

    m_cities.clear();
    for (const QJsonValue &v : json.value(QStringLiteral("cities")).toArray()) {
        const QJsonObject o = v.toObject();
        City c;
        c.id = o.value(QStringLiteral("id")).toInt();
        c.cells = cellsFromJson(o.value(QStringLiteral("cells")).toArray());
        c.variantsByLevel = variantsByLevelFromJson(
            o.value(QStringLiteral("variantsByLevel")).toArray(), City::kLevelCount);
        m_cities.append(c);
    }
    m_nextCityId = json.value(QStringLiteral("nextCityId")).toInt(m_cities.size() + 1);

    m_buildingSlots.clear();
    for (const QJsonValue &v : json.value(QStringLiteral("buildingSlots")).toArray()) {
        const QJsonObject o = v.toObject();
        BuildingSlot s;
        s.id = o.value(QStringLiteral("id")).toInt();
        s.cells = cellsFromJson(o.value(QStringLiteral("cells")).toArray());
        s.variantsByLevel = variantsByLevelFromJson(
            o.value(QStringLiteral("variantsByLevel")).toArray(), BuildingSlot::kLevelCount);
        m_buildingSlots.append(s);
    }
    m_nextBuildingSlotId =
        json.value(QStringLiteral("nextBuildingSlotId")).toInt(m_buildingSlots.size() + 1);
    m_slotRotationTypes = stringListFromJson(json.value(QStringLiteral("slotRotationTypes")).toArray());
    m_customBuildingTypes =
        stringListFromJson(json.value(QStringLiteral("customBuildingTypes")).toArray());

    m_resourceSlots.clear();
    for (const QJsonValue &v : json.value(QStringLiteral("resourceSlots")).toArray()) {
        const QJsonObject o = v.toObject();
        ResourceSlot s;
        s.id = o.value(QStringLiteral("id")).toInt();
        s.cells = cellsFromJson(o.value(QStringLiteral("cells")).toArray());
        s.sizes = intVectorFromJson(o.value(QStringLiteral("sizes")).toArray());
        m_resourceSlots.append(s);
    }
    m_nextResourceSlotId =
        json.value(QStringLiteral("nextResourceSlotId")).toInt(m_resourceSlots.size() + 1);

    m_resourcePatches.clear();
    for (const QJsonValue &v : json.value(QStringLiteral("resourcePatches")).toArray()) {
        const QJsonObject o = v.toObject();
        ResourcePatch p;
        p.id = o.value(QStringLiteral("id")).toInt();
        p.cell = pointFromJson(o.value(QStringLiteral("cell")).toObject());
        p.size = o.value(QStringLiteral("size")).toInt(4);
        p.gatherers = o.value(QStringLiteral("gatherers")).toInt(p.size);
        p.group = o.value(QStringLiteral("group")).toString();
        m_resourcePatches.append(p);
    }
    m_nextResourcePatchId =
        json.value(QStringLiteral("nextResourcePatchId")).toInt(m_resourcePatches.size() + 1);
    m_resourceGroups = stringListFromJson(json.value(QStringLiteral("resourceGroups")).toArray());
    if (m_resourceGroups.isEmpty()) {
        m_resourceGroups = QStringList{ QStringLiteral("Resource") };
    }
    m_currentResourceGroup = json.value(QStringLiteral("currentResourceGroup")).toString();
    if (!m_resourceGroups.contains(m_currentResourceGroup)) {
        m_currentResourceGroup = m_resourceGroups.first();
    }
    m_currentResourceSize = std::max(
        ResourcePatch::kMinSize,
        std::min(ResourcePatch::kMaxSize, json.value(QStringLiteral("currentResourceSize")).toInt(4)));

    m_mixedGroups = stringListFromJson(json.value(QStringLiteral("mixedGroups")).toArray());
    if (m_mixedGroups.isEmpty()) {
        m_mixedGroups = QStringList{ QStringLiteral("Mix_group_unique_name") };
    }
    m_currentMixedGroup = json.value(QStringLiteral("currentMixedGroup")).toString();
    if (!m_mixedGroups.contains(m_currentMixedGroup)) {
        m_currentMixedGroup = m_mixedGroups.first();
    }

    m_unusedStartVariants =
        intVectorFromJson(json.value(QStringLiteral("unusedStartVariants")).toArray());
    m_unusedStartVariants.resize(DifficultyModel::kLevelCount);

    // A cached heightfield belongs to whatever project was open before;
    // it is not part of the saved document, so drop it on load.
    m_lastHeightfield = QImage();

    emit mapSizeChanged(m_mapSize);
    emit symmetryChanged();
    emit changed();
    emit heightfieldChanged();
    return true;
}
