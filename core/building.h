/**
 * @file building.h
 * @brief Value type for a placed game-object building.
 */

#ifndef BUILDING_H
#define BUILDING_H

#include <QPoint>
#include <QString>
#include <QVector>

#include "defender.h"

/**
 * @brief A single building placed on the map grid.
 *
 * Buildings created together by a symmetry operation share the same
 * @ref symmetryGroupId so that later edits (move, delete) can act on the whole
 * set. A standalone building has @ref symmetryGroupId equal to -1.
 */
struct Building
{
    int id = 0;                                   /**< Stable identifier assigned by MapProject. */
    QPoint cell;                                  /**< Integer grid position in [0, mapSize]. */
    QString type = QStringLiteral("SmallCity");   /**< Building type id from the building catalog. */
    QString name;                                 /**< Free-form instance name (e.g. "Village 0"). */
    QVector<Defender> defenders;                  /**< Guard list; empty means no guards. */
    int colorIndex = 0;                           /**< Palette slot used to draw the marker. */
    int symmetryGroupId = -1;                     /**< Shared group id, or -1 when standalone. */
    QString mixedGroup;                           /**< Owning mixed-group name, or empty. */
};

#endif // BUILDING_H
