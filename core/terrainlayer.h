/**
 * @file terrainlayer.h
 * @brief Value type for one terrain height layer.
 */

#ifndef TERRAINLAYER_H
#define TERRAINLAYER_H

#include <QImage>
#include <QString>

/**
 * @brief One painted terrain layer.
 *
 * Ported from the MATLAB `layers` struct. @ref mask is a grayscale image at
 * TerrainModel::kMinimapSize where a non-zero pixel means "this layer covers
 * this spot"; layers are mutually exclusive, so painting one clears the others.
 */
struct TerrainLayer
{
    QString name;                        /**< Display name, e.g. "Слой 1". */
    double height = 0.5;                 /**< Target height, 0-1. */
    QString style = QStringLiteral("plain");  /**< Style id from TerrainStyleCatalog. */
    bool autoSigma = true;               /**< Derive @ref sigma from the style automatically. */
    double sigma = 1.0;                  /**< Manual smoothing sigma when @ref autoSigma is off. */
    double ridgeAngle = 0.0;             /**< Dune/ridge angle in degrees (desert styles). */
    QImage mask;                         /**< Coverage mask, TerrainModel::kMinimapSize, Grayscale8. */
};

#endif // TERRAINLAYER_H
