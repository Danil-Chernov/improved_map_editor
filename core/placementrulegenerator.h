/**
 * @file placementrulegenerator.h
 * @brief Turns the auto-generator model into placement rules and mixed groups.
 */

#ifndef PLACEMENTRULEGENERATOR_H
#define PLACEMENTRULEGENERATOR_H

#include <QVector>

#include "placementrule.h"

class MapProject;

/**
 * @brief Builds the `Difficulty` rule, the `Diff_*` marker groups and the
 *        per-city / per-unused-start groups and rules from a MapProject.
 *
 * Ports the MATLAB `generateCityRules`, `generateSlotRules` /
 * `addPermutationRules`, `generateUnusedStartGroups` and
 * `generateResourceRules`. When nothing in the auto-generator is configured
 * the result is empty.
 */
namespace PlacementRuleGenerator {

/**
 * @brief The rules and generated mixed groups for a project.
 */
struct Output
{
    QVector<PlacementRule> rules;                    /**< Generated `<PLACEMENT_RULE>` entries. */
    QVector<GeneratedGroup> groups;                  /**< Generated building groups (incl. `Diff_*`). */
    QVector<GeneratedResourceGroup> resourceGroups;  /**< Generated timonium groups (resource slots). */
};

/**
 * @brief Generates rules and groups for the current auto-generator state.
 * @param[in] project Project to read (cities, unused-start variants, difficulty).
 * @return The generated rules and groups; empty when nothing is configured.
 */
Output generate(const MapProject &project);

}  // namespace PlacementRuleGenerator

#endif // PLACEMENTRULEGENERATOR_H
