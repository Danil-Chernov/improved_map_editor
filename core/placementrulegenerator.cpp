/**
 * @file placementrulegenerator.cpp
 * @brief Implementation of PlacementRuleGenerator.
 */

#include "placementrulegenerator.h"

#include "city.h"
#include "difficultymodel.h"
#include "mapproject.h"

namespace {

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
 * @brief Whether any auto-generator feature is configured.
 * @param[in] project Project to inspect.
 * @return true when at least one city or unused-start variant exists.
 */
bool hasAutoGenerator(const MapProject &project)
{
    if (!project.cities().isEmpty()) {
        return true;
    }
    for (int level = 0; level < DifficultyModel::kLevelCount; ++level) {
        if (project.unusedStartVariant(level) != 0) {
            return true;
        }
    }
    return false;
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
