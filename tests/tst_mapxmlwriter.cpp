/**
 * @file tst_mapxmlwriter.cpp
 * @brief Unit tests for MapXmlWriter.
 */

#include <QtTest/QtTest>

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

QTEST_MAIN(TestMapXmlWriter)
#include "tst_mapxmlwriter.moc"
