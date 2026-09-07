/**
 * @file terrainmodel.h
 * @brief Editable state of the map's terrain: layers, passage mask, settings.
 */

#ifndef TERRAINMODEL_H
#define TERRAINMODEL_H

#include <QImage>
#include <QJsonObject>
#include <QObject>
#include <QVector>

#include "terrainlayer.h"

/**
 * @brief Generation parameters shared by the whole terrain.
 *
 * Ported from the scalar controls of `improved_landscape_editor.m`.
 */
struct TerrainGenerationParams
{
    double baseSigma = 1.0;        /**< Global smoothing sigma. */
    double slopeExpansionK = 1.0;  /**< Slope-widening strength ("k"). */
    double ridgeStrength = 1.0;    /**< Mountain transition strength, 0-1. */
    int maxHeight = 8000;          /**< Height in metres mapped to full white. */
    bool wavyBorders = true;       /**< Add wobble to layer borders. */
    bool globalNoise = true;       /**< Add the low-amplitude base landscape. */
};

/**
 * @brief The terrain half of a map project.
 *
 * A child of MapProject, so the object editor and the terrain editor share one
 * document. The playable area is MapProject's grid; the terrain adds a
 * @ref kBorderCells ring on every side, so the full terrain span is
 * `mapSize + 2 * kBorderCells` game cells. Masks are kept at a fixed
 * @ref kMinimapSize raster.
 */
class TerrainModel : public QObject
{
    Q_OBJECT

public:
    /** @brief Working raster size for every layer mask and the passage mask. */
    static constexpr int kMinimapSize = 256;

    /** @brief Non-playable border width on each side, in game cells. */
    static constexpr int kBorderCells = 16;

    /**
     * @brief Constructs a model with a single default "plain" layer.
     * @param[in] parent Owning QObject, or nullptr.
     */
    explicit TerrainModel(QObject *parent = nullptr);

    /**
     * @brief All layers, bottom to top.
     * @return Reference to the internal list; always has at least one entry.
     */
    const QVector<TerrainLayer> &layers() const;

    /**
     * @brief Index of the layer edited by the brush.
     * @return A valid index into layers().
     */
    int currentLayer() const;

    /**
     * @brief The passage (walkability) mask.
     * @return Grayscale8 image, kMinimapSize square.
     */
    const QImage &passMask() const;

    /**
     * @brief The generation parameters.
     * @return Reference to the current parameters.
     */
    const TerrainGenerationParams &params() const;

public slots:
    /**
     * @brief Selects the layer the brush edits.
     * @param[in] index Layer index; clamped to a valid range.
     */
    void setCurrentLayer(int index);

    /**
     * @brief Appends a new empty "plain" layer and selects it.
     * @return The new layer's index.
     */
    int addLayer();

    /**
     * @brief Removes a layer.
     * @param[in] index Layer to remove; ignored when only one layer is left.
     * @return true if a layer was removed.
     */
    bool removeLayer(int index);

    /**
     * @brief Sets the target height of a layer.
     * @param[in] index Layer index.
     * @param[in] height New height, clamped to 0-1.
     */
    void setLayerHeight(int index, double height);

    /**
     * @brief Sets the style id of a layer.
     * @param[in] index Layer index.
     * @param[in] styleId Style id from TerrainStyleCatalog.
     */
    void setLayerStyle(int index, const QString &styleId);

    /**
     * @brief Toggles automatic sigma for a layer.
     * @param[in] index Layer index.
     * @param[in] automatic Whether sigma is derived from the style.
     */
    void setLayerAutoSigma(int index, bool automatic);

    /**
     * @brief Sets the manual sigma of a layer.
     * @param[in] index Layer index.
     * @param[in] sigma New sigma; negative values are clamped to 0.
     */
    void setLayerSigma(int index, double sigma);

    /**
     * @brief Sets the ridge/dune angle of a layer, in degrees.
     * @param[in] index Layer index.
     * @param[in] degrees New angle.
     */
    void setLayerRidgeAngle(int index, double degrees);

    /**
     * @brief Stamps a circular brush into a layer's mask, clearing the same
     *        spot from every other layer.
     * @param[in] index Layer index.
     * @param[in] centre Brush centre in minimap pixels.
     * @param[in] radius Brush radius in minimap pixels.
     * @param[in] erase When true, clears instead of paints.
     * @param[in] symmetryX Also stamp the horizontal mirror.
     * @param[in] symmetryY Also stamp the vertical mirror.
     */
    void brushLayer(int index, const QPointF &centre, double radius, bool erase, bool symmetryX,
                    bool symmetryY);

    /**
     * @brief Stamps a circular brush into the passage mask.
     * @param[in] centre Brush centre in minimap pixels.
     * @param[in] radius Brush radius in minimap pixels.
     * @param[in] erase When true, clears instead of paints.
     * @param[in] symmetryX Also stamp the horizontal mirror.
     * @param[in] symmetryY Also stamp the vertical mirror.
     */
    void brushPass(const QPointF &centre, double radius, bool erase, bool symmetryX, bool symmetryY);

    /**
     * @brief Clears every layer mask.
     */
    void clearLayers();

    /**
     * @brief Clears the passage mask.
     */
    void clearPass();

    /**
     * @brief Replaces the generation parameters.
     * @param[in] params New parameters.
     */
    void setParams(const TerrainGenerationParams &params);

public:
    /**
     * @brief Serialises the terrain to a JSON object (masks as base64 PNG).
     * @return A JSON object accepted by loadFrom().
     */
    QJsonObject toJson() const;

    /**
     * @brief Replaces the terrain state from a toJson() object.
     * @param[in] json Terrain JSON; a missing or empty object resets to one
     *            default layer.
     */
    void loadFrom(const QJsonObject &json);

signals:
    /**
     * @brief Emitted after any change that affects rendering.
     */
    void changed();

private:
    /**
     * @brief A blank Grayscale8 mask of size kMinimapSize.
     * @return The cleared image.
     */
    static QImage makeMask();

    /**
     * @brief Paints one circular stamp (and its mirrors) into @p target.
     * @param[in,out] target Mask to paint into.
     * @param[in] centre Brush centre in minimap pixels.
     * @param[in] radius Brush radius in minimap pixels.
     * @param[in] paint true to set, false to clear.
     * @param[in] symmetryX Also stamp the horizontal mirror.
     * @param[in] symmetryY Also stamp the vertical mirror.
     */
    static void stamp(QImage &target, const QPointF &centre, double radius, bool paint,
                      bool symmetryX, bool symmetryY);

    QVector<TerrainLayer> m_layers;
    int m_currentLayer;
    QImage m_passMask;
    TerrainGenerationParams m_params;
};

#endif // TERRAINMODEL_H
