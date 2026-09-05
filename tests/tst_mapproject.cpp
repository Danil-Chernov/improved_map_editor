/**
 * @file tst_mapproject.cpp
 * @brief Unit tests for MapProject mutations (buildings, groups, start points).
 */

#include <QtTest/QtTest>

#include "core/mapproject.h"

/**
 * @brief Test fixture for MapProject.
 */
class TestMapProject : public QObject
{
    Q_OBJECT

private slots:
    /** @brief A plain placement creates one standalone building. */
    void addBuildingStandalone();

    /** @brief Mirror symmetry places a linked group in one call. */
    void addBuildingWithSymmetryGroups();

    /** @brief Moving a grouped building shifts every member by the same delta. */
    void moveKeepsGroupRigid();

    /** @brief A move that pushes any group member off-grid is rejected whole. */
    void moveRejectedWhenGroupLeavesGrid();

    /** @brief Removing one grouped building removes the whole group. */
    void removeBuildingDropsGroup();

    /** @brief Start points stop being added at the hard cap. */
    void startPointsRespectCap();
};

void TestMapProject::addBuildingStandalone()
{
    MapProject project;
    project.setMapSize(64);

    const QVector<int> ids = project.addBuilding(QPoint(10, 10), QStringLiteral("Camp"), 0);
    QCOMPARE(ids.size(), 1);
    QCOMPARE(project.buildings().size(), 1);
    QCOMPARE(project.buildings().first().symmetryGroupId, -1);
}

void TestMapProject::addBuildingWithSymmetryGroups()
{
    MapProject project;
    project.setMapSize(64);

    SymmetryModel symmetry;
    symmetry.mirrorX = true;
    project.setSymmetry(symmetry);

    const QVector<int> ids = project.addBuilding(QPoint(10, 20), QStringLiteral("Camp"), 0);
    QCOMPARE(ids.size(), 2);

    const int groupId = project.building(ids.at(0))->symmetryGroupId;
    QVERIFY(groupId >= 0);
    QCOMPARE(project.building(ids.at(1))->symmetryGroupId, groupId);
}

void TestMapProject::moveKeepsGroupRigid()
{
    MapProject project;
    project.setMapSize(64);

    SymmetryModel symmetry;
    symmetry.mirrorX = true;
    project.setSymmetry(symmetry);

    const QVector<int> ids = project.addBuilding(QPoint(10, 20), QStringLiteral("Camp"), 0);
    const QPoint otherBefore = project.building(ids.at(1))->cell;

    QVERIFY(project.moveBuilding(ids.at(0), QPoint(12, 25)));

    QCOMPARE(project.building(ids.at(0))->cell, QPoint(12, 25));
    QCOMPARE(project.building(ids.at(1))->cell, otherBefore + QPoint(2, 5));
}

void TestMapProject::moveRejectedWhenGroupLeavesGrid()
{
    MapProject project;
    project.setMapSize(64);

    SymmetryModel symmetry;
    symmetry.mirrorX = true;
    project.setSymmetry(symmetry);

    const QVector<int> ids = project.addBuilding(QPoint(10, 20), QStringLiteral("Camp"), 0);
    const QPoint movedBefore = project.building(ids.at(0))->cell;   // (10, 20)
    const QPoint otherBefore = project.building(ids.at(1))->cell;   // (54, 20)

    // Delta (+11, 0) keeps the clicked point in bounds but pushes its mirror
    // copy from x=54 to x=65, past the grid edge, so the whole move is rejected.
    QVERIFY(!project.moveBuilding(ids.at(0), QPoint(21, 20)));
    QCOMPARE(project.building(ids.at(0))->cell, movedBefore);
    QCOMPARE(project.building(ids.at(1))->cell, otherBefore);
}

void TestMapProject::removeBuildingDropsGroup()
{
    MapProject project;
    project.setMapSize(64);

    SymmetryModel symmetry;
    symmetry.mirrorX = true;
    symmetry.mirrorY = true;
    project.setSymmetry(symmetry);

    const QVector<int> ids = project.addBuilding(QPoint(10, 20), QStringLiteral("Camp"), 0);
    QVERIFY(ids.size() > 1);

    QVERIFY(project.removeBuilding(ids.at(1)));
    QCOMPARE(project.buildings().size(), 0);
}

void TestMapProject::startPointsRespectCap()
{
    MapProject project;
    project.setMapSize(64);

    for (int i = 0; i < MapProject::kMaxStartPoints + 3; ++i) {
        project.addStartPoint(QPoint(i, 0), 0);
    }

    QCOMPARE(project.startPoints().size(), MapProject::kMaxStartPoints);
}

QTEST_MAIN(TestMapProject)
#include "tst_mapproject.moc"
