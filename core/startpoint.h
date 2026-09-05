/**
 * @file startpoint.h
 * @brief Value type for a placed player start location.
 */

#ifndef STARTPOINT_H
#define STARTPOINT_H

#include <QPoint>

/**
 * @brief A single start point placed on the map grid.
 *
 * Unlike Building, start points are not linked into a persistent symmetry
 * group after placement (matching the MATLAB editor): symmetry only decides
 * how many independent points a single click creates, and each can be edited
 * or removed on its own afterwards.
 */
struct StartPoint
{
    int id = 0;      /**< Stable identifier assigned by MapProject. */
    QPoint cell;     /**< Integer grid position in [0, mapSize]. */
    int group = 0;   /**< Player/team group this start belongs to, 0-7. */
};

#endif // STARTPOINT_H
