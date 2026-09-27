/**
 * @file mapproject.h
 * @brief Aggregate root holding the editable state of one game-object map.
 */

#ifndef MAPPROJECT_H
#define MAPPROJECT_H

#include <QImage>
#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QVector>

#include "building.h"
#include "buildingslot.h"
#include "city.h"
#include "resourcepatch.h"
#include "resourceslot.h"
#include "startpoint.h"
#include "symmetrymodel.h"

class DifficultyModel;
class TerrainModel;

/**
 * @brief In-memory model of a prebuild map's game objects.
 *
 * Owns the grid size, the active symmetry rules, and the placed buildings and
 * start points. All mutation goes through the slots below so that views stay
 * in sync via the signals; no widget code manipulates the containers
 * directly. This class depends only on Qt Core and is unit tested without a
 * GUI.
 */
class MapProject : public QObject
{
    Q_OBJECT

public:
    /** @brief Largest number of start points the map may hold. */
    static constexpr int kMaxStartPoints = 8;

    /**
     * @brief Constructs an empty project at the maximum grid size.
     * @param[in] parent Owning QObject, or nullptr.
     */
    explicit MapProject(QObject *parent = nullptr);

    /**
     * @brief Current grid edge length in cells.
     * @return Number of rows, equal to the number of columns.
     */
    int mapSize() const;

    /**
     * @brief The active symmetry rules.
     * @return Reference to the current SymmetryModel.
     */
    const SymmetryModel &symmetry() const;

    /**
     * @brief All placed buildings, in creation order.
     * @return Reference to the internal list.
     */
    const QVector<Building> &buildings() const;

    /**
     * @brief Finds a building by id.
     * @param[in] id Identifier returned by addBuilding().
     * @return Pointer to the building, or nullptr when no building has that id.
     */
    const Building *building(int id) const;

    /**
     * @brief All placed start points, in creation order.
     * @return Reference to the internal list.
     */
    const QVector<StartPoint> &startPoints() const;

    /**
     * @brief Finds a start point by id.
     * @param[in] id Identifier returned by addStartPoint().
     * @return Pointer to the start point, or nullptr when no id matches.
     */
    const StartPoint *startPoint(int id) const;

    /**
     * @brief The auto-generator's difficulty variant pools.
     * @return Non-owning pointer to the child DifficultyModel; never nullptr.
     */
    DifficultyModel *difficulty() const;

    /**
     * @brief The map's terrain (layers, passage mask, generation settings).
     * @return Non-owning pointer to the child TerrainModel; never nullptr.
     */
    TerrainModel *terrain() const;

    /**
     * @brief The most recently generated terrain heightfield, if any.
     *
     * Session-only cache (not persisted by toJson()/loadFrom()) so the object
     * and terrain editors can optionally show the actual baked result as a
     * map background instead of the live per-layer paint colours.
     * @return The last image passed to setLastHeightfield(), or a null QImage
     *         if none has been generated yet this session.
     */
    const QImage &lastHeightfield() const;

    /**
     * @brief Serialises the entire project to a JSON object.
     * @return A JSON object accepted by loadFrom().
     */
    QJsonObject toJson() const;

    /**
     * @brief Replaces every field of the project from a toJson() object.
     * @param[in] json Project JSON.
     * @return true if @p json is a recognised project document.
     */
    bool loadFrom(const QJsonObject &json);

    /**
     * @brief All auto-generator cities, in creation order.
     * @return Reference to the internal list.
     */
    const QVector<City> &cities() const;

    /**
     * @brief Finds a city by id.
     * @param[in] id Identifier returned by addCity().
     * @return Pointer to the city, or nullptr when no id matches.
     */
    const City *city(int id) const;

    /**
     * @brief All auto-generator small-building slots, in creation order.
     * @return Reference to the internal list.
     */
    const QVector<BuildingSlot> &buildingSlots() const;

    /**
     * @brief Finds a building slot by id.
     * @param[in] id Identifier returned by addBuildingSlot().
     * @return Pointer to the slot, or nullptr when no id matches.
     */
    const BuildingSlot *buildingSlot(int id) const;

    /**
     * @brief Building type ids the slot generator rotates among.
     * @return Reference to the current selection (may be empty).
     */
    const QStringList &slotRotationTypes() const;

    /**
     * @brief User-added building type names, appended to the built-in catalog
     *        wherever a building type can be chosen.
     * @return Reference to the current list.
     */
    const QStringList &customBuildingTypes() const;

    /**
     * @brief All auto-generator resource slots, in creation order.
     * @return Reference to the internal list.
     */
    const QVector<ResourceSlot> &resourceSlots() const;

    /**
     * @brief Finds a resource slot by id.
     * @param[in] id Identifier returned by addResourceSlot().
     * @return Pointer to the slot, or nullptr when no id matches.
     */
    const ResourceSlot *resourceSlot(int id) const;

    /**
     * @brief Guard variant assigned to unused start positions for a level.
     * @param[in] level Difficulty level index, 0-2.
     * @return The DifficultyModel variant id, or 0 when none / out of range.
     */
    int unusedStartVariant(int level) const;

    /**
     * @brief The ordered mixed-group names for the detailed generator.
     * @return Reference to the current list; always has at least one entry.
     */
    const QStringList &mixedGroups() const;

    /**
     * @brief The group that newly placed buildings join.
     * @return A name present in mixedGroups().
     */
    const QString &currentMixedGroup() const;

    /**
     * @brief All hand-placed resource patches, in creation order.
     * @return Reference to the internal list.
     */
    const QVector<ResourcePatch> &resourcePatches() const;

    /**
     * @brief Finds a resource patch by id.
     * @param[in] id Identifier returned by addResourcePatch().
     * @return Pointer to the patch, or nullptr when no id matches.
     */
    const ResourcePatch *resourcePatch(int id) const;

    /**
     * @brief The ordered resource-group names; always has at least one entry.
     * @return Reference to the current list.
     */
    const QStringList &resourceGroups() const;

    /**
     * @brief The group that newly placed patches join.
     * @return A name present in resourceGroups().
     */
    const QString &currentResourceGroup() const;

    /**
     * @brief The deposit size applied to newly placed patches.
     * @return A value in [ResourcePatch::kMinSize, ResourcePatch::kMaxSize].
     */
    int currentResourceSize() const;

public slots:
    /**
     * @brief Resizes the grid, discarding buildings that fall outside it.
     * @param[in] size New edge length in cells; clamped to the supported range.
     */
    void setMapSize(int size);

    /**
     * @brief Replaces the active symmetry rules.
     * @param[in] symmetry New rules to apply to later placements.
     */
    void setSymmetry(const SymmetryModel &symmetry);

    /**
     * @brief Places a building and its symmetric copies.
     * @param[in] cell Grid cell the user clicked.
     * @param[in] type Building type id.
     * @param[in] colorIndex Palette slot for the markers.
     * @param[in] defenders Guard list copied onto every created building
     *            (the origin and every symmetric copy), same as the MATLAB
     *            editor attaching one guard list to a whole symmetry group.
     * @param[in] name Instance name copied onto every created building.
     * @return Ids of every building created, or an empty list when the cell is
     *         out of bounds or already occupied. When more than one building is
     *         created they share a fresh symmetry group.
     */
    QVector<int> addBuilding(const QPoint &cell, const QString &type, int colorIndex,
                              const QVector<Defender> &defenders = {},
                              const QString &name = QString());

    /**
     * @brief Removes a building; if it belongs to a symmetry group the whole
     *        group is removed.
     * @param[in] id Identifier of any building in the group.
     * @return true if at least one building was removed.
     */
    bool removeBuilding(int id);

    /**
     * @brief Moves a building to another cell, dragging its whole symmetry
     *        group along by the same offset.
     * @param[in] id Identifier of the building to move.
     * @param[in] cell Target cell for @p id. Every member of its symmetry
     *            group is shifted by (cell - current cell of @p id).
     * @return true if the move was applied. It is rejected (nothing changes)
     *         when any group member would leave the grid or land on a
     *         building outside the group. A standalone building is treated as
     *         a group of one.
     */
    bool moveBuilding(int id, const QPoint &cell);

    /**
     * @brief Removes every building. Grid size and symmetry are left unchanged.
     */
    void clear();

    /**
     * @brief Places a start point and its symmetric copies.
     * @param[in] cell Grid cell the user clicked.
     * @param[in] group Player/team group id, 0-7, stored on every copy.
     * @return Ids of the start points created. Copies that would land on a
     *         cell already holding a start point are skipped, and the total
     *         count is capped at kMaxStartPoints; the result is empty once
     *         that cap is already reached or the cell is out of bounds.
     */
    QVector<int> addStartPoint(const QPoint &cell, int group);

    /**
     * @brief Changes the group of a single start point.
     * @param[in] id Identifier of the start point to update.
     * @param[in] group New player/team group id, 0-7.
     * @return true if a start point with that id was found and updated.
     */
    bool setStartPointGroup(int id, int group);

    /**
     * @brief Removes a single start point (not its siblings from the same
     *        placement, unlike removeBuilding()).
     * @param[in] id Identifier of the start point to remove.
     * @return true if a start point with that id was found and removed.
     */
    bool removeStartPoint(int id);

    /**
     * @brief Removes every start point. Grid size and symmetry are unchanged.
     */
    void clearStartPoints();

    /**
     * @brief Places a city from a click, applying the active symmetry.
     * @param[in] cell Grid cell the user clicked.
     * @return Ids of the cities created. With any symmetry active the click
     *         and all its copies form a single multi-point city; otherwise a
     *         single one-point city is created. Empty if @p cell is off-grid.
     */
    QVector<int> addCity(const QPoint &cell);

    /**
     * @brief Removes a city.
     * @param[in] id Identifier of the city to remove.
     * @return true if a city was removed.
     */
    bool removeCity(int id);

    /**
     * @brief Merges cities into the first one, keeping its guard assignments.
     * @param[in] ids Target id first, then the cities to fold into it. Their
     *            points are appended to the target (duplicates dropped) and
     *            the source cities are removed.
     * @return true if at least two valid cities were merged.
     */
    bool mergeCities(const QVector<int> &ids);

    /**
     * @brief Assigns the guard variants for one difficulty level of a city.
     * @param[in] cityId Identifier of the city.
     * @param[in] level Difficulty level index, 0-2.
     * @param[in] variantIds Variant ids to assign (may be empty).
     * @return true if the city and level are valid.
     */
    bool setCityVariants(int cityId, int level, const QVector<int> &variantIds);

    /**
     * @brief Places a building slot from a click, applying the active symmetry.
     * @param[in] cell Grid cell the user clicked.
     * @return Ids of the slots created; grouped into one multi-point slot when
     *         symmetry is active, otherwise a single one-point slot. Empty if
     *         @p cell is off-grid.
     */
    QVector<int> addBuildingSlot(const QPoint &cell);

    /**
     * @brief Removes a building slot.
     * @param[in] id Identifier of the slot to remove.
     * @return true if a slot was removed.
     */
    bool removeBuildingSlot(int id);

    /**
     * @brief Assigns the guard variants for one difficulty level of a slot.
     * @param[in] slotId Identifier of the slot.
     * @param[in] level Difficulty level index, 0-2.
     * @param[in] variantIds Variant ids to assign (may be empty).
     * @return true if the slot and level are valid.
     */
    bool setBuildingSlotVariants(int slotId, int level, const QVector<int> &variantIds);

    /**
     * @brief Replaces the building type ids the slot generator rotates among.
     * @param[in] typeIds New selection.
     */
    void setSlotRotationTypes(const QStringList &typeIds);

    /**
     * @brief Adds a user-defined building type name if new and non-empty.
     * @param[in] name Type name to add.
     */
    void addCustomBuildingType(const QString &name);

    /**
     * @brief Places a resource slot from a click, applying the active symmetry.
     * @param[in] cell Grid cell the user clicked.
     * @return Ids of the slots created; grouped into one multi-point slot when
     *         symmetry is active, otherwise a single one-point slot. Empty if
     *         @p cell is off-grid.
     */
    QVector<int> addResourceSlot(const QPoint &cell);

    /**
     * @brief Removes a resource slot.
     * @param[in] id Identifier of the slot to remove.
     * @return true if a slot was removed.
     */
    bool removeResourceSlot(int id);

    /**
     * @brief Sets the allowed deposit sizes of a resource slot.
     * @param[in] slotId Identifier of the slot.
     * @param[in] sizes Sizes to allow; values outside [kMinSize, kMaxSize] are
     *            dropped and the result is sorted and de-duplicated.
     * @return true if the slot was found.
     */
    bool setResourceSlotSizes(int slotId, const QVector<int> &sizes);

    /**
     * @brief Assigns the guard variant for unused starts at one level.
     * @param[in] level Difficulty level index, 0-2.
     * @param[in] variantId DifficultyModel variant id, or 0 to clear.
     * @return true if @p level is in range.
     */
    bool setUnusedStartVariant(int level, int variantId);

    /**
     * @brief Chooses the mixed group that later placements join.
     * @param[in] name Group name; ignored if not in mixedGroups().
     */
    void setCurrentMixedGroup(const QString &name);

    /**
     * @brief Appends a new empty mixed group.
     * @param[in] name Group name; must be non-empty and not already present.
     * @return true if the group was added.
     */
    bool createMixedGroup(const QString &name);

    /**
     * @brief Renames a mixed group, updating every building that referenced it.
     * @param[in] oldName Existing group name.
     * @param[in] newName New name; must be non-empty and not already used by a
     *            different group.
     * @return true if the rename was applied.
     */
    bool renameMixedGroup(const QString &oldName, const QString &newName);

    /**
     * @brief Removes a mixed group and every building assigned to it.
     * @param[in] name Group to remove.
     * @return true if removed; false when @p name is unknown or is the last
     *         remaining group.
     */
    bool removeMixedGroup(const QString &name);

    /**
     * @brief Reassigns a building to another mixed group.
     * @param[in] buildingId Identifier of the building.
     * @param[in] groupName Target group; must exist.
     * @return true if the building and group are valid.
     */
    bool setBuildingMixedGroup(int buildingId, const QString &groupName);

    /**
     * @brief Chooses the resource group that later patches join.
     * @param[in] name Group name; ignored if not in resourceGroups().
     */
    void setCurrentResourceGroup(const QString &name);

    /**
     * @brief Sets the deposit size for newly placed patches (gatherers track it).
     * @param[in] size Requested size; clamped to the supported range.
     */
    void setCurrentResourceSize(int size);

    /**
     * @brief Places a resource patch from a click, applying the active symmetry.
     * @param[in] cell Grid cell the user clicked.
     * @return Ids of every patch created (one per symmetric copy), or an empty
     *         list when @p cell is off-grid. Each patch takes the current group
     *         and size.
     */
    QVector<int> addResourcePatch(const QPoint &cell);

    /**
     * @brief Removes a resource patch.
     * @param[in] id Identifier of the patch to remove.
     * @return true if a patch was removed.
     */
    bool removeResourcePatch(int id);

    /**
     * @brief Appends a new empty resource group.
     * @param[in] name Group name; must be non-empty and not already present.
     * @return true if the group was added.
     */
    bool createResourceGroup(const QString &name);

    /**
     * @brief Renames a resource group, updating every patch that referenced it.
     * @param[in] oldName Existing group name.
     * @param[in] newName New name; non-empty and not used by another group.
     * @return true if the rename was applied.
     */
    bool renameResourceGroup(const QString &oldName, const QString &newName);

    /**
     * @brief Removes a resource group and every patch assigned to it.
     * @param[in] name Group to remove.
     * @return true if removed; false when @p name is unknown or is the last one.
     */
    bool removeResourceGroup(const QString &name);

    /**
     * @brief Caches the latest generated heightfield and notifies listeners.
     * @param[in] heightfield Image just produced by TerrainHeightField::generate().
     */
    void setLastHeightfield(const QImage &heightfield);

signals:
    /**
     * @brief Emitted after mapSize() changes.
     * @param[in] size The new edge length in cells.
     */
    void mapSizeChanged(int size);

    /**
     * @brief Emitted after the symmetry rules change.
     */
    void symmetryChanged();

    /**
     * @brief Emitted after any change that affects rendering.
     */
    void changed();

    /**
     * @brief Emitted after setLastHeightfield() replaces the cached heightfield.
     */
    void heightfieldChanged();

private:
    /**
     * @brief Whether a building already occupies @p cell.
     * @param[in] cell Cell to test.
     * @return true if some building's cell equals @p cell.
     */
    bool occupied(const QPoint &cell) const;

    /**
     * @brief Whether a building outside a given symmetry group occupies @p cell.
     * @param[in] cell Cell to test.
     * @param[in] groupId Symmetry group to exclude, or -1 to exclude by id.
     * @param[in] selfId Building id to exclude when @p groupId is -1.
     * @return true if some other building sits on @p cell.
     */
    bool occupiedByOther(const QPoint &cell, int groupId, int selfId) const;

    /**
     * @brief The start point occupying @p cell, if any.
     * @param[in] cell Cell to test.
     * @return Pointer to the start point at that cell, or nullptr.
     */
    const StartPoint *startPointAt(const QPoint &cell) const;

    int m_mapSize;
    SymmetryModel m_symmetry;
    QVector<Building> m_buildings;
    int m_nextBuildingId;
    int m_nextSymmetryGroupId;
    QVector<StartPoint> m_startPoints;
    int m_nextStartPointId;
    DifficultyModel *m_difficulty;
    TerrainModel *m_terrain;
    QVector<City> m_cities;
    int m_nextCityId;
    QVector<BuildingSlot> m_buildingSlots;
    int m_nextBuildingSlotId;
    QStringList m_slotRotationTypes;
    QStringList m_customBuildingTypes;
    QVector<ResourceSlot> m_resourceSlots;
    int m_nextResourceSlotId;
    QVector<int> m_unusedStartVariants;
    QStringList m_mixedGroups;
    QString m_currentMixedGroup;
    QVector<ResourcePatch> m_resourcePatches;
    int m_nextResourcePatchId;
    QStringList m_resourceGroups;
    QString m_currentResourceGroup;
    int m_currentResourceSize;
    QImage m_lastHeightfield;
};

#endif // MAPPROJECT_H
