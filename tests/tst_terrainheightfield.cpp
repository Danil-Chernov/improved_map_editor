/**
 * @file tst_terrainheightfield.cpp
 * @brief Unit tests for TerrainHeightField and TgaWriter.
 */

#include <QtTest/QtTest>

#include <QByteArray>
#include <QFile>
#include <QImage>
#include <QTemporaryDir>

#include "core/terrainheightfield.h"
#include "core/terrainmodel.h"
#include "core/tgawriter.h"

/**
 * @brief Test fixture for the procedural heightfield and the Targa writer.
 */
class TestTerrainHeightField : public QObject
{
    Q_OBJECT

private slots:
    /** @brief rasterSizeFor() follows round(256 * (mapSize / 16 + 2)), capped. */
    void rasterSizeFormula();

    /** @brief generate() returns a square Grayscale8 image of the export size. */
    void generateShape();

    /** @brief A painted high layer lifts the mean height above a flat baseline. */
    void paintedLayerRaisesHeight();

    /** @brief write32() produces a readable 32-bit Targa of the right size. */
    void tgaRoundTrip();
};

void TestTerrainHeightField::rasterSizeFormula()
{
    QCOMPARE(TerrainHeightField::rasterSizeFor(16), 768);    // 256 * (1 + 2)
    QCOMPARE(TerrainHeightField::rasterSizeFor(64), 1536);   // 256 * (4 + 2)
    QCOMPARE(TerrainHeightField::rasterSizeFor(256), 4096);  // capped
}

void TestTerrainHeightField::generateShape()
{
    TerrainModel terrain;
    const QImage image = TerrainHeightField::generate(terrain, 32);
    const int expected = TerrainHeightField::rasterSizeFor(32);
    QCOMPARE(image.size(), QSize(expected, expected));
    QCOMPARE(image.format(), QImage::Format_Grayscale8);
    QVERIFY(!image.isNull());
}

void TestTerrainHeightField::paintedLayerRaisesHeight()
{
    TerrainModel terrain;
    terrain.setLayerHeight(0, 0.1);
    const int idx = terrain.addLayer();
    terrain.setLayerHeight(idx, 0.95);
    terrain.setLayerStyle(idx, QStringLiteral("plain"));
    // Cover most of the map with the tall layer.
    terrain.brushLayer(idx, QPointF(128, 128), 160, false, false, false);

    const QImage image = TerrainHeightField::generate(terrain, 32);

    qint64 sum = 0;
    qint64 count = 0;
    for (int y = 0; y < image.height(); y += 4) {
        const uchar *row = image.constScanLine(y);
        for (int x = 0; x < image.width(); x += 4) {
            sum += row[x];
            ++count;
        }
    }
    const double mean = double(sum) / double(count);
    QVERIFY2(mean > 128.0, qPrintable(QStringLiteral("mean height %1").arg(mean)));
}

void TestTerrainHeightField::tgaRoundTrip()
{
    QImage image(24, 16, QImage::Format_Grayscale8);
    image.fill(200);
    image.setPixel(3, 4, qRgb(10, 10, 10));

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("out.tga"));
    QVERIFY(TgaWriter::write32(path, image));

    // Parse the raw Targa rather than depending on the optional qtga plugin.
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray bytes = file.readAll();
    QCOMPARE(bytes.size(), 18 + 24 * 16 * 4);

    const auto u8 = [&](int i) { return static_cast<int>(static_cast<uchar>(bytes[i])); };
    QCOMPARE(u8(2), 2);                      // uncompressed true-colour
    QCOMPARE(u8(12) | (u8(13) << 8), 24);   // width
    QCOMPARE(u8(14) | (u8(15) << 8), 16);   // height
    QCOMPARE(u8(16), 32);                    // bpp

    // Row 0 of the file is the bottom row (y = 15); first pixel is BGRA of 200.
    const int base = 18;
    QCOMPARE(u8(base + 0), 200);   // B
    QCOMPARE(u8(base + 1), 200);   // G
    QCOMPARE(u8(base + 2), 200);   // R
    QCOMPARE(u8(base + 3), 255);   // A

    // The dark pixel at (3, 4) lands in file row (15 - 4) = 11.
    const int darkOffset = 18 + (11 * 24 + 3) * 4;
    QCOMPARE(u8(darkOffset + 0), 10);
    QCOMPARE(u8(darkOffset + 2), 10);
}

QTEST_MAIN(TestTerrainHeightField)
#include "tst_terrainheightfield.moc"
