/**
 * @file symmetrymodel.h
 * @brief Mirror and rotational symmetry rules for point placement.
 */

#ifndef SYMMETRYMODEL_H
#define SYMMETRYMODEL_H

#include <QPoint>
#include <QVector>

/**
 * @brief Describes which symmetry transforms apply when a cell is placed.
 *
 * Ported from the MATLAB `addPoint` logic. Two families are supported:
 * - Mirror axes: vertical, horizontal and both diagonals. In @ref stepMode the
 *   enabled axes are applied in sequence to a single mirrored copy; otherwise
 *   each axis (and their meaningful combinations) yields its own copy.
 * - Rotational: @ref playerCount evenly spaced rotations about the map centre.
 */
class SymmetryModel
{
public:
    bool mirrorX = false;      /**< Mirror across the vertical centre line. */
    bool mirrorY = false;      /**< Mirror across the horizontal centre line. */
    bool mirrorDiag1 = false;  /**< Mirror across the main diagonal (y = x). */
    bool mirrorDiag2 = false;  /**< Mirror across the anti-diagonal. */
    bool stepMode = false;     /**< Apply enabled mirror axes sequentially, one extra copy. */
    bool rotational = false;   /**< Enable rotational symmetry about the map centre. */
    int playerCount = 2;       /**< Number of rotational sectors when @ref rotational is set. */

    /**
     * @brief Expands a placed cell into every distinct cell it maps to.
     * @param[in] cell The cell the user clicked.
     * @param[in] mapSize Current grid edge length in cells.
     * @return The origin cell followed by its symmetric copies, de-duplicated
     *         and restricted to the grid bounds. Always contains at least the
     *         origin when it is in bounds.
     */
    QVector<QPoint> expand(const QPoint &cell, int mapSize) const;

    /**
     * @brief Whether any transform is active.
     * @return true if at least one mirror axis or rotational symmetry is on.
     */
    bool isActive() const;
};

#endif // SYMMETRYMODEL_H
