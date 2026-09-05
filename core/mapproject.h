/**
 * @file mapproject.h
 * @brief Aggregate root holding the editable state of one game-object map.
 */

#ifndef MAPPROJECT_H
#define MAPPROJECT_H

#include <QObject>
#include <QVector>

#include "building.h"
#include "symmetrymodel.h"

/**
 * @brief In-memory model of a prebuild map's game objects.
 *
 * Owns the grid size, the active symmetry rules and the list of placed
 * buildings. All mutation goes through the slots below so that views stay in
 * sync via the signals; no widget code manipulates the containers directly.
 * This class depends only on Qt Core and is unit tested without a GUI.
 */
class MapProject : public QObject
{
    Q_OBJECT

public:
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
     * @return Ids of every building created, or an empty list when the cell is
     *         out of bounds or already occupied. When more than one building is
     *         created they share a fresh symmetry group.
     */
    QVector<int> addBuilding(const QPoint &cell, const QString &type, int colorIndex,
                              const QVector<Defender> &defenders = {});

    /**
     * @brief Removes a building; if it belongs to a symmetry group the whole
     *        group is removed.
     * @param[in] id Identifier of any building in the group.
     * @return true if at least one building was removed.
     */
    bool removeBuilding(int id);

    /**
     * @brief Moves a single building to another cell.
     * @param[in] id Identifier of the building to move.
     * @param[in] cell Target cell; must be in bounds and unoccupied.
     * @return true if the building was moved.
     */
    bool moveBuilding(int id, const QPoint &cell);

    /**
     * @brief Removes every building. Grid size and symmetry are left unchanged.
     */
    void clear();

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

private:
    /**
     * @brief Whether a building already occupies @p cell.
     * @param[in] cell Cell to test.
     * @return true if some building's cell equals @p cell.
     */
    bool occupied(const QPoint &cell) const;

    int m_mapSize;
    SymmetryModel m_symmetry;
    QVector<Building> m_buildings;
    int m_nextBuildingId;
    int m_nextSymmetryGroupId;
};

#endif // MAPPROJECT_H
