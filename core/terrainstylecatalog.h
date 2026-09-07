/**
 * @file terrainstylecatalog.h
 * @brief The fixed set of terrain layer styles.
 */

#ifndef TERRAINSTYLECATALOG_H
#define TERRAINSTYLECATALOG_H

#include <QColor>
#include <QString>
#include <QVector>

/**
 * @brief One selectable terrain relief style.
 */
struct TerrainStyle
{
    QString id;      /**< Style id stored in the model and TGA generator. */
    QString nameRu;  /**< Russian display label. */
    QColor color;    /**< Minimap tint for layers of this style. */
};

/**
 * @brief Read-only access to the built-in terrain styles.
 *
 * Mirrors the `styles` table from `improved_landscape_editor.m`.
 */
namespace TerrainStyleCatalog {

/**
 * @brief The styles, in display order (index 2 = "plain" is the default).
 * @return Reference to a shared, immutable list.
 */
const QVector<TerrainStyle> &all();

/**
 * @brief The minimap tint for a style id.
 * @param[in] id Style id to resolve.
 * @return The style colour, or grey when @p id is unknown.
 */
QColor colorFor(const QString &id);

/**
 * @brief The display label for a style id.
 * @param[in] id Style id to resolve.
 * @return The Russian label, or @p id itself when unknown.
 */
QString displayName(const QString &id);

}  // namespace TerrainStyleCatalog

#endif // TERRAINSTYLECATALOG_H
