/**
 * @file buildingslot.h
 * @brief Value type for an auto-generator small-building slot.
 */

#ifndef BUILDINGSLOT_H
#define BUILDINGSLOT_H

#include <QPoint>
#include <QVector>

/**
 * @brief One small-building slot handled by the auto-generator.
 *
 * Structurally like City: a set of positions treated as a unit, plus the ids
 * of the DifficultyModel guard variants assigned per difficulty level. The
 * building types a slot rotates among are a project-wide list, not per slot.
 * Ported from the MATLAB `buildingSlots` / `buildingSlotDefenders`.
 */
struct BuildingSlot
{
    /** @brief Number of difficulty levels a slot carries guard variants for. */
    static constexpr int kLevelCount = 3;

    int id = 0;                                                  /**< Stable identifier from MapProject. */
    QVector<QPoint> cells;                                       /**< One or more slot positions. */
    QVector<QVector<int>> variantsByLevel = QVector<QVector<int>>(kLevelCount);
                                                                /**< [level] -> assigned variant ids. */
};

#endif // BUILDINGSLOT_H
