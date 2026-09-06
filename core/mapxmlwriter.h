/**
 * @file mapxmlwriter.h
 * @brief Serialises a MapProject to Rise of Legends `.map` XML fragments.
 */

#ifndef MAPXMLWRITER_H
#define MAPXMLWRITER_H

#include <QString>

class MapProject;

/**
 * @brief Builds the `.map` XML the game reads: Mixed Groups, Starts and
 *        Placement Rules.
 *
 * Ports the MATLAB `generateMixedGroupsXML` / `generateStartsXML` /
 * `generatePlacementRulesXML` / `generateXML_all`. Coordinates use
 * MapGeometry::kCoordScale. Generated city / slot / unused-start groups and
 * rules come from PlacementRuleGenerator; hand-placed resource patches become
 * timonium blocks. Resource-slot rule generation is not covered yet.
 */
namespace MapXmlWriter {

/**
 * @brief The `<CASTMEMBER type="MixedGroup">` blocks for the placed buildings.
 * @param[in] project Project to read.
 * @return XML text (may be empty when no group holds a building).
 */
QString mixedGroupsBlock(const MapProject &project);

/**
 * @brief The `<STARTS>` block for the placed start points.
 * @param[in] project Project to read.
 * @return `<STARTS random="0"/>` when there are none, otherwise a populated
 *         `<STARTS>...</STARTS>`.
 */
QString startsBlock(const MapProject &project);

/**
 * @brief The `<PLACEMENT_RULES>` block: the mandatory relic rules always, then
 *        any generated custom rules (none yet).
 * @param[in] project Project to read.
 * @return XML text including the enclosing `<PLACEMENT_RULES>` element.
 */
QString placementRulesBlock(const MapProject &project);

/**
 * @brief The concatenated fragments (mixed groups, starts, placement rules),
 *        equivalent to the MATLAB `generateXML_all` minus timonium.
 * @param[in] project Project to read.
 * @return XML fragment text, not wrapped in a `<MAP>` element.
 */
QString fullFragment(const MapProject &project);

/**
 * @brief A complete standalone `.map` document built around the fragments.
 * @param[in] project Project to read.
 * @return XML text from `<MAP>` to `</MAP>`.
 */
QString standaloneMapDocument(const MapProject &project);

}  // namespace MapXmlWriter

#endif // MAPXMLWRITER_H
