/**
 * @file tst_terrainminimap.cpp
 * @brief Unit tests for TerrainMinimap.
 */

#include <QtTest/QtTest>

#include <QColor>
#include <QImage>

#include "core/terrainminimap.h"
#include "core/terrainmodel.h"

/**
 * @brief Test fixture for the shared terrain-image compositing helpers.
 */
class TestTerrainMinimap : public QObject
{
    Q_OBJECT

private slots:
    /** @brief compose() returns a kMinimapSize square RGB image. */
    void composeShape();

    /** @brief A painted layer's colour shows through at its painted spot. */
    void composeShowsPaintedLayer();

    /**
     * @brief cropToPlayable() keeps only the centred playable fraction, on
     *        both a compose()d minimap and a differently-sized heightfield.
     */
    void cropKeepsPlayableFraction();
};

void TestTerrainMinimap::composeShape()
{
    TerrainModel terrain;
    const QImage minimap = TerrainMinimap::compose(terrain);
    QCOMPARE(minimap.size(), QSize(TerrainModel::kMinimapSize, TerrainModel::kMinimapSize));
    QVERIFY(!minimap.isNull());
}

void TestTerrainMinimap::composeShowsPaintedLayer()
{
    TerrainModel terrain;
    terrain.setLayerStyle(0, QStringLiteral("mountain"));
    terrain.brushLayer(0, QPointF(128, 128), 40, false, false, false);

    const QImage minimap = TerrainMinimap::compose(terrain);
    const QColor painted = minimap.pixelColor(128, 128);
    const QColor empty = minimap.pixelColor(5, 5);

    // The painted centre should differ clearly from the untouched background.
    const int diff = qAbs(painted.red() - empty.red()) + qAbs(painted.green() - empty.green())
                    + qAbs(painted.blue() - empty.blue());
    QVERIFY2(diff > 30, qPrintable(QStringLiteral("painted %1 vs empty %2")
                                       .arg(painted.name(), empty.name())));
}

void TestTerrainMinimap::cropKeepsPlayableFraction()
{
    const int mapSize = 64;
    const double span = mapSize + 2.0 * TerrainModel::kBorderCells;
    const double expectedFrac = mapSize / span;

    TerrainModel terrain;
    const QImage minimap = TerrainMinimap::compose(terrain);
    const QImage cropped = TerrainMinimap::cropToPlayable(minimap, mapSize);

    const int expectedSize = qRound(minimap.width() * expectedFrac);
    QVERIFY(qAbs(cropped.width() - expectedSize) <= 1);
    QCOMPARE(cropped.width(), cropped.height());

    // Also works on a differently-sized "heightfield" source image.
    QImage heightfield(1536, 1536, QImage::Format_Grayscale8);
    heightfield.fill(128);
    const QImage croppedHf = TerrainMinimap::cropToPlayable(heightfield, mapSize);
    const int expectedHfSize = qRound(1536 * expectedFrac);
    QVERIFY(qAbs(croppedHf.width() - expectedHfSize) <= 1);
}

QTEST_MAIN(TestTerrainMinimap)
#include "tst_terrainminimap.moc"
