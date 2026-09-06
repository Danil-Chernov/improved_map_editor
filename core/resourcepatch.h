/**
 * @file resourcepatch.h
 * @brief Value type for a manually placed resource (timonium) deposit.
 */

#ifndef RESOURCEPATCH_H
#define RESOURCEPATCH_H

#include <QPoint>
#include <QString>

/**
 * @brief One resource deposit placed by hand in the detailed generator.
 *
 * Ported from the MATLAB `resourcePoints` rows `[x, y, size, gatherers,
 * groupIndex]`. Gatherers always equal size. Each patch belongs to a named
 * resource group.
 */
struct ResourcePatch
{
    /** @brief Smallest and largest deposit size the editor allows. */
    static constexpr int kMinSize = 3;
    static constexpr int kMaxSize = 12;

    int id = 0;             /**< Stable identifier from MapProject. */
    QPoint cell;            /**< Lattice position, 0..mapSize. */
    int size = 4;           /**< Deposit size in [kMinSize, kMaxSize]. */
    int gatherers = 4;      /**< Gatherer count; kept equal to size. */
    QString group;          /**< Owning resource group name. */
};

#endif // RESOURCEPATCH_H
