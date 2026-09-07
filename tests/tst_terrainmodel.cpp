/**
 * @file tst_terrainmodel.cpp
 * @brief Unit tests for TerrainModel.
 */

#include <QtTest/QtTest>

#include "core/terrainmodel.h"

/**
 * @brief Test fixture for the terrain model.
 */
class TestTerrainModel : public QObject
{
    Q_OBJECT

private slots:
    /** @brief A fresh model has one plain layer and an empty passage mask. */
    void startsWithOneLayer();

    /** @brief Layers can be added and removed, never below one. */
    void layerCrud();

    /** @brief Painting a layer marks its mask and clears the others. */
    void brushIsExclusive();

    /** @brief toJson()/loadFrom() round-trips layers, masks and params. */
    void jsonRoundTrip();
};

void TestTerrainModel::startsWithOneLayer()
{
    TerrainModel model;
    QCOMPARE(model.layers().size(), 1);
    QCOMPARE(model.currentLayer(), 0);
    QCOMPARE(model.passMask().size(), QSize(TerrainModel::kMinimapSize, TerrainModel::kMinimapSize));
}

void TestTerrainModel::layerCrud()
{
    TerrainModel model;
    QCOMPARE(model.addLayer(), 1);
    QCOMPARE(model.addLayer(), 2);
    QCOMPARE(model.layers().size(), 3);

    QVERIFY(model.removeLayer(1));
    QCOMPARE(model.layers().size(), 2);

    QVERIFY(model.removeLayer(0));
    QVERIFY(!model.removeLayer(0));   // last layer stays
    QCOMPARE(model.layers().size(), 1);
}

void TestTerrainModel::brushIsExclusive()
{
    TerrainModel model;
    model.addLayer();   // now 2 layers, current = 1

    model.setCurrentLayer(0);
    model.brushLayer(0, QPointF(128, 128), 20, false, false, false);
    model.setCurrentLayer(1);
    model.brushLayer(1, QPointF(128, 128), 20, false, false, false);

    // The overlapping centre pixel now belongs to layer 1 only.
    QVERIFY(qGray(model.layers().at(1).mask.pixel(128, 128)) > 0);
    QCOMPARE(qGray(model.layers().at(0).mask.pixel(128, 128)), 0);
}

void TestTerrainModel::jsonRoundTrip()
{
    TerrainModel source;
    source.addLayer();
    source.setLayerStyle(1, QStringLiteral("mountain"));
    source.setLayerHeight(1, 0.8);
    source.setLayerAutoSigma(1, false);
    source.setLayerSigma(1, 3.5);
    source.brushLayer(1, QPointF(64, 64), 15, false, false, false);
    source.brushPass(QPointF(200, 200), 10, false, false, false);

    TerrainGenerationParams params = source.params();
    params.maxHeight = 5000;
    params.wavyBorders = false;
    source.setParams(params);

    TerrainModel loaded;
    loaded.loadFrom(source.toJson());

    QCOMPARE(loaded.layers().size(), 2);
    QCOMPARE(loaded.layers().at(1).style, QStringLiteral("mountain"));
    QCOMPARE(loaded.layers().at(1).height, 0.8);
    QCOMPARE(loaded.layers().at(1).autoSigma, false);
    QCOMPARE(loaded.layers().at(1).sigma, 3.5);
    QCOMPARE(loaded.params().maxHeight, 5000);
    QCOMPARE(loaded.params().wavyBorders, false);
    QVERIFY(qGray(loaded.layers().at(1).mask.pixel(64, 64)) > 0);
    QVERIFY(qGray(loaded.passMask().pixel(200, 200)) > 0);
}

QTEST_MAIN(TestTerrainModel)
#include "tst_terrainmodel.moc"
