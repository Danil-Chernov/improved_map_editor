/**
 * @file resourceslot.h
 * @brief Value type for an auto-generator resource (timonium) slot.
 */

#ifndef RESOURCESLOT_H
#define RESOURCESLOT_H

#include <QPoint>
#include <QVector>

/**
 * @brief One resource slot handled by the auto-generator.
 *
 * Like BuildingSlot it is a set of positions treated as a unit, but instead of
 * guard variants it carries a set of allowed deposit sizes (3-12) the
 * generator picks among. Ported from the MATLAB `resourceSlotPoints` /
 * `resourceSlotSizes`.
 */
struct ResourceSlot
{
    /** @brief Smallest and largest deposit size the editor allows. */
    static constexpr int kMinSize = 3;
    static constexpr int kMaxSize = 12;

    int id = 0;              /**< Stable identifier from MapProject. */
    QVector<QPoint> cells;   /**< One or more slot positions. */
    QVector<int> sizes;      /**< Allowed deposit sizes, each in [kMinSize, kMaxSize]. */
};

#endif // RESOURCESLOT_H
