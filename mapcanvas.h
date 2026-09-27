/**
 * @file mapcanvas.h
 * @brief QGraphicsView that renders a MapProject and edits it on click.
 */

#ifndef MAPCANVAS_H
#define MAPCANVAS_H

#include <QGraphicsView>
#include <QVector>

#include "core/defender.h"

class MapProject;
class QGraphicsPixmapItem;
class QGraphicsScene;
class QPaintEvent;
class QPainter;
class QWheelEvent;
class TerrainModel;

/**
 * @brief Interactive grid view for the game-object map.
 *
 * Binds to a MapProject: it draws the grid and one marker per building and
 * start point, and translates mouse clicks into project edits according to
 * the current Mode. A right click always removes whatever building or start
 * point is under the cursor, regardless of mode. The mouse wheel zooms and a
 * middle-button drag pans, independent of the active Mode.
 */
class MapCanvas : public QGraphicsView
{
    Q_OBJECT

public:
    /**
     * @brief Interaction mode selected by the map toolbar.
     */
    enum class Mode {
        Place,       /**< Left click places a building of the current type. */
        Select,      /**< Left click selects a building for the inspector. */
        Move,        /**< First click picks a building, second click moves it. */
        StartPoint,    /**< Left click places a start point of the current group. */
        City,          /**< Left click places an auto-generator city. */
        BuildingSlot,  /**< Left click places an auto-generator building slot. */
        ResourceSlot,  /**< Left click places an auto-generator resource slot. */
        ResourcePatch, /**< Left click places a hand-made resource deposit. */
    };

    /**
     * @brief Constructs an empty canvas with no project bound.
     * @param[in] parent Parent widget, or nullptr.
     */
    explicit MapCanvas(QWidget *parent = nullptr);

    /**
     * @brief Binds the project this canvas displays and edits.
     * @param[in] project Project to show; ownership stays with the caller.
     */
    void setProject(MapProject *project);

    /**
     * @brief Palette color for a marker index.
     * @param[in] index Palette slot; wrapped into range when out of bounds.
     * @return The fill color for markers of that index.
     */
    static QColor paletteColor(int index);

public slots:
    /**
     * @brief Switches the interaction mode; clears any pending move source.
     * @param[in] mode New mode.
     */
    void setMode(Mode mode);

    /**
     * @brief Sets the building type placed by later left clicks in Place mode.
     * @param[in] typeId Building type id from the catalog.
     */
    void setCurrentType(const QString &typeId);

    /**
     * @brief Sets the palette slot applied to buildings created by later clicks.
     * @param[in] index Palette slot; stored as-is.
     */
    void setCurrentColor(int index);

    /**
     * @brief Sets the guard list attached to buildings placed by later clicks.
     * @param[in] defenders Guard list to copy onto the next placed building
     *            (and its symmetric copies).
     */
    void setCurrentDefenders(const QVector<Defender> &defenders);

    /**
     * @brief Sets the instance name applied to buildings placed by later clicks.
     * @param[in] name Instance name; stored as-is.
     */
    void setCurrentName(const QString &name);

    /**
     * @brief Sets the player/team group applied to start points placed by
     *        later clicks in StartPoint mode.
     * @param[in] group Group id, 0-7; stored as-is.
     */
    void setCurrentStartGroup(int group);

    /**
     * @brief Selects a building (as if clicked in Select mode) and emits
     *        selectionChanged(). Used to drive selection from the tool panel.
     * @param[in] id Building id, or 0 to clear the selection.
     */
    void setSelectedBuilding(int id);

    /**
     * @brief Switches to Move mode with @p id already picked up, so the next
     *        canvas click drops it (and its symmetry group) at the target.
     * @param[in] id Building id to move; ignored if no such building exists.
     */
    void beginMove(int id);

    /**
     * @brief Drops any picked-up building without moving it.
     */
    void cancelMove();

    /**
     * @brief Chooses what the dimmed terrain background shows: the live
     *        per-layer paint colours (false, the default) or the last
     *        generated heightfield (true), in grayscale, if one exists yet.
     * @param[in] on Whether to show the generated heightfield.
     */
    void setShowGeneratedTga(bool on);

signals:
    /**
     * @brief Emitted after the Select-mode selection changes.
     * @param[in] buildingId Id of the newly selected building, or 0 for none.
     */
    void selectionChanged(int buildingId);

protected:
    /**
     * @brief Handles placement, selection and move clicks per the current mode,
     *        or starts a pan drag on a middle-button press.
     * @param[in,out] event The mouse event delivered by Qt.
     */
    void mousePressEvent(QMouseEvent *event) override;

    /**
     * @brief Scrolls the view while a middle-button pan drag is active.
     * @param[in,out] event The mouse event delivered by Qt.
     */
    void mouseMoveEvent(QMouseEvent *event) override;

    /**
     * @brief Ends a middle-button pan drag.
     * @param[in,out] event The mouse event delivered by Qt.
     */
    void mouseReleaseEvent(QMouseEvent *event) override;

    /**
     * @brief Cancels a pending move source on Escape.
     * @param[in,out] event The key event delivered by Qt.
     */
    void keyPressEvent(QKeyEvent *event) override;

    /**
     * @brief Keeps the whole grid fitted to the viewport on resize, unless the
     *        user has since navigated (zoomed or panned) manually.
     * @param[in,out] event The resize event delivered by Qt.
     */
    void resizeEvent(QResizeEvent *event) override;

    /**
     * @brief Zooms the view around the cursor position.
     * @param[in,out] event The wheel event delivered by Qt.
     */
    void wheelEvent(QWheelEvent *event) override;

    /**
     * @brief Paints the scene, then a fixed-size coordinate ruler on top.
     * @param[in,out] event The paint event delivered by Qt.
     */
    void paintEvent(QPaintEvent *event) override;

private:
    /**
     * @brief Rebuilds every scene item (terrain background, grid, playable
     *        circle, centre axes, symmetry guides, buildings, start points,
     *        cities, building/resource slots, resource patches) from the
     *        project. Does not change the zoom.
     */
    void rebuildScene();

    /**
     * @brief Adds the dimmed terrain image as the bottom-most scene item.
     *
     * Called at the start of rebuildScene(), right after clearing the scene,
     * so everything else draws on top of it. Crops the non-playable border
     * ring off whichever source is active (see setShowGeneratedTga()) so it
     * lines up with the object grid, which only spans the playable area.
     */
    void addTerrainBackground();

    /**
     * @brief Scales the scene rectangle to fill the viewport.
     */
    void fitGrid();

    /**
     * @brief Resets manual navigation and re-fits after the grid size changes.
     */
    void handleMapSizeChanged();

    /**
     * @brief Draws cell-coordinate numbers along the top and left viewport
     *        edges, in fixed device pixels so they stay legible at any zoom.
     * @param[in,out] painter Painter already bound to the viewport widget.
     */
    void drawCoordinateRuler(QPainter &painter);

    /**
     * @brief Maps a viewport position to a grid cell.
     * @param[in] viewPos Position in viewport pixels.
     * @return The cell under @p viewPos; may be outside the grid bounds.
     */
    QPoint cellAt(const QPoint &viewPos) const;

    /**
     * @brief Id of the building whose cell equals @p cell.
     * @param[in] cell Grid cell to test.
     * @return The building id, or 0 when the cell is empty.
     */
    int buildingIdAt(const QPoint &cell) const;

    /**
     * @brief Id of the start point whose cell equals @p cell.
     * @param[in] cell Grid cell to test.
     * @return The start point id, or 0 when the cell is empty.
     */
    int startPointIdAt(const QPoint &cell) const;

    /**
     * @brief Id of the city that has a point on @p cell.
     * @param[in] cell Grid cell to test.
     * @return The city id, or 0 when no city covers the cell.
     */
    int cityIdAt(const QPoint &cell) const;

    /**
     * @brief Id of the building slot that has a point on @p cell.
     * @param[in] cell Grid cell to test.
     * @return The slot id, or 0 when no slot covers the cell.
     */
    int buildingSlotIdAt(const QPoint &cell) const;

    /**
     * @brief Id of the resource slot that has a point on @p cell.
     * @param[in] cell Grid cell to test.
     * @return The slot id, or 0 when no slot covers the cell.
     */
    int resourceSlotIdAt(const QPoint &cell) const;

    /**
     * @brief Id of the resource patch on @p cell.
     * @param[in] cell Grid cell to test.
     * @return The patch id, or 0 when the cell has no patch.
     */
    int resourcePatchIdAt(const QPoint &cell) const;

    QGraphicsScene *m_scene;
    MapProject *m_project;
    TerrainModel *m_terrain;
    bool m_showGeneratedTga;
    Mode m_mode;
    QString m_currentType;
    int m_currentColor;
    QVector<Defender> m_currentDefenders;
    QString m_currentName;
    int m_currentStartGroup;
    int m_selectedId;
    int m_moveSourceId;
    qreal m_cellPixels;
    bool m_manualNavigation;
    bool m_panning;
    QPoint m_lastPanPos;
};

#endif // MAPCANVAS_H
