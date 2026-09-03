/**
 * @file mapmodel.h
 * @brief In-memory prebuild map: grid size and placed points.
 */

#ifndef MAPMODEL_H
#define MAPMODEL_H

#include <QObject>
#include <QVector>

/**
 * @brief A single point placed on the map grid.
 */
struct MapPoint
{
    int row;         /**< Zero-based grid row. */
    int col;         /**< Zero-based grid column. */
    int colorIndex;  /**< Palette index used to draw the point. */
};

/**
 * @brief Editable state of one prebuild map, independent of any widget.
 *
 * The model owns the grid dimensions and the set of placed points. It emits
 * signals when either changes so that views can redraw. All map geometry is a
 * square of mapSize() cells per side.
 */
class MapModel : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructs an empty map at the default size.
     * @param[in] parent Owning QObject, or nullptr.
     */
    explicit MapModel(QObject *parent = nullptr);

    /**
     * @brief Current grid edge length in cells.
     * @return Number of rows, which always equals the number of columns.
     */
    int mapSize() const;

    /**
     * @brief Read-only access to the placed points.
     * @return Reference to the internal point list.
     */
    const QVector<MapPoint> &points() const;

public slots:
    /**
     * @brief Resizes the grid, discarding points that fall outside the new bounds.
     * @param[in] size New edge length in cells; values below 1 are clamped to 1.
     */
    void setMapSize(int size);

    /**
     * @brief Adds a point at a cell, or removes it if one is already there.
     * @param[in] row Zero-based row; the call is ignored when out of range.
     * @param[in] col Zero-based column; the call is ignored when out of range.
     * @param[in] colorIndex Palette index stored with a newly added point.
     * @return true if a point exists at the cell after the call.
     * @retval false if the cell was out of range or a point was removed.
     */
    bool togglePoint(int row, int col, int colorIndex);

    /**
     * @brief Removes every placed point. The grid size is left unchanged.
     */
    void clear();

signals:
    /**
     * @brief Emitted after mapSize() changes.
     * @param[in] size The new edge length in cells.
     */
    void mapSizeChanged(int size);

    /**
     * @brief Emitted after any change that affects rendering.
     */
    void changed();

private:
    int m_mapSize;
    QVector<MapPoint> m_points;
};

#endif // MAPMODEL_H
