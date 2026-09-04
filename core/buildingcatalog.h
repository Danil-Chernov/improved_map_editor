/**
 * @file buildingcatalog.h
 * @brief Static list of known Rise of Legends building types.
 */

#ifndef BUILDINGCATALOG_H
#define BUILDINGCATALOG_H

#include <QString>
#include <QVector>

/**
 * @brief One selectable building type.
 */
struct BuildingType
{
    QString id;      /**< Game-facing type name written to the `.map` file. */
    QString nameRu;  /**< Russian display label for the UI. */
};

/**
 * @brief Read-only access to the built-in building types.
 *
 * The list mirrors the `buildingTypes` table from the MATLAB editor. Custom
 * user-defined types are handled separately by the project, not here.
 */
namespace BuildingCatalog {

/**
 * @brief The built-in building types, in display order.
 * @return Reference to a shared, immutable list.
 */
const QVector<BuildingType> &all();

/**
 * @brief Looks up a display label by type id.
 * @param[in] id Building type id to resolve.
 * @return The Russian label, or @p id itself when it is not a built-in type.
 */
QString displayName(const QString &id);

}  // namespace BuildingCatalog

#endif // BUILDINGCATALOG_H
