/**
 * @file mapcanvas.cpp
 * @brief Implementation of MapCanvas.
 */

#include "mapcanvas.h"

#include <QBrush>
#include <QGraphicsScene>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QResizeEvent>

#include <cmath>

#include "mapmodel.h"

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

}  // namespace

MapCanvas::MapCanvas(QWidget *parent)
    : QGraphicsView(parent)
    , m_scene(new QGraphicsScene(this))
    , m_model(new MapModel(this))
    , m_currentColor(0)
    , m_cellPixels(kCellPixels)
{
    setScene(m_scene);
    setRenderHint(QPainter::Antialiasing, true);
    setDragMode(QGraphicsView::NoDrag);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    connect(m_model, &MapModel::changed, this, &MapCanvas::rebuildScene);

    rebuildScene();
}

MapModel *MapCanvas::model() const
{
    return m_model;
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

void MapCanvas::setMapSize(int size)
{
    m_model->setMapSize(size);
}

void MapCanvas::setCurrentColor(int index)
{
    m_currentColor = index;
}

void MapCanvas::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QGraphicsView::mousePressEvent(event);
        return;
    }

    const QPointF scenePos = mapToScene(event->pos());
    const int col = int(std::floor(scenePos.x() / m_cellPixels));
    const int row = int(std::floor(scenePos.y() / m_cellPixels));

    m_model->togglePoint(row, col, m_currentColor);
}

void MapCanvas::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    fitGrid();
}

void MapCanvas::rebuildScene()
{
    m_scene->clear();

    const int size = m_model->mapSize();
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

    const qreal dotMargin = m_cellPixels * 0.15;
    const qreal dotSize = m_cellPixels - 2.0 * dotMargin;

    const QVector<MapPoint> &points = m_model->points();
    for (int i = 0; i < points.size(); ++i) {
        const MapPoint &p = points.at(i);
        const qreal x = p.col * m_cellPixels + dotMargin;
        const qreal y = p.row * m_cellPixels + dotMargin;
        m_scene->addEllipse(x, y, dotSize, dotSize,
                            QPen(Qt::NoPen), QBrush(paletteColor(p.colorIndex)));
    }

    fitGrid();
}

void MapCanvas::fitGrid()
{
    if (m_scene->sceneRect().isEmpty()) {
        return;
    }

    fitInView(m_scene->sceneRect(), Qt::KeepAspectRatio);
}
