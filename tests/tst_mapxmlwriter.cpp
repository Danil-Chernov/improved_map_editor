/**
 * @file tst_mapxmlwriter.cpp
 * @brief Unit tests for MapXmlWriter.
 */

#include <QtTest/QtTest>

#include "core/difficultymodel.h"
#include "core/mapgeometry.h"
#include "core/mapproject.h"
#include "core/mapxmlwriter.h"

/**
 * @brief Test fixture for the `.map` XML serialiser.
 */
class TestMapXmlWriter : public QObject
{
    Q_OBJECT

private slots:
    /** @brief A building becomes a LANDSCAPE_ENTRY with scaled BOUNDS. */
    void buildingEntryHasScaledBounds();

    /** @brief Empty groups are skipped, Diff_* empty groups are kept. */
    void diffGroupsKeptWhenEmpty();

    /** @brief Starts render one START line each. */
    void startsRendered();

    /** @brief The relic rules are always present. */
    void relicRulesAlwaysPresent();

    /** @brief A standalone document is a single MAP element. */
    void standaloneDocumentWrapsMap();

    /** @brief A guarded city adds its castmember and custom rule to the output. */
    void cityRulesFlowThrough();

    /** @brief A resource patch becomes a timonium castmember with its template. */
    void resourcePatchYieldsTimonium();

    /** @brief injectIntoMap replaces the three sections and keeps the rest. */
    void injectReplacesSections();
};

void TestMapXmlWriter::buildingEntryHasScaledBounds()
{
    MapProject project;
    project.setMapSize(64);
    project.addBuilding(QPoint(2, 3), QStringLiteral("Camp"), 0, {}, QStringLiteral("Village 1"));

    const QString xml = MapXmlWriter::mixedGroupsBlock(project);
    QVERIFY(xml.contains(QStringLiteral("type=\"build\"")));
    QVERIFY(xml.contains(QStringLiteral("Camp(0) Neutral(8)")));
    QVERIFY(xml.contains(QStringLiteral("name=\"Village 1\"")));

    const long long left = MapGeometry::toCoord(2);
    const long long top = MapGeometry::toCoord(3);
    QVERIFY(xml.contains(QStringLiteral("<BOUNDS left=\"%1\" top=\"%2\" right=\"%3\" bottom=\"%4\"/>")
                             .arg(left)
                             .arg(top)
                             .arg(left + 1)
                             .arg(top + 1)));
}

void TestMapXmlWriter::diffGroupsKeptWhenEmpty()
{
    MapProject project;
    project.createMixedGroup(QStringLiteral("Empty_one"));
    project.createMixedGroup(QStringLiteral("Diff_Easy"));

    const QString xml = MapXmlWriter::mixedGroupsBlock(project);
    QVERIFY(!xml.contains(QStringLiteral("name=\"Empty_one\"")));
    QVERIFY(xml.contains(QStringLiteral("name=\"Diff_Easy\"")));
}

void TestMapXmlWriter::startsRendered()
{
    MapProject project;
    project.setMapSize(64);
    project.addStartPoint(QPoint(10, 10), 0);
    project.addStartPoint(QPoint(20, 20), 3);

    const QString xml = MapXmlWriter::startsBlock(project);
    QVERIFY(xml.contains(QStringLiteral("<STARTS random=\"0\">")));
    QVERIFY(xml.contains(QStringLiteral("<START x=\"10\" y=\"10\" setup_name=\"default\" group=\"0\"/>")));
    QVERIFY(xml.contains(QStringLiteral("<START x=\"20\" y=\"20\" setup_name=\"default\" group=\"3\"/>")));
}

void TestMapXmlWriter::relicRulesAlwaysPresent()
{
    MapProject project;
    const QString xml = MapXmlWriter::placementRulesBlock(project);
    QVERIFY(xml.contains(QStringLiteral("Goody Boxes 100x6")));
    QVERIFY(xml.contains(QStringLiteral("Goody Boxes 70x1")));
    QVERIFY(xml.contains(QStringLiteral("Goody Boxes 30x1")));
    QVERIFY(xml.contains(QStringLiteral("<OFF_LIMITS/>")));
}

void TestMapXmlWriter::standaloneDocumentWrapsMap()
{
    MapProject project;
    project.setMapSize(48);
    const QString xml = MapXmlWriter::standaloneMapDocument(project);
    QVERIFY(xml.startsWith(QStringLiteral("<MAP map_xs=\"48\" map_ys=\"48\">")));
    QVERIFY(xml.trimmed().endsWith(QStringLiteral("</MAP>")));
    QVERIFY(xml.contains(QStringLiteral("<CASTMEMBER type=\"Group\" name=\"Mixed Groups\">")));
}

void TestMapXmlWriter::cityRulesFlowThrough()
{
    MapProject project;
    project.setMapSize(64);

    const int variant = project.difficulty()->addVariant(0);
    project.difficulty()->setVariantDefenders(0, variant, { { 2, QStringLiteral("Default") } });
    const int cityId = project.addCity(QPoint(20, 20)).first();
    project.setCityVariants(cityId, 0, { variant });

    const QString groups = MapXmlWriter::mixedGroupsBlock(project);
    QVERIFY(groups.contains(QStringLiteral("name=\"Diff_Easy\"")));
    QVERIFY(groups.contains(QStringLiteral("name=\"City1_Easy_V1\"")));

    const QString rules = MapXmlWriter::placementRulesBlock(project);
    QVERIFY(rules.contains(QStringLiteral("Goody Boxes 100x6")));
    QVERIFY(rules.contains(QStringLiteral("name=\"Difficulty\"")));
    QVERIFY(rules.contains(QStringLiteral("name=\"City1_Easy_Rule\"")));
    QVERIFY(rules.contains(QStringLiteral("<MIXED_GROUP name=\"City1_Easy_V1\" multiplier=\"1\"/>")));
}

void TestMapXmlWriter::resourcePatchYieldsTimonium()
{
    MapProject project;
    project.setMapSize(64);
    project.setCurrentResourceSize(5);
    project.addResourcePatch(QPoint(8, 8));

    const QString xml = MapXmlWriter::mixedGroupsBlock(project);
    QVERIFY(xml.contains(QStringLiteral("type=\"timonium\"")));
    QVERIFY(xml.contains(QStringLiteral("on_filename=\"timonium_05.xml\"")));
    QVERIFY(xml.contains(QStringLiteral("num_gatherers=\"5\"")));
    QVERIFY(xml.contains(QStringLiteral("<CORNER_VERTS num=\"90\"")));   // size-5 template
}

void TestMapXmlWriter::injectReplacesSections()
{
    const QString existing = QStringLiteral(
        "<MAP map_xs=\"64\" map_ys=\"64\">\n"
        "  <SOME_OTHER_STUFF keep=\"me\"/>\n"
        "  <CASTMEMBERS>\n"
        "    <CASTMEMBER type=\"Group\" name=\"Mixed Groups\">\n"
        "      <CASTMEMBER type=\"MixedGroup\" name=\"OldGroup\">\n"
        "        <CAST_LANDSCAPES/>\n"
        "      </CASTMEMBER>\n"
        "    </CASTMEMBER>\n"
        "  </CASTMEMBERS>\n"
        "  <STARTS random=\"0\"/>\n"
        "  <FCOORDS_SEEN_BY_LEADER/>\n"
        "  <PLACEMENT_RULES run_rules=\"1\">\n"
        "    <OLD_RULE/>\n"
        "  </PLACEMENT_RULES>\n"
        "</MAP>\n");

    MapProject project;
    project.setMapSize(64);
    project.addBuilding(QPoint(3, 3), QStringLiteral("Camp"), 0);
    project.addStartPoint(QPoint(9, 9), 1);

    bool ok = false;
    const QString result = MapXmlWriter::injectIntoMap(existing, project, &ok);

    QVERIFY(ok);
    QVERIFY(result.contains(QStringLiteral("<SOME_OTHER_STUFF keep=\"me\"/>")));  // untouched
    QVERIFY(!result.contains(QStringLiteral("OldGroup")));
    QVERIFY(!result.contains(QStringLiteral("<OLD_RULE/>")));
    QVERIFY(result.contains(QStringLiteral("type=\"build\"")));
    QVERIFY(result.contains(QStringLiteral("<START x=\"9\" y=\"9\"")));
    QVERIFY(result.contains(QStringLiteral("Goody Boxes 100x6")));
    QCOMPARE(result.count(QStringLiteral("</MAP>")), 1);
}

QTEST_MAIN(TestMapXmlWriter)
#include "tst_mapxmlwriter.moc"
