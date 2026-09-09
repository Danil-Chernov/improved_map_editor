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
};

namespace {

/** @brief Maps a minimap coordinate (0..256) to the 400px render. */
QPoint toShot(int minimapX, int minimapY)
{
    // fittedRect() is the full 400x400 square, so the scale is 400/256.
    return QPoint(minimapX * 400 / TerrainModel::kMinimapSize,
                  minimapY * 400 / TerrainModel::kMinimapSize);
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

QTEST_MAIN(TestTerrainCanvas)
#include "tst_terraincanvas.moc"
