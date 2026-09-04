/**
 * @file symmetrymodel.cpp
 * @brief Implementation of SymmetryModel.
 */

#include "symmetrymodel.h"

#include <QtMath>

namespace {

/**
 * @brief Appends a cell to @p out when it is in bounds and not already present.
 * @param[in,out] out Accumulating list of unique cells.
 * @param[in] x Candidate column.
 * @param[in] y Candidate row.
 * @param[in] mapSize Grid edge length in cells.
 */
void addUnique(QVector<QPoint> &out, int x, int y, int mapSize)
{
    if (x < 0 || x > mapSize || y < 0 || y > mapSize) {
        return;
    }

    const QPoint p(x, y);
    if (!out.contains(p)) {
        out.append(p);
    }
}

}  // namespace

bool SymmetryModel::isActive() const
{
    return mirrorX || mirrorY || mirrorDiag1 || mirrorDiag2 || rotational;
}

QVector<QPoint> SymmetryModel::expand(const QPoint &cell, int mapSize) const
{
    QVector<QPoint> out;

    const int x = cell.x();
    const int y = cell.y();
    const int s = mapSize;

    addUnique(out, x, y, s);

    if (stepMode) {
        int cx = x;
        int cy = y;
        if (mirrorX) {
            cx = s - cx;
        }
        if (mirrorY) {
            cy = s - cy;
        }
        if (mirrorDiag1) {
            std::swap(cx, cy);
        }
        if (mirrorDiag2) {
            const int tmp = cx;
            cx = s - cy;
            cy = s - tmp;
        }
        addUnique(out, cx, cy, s);
    } else {
        if (mirrorX) {
            addUnique(out, s - x, y, s);
        }
        if (mirrorY) {
            addUnique(out, x, s - y, s);
        }
        if (mirrorX && mirrorY) {
            addUnique(out, s - x, s - y, s);
        }
        if (mirrorDiag1) {
            addUnique(out, y, x, s);
        }
        if (mirrorDiag2) {
            addUnique(out, s - y, s - x, s);
        }
        if (mirrorDiag1 && mirrorDiag2) {
            addUnique(out, s - x, s - y, s);
        }
        if (mirrorX && mirrorY && mirrorDiag1 && mirrorDiag2) {
            addUnique(out, s - y, x, s);
            addUnique(out, y, s - x, s);
        }
    }

    if (rotational && playerCount >= 2) {
        const double center = s / 2.0;
        const double dx = x - center;
        const double dy = y - center;
        const double step = 2.0 * M_PI / playerCount;

        for (int k = 1; k < playerCount; ++k) {
            const double a = k * step;
            const double nx = dx * std::cos(a) - dy * std::sin(a);
            const double ny = dx * std::sin(a) + dy * std::cos(a);
            addUnique(out, qRound(center + nx), qRound(center + ny), s);
        }
    }

    return out;
}
