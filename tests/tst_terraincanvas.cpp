/**
 * @file tst_terraincanvas.cpp
 * @brief Rendering regression tests for TerrainCanvas.
 */

#include <QtTest/QtTest>

#include <QColor>
#include <QImage>

#include "core/mapproject.h"
#include "core/terrainmodel.h"
#include "core/terrainstylecatalog.h"
#include "terraincanvas.h"

/**
 * @brief Test fixture for the terrain minimap widget.
 */
class TestTerrainCanvas : public QObject
{
    Q_OBJECT

private slots:
    /**
     * @brief A painted layer shows its own colour at the painted spot, and
     *        nothing at an unpainted spot (guards against the mask being used
     *        inverted).
     */
    void paintedSpotShowsLayerColour();

    /**
     * @brief Every object-editor placeable — building, start point, city,
     *        building slot, resource slot, resource patch — leaves a visible
     *        dim marker (guards against a type silently being left out of the
     *        "show objects as inactive markers" loop, as building/resource
     *        slots and patches originally were).
     */
    void everyObjectTypeIsMarked();
};

namespace {

/** @brief Maps a minimap coordinate (0..256) to the 400px render. */
QPoint toShot(int minimapX, int minimapY)
{
    // fittedRect() is the full 400x400 square, so the scale is 400/256.
    return QPoint(minimapX * 400 / TerrainModel::kMinimapSize,
                  minimapY * 400 / TerrainModel::kMinimapSize);
}

/** @brief Maps a grid cell (0..mapSize) to the 400px render, mirroring
 *  TerrainCanvas's own toWidget(): the terrain adds a kBorderCells ring
 *  around the playable mapSize x mapSize area the object grid covers. */
QPoint cellToShot(const QPoint &cell, int mapSize)
{
    const double span = mapSize + 2.0 * TerrainModel::kBorderCells;
    const double fx = (TerrainModel::kBorderCells + cell.x()) / span;
    const double fy = (TerrainModel::kBorderCells + cell.y()) / span;
    return QPoint(int(fx * 400.0), int(fy * 400.0));
}

}  // namespace

void TestTerrainCanvas::paintedSpotShowsLayerColour()
{
    MapProject project;
    project.setMapSize(64);
    TerrainModel *terrain = project.terrain();

    const int hill = terrain->addLayer();
    terrain->setLayerStyle(hill, QStringLiteral("mountain"));

    terrain->setCurrentLayer(0);
    terrain->brushLayer(0, QPointF(80, 80), 20, false, false, false);
    terrain->setCurrentLayer(hill);
    terrain->brushLayer(hill, QPointF(180, 180), 20, false, false, false);

    TerrainCanvas canvas;
    canvas.setProject(&project);
    canvas.resize(400, 400);

    QImage shot(400, 400, QImage::Format_ARGB32);
    shot.fill(Qt::black);
    canvas.render(&shot);

    const QColor mountain = TerrainStyleCatalog::colorFor(QStringLiteral("mountain"));

    const QColor atCurrentStroke = shot.pixelColor(toShot(180, 180));  // hill layer, painted
    const QColor atEmpty = shot.pixelColor(toShot(128, 40));           // nothing painted here

    auto near = [](const QColor &a, const QColor &b, int tol) {
        return qAbs(a.red() - b.red()) < tol && qAbs(a.green() - b.green()) < tol
            && qAbs(a.blue() - b.blue()) < tol;
    };

    // The current layer's painted spot shows that layer's colour...
    QVERIFY2(near(atCurrentStroke, mountain, 40), qPrintable(atCurrentStroke.name()));

    // ...while an unpainted spot does NOT (before the fix the mask was used
    // inverted, flooding the whole canvas with the layer colour and leaving a
    // hole at the stroke).
    QVERIFY2(!near(atEmpty, mountain, 40), qPrintable(atEmpty.name()));
    QVERIFY2(atEmpty.red() < 80 && atEmpty.green() < 80 && atEmpty.blue() < 80,
             qPrintable(atEmpty.name()));
}

void TestTerrainCanvas::everyObjectTypeIsMarked()
{
    MapProject project;
    project.setMapSize(64);

    project.addBuilding(QPoint(10, 10), QStringLiteral("SmallCity"), 0);
    project.addStartPoint(QPoint(54, 10), 0);
    project.addCity(QPoint(10, 54));
    project.addBuildingSlot(QPoint(54, 54));
    project.addResourceSlot(QPoint(32, 10));
    project.addResourcePatch(QPoint(32, 54));

    TerrainCanvas canvas;
    canvas.setProject(&project);
    canvas.resize(400, 400);

    QImage shot(400, 400, QImage::Format_ARGB32);
    shot.fill(Qt::black);
    canvas.render(&shot);

    const QPoint cells[] = { { 10, 10 }, { 54, 10 }, { 10, 54 }, { 54, 54 }, { 32, 10 }, { 32, 54 } };
    const char *names[] = { "building", "start point", "city",
                            "building slot", "resource slot", "resource patch" };

    for (int i = 0; i < 6; ++i) {
        const QPoint shotPos = cellToShot(cells[i], 64);
        const QColor colour = shot.pixelColor(shotPos);
        // The unpainted terrain background is a near-black grey (~24-38 per
        // channel); a marker's alpha-blended colour lifts at least one
        // channel well above that.
        const int brightest = qMax(colour.red(), qMax(colour.green(), colour.blue()));
        QVERIFY2(brightest > 70, qPrintable(QStringLiteral("%1 marker missing at %2,%3 (got %4)")
                                                .arg(names[i])
                                                .arg(shotPos.x())
                                                .arg(shotPos.y())
                                                .arg(colour.name())));
    }
}

QTEST_MAIN(TestTerrainCanvas)
#include "tst_terraincanvas.moc"
