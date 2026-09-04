/**
 * @file tst_symmetrymodel.cpp
 * @brief Unit tests for SymmetryModel::expand.
 */

#include <QtTest/QtTest>

#include "core/symmetrymodel.h"

/**
 * @brief Test fixture for the symmetry expansion rules.
 */
class TestSymmetryModel : public QObject
{
    Q_OBJECT

private slots:
    /** @brief With no transforms active only the origin is returned. */
    void identity();

    /** @brief A vertical mirror adds the horizontally opposite cell. */
    void mirrorXAddsOpposite();

    /** @brief Step mode applies enabled axes to a single extra copy. */
    void stepModeChainsAxes();

    /** @brief Rotational symmetry yields playerCount distinct cells. */
    void rotationalYieldsAllSectors();

    /** @brief Copies that collapse onto the origin are de-duplicated. */
    void centreCellHasNoCopies();
};

void TestSymmetryModel::identity()
{
    SymmetryModel sym;
    const QVector<QPoint> out = sym.expand(QPoint(10, 20), 128);
    QCOMPARE(out.size(), 1);
    QCOMPARE(out.first(), QPoint(10, 20));
}

void TestSymmetryModel::mirrorXAddsOpposite()
{
    SymmetryModel sym;
    sym.mirrorX = true;
    const QVector<QPoint> out = sym.expand(QPoint(32, 40), 128);
    QCOMPARE(out.size(), 2);
    QVERIFY(out.contains(QPoint(32, 40)));
    QVERIFY(out.contains(QPoint(96, 40)));
}

void TestSymmetryModel::stepModeChainsAxes()
{
    SymmetryModel sym;
    sym.mirrorX = true;
    sym.mirrorY = true;
    sym.stepMode = true;
    const QVector<QPoint> out = sym.expand(QPoint(32, 40), 128);
    QCOMPARE(out.size(), 2);
    QVERIFY(out.contains(QPoint(32, 40)));
    QVERIFY(out.contains(QPoint(96, 88)));
}

void TestSymmetryModel::rotationalYieldsAllSectors()
{
    SymmetryModel sym;
    sym.rotational = true;
    sym.playerCount = 4;
    const QVector<QPoint> out = sym.expand(QPoint(32, 32), 128);
    QCOMPARE(out.size(), 4);
    QVERIFY(out.contains(QPoint(32, 32)));
    QVERIFY(out.contains(QPoint(96, 32)));
    QVERIFY(out.contains(QPoint(96, 96)));
    QVERIFY(out.contains(QPoint(32, 96)));
}

void TestSymmetryModel::centreCellHasNoCopies()
{
    SymmetryModel sym;
    sym.mirrorX = true;
    sym.mirrorY = true;
    sym.rotational = true;
    sym.playerCount = 4;
    const QVector<QPoint> out = sym.expand(QPoint(64, 64), 128);
    QCOMPARE(out.size(), 1);
}

QTEST_MAIN(TestSymmetryModel)
#include "tst_symmetrymodel.moc"
