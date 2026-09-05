/**
 * @file city.h
 * @brief Value type for an auto-generator city (a linked SmallCity cluster).
 */

#ifndef CITY_H
#define CITY_H

#include <QPoint>
#include <QVector>

/**
 * @brief One city handled by the auto-generator.
 *
 * A city is a set of SmallCity positions treated as a unit. For each of the
 * three difficulty levels it holds the ids of the DifficultyModel variants
 * assigned to it (more than one means the generator picks among them).
 * Ported from the MATLAB `cityPoints` / `cityDefenders` structures.
 */
struct City
{
    /** @brief Number of difficulty levels a city carries guard variants for. */
    static constexpr int kLevelCount = 3;

    int id = 0;                                                  /**< Stable identifier from MapProject. */
    QVector<QPoint> cells;                                       /**< One or more SmallCity positions. */
    QVector<QVector<int>> variantsByLevel = QVector<QVector<int>>(kLevelCount);
                                                                /**< [level] -> assigned variant ids. */
};

#endif // CITY_H
