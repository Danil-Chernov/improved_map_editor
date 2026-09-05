/**
 * @file tst_difficultymodel.cpp
 * @brief Unit tests for DifficultyModel variant pools.
 */

#include <QtTest/QtTest>

#include "core/difficultymodel.h"

/**
 * @brief Test fixture for DifficultyModel.
 */
class TestDifficultyModel : public QObject
{
    Q_OBJECT

private slots:
    /** @brief A fresh model has three empty pools. */
    void startsEmpty();

    /** @brief Added variants get distinct, stable ids. */
    void addVariantAssignsStableIds();

    /** @brief Editing a variant by id updates only that variant. */
    void setVariantDefendersById();

    /** @brief Removing a variant leaves the others' ids untouched. */
    void removeVariantKeepsOtherIds();

    /** @brief An out-of-range level is rejected, not crashed on. */
    void rejectsBadLevel();
};

void TestDifficultyModel::startsEmpty()
{
    DifficultyModel model;
    for (int level = 0; level < DifficultyModel::kLevelCount; ++level) {
        QVERIFY(model.variants(level).isEmpty());
    }
}

void TestDifficultyModel::addVariantAssignsStableIds()
{
    DifficultyModel model;
    const int a = model.addVariant(0);
    const int b = model.addVariant(0);
    const int c = model.addVariant(1);

    QVERIFY(a > 0);
    QVERIFY(b > 0 && b != a);
    QVERIFY(c > 0 && c != a && c != b);
    QCOMPARE(model.variants(0).size(), 2);
    QCOMPARE(model.variants(1).size(), 1);
}

void TestDifficultyModel::setVariantDefendersById()
{
    DifficultyModel model;
    const int id = model.addVariant(2);

    const QVector<Defender> guards = { { 3, QStringLiteral("Barbarian") } };
    QVERIFY(model.setVariantDefenders(2, id, guards));

    const DefenderVariant *variant = model.variant(2, id);
    QVERIFY(variant != nullptr);
    QCOMPARE(variant->defenders.size(), 1);
    QCOMPARE(variant->defenders.first().count, 3);
}

void TestDifficultyModel::removeVariantKeepsOtherIds()
{
    DifficultyModel model;
    const int first = model.addVariant(0);
    const int second = model.addVariant(0);
    const int third = model.addVariant(0);

    QVERIFY(model.removeVariant(0, second));

    QCOMPARE(model.variants(0).size(), 2);
    QVERIFY(model.variant(0, first) != nullptr);
    QVERIFY(model.variant(0, third) != nullptr);
    QVERIFY(model.variant(0, second) == nullptr);
}

void TestDifficultyModel::rejectsBadLevel()
{
    DifficultyModel model;
    QCOMPARE(model.addVariant(-1), 0);
    QCOMPARE(model.addVariant(DifficultyModel::kLevelCount), 0);
    QVERIFY(model.variants(99).isEmpty());
}

QTEST_MAIN(TestDifficultyModel)
#include "tst_difficultymodel.moc"
