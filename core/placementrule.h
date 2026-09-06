/**
 * @file placementrule.h
 * @brief Value types for generated `.map` placement rules and mixed groups.
 */

#ifndef PLACEMENTRULE_H
#define PLACEMENTRULE_H

#include <QString>
#include <QStringList>
#include <QVector>

#include "building.h"
#include "resourcepatch.h"

/**
 * @brief A `<MIXED_GROUP>` reference inside a placement rule, with a multiplier.
 */
struct RuleGroupRef
{
    QString name;                         /**< Referenced mixed-group name. */
    QString multiplier = QStringLiteral("1");  /**< Weight; ignored for dependant/exclusive. */
};

/**
 * @brief One generated `<PLACEMENT_RULE>` (city / slot / unused-start / Difficulty).
 */
struct PlacementRule
{
    QString name;                       /**< Rule name. */
    QString type = QStringLiteral("3"); /**< Game rule type ("3" group, "4" starts). */
    QString chance = QStringLiteral("100"); /**< Percent chance. */
    QVector<RuleGroupRef> mixedGroups;  /**< `<MIXED_GROUPS>` entries. */
    QStringList dependant;              /**< `<DEPENDANT_ENTRIES>` group names. */
    QStringList exclusive;              /**< `<EXCLUSIVE_ENTRIES>` group names. */
};

/**
 * @brief A generated mixed group: a name plus the buildings it contains.
 *
 * An empty @ref buildings list is emitted as an empty `<CASTMEMBER>` (used for
 * the `Diff_Easy` / `Diff_Medium` / `Diff_Hard` marker groups).
 */
struct GeneratedGroup
{
    QString name;                  /**< Mixed-group name. */
    QVector<Building> buildings;   /**< Buildings placed in the group (may be empty). */
};

/**
 * @brief A generated mixed group of timonium deposits (for resource slots).
 */
struct GeneratedResourceGroup
{
    QString name;                    /**< Mixed-group name. */
    QVector<ResourcePatch> patches;  /**< Deposits placed in the group. */
};

#endif // PLACEMENTRULE_H
