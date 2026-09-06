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
 * MapGeometry::kCoordScale. Generated city / slot / resource-slot /
 * unused-start groups and rules come from PlacementRuleGenerator; hand-placed
 * and generated resource deposits become timonium blocks.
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

/**
 * @brief Replaces the Mixed Groups, Starts and Placement Rules sections of an
 *        existing game `.map` with the project's, leaving the rest intact.
 *
 * Ports the MATLAB `exportToMapFile` injection (replace mode only). The Mixed
 * Groups `<CASTMEMBER type="Group" name="Mixed Groups">` element must be
 * present; missing `<STARTS>` / `<PLACEMENT_RULES>` are inserted before
 * `</MAP>`.
 *
 * @param[in] existingMap Full text of a `.map` document.
 * @param[in] project Project to serialise.
 * @param[out] ok When non-null, set to true on success, false when the Mixed
 *             Groups anchor is missing (the input is then returned unchanged).
 * @return The modified `.map` text.
 */
QString injectIntoMap(const QString &existingMap, const MapProject &project, bool *ok = nullptr);

}  // namespace MapXmlWriter

#endif // MAPXMLWRITER_H
