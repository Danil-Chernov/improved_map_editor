/**
 * @file tst_mapproject.cpp
 * @brief Unit tests for MapProject mutations (buildings, groups, start points).
 */

#include <QtTest/QtTest>

#include <QJsonDocument>

#include "core/difficultymodel.h"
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

    /** @brief With no symmetry a click makes one single-point city. */
    void addCityWithoutSymmetry();

    /** @brief With symmetry a click makes one multi-point city. */
    void addCityGroupsUnderSymmetry();

    /** @brief Merging folds points into the first city and drops the rest. */
    void mergeCitiesCombinesPoints();

    /** @brief Guard variants are stored per level for a city. */
    void setCityVariantsPerLevel();

    /** @brief A building slot groups under symmetry like a city does. */
    void addBuildingSlotGroups();

    /** @brief Slot rotation types round-trip through the project. */
    void slotRotationTypesRoundTrip();

    /** @brief Custom building types are de-duplicated and trimmed. */
    void customBuildingTypesDedup();

    /** @brief Resource slot sizes are filtered, sorted and de-duplicated. */
    void resourceSlotSizesCleaned();

    /** @brief Unused-start guard variant is stored per level, 0 = none. */
    void unusedStartVariantPerLevel();

    /** @brief New buildings join the current mixed group; rename/remove cascade. */
    void mixedGroupsLifecycle();

    /** @brief Patches take the current group and size; group ops cascade. */
    void resourcePatchesLifecycle();

    /** @brief toJson()/loadFrom() round-trips the whole project. */
    void jsonRoundTrip();
};

void TestMapProject::addBuildingStandalone()
{
    MapProject project;
    project.setMapSize(64);

    const QVector<int> ids = project.addBuilding(QPoint(10, 10), QStringLiteral("Camp"), 2, {},
                                                QStringLiteral("Village 3"));
    QCOMPARE(ids.size(), 1);
    QCOMPARE(project.buildings().size(), 1);

    const Building &b = project.buildings().first();
    QCOMPARE(b.symmetryGroupId, -1);
    QCOMPARE(b.type, QStringLiteral("Camp"));
    QCOMPARE(b.colorIndex, 2);
    QCOMPARE(b.name, QStringLiteral("Village 3"));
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

void TestMapProject::addCityWithoutSymmetry()
{
    MapProject project;
    project.setMapSize(64);

    const QVector<int> ids = project.addCity(QPoint(10, 10));
    QCOMPARE(ids.size(), 1);
    QCOMPARE(project.cities().size(), 1);
    QCOMPARE(project.cities().first().cells.size(), 1);
}

void TestMapProject::addCityGroupsUnderSymmetry()
{
    MapProject project;
    project.setMapSize(64);

    SymmetryModel symmetry;
    symmetry.mirrorX = true;
    project.setSymmetry(symmetry);

    const QVector<int> ids = project.addCity(QPoint(10, 20));
    QCOMPARE(ids.size(), 1);
    QCOMPARE(project.cities().size(), 1);
    QCOMPARE(project.cities().first().cells.size(), 2);
}

void TestMapProject::mergeCitiesCombinesPoints()
{
    MapProject project;
    project.setMapSize(64);

    const int a = project.addCity(QPoint(10, 10)).first();
    const int b = project.addCity(QPoint(20, 20)).first();
    const int c = project.addCity(QPoint(10, 10)).first();  // duplicate cell

    QVERIFY(project.mergeCities({ a, b, c }));
    QCOMPARE(project.cities().size(), 1);
    QCOMPARE(project.cities().first().id, a);
    QCOMPARE(project.cities().first().cells.size(), 2);  // (10,10) deduped
}

void TestMapProject::setCityVariantsPerLevel()
{
    MapProject project;
    project.setMapSize(64);

    const int id = project.addCity(QPoint(30, 30)).first();

    QVERIFY(project.setCityVariants(id, 1, { 7, 9 }));
    QCOMPARE(project.city(id)->variantsByLevel.at(1).size(), 2);
    QCOMPARE(project.city(id)->variantsByLevel.at(0).size(), 0);
    QVERIFY(!project.setCityVariants(id, 5, { 1 }));
}

void TestMapProject::addBuildingSlotGroups()
{
    MapProject project;
    project.setMapSize(64);

    SymmetryModel symmetry;
    symmetry.mirrorY = true;
    project.setSymmetry(symmetry);

    const QVector<int> ids = project.addBuildingSlot(QPoint(20, 10));
    QCOMPARE(ids.size(), 1);
    QCOMPARE(project.buildingSlots().size(), 1);
    QCOMPARE(project.buildingSlots().first().cells.size(), 2);

    QVERIFY(project.setBuildingSlotVariants(ids.first(), 2, { 4 }));
    QCOMPARE(project.buildingSlot(ids.first())->variantsByLevel.at(2).size(), 1);
}

void TestMapProject::slotRotationTypesRoundTrip()
{
    MapProject project;
    const QStringList types = { QStringLiteral("Camp"), QStringLiteral("Cave") };
    project.setSlotRotationTypes(types);
    QCOMPARE(project.slotRotationTypes(), types);
}

void TestMapProject::customBuildingTypesDedup()
{
    MapProject project;
    project.addCustomBuildingType(QStringLiteral("  My Tower  "));
    project.addCustomBuildingType(QStringLiteral("My Tower"));
    project.addCustomBuildingType(QString());

    QCOMPARE(project.customBuildingTypes().size(), 1);
    QCOMPARE(project.customBuildingTypes().first(), QStringLiteral("My Tower"));
}

void TestMapProject::resourceSlotSizesCleaned()
{
    MapProject project;
    project.setMapSize(64);

    const int id = project.addResourceSlot(QPoint(15, 15)).first();

    // Out of range (2, 13), a duplicate (5) and unsorted input.
    QVERIFY(project.setResourceSlotSizes(id, { 5, 2, 12, 5, 13, 3 }));

    const QVector<int> got = project.resourceSlot(id)->sizes;
    QCOMPARE(got, QVector<int>({ 3, 5, 12 }));
}

void TestMapProject::unusedStartVariantPerLevel()
{
    MapProject project;

    QCOMPARE(project.unusedStartVariant(0), 0);
    QCOMPARE(project.unusedStartVariant(1), 0);

    QVERIFY(project.setUnusedStartVariant(1, 42));
    QCOMPARE(project.unusedStartVariant(1), 42);
    QCOMPARE(project.unusedStartVariant(0), 0);

    QVERIFY(project.setUnusedStartVariant(1, 0));
    QCOMPARE(project.unusedStartVariant(1), 0);

    QVERIFY(!project.setUnusedStartVariant(5, 1));
    QCOMPARE(project.unusedStartVariant(5), 0);
}

void TestMapProject::mixedGroupsLifecycle()
{
    MapProject project;
    project.setMapSize(64);

    const QString first = project.currentMixedGroup();
    const int b1 = project.addBuilding(QPoint(1, 1), QStringLiteral("Camp"), 0).first();
    QCOMPARE(project.building(b1)->mixedGroup, first);

    QVERIFY(project.createMixedGroup(QStringLiteral("Grp2")));
    QCOMPARE(project.currentMixedGroup(), QStringLiteral("Grp2"));
    const int b2 = project.addBuilding(QPoint(2, 2), QStringLiteral("Camp"), 0).first();
    QCOMPARE(project.building(b2)->mixedGroup, QStringLiteral("Grp2"));

    QVERIFY(project.renameMixedGroup(QStringLiteral("Grp2"), QStringLiteral("Renamed")));
    QCOMPARE(project.building(b2)->mixedGroup, QStringLiteral("Renamed"));
    QCOMPARE(project.currentMixedGroup(), QStringLiteral("Renamed"));

    QVERIFY(project.setBuildingMixedGroup(b2, first));
    QCOMPARE(project.building(b2)->mixedGroup, first);

    QVERIFY(project.removeMixedGroup(QStringLiteral("Renamed")));   // now empty
    QCOMPARE(project.mixedGroups().size(), 1);
    QVERIFY(!project.removeMixedGroup(first));                      // last one stays
    QCOMPARE(project.buildings().size(), 2);
}

void TestMapProject::resourcePatchesLifecycle()
{
    MapProject project;
    project.setMapSize(64);

    project.setCurrentResourceSize(7);
    const int p1 = project.addResourcePatch(QPoint(5, 5)).first();
    QCOMPARE(project.resourcePatch(p1)->size, 7);
    QCOMPARE(project.resourcePatch(p1)->gatherers, 7);
    QCOMPARE(project.resourcePatch(p1)->group, project.currentResourceGroup());

    project.setCurrentResourceSize(99);   // clamped
    QCOMPARE(project.currentResourceSize(), ResourcePatch::kMaxSize);

    QVERIFY(project.createResourceGroup(QStringLiteral("Gold")));
    const int p2 = project.addResourcePatch(QPoint(6, 6)).first();
    QCOMPARE(project.resourcePatch(p2)->group, QStringLiteral("Gold"));

    QVERIFY(project.renameResourceGroup(QStringLiteral("Gold"), QStringLiteral("Ore")));
    QCOMPARE(project.resourcePatch(p2)->group, QStringLiteral("Ore"));

    QVERIFY(project.removeResourceGroup(QStringLiteral("Ore")));
    QCOMPARE(project.resourcePatches().size(), 1);   // p2 gone with its group
    QVERIFY(!project.removeResourceGroup(project.currentResourceGroup()));
}

void TestMapProject::jsonRoundTrip()
{
    MapProject source;
    source.setMapSize(48);

    SymmetryModel sym;
    sym.mirrorX = true;
    sym.rotational = true;
    sym.playerCount = 4;
    source.setSymmetry(sym);

    source.addBuilding(QPoint(10, 12), QStringLiteral("Camp"), 3,
                       { { 2, QStringLiteral("Default") } }, QStringLiteral("Village 7"));
    source.addStartPoint(QPoint(5, 5), 2);
    source.createMixedGroup(QStringLiteral("Grp2"));

    const int variant = source.difficulty()->addVariant(0);
    source.difficulty()->setVariantDefenders(0, variant, { { 1, QStringLiteral("Barbarian") } });
    const int cityId = source.addCity(QPoint(20, 20)).first();
    source.setCityVariants(cityId, 0, { variant });

    source.setCurrentResourceSize(7);
    source.addResourcePatch(QPoint(30, 30));

    MapProject loaded;
    QVERIFY(loaded.loadFrom(source.toJson()));

    QCOMPARE(loaded.mapSize(), 48);
    QCOMPARE(loaded.symmetry().mirrorX, true);
    QCOMPARE(loaded.symmetry().playerCount, 4);
    QCOMPARE(loaded.buildings().size(), source.buildings().size());
    QCOMPARE(loaded.buildings().first().name, QStringLiteral("Village 7"));
    QCOMPARE(loaded.buildings().first().defenders.size(), 1);
    QCOMPARE(loaded.startPoints().size(), source.startPoints().size());
    QVERIFY(loaded.mixedGroups().contains(QStringLiteral("Grp2")));
    QCOMPARE(loaded.cities().size(), source.cities().size());
    QCOMPARE(loaded.city(loaded.cities().first().id)->variantsByLevel.at(0), QVector<int>{ variant });
    QCOMPARE(loaded.difficulty()->variants(0).size(), 1);
    QCOMPARE(loaded.resourcePatches().size(), source.resourcePatches().size());
    QCOMPARE(loaded.resourcePatches().first().size, 7);

    // A round-tripped project serialises to the same JSON again.
    QCOMPARE(QJsonDocument(loaded.toJson()), QJsonDocument(source.toJson()));
}

QTEST_MAIN(TestMapProject)
#include "tst_mapproject.moc"
