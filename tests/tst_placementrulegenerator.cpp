/**
 * @file tst_placementrulegenerator.cpp
 * @brief Unit tests for PlacementRuleGenerator.
 */

#include <QtTest/QtTest>

#include <algorithm>

#include "core/difficultymodel.h"
#include "core/mapproject.h"
#include "core/placementrulegenerator.h"

/**
 * @brief Test fixture for the placement-rule generator.
 */
class TestPlacementRuleGenerator : public QObject
{
    Q_OBJECT

private slots:
    /** @brief Nothing configured yields no rules or groups. */
    void emptyWhenNothingConfigured();

    /** @brief A guarded city yields Diff_* markers, a variant group and a rule. */
    void cityYieldsGroupsAndRule();

    /** @brief An unused-start choice yields a type-4 rule and a centre group. */
    void unusedStartYieldsRule();
};

void TestPlacementRuleGenerator::emptyWhenNothingConfigured()
{
    MapProject project;
    const PlacementRuleGenerator::Output out = PlacementRuleGenerator::generate(project);
    QVERIFY(out.rules.isEmpty());
    QVERIFY(out.groups.isEmpty());
}

void TestPlacementRuleGenerator::cityYieldsGroupsAndRule()
{
    MapProject project;
    project.setMapSize(64);

    const int variant = project.difficulty()->addVariant(0);   // Easy, variant #1
    project.difficulty()->setVariantDefenders(0, variant, { { 2, QStringLiteral("Default") } });

    const int cityId = project.addCity(QPoint(20, 20)).first();
    QVERIFY(project.setCityVariants(cityId, 0, { variant }));

    const PlacementRuleGenerator::Output out = PlacementRuleGenerator::generate(project);

    // Difficulty rule + the city rule.
    QVERIFY(std::any_of(out.rules.begin(), out.rules.end(),
                        [](const PlacementRule &r) { return r.name == QStringLiteral("Difficulty"); }));
    const auto cityRule = std::find_if(out.rules.begin(), out.rules.end(), [](const PlacementRule &r) {
        return r.name == QStringLiteral("City1_Easy_Rule");
    });
    QVERIFY(cityRule != out.rules.end());
    QCOMPARE(cityRule->dependant, QStringList{ QStringLiteral("Diff_Easy") });
    QCOMPARE(cityRule->exclusive,
             (QStringList{ QStringLiteral("Diff_Medium"), QStringLiteral("Diff_Hard") }));
    QCOMPARE(cityRule->mixedGroups.size(), 1);
    QCOMPARE(cityRule->mixedGroups.first().name, QStringLiteral("City1_Easy_V1"));

    // Diff_* markers + the variant group.
    QVERIFY(std::any_of(out.groups.begin(), out.groups.end(), [](const GeneratedGroup &g) {
        return g.name == QStringLiteral("Diff_Easy") && g.buildings.isEmpty();
    }));
    const auto variantGroup = std::find_if(out.groups.begin(), out.groups.end(),
                                           [](const GeneratedGroup &g) {
                                               return g.name == QStringLiteral("City1_Easy_V1");
                                           });
    QVERIFY(variantGroup != out.groups.end());
    QCOMPARE(variantGroup->buildings.size(), 1);
    QCOMPARE(variantGroup->buildings.first().type, QStringLiteral("SmallCity"));
    QCOMPARE(variantGroup->buildings.first().defenders.size(), 1);
}

void TestPlacementRuleGenerator::unusedStartYieldsRule()
{
    MapProject project;
    project.setMapSize(64);

    const int variant = project.difficulty()->addVariant(2);   // Hard
    project.difficulty()->setVariantDefenders(2, variant, { { 1, QStringLiteral("Barbarian") } });
    QVERIFY(project.setUnusedStartVariant(2, variant));

    const PlacementRuleGenerator::Output out = PlacementRuleGenerator::generate(project);

    const auto rule = std::find_if(out.rules.begin(), out.rules.end(), [](const PlacementRule &r) {
        return r.name == QStringLiteral("Unused_starts_Hard");
    });
    QVERIFY(rule != out.rules.end());
    QCOMPARE(rule->type, QStringLiteral("4"));
    QCOMPARE(rule->mixedGroups.first().name, QStringLiteral("Unused_start_Hard"));

    const auto group = std::find_if(out.groups.begin(), out.groups.end(), [](const GeneratedGroup &g) {
        return g.name == QStringLiteral("Unused_start_Hard");
    });
    QVERIFY(group != out.groups.end());
    QCOMPARE(group->buildings.size(), 1);
    QCOMPARE(group->buildings.first().cell, QPoint(32, 32));
}

QTEST_MAIN(TestPlacementRuleGenerator)
#include "tst_placementrulegenerator.moc"
