/**
 * @file placementrulegenerator.cpp
 * @brief Implementation of PlacementRuleGenerator.
 */

#include "placementrulegenerator.h"

#include <QtGlobal>

#include "buildingslot.h"
#include "city.h"
#include "difficultymodel.h"
#include "mapgeometry.h"
#include "mapproject.h"
#include "resourceslot.h"
#include "timoniumtemplate.h"

namespace {

/** @brief Largest rotation-type count `addPermutationRules` will process. */
const int kMaxRotationTypes = 5;

/**
 * @brief `Diff_Easy` / `Diff_Medium` / `Diff_Hard` for a level.
 * @param[in] level Difficulty level index, 0-2.
 * @return The marker group name.
 */
QString diffGroupName(int level)
{
    return QStringLiteral("Diff_") + DifficultyModel::levelName(level);
}

/**
 * @brief The two `Diff_*` names other than @p level.
 * @param[in] level Difficulty level index, 0-2.
 * @return The other two marker group names.
 */
QStringList otherDiffGroups(int level)
{
    QStringList names;
    for (int other = 0; other < DifficultyModel::kLevelCount; ++other) {
        if (other != level) {
            names << diffGroupName(other);
        }
    }
    return names;
}

/**
 * @brief One-based position of a variant id within its level's pool.
 * @param[in] difficulty The difficulty model.
 * @param[in] level Difficulty level index, 0-2.
 * @param[in] variantId Variant id to locate.
 * @return The 1-based position, or 0 when not found.
 */
int variantOrdinal(const DifficultyModel &difficulty, int level, int variantId)
{
    const QVector<DefenderVariant> &variants = difficulty.variants(level);
    for (int i = 0; i < variants.size(); ++i) {
        if (variants.at(i).id == variantId) {
            return i + 1;
        }
    }
    return 0;
}

/**
 * @brief The rotation types the slot generator uses, capped at kMaxRotationTypes.
 * @param[in] project Project to read.
 * @return De-duplicated type ids, at most kMaxRotationTypes of them.
 */
QStringList rotationTypes(const MapProject &project)
{
    QStringList out;
    for (const QString &type : project.slotRotationTypes()) {
        if (!out.contains(type)) {
            out << type;
        }
        if (out.size() == kMaxRotationTypes) {
            break;
        }
    }
    return out;
}

/**
 * @brief Whether the building-slot generator has enough to run.
 * @param[in] project Project to inspect.
 * @return true when there is at least one slot and one rotation type.
 */
bool hasSlotGenerator(const MapProject &project)
{
    return !project.buildingSlots().isEmpty() && !rotationTypes(project).isEmpty();
}

/**
 * @brief Whether any resource slot has at least one size chosen.
 * @param[in] project Project to inspect.
 * @return true when a resource-slot rule can be generated.
 */
bool hasResourceSlotGenerator(const MapProject &project)
{
    for (const ResourceSlot &slot : project.resourceSlots()) {
        if (!slot.sizes.isEmpty()) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Whether any auto-generator feature is configured.
 * @param[in] project Project to inspect.
 * @return true when at least one city, slot rotation, resource slot or
 *         unused-start exists.
 */
bool hasAutoGenerator(const MapProject &project)
{
    if (!project.cities().isEmpty() || hasSlotGenerator(project)
        || hasResourceSlotGenerator(project)) {
        return true;
    }
    for (int level = 0; level < DifficultyModel::kLevelCount; ++level) {
        if (project.unusedStartVariant(level) != 0) {
            return true;
        }
    }
    return false;
}

/**
 * @brief The `Slot<n>_<type>_<level>_V<ord>` mixed-group name.
 * @param[in] slotOrdinal One-based slot index.
 * @param[in] type Building type id.
 * @param[in] level Difficulty level index, 0-2.
 * @param[in] variantOrd One-based variant position.
 * @return The group name.
 */
QString slotGroupName(int slotOrdinal, const QString &type, int level, int variantOrd)
{
    return QStringLiteral("Slot%1_%2_%3_V%4")
        .arg(slotOrdinal)
        .arg(type)
        .arg(DifficultyModel::levelName(level))
        .arg(variantOrd);
}

/**
 * @brief Recursively emits the permutation-chain rules for a group of slots.
 *
 * Ports the MATLAB `addPermutationRules`: at each depth the current slot may
 * take any rotation type not used by earlier slots in the chain, and the rule
 * depends on the groups chosen for those earlier slots.
 *
 * @param[in,out] out Accumulating generator output.
 * @param[in] difficulty Variant pools, for resolving variant ordinals.
 * @param[in] project Project, for slot points and guard variants.
 * @param[in] level Difficulty level index, 0-2.
 * @param[in] slotIndices Zero-based indices of the slots in this chain.
 * @param[in] depth Current position within @p slotIndices.
 * @param[in] prevTypes Types already assigned to slots 0..depth-1 of the chain.
 * @param[in] types The rotation type list.
 */
void addPermutationRules(PlacementRuleGenerator::Output &out, const DifficultyModel &difficulty,
                         const MapProject &project, int level, const QVector<int> &slotIndices,
                         int depth, const QStringList &prevTypes, const QStringList &types)
{
    const int currentSlot = slotIndices.at(depth);
    const int slotOrdinal = currentSlot + 1;
    const QVector<int> slotVariants =
        project.buildingSlots().at(currentSlot).variantsByLevel.value(level);

    QStringList allowed;
    for (const QString &type : types) {
        if (!prevTypes.contains(type)) {
            allowed << type;
        }
    }

    PlacementRule rule;
    rule.name = QStringLiteral("Slot%1_Chain_%2%3")
                    .arg(slotOrdinal)
                    .arg(DifficultyModel::levelName(level))
                    .arg(prevTypes.isEmpty() ? QString()
                                             : QStringLiteral("_") + prevTypes.join(QLatin1Char('_')));

    for (const QString &type : allowed) {
        for (int variantId : slotVariants) {
            const int ord = variantOrdinal(difficulty, level, variantId);
            rule.mixedGroups.append({ slotGroupName(slotOrdinal, type, level, ord),
                                      QStringLiteral("1") });
        }
    }

    rule.dependant << diffGroupName(level);
    for (int p = 0; p < prevTypes.size(); ++p) {
        const int prevSlot = slotIndices.at(p);
        const QVector<int> prevVariants =
            project.buildingSlots().at(prevSlot).variantsByLevel.value(level);
        for (int variantId : prevVariants) {
            const int ord = variantOrdinal(difficulty, level, variantId);
            rule.dependant << slotGroupName(prevSlot + 1, prevTypes.at(p), level, ord);
        }
    }
    rule.exclusive = otherDiffGroups(level);

    if (!rule.mixedGroups.isEmpty()) {
        out.rules.append(rule);
    }

    if (depth + 1 < slotIndices.size()) {
        for (const QString &type : allowed) {
            addPermutationRules(out, difficulty, project, level, slotIndices, depth + 1,
                                QStringList(prevTypes) << type, types);
        }
    }
}

}  // namespace

namespace PlacementRuleGenerator {

Output generate(const MapProject &project)
{
    Output out;
    if (!hasAutoGenerator(project)) {
        return out;
    }

    const DifficultyModel &difficulty = *project.difficulty();

    // Difficulty rule + empty Diff_* marker groups.
    PlacementRule difficultyRule;
    difficultyRule.name = QStringLiteral("Difficulty");
    for (int level = 0; level < DifficultyModel::kLevelCount; ++level) {
        difficultyRule.mixedGroups.append({ diffGroupName(level), QStringLiteral("1") });
        out.groups.append({ diffGroupName(level), {} });
    }
    out.rules.append(difficultyRule);

    // Cities: CityN_Level_Vk groups + a CityN_Level_Rule per (city, level).
    int cityOrdinal = 1;
    for (const City &c : project.cities()) {
        for (int level = 0; level < City::kLevelCount; ++level) {
            const QVector<int> &variantIds = c.variantsByLevel.value(level);
            if (variantIds.isEmpty()) {
                continue;
            }

            PlacementRule rule;
            rule.name = QStringLiteral("City%1_%2_Rule")
                            .arg(cityOrdinal)
                            .arg(DifficultyModel::levelName(level));
            rule.dependant = { diffGroupName(level) };
            rule.exclusive = otherDiffGroups(level);

            for (int variantId : variantIds) {
                const DefenderVariant *variant = difficulty.variant(level, variantId);
                if (variant == nullptr) {
                    continue;
                }

                const QString groupName =
                    QStringLiteral("City%1_%2_V%3")
                        .arg(cityOrdinal)
                        .arg(DifficultyModel::levelName(level))
                        .arg(variantOrdinal(difficulty, level, variantId));

                GeneratedGroup group;
                group.name = groupName;
                for (const QPoint &cell : c.cells) {
                    Building b;
                    b.cell = cell;
                    b.type = QStringLiteral("SmallCity");
                    b.name = QStringLiteral("City%1").arg(cityOrdinal);
                    b.defenders = variant->defenders;
                    group.buildings.append(b);
                }
                out.groups.append(group);
                rule.mixedGroups.append({ groupName, QStringLiteral("1") });
            }

            if (!rule.mixedGroups.isEmpty()) {
                out.rules.append(rule);
            }
        }
        ++cityOrdinal;
    }

    // Building slots: Slot<n>_<type>_<level>_V<k> groups + permutation-chain
    // rules for full groups of k slots, plain rules for the remainder.
    if (hasSlotGenerator(project)) {
        const QStringList types = rotationTypes(project);
        const QVector<BuildingSlot> &slotList = project.buildingSlots();
        const int k = types.size();
        const int n = slotList.size();

        for (int si = 0; si < n; ++si) {
            const BuildingSlot &slot = slotList.at(si);
            for (int level = 0; level < BuildingSlot::kLevelCount; ++level) {
                for (int variantId : slot.variantsByLevel.value(level)) {
                    const DefenderVariant *variant = difficulty.variant(level, variantId);
                    if (variant == nullptr) {
                        continue;
                    }
                    const int ord = variantOrdinal(difficulty, level, variantId);
                    for (const QString &type : types) {
                        GeneratedGroup group;
                        group.name = slotGroupName(si + 1, type, level, ord);
                        for (const QPoint &cell : slot.cells) {
                            Building b;
                            b.cell = cell;
                            b.type = type;
                            b.name = QStringLiteral("Slot%1_%2").arg(si + 1).arg(type);
                            b.defenders = variant->defenders;
                            group.buildings.append(b);
                        }
                        out.groups.append(group);
                    }
                }
            }
        }

        for (int level = 0; level < BuildingSlot::kLevelCount; ++level) {
            const int fullGroups = n / k;
            for (int g = 0; g < fullGroups; ++g) {
                QVector<int> chain;
                for (int d = 0; d < k; ++d) {
                    chain.append(g * k + d);
                }
                addPermutationRules(out, difficulty, project, level, chain, 0, {}, types);
            }

            for (int si = fullGroups * k; si < n; ++si) {
                PlacementRule rule;
                rule.name = QStringLiteral("Slot%1_%2_Indep")
                                .arg(si + 1)
                                .arg(DifficultyModel::levelName(level));
                for (const QString &type : types) {
                    for (int variantId : slotList.at(si).variantsByLevel.value(level)) {
                        const int ord = variantOrdinal(difficulty, level, variantId);
                        rule.mixedGroups.append({ slotGroupName(si + 1, type, level, ord),
                                                  QStringLiteral("1") });
                    }
                }
                rule.dependant = { diffGroupName(level) };
                rule.exclusive = otherDiffGroups(level);
                if (!rule.mixedGroups.isEmpty()) {
                    out.rules.append(rule);
                }
            }
        }
    }

    // Resource slots: ResSlot<n>_Size<s> timonium groups + a ResSlot<n>_Rule.
    if (hasResourceSlotGenerator(project)) {
        int slotOrdinal = 1;
        for (const ResourceSlot &slot : project.resourceSlots()) {
            if (slot.sizes.isEmpty()) {
                ++slotOrdinal;
                continue;
            }

            PlacementRule rule;
            rule.name = QStringLiteral("ResSlot%1_Rule").arg(slotOrdinal);

            for (int size : slot.sizes) {
                const TimoniumTemplate *tmpl = TimoniumTemplates::forSize(size);
                if (tmpl == nullptr) {
                    continue;
                }

                const int halfWidthCells = qRound(tmpl->patchWidth / (2.0 * MapGeometry::kCoordScale));
                const int halfHeightCells =
                    qRound(tmpl->patchHeight / (2.0 * MapGeometry::kCoordScale));

                const QString groupName = QStringLiteral("ResSlot%1_Size%2").arg(slotOrdinal).arg(size);
                GeneratedResourceGroup group;
                group.name = groupName;

                for (const QPoint &cell : slot.cells) {
                    const QPoint corner(cell.x() - halfWidthCells, cell.y() - halfHeightCells);
                    if (!MapGeometry::insideGrid(corner, project.mapSize())) {
                        continue;
                    }
                    ResourcePatch patch;
                    patch.cell = corner;
                    patch.size = size;
                    patch.gatherers = size;
                    patch.group = groupName;
                    group.patches.append(patch);
                }

                if (!group.patches.isEmpty()) {
                    out.resourceGroups.append(group);
                    rule.mixedGroups.append({ groupName, QStringLiteral("1") });
                }
            }

            if (!rule.mixedGroups.isEmpty()) {
                out.rules.append(rule);
            }
            ++slotOrdinal;
        }
    }

    // Unused starts: a SmallCity at the map centre per configured level.
    const QPoint centre(project.mapSize() / 2, project.mapSize() / 2);
    for (int level = 0; level < DifficultyModel::kLevelCount; ++level) {
        const int variantId = project.unusedStartVariant(level);
        if (variantId == 0) {
            continue;
        }
        const DefenderVariant *variant = difficulty.variant(level, variantId);
        if (variant == nullptr) {
            continue;
        }

        const QString groupName = QStringLiteral("Unused_start_") + DifficultyModel::levelName(level);

        GeneratedGroup group;
        group.name = groupName;
        Building b;
        b.cell = centre;
        b.type = QStringLiteral("SmallCity");
        b.name = QStringLiteral("Village0");
        b.defenders = variant->defenders;
        group.buildings.append(b);
        out.groups.append(group);

        PlacementRule rule;
        rule.name = QStringLiteral("Unused_starts_") + DifficultyModel::levelName(level);
        rule.type = QStringLiteral("4");
        rule.mixedGroups.append({ groupName, QStringLiteral("1") });
        rule.dependant = { diffGroupName(level) };
        rule.exclusive = otherDiffGroups(level);
        out.rules.append(rule);
    }

    return out;
}

}  // namespace PlacementRuleGenerator
