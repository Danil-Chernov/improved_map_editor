/**
 * @file terraincanvas.cpp
 * @brief Implementation of TerrainCanvas.
 */

#include "terraincanvas.h"

#include <QBitmap>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QRegion>

#include "core/building.h"
#include "core/city.h"
#include "core/mapproject.h"
#include "core/startpoint.h"
#include "core/terrainmodel.h"
#include "core/terrainstylecatalog.h"

namespace {

/** @brief Full minimap raster edge, in pixels. */
constexpr int kMinimap = TerrainModel::kMinimapSize;

/**
 * @brief A clip region covering the non-zero pixels of a Grayscale8 mask.
 * @param[in] mask The mask image.
 * @return The region, in minimap pixels.
 */
QRegion maskRegion(const QImage &mask)
{
    return QRegion(QBitmap::fromImage(mask.convertToFormat(QImage::Format_Mono)));
}

}  // namespace

TerrainCanvas::TerrainCanvas(QWidget *parent)
    : QWidget(parent)
    , m_project(nullptr)
    , m_terrain(nullptr)
    , m_target(PaintTarget::Layer)
    , m_erase(false)
    , m_brushRadius(12)
    , m_symmetryX(false)
    , m_symmetryY(false)
{
    setMouseTracking(false);
    setMinimumSize(200, 200);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

QSize TerrainCanvas::sizeHint() const
{
    return QSize(640, 640);
}

void TerrainCanvas::setProject(MapProject *project)
{
    if (m_project == project) {
        return;
    }

    if (m_terrain != nullptr) {
        m_terrain->disconnect(this);
    }

    m_project = project;
    m_terrain = project != nullptr ? project->terrain() : nullptr;

    if (m_terrain != nullptr) {
        connect(m_terrain, &TerrainModel::changed, this, qOverload<>(&QWidget::update));
    }
    if (m_project != nullptr) {
        connect(m_project, &MapProject::changed, this, qOverload<>(&QWidget::update));
    }
    update();
}

void TerrainCanvas::setPaintTarget(PaintTarget target)
{
    m_target = target;
    update();
}

void TerrainCanvas::setErase(bool erase)
{
    m_erase = erase;
}

void TerrainCanvas::setBrushRadius(int radius)
{
    m_brushRadius = qMax(1, radius);
}

void TerrainCanvas::setSymmetryX(bool on)
{
    m_symmetryX = on;
}

void TerrainCanvas::setSymmetryY(bool on)
{
    m_symmetryY = on;
}

QRectF TerrainCanvas::fittedRect() const
{
    const qreal side = qMin(width(), height());
    return QRectF((width() - side) / 2.0, (height() - side) / 2.0, side, side);
}

QPointF TerrainCanvas::toMinimap(const QPointF &widgetPos) const
{
    const QRectF fit = fittedRect();
    if (fit.width() <= 0.0) {
        return QPointF();
    }
    return QPointF((widgetPos.x() - fit.left()) / fit.width() * kMinimap,
                   (widgetPos.y() - fit.top()) / fit.height() * kMinimap);
}

void TerrainCanvas::paintEvent(QPaintEvent *)
{
    QPainter widgetPainter(this);
    widgetPainter.fillRect(rect(), QColor(24, 24, 24));

    const QRectF fit = fittedRect();
    if (m_terrain == nullptr || fit.width() <= 0.0) {
        return;
    }

    // 1. Compose the minimap raster.
    QImage minimap(kMinimap, kMinimap, QImage::Format_RGB32);
    minimap.fill(QColor(38, 38, 38));
    {
        QPainter mp(&minimap);
        const QVector<TerrainLayer> &layers = m_terrain->layers();
        for (int i = 0; i < layers.size(); ++i) {
            const double alpha =
                (i == m_terrain->currentLayer() && m_target == PaintTarget::Layer) ? 1.0 : 0.4;
            mp.setOpacity(alpha);
            mp.setClipRegion(maskRegion(layers.at(i).mask));
            mp.fillRect(minimap.rect(), TerrainStyleCatalog::colorFor(layers.at(i).style));
            mp.setClipping(false);
        }

        const double passAlpha = m_target == PaintTarget::Pass ? 0.75 : 0.35;
        mp.setOpacity(passAlpha);
        mp.setClipRegion(maskRegion(m_terrain->passMask()));
        mp.fillRect(minimap.rect(), QColor(77, 179, 255));
        mp.setClipping(false);
        mp.setOpacity(1.0);
    }
    widgetPainter.drawImage(fit, minimap);

    // 2. Playable circle + border, in widget coordinates.
    const int mapSize = m_project != nullptr ? m_project->mapSize() : 64;
    const double span = mapSize + 2.0 * TerrainModel::kBorderCells;
    const double borderFrac = TerrainModel::kBorderCells / span;

    widgetPainter.setRenderHint(QPainter::Antialiasing, true);

    QPen borderPen(QColor(150, 150, 150));
    borderPen.setStyle(Qt::DashLine);
    widgetPainter.setPen(borderPen);
    widgetPainter.setBrush(Qt::NoBrush);
    const QRectF playable = fit.adjusted(fit.width() * borderFrac, fit.height() * borderFrac,
                                         -fit.width() * borderFrac, -fit.height() * borderFrac);
    widgetPainter.drawRect(playable);

    QPen circlePen(QColor(60, 90, 200));
    circlePen.setStyle(Qt::DashDotLine);
    circlePen.setWidthF(1.6);
    widgetPainter.setPen(circlePen);
    widgetPainter.drawEllipse(playable);

    // 3. Object-editor points, dim and inactive.
    if (m_project != nullptr) {
        auto toWidget = [&](const QPoint &cell) {
            const double fx = (TerrainModel::kBorderCells + cell.x()) / span;
            const double fy = (TerrainModel::kBorderCells + cell.y()) / span;
            return QPointF(fit.left() + fx * fit.width(), fit.top() + fy * fit.height());
        };

        widgetPainter.setPen(Qt::NoPen);
        widgetPainter.setBrush(QColor(200, 200, 200, 110));
        for (const Building &b : m_project->buildings()) {
            widgetPainter.drawEllipse(toWidget(b.cell), 2.4, 2.4);
        }
        widgetPainter.setBrush(QColor(120, 220, 140, 120));
        for (const StartPoint &sp : m_project->startPoints()) {
            widgetPainter.drawEllipse(toWidget(sp.cell), 2.6, 2.6);
        }
        widgetPainter.setBrush(QColor(150, 170, 235, 120));
        for (const City &c : m_project->cities()) {
            for (const QPoint &cell : c.cells) {
                widgetPainter.drawEllipse(toWidget(cell), 2.4, 2.4);
            }
        }
    }
}

void TerrainCanvas::paintAt(const QPointF &widgetPos)
{
    if (m_terrain == nullptr) {
        return;
    }

    const QPointF minimapPos = toMinimap(widgetPos);
    if (m_target == PaintTarget::Pass) {
        m_terrain->brushPass(minimapPos, m_brushRadius, m_erase, m_symmetryX, m_symmetryY);
    } else {
        m_terrain->brushLayer(m_terrain->currentLayer(), minimapPos, m_brushRadius, m_erase,
                              m_symmetryX, m_symmetryY);
    }
}

void TerrainCanvas::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        paintAt(event->position());
    } else {
        QWidget::mousePressEvent(event);
    }
}

void TerrainCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton) {
        paintAt(event->position());
    } else {
        QWidget::mouseMoveEvent(event);
    }
}
