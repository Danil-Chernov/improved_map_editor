/**
 * @file defendercatalog.h
 * @brief Static list of known Rise of Legends guard unit types.
 */

#ifndef DEFENDERCATALOG_H
#define DEFENDERCATALOG_H

#include <QString>
#include <QVector>

/**
 * @brief One selectable guard unit type.
 */
struct DefenderType
{
    QString id;      /**< Game-facing unit name written to the `.map` file. */
    QString nameRu;  /**< Russian display label for the UI. */
};

/**
 * @brief Read-only access to the built-in defender (guard) unit types.
 *
 * The list mirrors the `defenderTypes` table from the MATLAB editor. A custom,
 * free-typed unit name (entered by the user instead of picking from this list)
 * is handled by the caller, not stored here.
 */
namespace DefenderCatalog {

/**
 * @brief The built-in unit types, in display order.
 * @return Reference to a shared, immutable list.
 */
const QVector<DefenderType> &all();

/**
 * @brief Looks up a display label by unit id.
 * @param[in] id Unit id to resolve.
 * @return The Russian label, or @p id itself when it is not a built-in type.
 */
QString displayName(const QString &id);

}  // namespace DefenderCatalog

#endif // DEFENDERCATALOG_H
