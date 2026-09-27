/**
 * @file mapcanvas.cpp
 * @brief Implementation of MapCanvas.
 */

#include "mapcanvas.h"

#include <QBrush>
#include <QFontMetrics>
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPolygonF>
#include <QResizeEvent>
#include <QScrollBar>
#include <QTransform>
#include <QWheelEvent>
#include <QtMath>

#include "core/building.h"
#include "core/buildingslot.h"
#include "core/city.h"
#include "core/mapgeometry.h"
#include "core/mapproject.h"
#include "core/resourcepatch.h"
#include "core/resourceslot.h"
#include "core/startpoint.h"
#include "core/symmetrymodel.h"
#include "core/terrainminimap.h"
#include "core/terrainmodel.h"

namespace {

/** @brief Eight fixed colors mirroring the MATLAB editor palette. */
const QColor kPalette[] = {
    QColor(230,  30,  30),   // red
    QColor( 40, 180,  60),   // green
    QColor( 40,  90, 220),   // blue
    QColor(235, 200,  40),   // yellow
    QColor(210,  60, 200),   // magenta
    QColor( 40, 200, 210),   // cyan
    QColor(240, 140,  30),   // orange
    QColor(140,  60, 210),   // purple
};

/** @brief Number of entries in kPalette. */
const int kPaletteCount = int(sizeof(kPalette) / sizeof(kPalette[0]));

/** @brief Side length of one grid cell in scene units. */
const qreal kCellPixels = 24.0;

/** @brief Scale factor applied per wheel notch. */
const double kZoomStep = 1.15;

/** @brief Smallest allowed cumulative zoom factor. */
const double kMinZoom = 0.15;

/** @brief Largest allowed cumulative zoom factor. */
const double kMaxZoom = 12.0;

/** @brief Width in device pixels of the coordinate ruler strip. */
const int kRulerMargin = 18;

/** @brief Upper bound on how many tick labels are drawn per axis. */
const int kMaxTicks = 10;

/**
 * @brief Picks a round tick spacing that keeps the label count under kMaxTicks.
 * @param[in] mapSize Grid edge length in cells.
 * @return Spacing between consecutive tick marks, in cells.
 */
int tickStep(int mapSize)
{
    static const int candidates[] = { 1, 2, 4, 5, 8, 10, 16, 20, 25, 32, 40, 50, 64 };

    for (int step : candidates) {
        if (mapSize / step <= kMaxTicks) {
            return step;
        }
    }
    return 64;
}

}  // namespace

MapCanvas::MapCanvas(QWidget *parent)
    : QGraphicsView(parent)
    , m_scene(new QGraphicsScene(this))
    , m_project(nullptr)
    , m_terrain(nullptr)
    , m_showGeneratedTga(false)
    , m_mode(Mode::Place)
    , m_currentType(QStringLiteral("SmallCity"))
    , m_currentColor(0)
    , m_currentStartGroup(0)
    , m_selectedId(0)
    , m_moveSourceId(0)
    , m_cellPixels(kCellPixels)
    , m_manualNavigation(false)
    , m_panning(false)
{
    setScene(m_scene);
    setRenderHint(QPainter::Antialiasing, true);
    setDragMode(QGraphicsView::NoDrag);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setFocusPolicy(Qt::StrongFocus);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);

    // The coordinate ruler in paintEvent()/drawCoordinateRuler() repaints the
    // full viewport border every frame. QGraphicsView's default scroll
    // optimization blits existing pixels and only repaints the newly exposed
    // strip when panning, which would leave stale ruler digits smeared across
    // the view. Force a full repaint every time instead.
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);

    rebuildScene();
    fitGrid();
}

void MapCanvas::setProject(MapProject *project)
{
    if (m_project == project) {
        return;
    }

    if (m_project) {
        m_project->disconnect(this);
    }
    if (m_terrain) {
        m_terrain->disconnect(this);
    }

    m_project = project;
    m_terrain = project ? project->terrain() : nullptr;
    m_selectedId = 0;
    m_moveSourceId = 0;
    m_manualNavigation = false;

    if (m_project) {
        connect(m_project, &MapProject::changed, this, &MapCanvas::rebuildScene);
        connect(m_project, &MapProject::symmetryChanged, this, &MapCanvas::rebuildScene);
        connect(m_project, &MapProject::mapSizeChanged, this, &MapCanvas::handleMapSizeChanged);
        connect(m_project, &MapProject::heightfieldChanged, this, &MapCanvas::rebuildScene);
    }
    if (m_terrain) {
        connect(m_terrain, &TerrainModel::changed, this, &MapCanvas::rebuildScene);
    }

    rebuildScene();
    fitGrid();
}

QColor MapCanvas::paletteColor(int index)
{
    if (kPaletteCount == 0) {
        return QColor(Qt::black);
    }

    int wrapped = index % kPaletteCount;
    if (wrapped < 0) {
        wrapped += kPaletteCount;
    }

    return kPalette[wrapped];
}

void MapCanvas::setMode(Mode mode)
{
    if (m_mode == mode) {
        return;
    }

    m_mode = mode;
    m_moveSourceId = 0;
    rebuildScene();
}

void MapCanvas::setCurrentType(const QString &typeId)
{
    m_currentType = typeId;
}

void MapCanvas::setCurrentColor(int index)
{
    m_currentColor = index;
}

void MapCanvas::setCurrentDefenders(const QVector<Defender> &defenders)
{
    m_currentDefenders = defenders;
}

void MapCanvas::setCurrentName(const QString &name)
{
    m_currentName = name;
}

void MapCanvas::setCurrentStartGroup(int group)
{
    m_currentStartGroup = group;
}

void MapCanvas::setSelectedBuilding(int id)
{
    if (m_selectedId == id) {
        return;
    }

    m_selectedId = id;
    rebuildScene();
    emit selectionChanged(id);
}

void MapCanvas::beginMove(int id)
{
    setMode(Mode::Move);

    if (m_project && m_project->building(id) != nullptr) {
        m_moveSourceId = id;
        rebuildScene();
    }
}

void MapCanvas::cancelMove()
{
    if (m_moveSourceId != 0) {
        m_moveSourceId = 0;
        rebuildScene();
    }
}

void MapCanvas::setShowGeneratedTga(bool on)
{
    if (m_showGeneratedTga == on) {
        return;
    }
    m_showGeneratedTga = on;
    rebuildScene();
}

QPoint MapCanvas::cellAt(const QPoint &viewPos) const
{
    // Coordinates are lattice vertices (0..mapSize), so snap to the nearest
    // one, matching the MATLAB editor's round(clickX).
    const QPointF scenePos = mapToScene(viewPos);
    return QPoint(qRound(scenePos.x() / m_cellPixels),
                  qRound(scenePos.y() / m_cellPixels));
}

int MapCanvas::buildingIdAt(const QPoint &cell) const
{
    if (!m_project) {
        return 0;
    }

    for (const Building &b : m_project->buildings()) {
        if (b.cell == cell) {
            return b.id;
        }
    }
    return 0;
}

int MapCanvas::startPointIdAt(const QPoint &cell) const
{
    if (!m_project) {
        return 0;
    }

    for (const StartPoint &sp : m_project->startPoints()) {
        if (sp.cell == cell) {
            return sp.id;
        }
    }
    return 0;
}

int MapCanvas::cityIdAt(const QPoint &cell) const
{
    if (!m_project) {
        return 0;
    }

    for (const City &c : m_project->cities()) {
        if (c.cells.contains(cell)) {
            return c.id;
        }
    }
    return 0;
}

int MapCanvas::buildingSlotIdAt(const QPoint &cell) const
{
    if (!m_project) {
        return 0;
    }

    for (const BuildingSlot &s : m_project->buildingSlots()) {
        if (s.cells.contains(cell)) {
            return s.id;
        }
    }
    return 0;
}

int MapCanvas::resourceSlotIdAt(const QPoint &cell) const
{
    if (!m_project) {
        return 0;
    }

    for (const ResourceSlot &s : m_project->resourceSlots()) {
        if (s.cells.contains(cell)) {
            return s.id;
        }
    }
    return 0;
}

int MapCanvas::resourcePatchIdAt(const QPoint &cell) const
{
    if (!m_project) {
        return 0;
    }

    for (const ResourcePatch &p : m_project->resourcePatches()) {
        if (p.cell == cell) {
            return p.id;
        }
    }
    return 0;
}

void MapCanvas::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::MiddleButton) {
        m_panning = true;
        m_manualNavigation = true;
        m_lastPanPos = event->pos();
        setCursor(Qt::ClosedHandCursor);
        return;
    }

    if (!m_project) {
        QGraphicsView::mousePressEvent(event);
        return;
    }

    const QPoint cell = cellAt(event->pos());

    if (event->button() == Qt::RightButton) {
        if (m_mode == Mode::Move && m_moveSourceId != 0) {
            m_moveSourceId = 0;
            rebuildScene();
            return;
        }

        const int id = buildingIdAt(cell);
        if (id != 0) {
            if (id == m_selectedId) {
                m_selectedId = 0;
                emit selectionChanged(0);
            }
            m_project->removeBuilding(id);
            return;
        }

        const int startId = startPointIdAt(cell);
        if (startId != 0) {
            m_project->removeStartPoint(startId);
            return;
        }

        const int cityId = cityIdAt(cell);
        if (cityId != 0) {
            m_project->removeCity(cityId);
            return;
        }

        const int slotId = buildingSlotIdAt(cell);
        if (slotId != 0) {
            m_project->removeBuildingSlot(slotId);
            return;
        }

        const int resourceSlotId = resourceSlotIdAt(cell);
        if (resourceSlotId != 0) {
            m_project->removeResourceSlot(resourceSlotId);
            return;
        }

        const int resourcePatchId = resourcePatchIdAt(cell);
        if (resourcePatchId != 0) {
            m_project->removeResourcePatch(resourcePatchId);
        }
        return;
    }

    if (event->button() != Qt::LeftButton) {
        QGraphicsView::mousePressEvent(event);
        return;
    }

    switch (m_mode) {
    case Mode::Place:
        m_project->addBuilding(cell, m_currentType, m_currentColor, m_currentDefenders,
                               m_currentName);
        break;

    case Mode::Select:
        setSelectedBuilding(buildingIdAt(cell));
        break;

    case Mode::Move:
        if (m_moveSourceId == 0) {
            const int id = buildingIdAt(cell);
            if (id != 0) {
                m_moveSourceId = id;
                rebuildScene();
            }
        } else {
            // Clear the source before moving: MapProject::moveBuilding() emits
            // changed() synchronously, which would otherwise redraw the moved
            // building with the "picked up" highlight still showing.
            const int sourceId = m_moveSourceId;
            m_moveSourceId = 0;
            if (!m_project->moveBuilding(sourceId, cell)) {
                m_moveSourceId = sourceId;
            }
            rebuildScene();
        }
        break;

    case Mode::StartPoint:
        m_project->addStartPoint(cell, m_currentStartGroup);
        break;

    case Mode::City:
        m_project->addCity(cell);
        break;

    case Mode::BuildingSlot:
        m_project->addBuildingSlot(cell);
        break;

    case Mode::ResourceSlot:
        m_project->addResourceSlot(cell);
        break;

    case Mode::ResourcePatch:
        m_project->addResourcePatch(cell);
        break;
    }
}

void MapCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (m_panning) {
        const QPoint delta = event->pos() - m_lastPanPos;
        m_lastPanPos = event->pos();
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
        return;
    }

    QGraphicsView::mouseMoveEvent(event);
}

void MapCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::MiddleButton && m_panning) {
        m_panning = false;
        unsetCursor();
        return;
    }

    QGraphicsView::mouseReleaseEvent(event);
}

void MapCanvas::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape && m_moveSourceId != 0) {
        m_moveSourceId = 0;
        rebuildScene();
        return;
    }

    QGraphicsView::keyPressEvent(event);
}

void MapCanvas::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    if (!m_manualNavigation) {
        fitGrid();
    }
}

void MapCanvas::wheelEvent(QWheelEvent *event)
{
    if (event->angleDelta().y() == 0) {
        QGraphicsView::wheelEvent(event);
        return;
    }

    const double factor = event->angleDelta().y() > 0 ? kZoomStep : 1.0 / kZoomStep;
    const double newScale = transform().m11() * factor;

    if (newScale < kMinZoom || newScale > kMaxZoom) {
        return;
    }

    m_manualNavigation = true;
    scale(factor, factor);
}

void MapCanvas::handleMapSizeChanged()
{
    m_manualNavigation = false;
    fitGrid();
}

void MapCanvas::paintEvent(QPaintEvent *event)
{
    QGraphicsView::paintEvent(event);

    if (!m_project) {
        return;
    }

    QPainter painter(viewport());
    drawCoordinateRuler(painter);
}

void MapCanvas::drawCoordinateRuler(QPainter &painter)
{
    const int size = m_project->mapSize();
    const int step = tickStep(size);
    const QRect area = viewport()->rect();

    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.fillRect(QRect(area.left(), area.top(), area.width(), kRulerMargin),
                     QColor(255, 255, 255, 190));
    painter.fillRect(QRect(area.left(), area.top(), kRulerMargin, area.height()),
                     QColor(255, 255, 255, 190));

    painter.setPen(QColor(70, 70, 70));
    const QFontMetrics metrics = painter.fontMetrics();

    for (int v = 0; v <= size; v += step) {
        const int x = mapFromScene(QPointF(v * m_cellPixels, 0.0)).x();
        if (x < kRulerMargin || x > area.width()) {
            continue;
        }
        const QString label = QString::number(v);
        painter.drawText(x - metrics.horizontalAdvance(label) / 2, kRulerMargin - 4, label);
    }

    for (int v = 0; v <= size; v += step) {
        const int y = mapFromScene(QPointF(0.0, v * m_cellPixels)).y();
        if (y < kRulerMargin || y > area.height()) {
            continue;
        }
        const QString label = QString::number(v);
        painter.drawText(2, y + metrics.ascent() / 2, label);
    }
}

void MapCanvas::rebuildScene()
{
    m_scene->clear();
    addTerrainBackground();

    const int size = m_project ? m_project->mapSize() : MapGeometry::kMaxMapSize;
    const qreal extent = size * m_cellPixels;

    m_scene->setSceneRect(0.0, 0.0, extent, extent);

    QPen gridPen(QColor(200, 200, 200));
    gridPen.setCosmetic(true);

    for (int i = 0; i <= size; ++i) {
        const qreal offset = i * m_cellPixels;
        m_scene->addLine(offset, 0.0, offset, extent, gridPen);
        m_scene->addLine(0.0, offset, extent, offset, gridPen);
    }

    QPen borderPen(QColor(90, 90, 90));
    borderPen.setCosmetic(true);
    m_scene->addRect(0.0, 0.0, extent, extent, borderPen);

    // Inscribed circle: the game's playable area (radius mapSize / 2).
    QPen playablePen(QColor(60, 90, 200));
    playablePen.setCosmetic(true);
    playablePen.setStyle(Qt::DashDotLine);
    playablePen.setWidthF(1.6);
    m_scene->addEllipse(0.0, 0.0, extent, extent, playablePen, Qt::NoBrush);

    if (!m_project) {
        return;
    }

    const SymmetryModel &symmetry = m_project->symmetry();
    const qreal mid = extent / 2.0;

    // Permanent centre axes mark the map's origin for orientation even when no
    // symmetry is active. When the matching mirror axis is on, the same line
    // switches to the active-symmetry style instead of drawing a duplicate on
    // top of it (both sit at exactly mapSize / 2).
    QPen axisPen(QColor(150, 150, 150));
    axisPen.setCosmetic(true);
    axisPen.setStyle(Qt::DashDotLine);
    axisPen.setWidthF(1.2);

    QPen symmetryPen(QColor(120, 120, 220));
    symmetryPen.setCosmetic(true);
    symmetryPen.setStyle(Qt::DashLine);
    symmetryPen.setWidthF(1.8);

    m_scene->addLine(mid, 0.0, mid, extent, symmetry.mirrorX ? symmetryPen : axisPen);
    m_scene->addLine(0.0, mid, extent, mid, symmetry.mirrorY ? symmetryPen : axisPen);

    if (symmetry.mirrorDiag1) {
        m_scene->addLine(0.0, 0.0, extent, extent, symmetryPen);
    }
    if (symmetry.mirrorDiag2) {
        m_scene->addLine(0.0, extent, extent, 0.0, symmetryPen);
    }

    // Markers are centred on the lattice vertex (b.cell), not inside the cell
    // to its upper-right, so a mirror at mapSize - x lands symmetrically about
    // the centre axis.
    const qreal markerRadius = m_cellPixels * 0.35;

    QPen groupPen(QColor(60, 60, 60));
    groupPen.setCosmetic(true);

    QPen selectedPen(QColor(255, 255, 255));
    selectedPen.setWidth(2);
    selectedPen.setCosmetic(true);

    QPen moveSourcePen(QColor(255, 255, 255));
    moveSourcePen.setWidth(2);
    moveSourcePen.setCosmetic(true);
    moveSourcePen.setStyle(Qt::DashLine);

    for (const Building &b : m_project->buildings()) {
        const qreal cx = b.cell.x() * m_cellPixels;
        const qreal cy = b.cell.y() * m_cellPixels;

        QPen pen(Qt::NoPen);
        if (b.id == m_moveSourceId) {
            pen = moveSourcePen;
        } else if (b.id == m_selectedId) {
            pen = selectedPen;
        } else if (b.symmetryGroupId >= 0) {
            pen = groupPen;
        }

        m_scene->addEllipse(cx - markerRadius, cy - markerRadius,
                            markerRadius * 2.0, markerRadius * 2.0,
                            pen, QBrush(paletteColor(b.colorIndex)));
    }

    QPen startPen(QColor(20, 20, 20));
    startPen.setCosmetic(true);
    const QBrush startBrush(QColor(0, 190, 0));
    const qreal triangleRadius = m_cellPixels * 0.4;

    for (const StartPoint &sp : m_project->startPoints()) {
        const qreal cx = sp.cell.x() * m_cellPixels;
        const qreal cy = sp.cell.y() * m_cellPixels;

        QPolygonF triangle;
        triangle << QPointF(cx, cy - triangleRadius)
                 << QPointF(cx - triangleRadius, cy + triangleRadius)
                 << QPointF(cx + triangleRadius, cy + triangleRadius);

        m_scene->addPolygon(triangle, startPen, startBrush);
    }

    QPen cityPen(QColor(20, 20, 60));
    cityPen.setCosmetic(true);
    const QBrush cityBrush(QColor(150, 170, 235));
    const qreal citySide = m_cellPixels * 0.7;

    for (const City &c : m_project->cities()) {
        for (const QPoint &pt : c.cells) {
            const qreal cx = pt.x() * m_cellPixels;
            const qreal cy = pt.y() * m_cellPixels;
            m_scene->addRect(cx - citySide / 2.0, cy - citySide / 2.0, citySide, citySide,
                             cityPen, cityBrush);
        }
    }

    QPen slotPen(QColor(90, 20, 20));
    slotPen.setCosmetic(true);
    const QBrush slotBrush(QColor(235, 150, 150));
    const qreal slotRadius = m_cellPixels * 0.32;

    for (const BuildingSlot &s : m_project->buildingSlots()) {
        for (const QPoint &pt : s.cells) {
            const qreal cx = pt.x() * m_cellPixels;
            const qreal cy = pt.y() * m_cellPixels;

            QPolygonF downTriangle;
            downTriangle << QPointF(cx - slotRadius, cy - slotRadius)
                         << QPointF(cx + slotRadius, cy - slotRadius)
                         << QPointF(cx, cy + slotRadius);

            m_scene->addPolygon(downTriangle, slotPen, slotBrush);
        }
    }

    QPen resSlotPen(QColor(80, 65, 10));
    resSlotPen.setCosmetic(true);
    const QBrush resSlotBrush(QColor(230, 205, 90));
    const qreal resSlotRadius = m_cellPixels * 0.34;

    for (const ResourceSlot &s : m_project->resourceSlots()) {
        for (const QPoint &pt : s.cells) {
            const qreal cx = pt.x() * m_cellPixels;
            const qreal cy = pt.y() * m_cellPixels;

            QPolygonF diamond;
            diamond << QPointF(cx, cy - resSlotRadius) << QPointF(cx + resSlotRadius, cy)
                    << QPointF(cx, cy + resSlotRadius) << QPointF(cx - resSlotRadius, cy);

            m_scene->addPolygon(diamond, resSlotPen, resSlotBrush);
        }
    }

    QPen patchPen(QColor(70, 45, 0));
    patchPen.setCosmetic(true);
    patchPen.setWidthF(1.5);
    const QBrush patchBrush(QColor(245, 175, 20));
    const qreal patchRadius = m_cellPixels * 0.42;

    for (const ResourcePatch &p : m_project->resourcePatches()) {
        const qreal cx = p.cell.x() * m_cellPixels;
        const qreal cy = p.cell.y() * m_cellPixels;

        QPolygonF diamond;
        diamond << QPointF(cx, cy - patchRadius) << QPointF(cx + patchRadius, cy)
                << QPointF(cx, cy + patchRadius) << QPointF(cx - patchRadius, cy);

        m_scene->addPolygon(diamond, patchPen, patchBrush);
    }
}

void MapCanvas::addTerrainBackground()
{
    if (!m_project || !m_terrain) {
        return;
    }

    const int mapSize = m_project->mapSize();
    const qreal extent = mapSize * m_cellPixels;

    const bool useTga = m_showGeneratedTga && !m_project->lastHeightfield().isNull();
    const QImage terrainSpace = useTga
                                    ? m_project->lastHeightfield().convertToFormat(QImage::Format_RGB32)
                                    : TerrainMinimap::compose(*m_terrain);

    const QImage playable = TerrainMinimap::cropToPlayable(terrainSpace, mapSize);
    if (playable.width() <= 0 || playable.height() <= 0) {
        return;
    }

    const QPixmap pixmap = QPixmap::fromImage(playable);
    QGraphicsPixmapItem *item = m_scene->addPixmap(pixmap);
    item->setZValue(-1000.0);
    item->setOpacity(0.55);
    item->setTransform(
        QTransform::fromScale(extent / pixmap.width(), extent / pixmap.height()));
}

void MapCanvas::fitGrid()
{
    if (m_scene->sceneRect().isEmpty()) {
        return;
    }

    fitInView(m_scene->sceneRect(), Qt::KeepAspectRatio);
}
