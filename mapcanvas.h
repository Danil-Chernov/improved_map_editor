/**
 * @file mapcanvas.h
 * @brief QGraphicsView that renders the map grid and edits points on click.
 */

#ifndef MAPCANVAS_H
#define MAPCANVAS_H

#include <QGraphicsView>

class MapModel;
class QGraphicsScene;

/**
 * @brief Interactive grid view for placing points on a prebuild map.
 *
 * The canvas owns a MapModel and keeps a QGraphicsScene in sync with it: it
 * draws the grid lines and one filled dot per placed point. A left click
 * toggles a point in the cell under the cursor using the current color index.
 */
class MapCanvas : public QGraphicsView
{
    Q_OBJECT

public:
    /**
     * @brief Constructs the canvas together with its backing model and scene.
     * @param[in] parent Parent widget, or nullptr.
     */
    explicit MapCanvas(QWidget *parent = nullptr);

    /**
     * @brief The model backing this canvas.
     * @return Non-owning pointer to the MapModel; never nullptr.
     */
    MapModel *model() const;

    /**
     * @brief Palette color for a given index.
     * @param[in] index Palette slot; wrapped into range when out of bounds.
     * @return The color used to fill points of that index.
     */
    static QColor paletteColor(int index);

public slots:
    /**
     * @brief Forwards a new grid size to the model.
     * @param[in] size New edge length in cells.
     */
    void setMapSize(int size);

    /**
     * @brief Sets the color index applied to points created by later clicks.
     * @param[in] index Palette slot; stored as-is.
     */
    void setCurrentColor(int index);

protected:
    /**
     * @brief Toggles the point under the cursor on a left click.
     * @param[in,out] event The mouse event delivered by Qt.
     */
    void mousePressEvent(QMouseEvent *event) override;

    /**
     * @brief Keeps the whole grid fitted to the viewport on resize.
     * @param[in,out] event The resize event delivered by Qt.
     */
    void resizeEvent(QResizeEvent *event) override;

private:
    /**
     * @brief Rebuilds every scene item from the current model state.
     */
    void rebuildScene();

    /**
     * @brief Scales the scene rectangle to fill the viewport.
     */
    void fitGrid();

    QGraphicsScene *m_scene;
    MapModel *m_model;
    int m_currentColor;
    qreal m_cellPixels;
};

#endif // MAPCANVAS_H
