/**
 * @file mapxmlwriter.cpp
 * @brief Implementation of MapXmlWriter.
 */

#include "mapxmlwriter.h"

#include <QRegularExpression>
#include <QStringList>

#include "building.h"
#include "mapgeometry.h"
#include "mapproject.h"
#include "placementrulegenerator.h"
#include "resourcepatch.h"
#include "startpoint.h"
#include "timoniumtemplate.h"

namespace {

/**
 * @brief The eight identical `<LEADER>` lines every BUILD carries.
 * @return XML text, already indented.
 */
QString leadersBlock()
{
    static const QString line = QStringLiteral(
        "                  <LEADER friend_level=\"50.\" at_war=\"0\" provoked=\"0\" "
        "war_from_start=\"0\"/>\n");
    QString out = QStringLiteral("                <LEADERS>\n");
    for (int i = 0; i < 8; ++i) {
        out += line;
    }
    out += QStringLiteral("                </LEADERS>\n");
    return out;
}

/**
 * @brief One `<LANDSCAPE_ENTRY type="build">` for a building.
 * @param[in] b The building.
 * @param[in] ordinal Zero-based index of the building among all buildings.
 * @return XML text.
 */
QString buildingEntry(const Building &b, int ordinal)
{
    const long long left = MapGeometry::toCoord(b.cell.x());
    const long long top = MapGeometry::toCoord(b.cell.y());
    const QString who = QStringLiteral("8");
    const QString o = QString::number(ordinal);

    QString defenders;
    for (const Defender &d : b.defenders) {
        defenders += QStringLiteral(
                         "                <DEFENDER defenders_min=\"%1\" defenders_max=\"%1\" "
                         "defender_type=\"%2\" defender_spawn_rate_override=\"-1\"/>\n")
                         .arg(d.count)
                         .arg(d.unit);
    }

    QString out;
    out += QStringLiteral("        <LANDSCAPE_ENTRY difficulty_flags=\"15\" type=\"build\" "
                          "name=\"%1(%2) Neutral(%3)\">\n")
               .arg(b.type, o, who);
    out += QStringLiteral("          <ROOT disallow_direct_access=\"1\">\n");
    out += QStringLiteral("            <HEADER encrypted=\"1\" encrypted_ver=\"1\" version=\"12\" "
                          "filter_flags=\"-129\"/>\n");
    out += QStringLiteral("            <BOUNDS left=\"%1\" top=\"%2\" right=\"%3\" bottom=\"%4\"/>\n")
               .arg(left)
               .arg(top)
               .arg(left + 1)
               .arg(top + 1);
    out += QStringLiteral("            <BUILDS>\n");
    out += QStringLiteral(
               "              <BUILD type=\"%1\" who=\"%2\" o=\"%3\" cx=\"0\" cy=\"0\" z=\"0.\" "
               "z_rot=\"0.\" no_weathering=\"0\" damage=\"0\" dont_attack=\"0\" "
               "difficulty_flags=\"15\" tribute=\"0\" tribute_rate=\"0\" tribute_as_defender=\"0\" "
               "name=\"%4\" grid_filters=\"0\" processed_by_loader=\"1\">\n")
               .arg(b.type, who, o, b.name);
    out += defenders;
    out += leadersBlock();
    out += QStringLiteral("              </BUILD>\n");
    out += QStringLiteral("            </BUILDS>\n");
    out += QStringLiteral("          </ROOT>\n");
    out += QStringLiteral("        </LANDSCAPE_ENTRY>\n");
    return out;
}

/**
 * @brief One `<CASTMEMBER type="MixedGroup">` for a named building list.
 * @param[in] groupName Mixed-group name.
 * @param[in] buildings Buildings to place; empty emits an empty castmember.
 * @param[in,out] ordinal Running zero-based building ordinal for the `o`/name.
 * @return XML text.
 */
QString castMemberBlock(const QString &groupName, const QVector<Building> &buildings, int &ordinal)
{
    QString out = QStringLiteral("      <CASTMEMBER type=\"MixedGroup\" name=\"%1\" cx=\"-1\" "
                                 "cy=\"-1\" starting_location_index=\"-1\">\n")
                      .arg(groupName);
    for (const Building &b : buildings) {
        out += buildingEntry(b, ordinal++);
    }
    out += QStringLiteral("        <CAST_LANDSCAPES/>\n");
    out += QStringLiteral("      </CASTMEMBER>\n");
    return out;
}

/**
 * @brief One `<LANDSCAPE_ENTRY type="timonium">` for a resource patch.
 * @param[in] patch The patch.
 * @return XML text, or empty when the patch size has no template.
 */
QString timoniumEntry(const ResourcePatch &patch)
{
    const TimoniumTemplate *t = TimoniumTemplates::forSize(patch.size);
    if (t == nullptr) {
        return QString();
    }

    const long long left = MapGeometry::toCoord(patch.cell.x());
    const long long top = MapGeometry::toCoord(patch.cell.y());
    const QString name = patch.group;

    QString out;
    out += QStringLiteral("        <LANDSCAPE_ENTRY difficulty_flags=\"15\" type=\"timonium\" "
                          "name=\"%1\">\n")
               .arg(name);
    out += QStringLiteral("          <ROOT disallow_direct_access=\"1\">\n");
    out += QStringLiteral("            <HEADER encrypted=\"1\" encrypted_ver=\"1\" version=\"12\" "
                          "filter_flags=\"-1025\"/>\n");
    out += QStringLiteral("            <BOUNDS left=\"%1\" top=\"%2\" right=\"%3\" bottom=\"%4\"/>\n")
               .arg(left)
               .arg(top)
               .arg(left + 1)
               .arg(top + 1);
    out += QStringLiteral("            <TIMONIUM_PATCHES>\n");
    out += QStringLiteral("              <PATCH name=\"%1\" num_gatherers=\"%2\" active=\"0\" "
                          "on_filename=\"timonium_%3.xml\">\n")
               .arg(name)
               .arg(patch.gatherers)
               .arg(patch.size, 2, 10, QLatin1Char('0'));
    out += QStringLiteral("                <ROOT disallow_direct_access=\"1\">\n");
    out += QStringLiteral("                  <HEADER encrypted=\"1\" encrypted_ver=\"1\" "
                          "version=\"12\" filter_flags=\"1024\"/>\n");
    out += QStringLiteral("                  <BOUNDS left=\"%1\" top=\"%2\" right=\"%3\" "
                          "bottom=\"%4\"/>\n")
               .arg(left)
               .arg(top)
               .arg(left + t->patchWidth)
               .arg(top + t->patchHeight);
    out += QStringLiteral("                  <TERRAIN_VERTS binary_data=\"1\">\n");
    out += QStringLiteral("                    <CORNER_VERTS num=\"%1\" compressed=\"1\" "
                          "compressed_buff_size=\"%2\" "
                          "xmlns:dt=\"urn:schemas-microsoft-com:datatypes\" dt:dt=\"bin.base64\" "
                          "size=\"%3\">%4</CORNER_VERTS>\n")
               .arg(t->cornerNum)
               .arg(t->cornerBuffSize)
               .arg(t->cornerSize)
               .arg(t->cornerVerts);
    out += QStringLiteral("                    <CENTER_VERT_COLORS compressed=\"1\" "
                          "compressed_buff_size=\"%1\" "
                          "xmlns:dt=\"urn:schemas-microsoft-com:datatypes\" dt:dt=\"bin.base64\" "
                          "size=\"%2\" num=\"%3\">%4</CENTER_VERT_COLORS>\n")
               .arg(t->centerBuffSize)
               .arg(t->centerSize)
               .arg(t->centerNum)
               .arg(t->centerVerts);
    out += QStringLiteral("                  </TERRAIN_VERTS>\n");
    out += QStringLiteral("                  <TERRAIN_BASETYPES saved_with_mapindices=\"1\" "
                          "binary_data=\"1\" compressed=\"1\" compressed_buff_size=\"%1\" "
                          "xmlns:dt=\"urn:schemas-microsoft-com:datatypes\" dt:dt=\"bin.base64\" "
                          "size=\"%2\" num=\"%3\">%4</TERRAIN_BASETYPES>\n")
               .arg(t->baseBuffSize)
               .arg(t->baseSize)
               .arg(t->baseNum)
               .arg(t->baseTypes);
    out += QStringLiteral("                  <TERRAIN_CODES binary_data=\"1\">\n");
    out += QStringLiteral("                    <TCOORD_CODES compressed=\"1\" "
                          "compressed_buff_size=\"%1\" "
                          "xmlns:dt=\"urn:schemas-microsoft-com:datatypes\" dt:dt=\"bin.base64\" "
                          "size=\"%2\" num=\"%3\">%4</TCOORD_CODES>\n")
               .arg(t->tcoordBuffSize)
               .arg(t->tcoordSize)
               .arg(t->tcoordNum)
               .arg(t->tcoordCodes);
    out += QStringLiteral("                    <WCOORD_CODES compressed=\"1\" "
                          "compressed_buff_size=\"%1\" "
                          "xmlns:dt=\"urn:schemas-microsoft-com:datatypes\" dt:dt=\"bin.base64\" "
                          "size=\"%2\" num=\"%3\">%4</WCOORD_CODES>\n")
               .arg(t->wcoordBuffSize)
               .arg(t->wcoordSize)
               .arg(t->wcoordNum)
               .arg(t->wcoordCodes);
    out += QStringLiteral("                  </TERRAIN_CODES>\n");
    out += QStringLiteral("                  <TERRAIN_PREFABS binary_data=\"1\">\n");
    out += QStringLiteral("                    <FILENAMES/>\n");
    out += QStringLiteral("                    <CASTNAMES/>\n");
    out += QStringLiteral("                    <PREFAB_INFO num=\"0\"/>\n");
    out += QStringLiteral("                  </TERRAIN_PREFABS>\n");
    out += QStringLiteral("                  <TREES version=\"1\"/>\n");
    out += QStringLiteral("                  <GRASS/>\n");
    out += QStringLiteral("                  <UNITS/>\n");
    out += QStringLiteral("                  <BUILDS/>\n");
    out += QStringLiteral("                  <ITEMS/>\n");
    out += QStringLiteral("                </ROOT>\n");
    out += QStringLiteral("              </PATCH>\n");
    out += QStringLiteral("            </TIMONIUM_PATCHES>\n");
    out += QStringLiteral("          </ROOT>\n");
    out += QStringLiteral("        </LANDSCAPE_ENTRY>\n");
    return out;
}

/**
 * @brief One `<CASTMEMBER type="MixedGroup">` wrapping timonium entries.
 * @param[in] groupName Mixed-group name.
 * @param[in] patches Deposits to render.
 * @return XML text, or empty when @p patches produces no entry.
 */
QString timoniumCastMember(const QString &groupName, const QVector<ResourcePatch> &patches)
{
    QString entries;
    for (const ResourcePatch &patch : patches) {
        entries += timoniumEntry(patch);
    }
    if (entries.isEmpty()) {
        return QString();
    }

    QString out = QStringLiteral("      <CASTMEMBER type=\"MixedGroup\" name=\"%1\" cx=\"-1\" "
                                 "cy=\"-1\" starting_location_index=\"-1\">\n")
                      .arg(groupName);
    out += entries;
    out += QStringLiteral("        <CAST_LANDSCAPES/>\n");
    out += QStringLiteral("      </CASTMEMBER>\n");
    return out;
}

/**
 * @brief `<CASTMEMBER>` blocks for the hand-placed resource groups.
 * @param[in] project Project to read.
 * @return XML text (empty when no patch exists).
 */
QString resourcePatchesBlock(const MapProject &project)
{
    const QVector<ResourcePatch> &patches = project.resourcePatches();

    QString out;
    for (const QString &groupName : project.resourceGroups()) {
        QVector<ResourcePatch> inGroup;
        for (const ResourcePatch &patch : patches) {
            if (patch.group == groupName) {
                inGroup.append(patch);
            }
        }
        out += timoniumCastMember(groupName, inGroup);
    }
    return out;
}

/**
 * @brief A single mandatory relic placement rule.
 * @param[in] name Rule name.
 * @param[in] number Relic count.
 * @param[in] chance Percent chance.
 * @return XML text for the `<PLACEMENT_RULE>` element.
 */
QString relicRule(const QString &name, int number, int chance)
{
    QString out;
    out += QStringLiteral(
               "    <PLACEMENT_RULE name=\"%1\" type=\"1\" number=\"%2\" chance=\"%3\" spacing=\"7\" "
               "group_spacing=\"0\" pattern=\"0\" players_keep_away=\"7\" players_stay_near=\"0\" "
               "center_keep_away=\"0\" center_stay_near=\"0\" edge_keep_away=\"0\" "
               "edge_stay_near=\"0\" tribute_index=\"-1\" tribute_string=\"Not Set\" "
               "defenders_min=\"0\" defenders_max=\"0\" defender_spawn_rate_override=\"-1\" "
               "defender_type=\"Default\" village_type=\"Default\" difficulty_flags=\"15\">\n")
               .arg(name)
               .arg(number)
               .arg(chance);
    out += QStringLiteral("      <MIXED_GROUPS/>\n");
    out += QStringLiteral("      <DEPENDANT_ENTRIES/>\n");
    out += QStringLiteral("      <EXCLUSIVE_ENTRIES/>\n");
    out += QStringLiteral("    </PLACEMENT_RULE>\n");
    return out;
}

/**
 * @brief One generated custom `<PLACEMENT_RULE>` (city / unused-start / Difficulty).
 * @param[in] rule The rule to render.
 * @return XML text.
 */
QString customRuleBlock(const PlacementRule &rule)
{
    QString out;
    out += QStringLiteral(
               "    <PLACEMENT_RULE name=\"%1\" type=\"%2\" number=\"0\" chance=\"%3\" spacing=\"0\" "
               "group_spacing=\"0\" pattern=\"1\" players_keep_away=\"0\" players_stay_near=\"0\" "
               "center_keep_away=\"0\" center_stay_near=\"0\" edge_keep_away=\"0\" "
               "edge_stay_near=\"0\" tribute_index=\"-1\" tribute_string=\"Not Set\" "
               "defenders_min=\"0\" defenders_max=\"0\" defender_spawn_rate_override=\"-1\" "
               "defender_type=\"Default\" village_type=\"Default\" difficulty_flags=\"15\">\n")
               .arg(rule.name, rule.type, rule.chance);

    out += QStringLiteral("      <MIXED_GROUPS>\n");
    for (const RuleGroupRef &ref : rule.mixedGroups) {
        out += QStringLiteral("        <MIXED_GROUP name=\"%1\" multiplier=\"%2\"/>\n")
                   .arg(ref.name, ref.multiplier);
    }
    out += QStringLiteral("      </MIXED_GROUPS>\n");

    out += QStringLiteral("      <DEPENDANT_ENTRIES>\n");
    for (const QString &name : rule.dependant) {
        out += QStringLiteral("        <MIXED_GROUP name=\"%1\"/>\n").arg(name);
    }
    out += QStringLiteral("      </DEPENDANT_ENTRIES>\n");

    out += QStringLiteral("      <EXCLUSIVE_ENTRIES>\n");
    for (const QString &name : rule.exclusive) {
        out += QStringLiteral("        <MIXED_GROUP name=\"%1\"/>\n").arg(name);
    }
    out += QStringLiteral("      </EXCLUSIVE_ENTRIES>\n");

    out += QStringLiteral("    </PLACEMENT_RULE>\n");
    return out;
}

}  // namespace

namespace MapXmlWriter {

QString mixedGroupsBlock(const MapProject &project)
{
    const QVector<Building> &buildings = project.buildings();
    int ordinal = 0;

    QString out;
    for (const QString &groupName : project.mixedGroups()) {
        QVector<Building> inGroup;
        for (const Building &b : buildings) {
            if (b.mixedGroup == groupName) {
                inGroup.append(b);
            }
        }

        if (inGroup.isEmpty() && !groupName.startsWith(QLatin1String("Diff_"))) {
            continue;
        }
        out += castMemberBlock(groupName, inGroup, ordinal);
    }

    const PlacementRuleGenerator::Output generated = PlacementRuleGenerator::generate(project);
    for (const GeneratedGroup &group : generated.groups) {
        out += castMemberBlock(group.name, group.buildings, ordinal);
    }
    for (const GeneratedResourceGroup &group : generated.resourceGroups) {
        out += timoniumCastMember(group.name, group.patches);
    }

    out += resourcePatchesBlock(project);
    return out;
}

QString startsBlock(const MapProject &project)
{
    const QVector<StartPoint> &starts = project.startPoints();
    if (starts.isEmpty()) {
        return QStringLiteral("  <STARTS random=\"0\"/>\n");
    }

    QString out = QStringLiteral("  <STARTS random=\"0\">\n");
    for (const StartPoint &sp : starts) {
        out += QStringLiteral("      <START x=\"%1\" y=\"%2\" setup_name=\"default\" group=\"%3\"/>\n")
                   .arg(sp.cell.x())
                   .arg(sp.cell.y())
                   .arg(sp.group);
    }
    out += QStringLiteral("  </STARTS>\n");
    return out;
}

QString placementRulesBlock(const MapProject &project)
{
    QString out = QStringLiteral("  <PLACEMENT_RULES run_rules=\"1\">\n");
    out += QStringLiteral("    <OFF_LIMITS/>\n");
    out += relicRule(QStringLiteral("Goody Boxes 100x6"), 6, 100);
    out += relicRule(QStringLiteral("Goody Boxes 70x1"), 1, 70);
    out += relicRule(QStringLiteral("Goody Boxes 30x1"), 1, 30);

    const PlacementRuleGenerator::Output generated = PlacementRuleGenerator::generate(project);
    for (const PlacementRule &rule : generated.rules) {
        out += customRuleBlock(rule);
    }

    out += QStringLiteral("  </PLACEMENT_RULES>\n");
    return out;
}

QString fullFragment(const MapProject &project)
{
    return mixedGroupsBlock(project) + startsBlock(project) + placementRulesBlock(project);
}

QString standaloneMapDocument(const MapProject &project)
{
    const int size = project.mapSize();

    QString out;
    out += QStringLiteral("<MAP map_xs=\"%1\" map_ys=\"%1\">\n").arg(size);
    out += QStringLiteral("  <CASTMEMBERS>\n");
    out += QStringLiteral("    <CASTMEMBER type=\"Group\" name=\"Mixed Groups\">\n");
    out += mixedGroupsBlock(project);
    out += QStringLiteral("    </CASTMEMBER>\n");
    out += QStringLiteral("  </CASTMEMBERS>\n");
    out += startsBlock(project);
    out += QStringLiteral("  <FCOORDS_SEEN_BY_LEADER/>\n");
    out += placementRulesBlock(project);
    out += QStringLiteral("</MAP>\n");
    return out;
}

QString injectIntoMap(const QString &existingMap, const MapProject &project, bool *ok)
{
    const QString openTag = QStringLiteral("<CASTMEMBER type=\"Group\" name=\"Mixed Groups\">");
    const int openPos = existingMap.indexOf(openTag);
    if (openPos < 0) {
        if (ok != nullptr) {
            *ok = false;
        }
        return existingMap;
    }

    // Depth-scan from just after the opening tag to its matching </CASTMEMBER>.
    const int scanStart = openPos + openTag.length();
    int depth = 1;
    int pos = scanStart;
    int closeStart = -1;
    while (pos < existingMap.length() && depth > 0) {
        const int nextOpen = existingMap.indexOf(QStringLiteral("<CASTMEMBER"), pos);
        const int nextClose = existingMap.indexOf(QStringLiteral("</CASTMEMBER>"), pos);
        if (nextClose < 0) {
            break;
        }
        if (nextOpen >= 0 && nextOpen < nextClose) {
            ++depth;
            pos = nextOpen + 11;
        } else {
            --depth;
            if (depth == 0) {
                closeStart = nextClose;
            }
            pos = nextClose + 13;
        }
    }
    if (closeStart < 0) {
        if (ok != nullptr) {
            *ok = false;
        }
        return existingMap;
    }

    QString result = existingMap.left(scanStart) + QLatin1Char('\n') + mixedGroupsBlock(project)
        + existingMap.mid(closeStart);

    // Replace <STARTS .../> or <STARTS>...</STARTS>.
    const QString startsXml = startsBlock(project).trimmed();
    static const QRegularExpression startsRe(
        QStringLiteral("<STARTS\\b[^>]*/>|<STARTS\\b[^>]*>.*?</STARTS>"),
        QRegularExpression::DotMatchesEverythingOption);
    if (result.contains(startsRe)) {
        result.replace(startsRe, startsXml);
    } else {
        result.replace(QStringLiteral("</MAP>"), startsXml + QStringLiteral("\n</MAP>"));
    }

    // Replace the whole <PLACEMENT_RULES> element.
    const QString rulesXml = placementRulesBlock(project).trimmed();
    static const QRegularExpression rulesRe(
        QStringLiteral("<PLACEMENT_RULES\\b[^>]*>.*?</PLACEMENT_RULES>"),
        QRegularExpression::DotMatchesEverythingOption);
    if (result.contains(rulesRe)) {
        result.replace(rulesRe, rulesXml);
    } else {
        result.replace(QStringLiteral("</MAP>"), rulesXml + QStringLiteral("\n</MAP>"));
    }

    if (ok != nullptr) {
        *ok = true;
    }
    return result;
}

}  // namespace MapXmlWriter
