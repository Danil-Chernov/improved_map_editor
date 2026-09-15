/**
 * @file tst_terrainheightfield.cpp
 * @brief Unit tests for TerrainHeightField and TgaWriter.
 */

#include <QtTest/QtTest>

#include <cmath>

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

    /**
     * @brief A desert_ridge layer adds real relief — its height spread clearly
     *        exceeds a plain layer of the same target height (guards against the
     *        dune noise collapsing to a negligible amplitude).
     */
    void desertRidgeHasRelief();

    /**
     * @brief The boundary between two same-style layers of very different
     *        height is rugged, not a smooth ramp (guards the slope/relief
     *        ridge noise from collapsing — the ridge and relief envelope are
     *        each independently peak-normalised, so gating one by the other
     *        before re-peaking is what keeps the boundary textured).
     */
    void layerBoundaryIsRugged();

    /**
     * @brief A boundary ridge may crest a little above the taller layer, but
     *        must not spike far past it — the transition should still read as
     *        climbing into the upper layer.
     */
    void layerBoundaryDoesNotOvershoot();

    /**
     * @brief No single adjacent-pixel step anywhere is a cliff. Guards the
     *        boundary-ridge ceiling: it used to switch, at a hard 2%-weight
     *        cutoff, between "the taller layer's height" and "no cap" — a
     *        real step in the ceiling (and hence in the final height)
     *        wherever a fading layer's relief contribution was still
     *        nonzero past that cutoff. The fix makes the ceiling a
     *        threshold-free ratio that fades together with relief itself.
     */
    void noSinglePixelCliff();
};

namespace {

/** @brief Population standard deviation of a centred square window of an image. */
double windowStdDev(const QImage &image, int frac)
{
    const int lo = image.width() / frac;
    const int hi = image.width() - lo;
    double sum = 0.0;
    double sumSq = 0.0;
    int count = 0;
    for (int y = lo; y < hi; y += 3) {
        const uchar *row = image.constScanLine(y);
        for (int x = lo; x < hi; x += 3) {
            sum += row[x];
            sumSq += double(row[x]) * row[x];
            ++count;
        }
    }
    const double mean = sum / count;
    return std::sqrt(sumSq / count - mean * mean);
}

QImage renderStyle(const QString &style, double angle)
{
    TerrainModel terrain;
    terrain.setLayerHeight(0, 0.5);
    terrain.setLayerStyle(0, style);
    terrain.setLayerRidgeAngle(0, angle);
    terrain.brushLayer(0, QPointF(128, 128), 170, false, false, false);
    return TerrainHeightField::generate(terrain, 48);
}

/** @brief Standard deviation over an x-band of an image, full height. */
double columnStdDev(const QImage &image, double xFrac0, double xFrac1)
{
    const int x0 = int(xFrac0 * image.width());
    const int x1 = int(xFrac1 * image.width());
    double sum = 0.0, sumSq = 0.0;
    int count = 0;
    for (int y = image.height() / 4; y < image.height() * 3 / 4; y += 2) {
        const uchar *row = image.constScanLine(y);
        for (int x = x0; x < x1; x += 2) {
            sum += row[x];
            sumSq += double(row[x]) * row[x];
            ++count;
        }
    }
    const double mean = sum / count;
    return std::sqrt(std::max(0.0, sumSq / count - mean * mean));
}

}  // namespace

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

void TestTerrainHeightField::desertRidgeHasRelief()
{
    const double plainSpread = windowStdDev(renderStyle(QStringLiteral("plain"), 0.0), 4);
    const double duneSpread = windowStdDev(renderStyle(QStringLiteral("desert_ridge"), 30.0), 4);

    QVERIFY2(duneSpread > plainSpread * 1.5,
             qPrintable(QStringLiteral("plain %1 vs desert_ridge %2")
                            .arg(plainSpread)
                            .arg(duneSpread)));
}

void TestTerrainHeightField::layerBoundaryIsRugged()
{
    TerrainModel terrain;
    terrain.setLayerHeight(0, 0.15);
    terrain.setLayerStyle(0, QStringLiteral("plain"));
    const int hi = terrain.addLayer();
    terrain.setLayerStyle(hi, QStringLiteral("plain"));
    terrain.setLayerHeight(hi, 0.85);

    // Two overlapping discs sharing a boundary band around minimap x ~ 60-105.
    terrain.setCurrentLayer(0);
    terrain.brushLayer(0, QPointF(90, 128), 90, false, false, false);
    terrain.brushLayer(hi, QPointF(170, 128), 90, false, false, false);

    const QImage image = TerrainHeightField::generate(terrain, 64);

    const double interiorSd = columnStdDev(image, 0.02, 0.18);   // inside the low layer
    const double borderSd = columnStdDev(image, 0.27, 0.38);     // the shared boundary

    QVERIFY2(borderSd > interiorSd * 3.0,
             qPrintable(QStringLiteral("interior sd %1 vs border sd %2")
                            .arg(interiorSd / 255.0)
                            .arg(borderSd / 255.0)));
}

void TestTerrainHeightField::layerBoundaryDoesNotOvershoot()
{
    TerrainModel terrain;
    terrain.setLayerHeight(0, 0.2);
    terrain.setLayerStyle(0, QStringLiteral("plain"));
    const int hi = terrain.addLayer();
    terrain.setLayerStyle(hi, QStringLiteral("plain"));
    terrain.setLayerHeight(hi, 0.8);

    terrain.setCurrentLayer(0);
    terrain.brushLayer(0, QPointF(90, 128), 90, false, false, false);
    terrain.brushLayer(hi, QPointF(170, 128), 90, false, false, false);

    const QImage image = TerrainHeightField::generate(terrain, 64);

    int maxV = 0;
    for (int y = 0; y < image.height(); y += 2) {
        const uchar *row = image.constScanLine(y);
        for (int x = 0; x < image.width(); x += 2) {
            maxV = std::max(maxV, int(row[x]));
        }
    }
    const double peak = maxV / 255.0;
    // 0.8 layer height + the 0.10 boundary-overshoot allowance, plus a little
    // slack for the final light blur and the working-res -> export upscale.
    QVERIFY2(peak < 0.94, qPrintable(QStringLiteral("peak height %1").arg(peak)));
}

void TestTerrainHeightField::noSinglePixelCliff()
{
    TerrainModel terrain;
    terrain.setLayerHeight(0, 0.15);
    terrain.setLayerStyle(0, QStringLiteral("plain"));
    const int hi = terrain.addLayer();
    terrain.setLayerStyle(hi, QStringLiteral("plain"));
    terrain.setLayerHeight(hi, 0.85);

    terrain.setCurrentLayer(0);
    terrain.brushLayer(0, QPointF(90, 128), 90, false, false, false);
    terrain.brushLayer(hi, QPointF(170, 128), 90, false, false, false);

    const QImage image = TerrainHeightField::generate(terrain, 64);

    int maxStep = 0;
    int atX = -1, atY = -1;
    for (int y = 0; y < image.height(); ++y) {
        const uchar *row = image.constScanLine(y);
        const uchar *prevRow = y > 0 ? image.constScanLine(y - 1) : nullptr;
        for (int x = 1; x < image.width(); ++x) {
            const int dh = qAbs(int(row[x]) - int(row[x - 1]));
            if (dh > maxStep) {
                maxStep = dh;
                atX = x;
                atY = y;
            }
            if (prevRow) {
                const int dv = qAbs(int(row[x]) - int(prevRow[x]));
                if (dv > maxStep) {
                    maxStep = dv;
                    atX = x;
                    atY = y;
                }
            }
        }
    }
    // A smooth Gaussian-blurred boundary or ridge texture never takes more
    // than a few grey levels between adjacent pixels; the bug this guards
    // produced single-pixel steps of ~70-plus (a ~28% jump) at the outer
    // edge of a painted area.
    QVERIFY2(maxStep < 25, qPrintable(QStringLiteral("max adjacent-pixel step %1 at (%2, %3)")
                                          .arg(maxStep)
                                          .arg(atX)
                                          .arg(atY)));
}

QTEST_MAIN(TestTerrainHeightField)
#include "tst_terrainheightfield.moc"
