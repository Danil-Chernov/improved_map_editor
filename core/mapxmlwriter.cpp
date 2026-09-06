/**
 * @file mapxmlwriter.cpp
 * @brief Implementation of MapXmlWriter.
 */

#include "mapxmlwriter.h"

#include <QStringList>

#include "building.h"
#include "mapgeometry.h"
#include "mapproject.h"
#include "placementrulegenerator.h"
#include "startpoint.h"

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

}  // namespace MapXmlWriter
