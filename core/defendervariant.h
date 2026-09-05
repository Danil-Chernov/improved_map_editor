/**
 * @file defendervariant.h
 * @brief Value type for one named guard composition option.
 */

#ifndef DEFENDERVARIANT_H
#define DEFENDERVARIANT_H

#include <QVector>

#include "defender.h"

/**
 * @brief One guard composition in a difficulty level's pool of options.
 *
 * Cities, building slots, resource slots and unused starts reference a variant
 * by its stable @ref id (not its position), so deleting a variant never
 * silently reassigns another one.
 */
struct DefenderVariant
{
    int id = 0;                   /**< Stable identifier assigned by DifficultyModel. */
    QVector<Defender> defenders;  /**< The units this variant spawns; may be empty. */
};

#endif // DEFENDERVARIANT_H
