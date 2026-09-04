/**
 * @file defender.h
 * @brief Value type describing a group of guarding units.
 */

#ifndef DEFENDER_H
#define DEFENDER_H

#include <QString>

/**
 * @brief One entry in a building's guard list: a unit type and a count.
 *
 * Replaces the MATLAB free-form strings such as `"2 x Default"` with a parsed
 * pair so the model never has to re-parse text.
 */
struct Defender
{
    int count = 1;                              /**< Number of units in this entry. */
    QString unit = QStringLiteral("Default");   /**< Unit type id from the defender catalog. */
};

#endif // DEFENDER_H
