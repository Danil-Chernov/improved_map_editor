/**
 * @file terraincanvas.h
 * @brief Raster minimap widget for painting the map's terrain.
 */

#ifndef TERRAINCANVAS_H
#define TERRAINCANVAS_H

#include <QSize>
#include <QWidget>

class MapProject;
class TerrainModel;

/**
 * @brief Paints TerrainModel layer/passage masks on a square minimap.
 *
 * Shows the same map as MapCanvas: the playable circle and the non-playable
 * border ring, plus the object editor's placed points as dim inactive markers.
 * A left drag paints the current layer (or the passage mask) with a circular,
 * optionally mirrored brush.
 */
class TerrainCanvas : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief What a brush stroke edits.
     */
    enum class PaintTarget {
        Layer,  /**< The current terrain layer's mask. */
        Pass,   /**< The passage (walkability) mask. */
    };

    /**
     * @brief Constructs an unbound canvas.
     * @param[in] parent Parent widget, or nullptr.
     */
    explicit TerrainCanvas(QWidget *parent = nullptr);

    /**
     * @brief Binds the project whose terrain and objects are shown.
     * @param[in] project Project to display; ownership stays with the caller.
     */
    void setProject(MapProject *project);

    /**
     * @brief Preferred size — a large square so the splitter favours the canvas.
     * @return The hint, in pixels.
     */
    QSize sizeHint() const override;

public slots:
    /** @brief Selects what a stroke edits. @param[in] target Layer or passage. */
    void setPaintTarget(PaintTarget target);

    /** @brief Sets erase mode. @param[in] erase true to clear, false to paint. */
    void setErase(bool erase);

    /** @brief Sets the brush radius in minimap pixels. @param[in] radius Radius. */
    void setBrushRadius(int radius);

    /** @brief Mirrors strokes horizontally. @param[in] on Whether to mirror. */
    void setSymmetryX(bool on);

    /** @brief Mirrors strokes vertically. @param[in] on Whether to mirror. */
    void setSymmetryY(bool on);

    /**
     * @brief Chooses what the minimap shows: the live per-layer paint colours
     *        (false, the default) or the last generated heightfield (true) —
     *        the actual baked result, in grayscale, if one exists yet.
     * @param[in] on Whether to show the generated heightfield.
     */
    void setShowGeneratedTga(bool on);

protected:
    /**
     * @brief Composes the minimap, overlays and object markers.
     * @param[in,out] event The paint event delivered by Qt.
     */
    void paintEvent(QPaintEvent *event) override;

    /**
     * @brief Starts a brush stroke.
     * @param[in,out] event The mouse event delivered by Qt.
     */
    void mousePressEvent(QMouseEvent *event) override;

    /**
     * @brief Continues a brush stroke while the left button is held.
     * @param[in,out] event The mouse event delivered by Qt.
     */
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    /**
     * @brief The square sub-rectangle of the widget the minimap is drawn in.
     * @return The fitted, centred rectangle.
     */
    QRectF fittedRect() const;

    /**
     * @brief Maps a widget position to minimap pixels.
     * @param[in] widgetPos Position in widget coordinates.
     * @return The position in [0, kMinimapSize] minimap coordinates.
     */
    QPointF toMinimap(const QPointF &widgetPos) const;

    /**
     * @brief Applies the brush at @p widgetPos for the current settings.
     * @param[in] widgetPos Position in widget coordinates.
     */
    void paintAt(const QPointF &widgetPos);

    MapProject *m_project;
    TerrainModel *m_terrain;
    PaintTarget m_target;
    bool m_erase;
    int m_brushRadius;
    bool m_symmetryX;
    bool m_symmetryY;
    bool m_showGeneratedTga;
};

#endif // TERRAINCANVAS_H
