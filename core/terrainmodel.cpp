/**
 * @file terrainmodel.cpp
 * @brief Implementation of TerrainModel.
 */

#include "terrainmodel.h"

#include <algorithm>

#include <QBuffer>
#include <QByteArray>
#include <QJsonArray>
#include <QJsonValue>
#include <QPainter>

namespace {

double clamp01(double v)
{
    return std::max(0.0, std::min(1.0, v));
}

QImage maskFromBase64Png(const QString &base64)
{
    QImage image;
    image.loadFromData(QByteArray::fromBase64(base64.toLatin1()), "PNG");
    if (image.isNull() || image.width() != TerrainModel::kMinimapSize
        || image.height() != TerrainModel::kMinimapSize) {
        return QImage();
    }
    return image.convertToFormat(QImage::Format_Grayscale8);
}

QString maskToBase64Png(const QImage &mask)
{
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    mask.save(&buffer, "PNG");
    return QString::fromLatin1(bytes.toBase64());
}

}  // namespace

TerrainModel::TerrainModel(QObject *parent)
    : QObject(parent)
    , m_currentLayer(0)
    , m_passMask(makeMask())
{
    TerrainLayer first;
    first.name = QStringLiteral("Слой 1");
    first.mask = makeMask();
    m_layers.append(first);
}

QImage TerrainModel::makeMask()
{
    QImage image(kMinimapSize, kMinimapSize, QImage::Format_Grayscale8);
    image.fill(0);
    return image;
}

const QVector<TerrainLayer> &TerrainModel::layers() const
{
    return m_layers;
}

int TerrainModel::currentLayer() const
{
    return m_currentLayer;
}

const QImage &TerrainModel::passMask() const
{
    return m_passMask;
}

const TerrainGenerationParams &TerrainModel::params() const
{
    return m_params;
}

void TerrainModel::setCurrentLayer(int index)
{
    const int clamped = std::max(0, std::min(index, int(m_layers.size()) - 1));
    if (clamped != m_currentLayer) {
        m_currentLayer = clamped;
        emit changed();
    }
}

int TerrainModel::addLayer()
{
    TerrainLayer layer;
    layer.name = QStringLiteral("Слой %1").arg(m_layers.size() + 1);
    layer.mask = makeMask();
    m_layers.append(layer);
    m_currentLayer = m_layers.size() - 1;
    emit changed();
    return m_currentLayer;
}

bool TerrainModel::removeLayer(int index)
{
    if (m_layers.size() <= 1 || index < 0 || index >= m_layers.size()) {
        return false;
    }

    m_layers.removeAt(index);
    m_currentLayer = std::min(m_currentLayer, int(m_layers.size()) - 1);
    emit changed();
    return true;
}

void TerrainModel::setLayerHeight(int index, double height)
{
    if (index < 0 || index >= m_layers.size()) {
        return;
    }
    const double clamped = clamp01(height);
    if (!qFuzzyCompare(m_layers[index].height, clamped)) {
        m_layers[index].height = clamped;
        emit changed();
    }
}

void TerrainModel::setLayerStyle(int index, const QString &styleId)
{
    if (index < 0 || index >= m_layers.size() || m_layers.at(index).style == styleId) {
        return;
    }
    m_layers[index].style = styleId;
    emit changed();
}

void TerrainModel::setLayerAutoSigma(int index, bool automatic)
{
    if (index < 0 || index >= m_layers.size() || m_layers.at(index).autoSigma == automatic) {
        return;
    }
    m_layers[index].autoSigma = automatic;
    emit changed();
}

void TerrainModel::setLayerSigma(int index, double sigma)
{
    if (index < 0 || index >= m_layers.size()) {
        return;
    }
    const double clamped = std::max(0.0, sigma);
    if (!qFuzzyCompare(m_layers[index].sigma, clamped)) {
        m_layers[index].sigma = clamped;
        emit changed();
    }
}

void TerrainModel::setLayerRidgeAngle(int index, double degrees)
{
    if (index < 0 || index >= m_layers.size()) {
        return;
    }
    if (!qFuzzyCompare(m_layers[index].ridgeAngle, degrees)) {
        m_layers[index].ridgeAngle = degrees;
        emit changed();
    }
}

void TerrainModel::stamp(QImage &target, const QPointF &centre, double radius, bool paint,
                         bool symmetryX, bool symmetryY)
{
    QPainter painter(&target);
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setPen(Qt::NoPen);
    painter.setBrush(paint ? QColor(255, 255, 255) : QColor(0, 0, 0));

    const double mid = kMinimapSize;
    QVector<QPointF> centres{ centre };
    if (symmetryX) {
        centres.append(QPointF(mid - centre.x(), centre.y()));
    }
    if (symmetryY) {
        centres.append(QPointF(centre.x(), mid - centre.y()));
    }
    if (symmetryX && symmetryY) {
        centres.append(QPointF(mid - centre.x(), mid - centre.y()));
    }

    for (const QPointF &c : centres) {
        painter.drawEllipse(c, radius, radius);
    }
}

void TerrainModel::brushLayer(int index, const QPointF &centre, double radius, bool erase,
                              bool symmetryX, bool symmetryY)
{
    if (index < 0 || index >= m_layers.size()) {
        return;
    }

    stamp(m_layers[index].mask, centre, radius, !erase, symmetryX, symmetryY);

    if (!erase) {
        for (int i = 0; i < m_layers.size(); ++i) {
            if (i != index) {
                stamp(m_layers[i].mask, centre, radius, false, symmetryX, symmetryY);
            }
        }
    }
    emit changed();
}

void TerrainModel::brushPass(const QPointF &centre, double radius, bool erase, bool symmetryX,
                             bool symmetryY)
{
    stamp(m_passMask, centre, radius, !erase, symmetryX, symmetryY);
    emit changed();
}

void TerrainModel::clearLayers()
{
    for (TerrainLayer &layer : m_layers) {
        layer.mask.fill(0);
    }
    emit changed();
}

void TerrainModel::clearPass()
{
    m_passMask.fill(0);
    emit changed();
}

void TerrainModel::setParams(const TerrainGenerationParams &params)
{
    m_params = params;
    emit changed();
}

QJsonObject TerrainModel::toJson() const
{
    QJsonObject root;

    QJsonArray layers;
    for (const TerrainLayer &layer : m_layers) {
        layers.append(QJsonObject{
            { QStringLiteral("name"), layer.name },
            { QStringLiteral("height"), layer.height },
            { QStringLiteral("style"), layer.style },
            { QStringLiteral("autoSigma"), layer.autoSigma },
            { QStringLiteral("sigma"), layer.sigma },
            { QStringLiteral("ridgeAngle"), layer.ridgeAngle },
            { QStringLiteral("mask"), maskToBase64Png(layer.mask) },
        });
    }
    root[QStringLiteral("layers")] = layers;
    root[QStringLiteral("currentLayer")] = m_currentLayer;
    root[QStringLiteral("passMask")] = maskToBase64Png(m_passMask);

    root[QStringLiteral("params")] = QJsonObject{
        { QStringLiteral("baseSigma"), m_params.baseSigma },
        { QStringLiteral("slopeExpansionK"), m_params.slopeExpansionK },
        { QStringLiteral("ridgeStrength"), m_params.ridgeStrength },
        { QStringLiteral("maxHeight"), m_params.maxHeight },
        { QStringLiteral("wavyBorders"), m_params.wavyBorders },
        { QStringLiteral("globalNoise"), m_params.globalNoise },
    };

    return root;
}

void TerrainModel::loadFrom(const QJsonObject &json)
{
    m_layers.clear();
    for (const QJsonValue &v : json.value(QStringLiteral("layers")).toArray()) {
        const QJsonObject o = v.toObject();
        TerrainLayer layer;
        layer.name = o.value(QStringLiteral("name")).toString(QStringLiteral("Слой"));
        layer.height = clamp01(o.value(QStringLiteral("height")).toDouble(0.5));
        layer.style = o.value(QStringLiteral("style")).toString(QStringLiteral("plain"));
        layer.autoSigma = o.value(QStringLiteral("autoSigma")).toBool(true);
        layer.sigma = o.value(QStringLiteral("sigma")).toDouble(1.0);
        layer.ridgeAngle = o.value(QStringLiteral("ridgeAngle")).toDouble(0.0);
        layer.mask = maskFromBase64Png(o.value(QStringLiteral("mask")).toString());
        if (layer.mask.isNull()) {
            layer.mask = makeMask();
        }
        m_layers.append(layer);
    }
    if (m_layers.isEmpty()) {
        TerrainLayer first;
        first.name = QStringLiteral("Слой 1");
        first.mask = makeMask();
        m_layers.append(first);
    }
    m_currentLayer = std::max(
        0, std::min(json.value(QStringLiteral("currentLayer")).toInt(0), int(m_layers.size()) - 1));

    m_passMask = maskFromBase64Png(json.value(QStringLiteral("passMask")).toString());
    if (m_passMask.isNull()) {
        m_passMask = makeMask();
    }

    const QJsonObject p = json.value(QStringLiteral("params")).toObject();
    m_params.baseSigma = p.value(QStringLiteral("baseSigma")).toDouble(1.0);
    m_params.slopeExpansionK = p.value(QStringLiteral("slopeExpansionK")).toDouble(1.0);
    m_params.ridgeStrength = p.value(QStringLiteral("ridgeStrength")).toDouble(1.0);
    m_params.maxHeight = p.value(QStringLiteral("maxHeight")).toInt(8000);
    m_params.wavyBorders = p.value(QStringLiteral("wavyBorders")).toBool(true);
    m_params.globalNoise = p.value(QStringLiteral("globalNoise")).toBool(true);

    emit changed();
}
