/**
 * @file difficultymodel.cpp
 * @brief Implementation of DifficultyModel.
 */

#include "difficultymodel.h"

#include <algorithm>

#include <QJsonArray>
#include <QJsonValue>

DifficultyModel::DifficultyModel(QObject *parent)
    : QObject(parent)
    , m_nextVariantId(1)
{
}

QString DifficultyModel::levelName(int level)
{
    switch (level) {
    case 0:
        return QStringLiteral("Easy");
    case 1:
        return QStringLiteral("Medium");
    case 2:
        return QStringLiteral("Hard");
    default:
        return QString();
    }
}

const QVector<DefenderVariant> &DifficultyModel::variants(int level) const
{
    static const QVector<DefenderVariant> empty;
    if (level < 0 || level >= kLevelCount) {
        return empty;
    }
    return m_pools[level];
}

const DefenderVariant *DifficultyModel::variant(int level, int variantId) const
{
    if (level < 0 || level >= kLevelCount) {
        return nullptr;
    }

    for (const DefenderVariant &v : m_pools[level]) {
        if (v.id == variantId) {
            return &v;
        }
    }
    return nullptr;
}

int DifficultyModel::addVariant(int level)
{
    if (level < 0 || level >= kLevelCount) {
        return 0;
    }

    DefenderVariant variant;
    variant.id = m_nextVariantId++;
    m_pools[level].append(variant);

    emit changed();
    return variant.id;
}

bool DifficultyModel::removeVariant(int level, int variantId)
{
    if (level < 0 || level >= kLevelCount) {
        return false;
    }

    for (int i = 0; i < m_pools[level].size(); ++i) {
        if (m_pools[level].at(i).id == variantId) {
            m_pools[level].removeAt(i);
            emit changed();
            return true;
        }
    }
    return false;
}

bool DifficultyModel::setVariantDefenders(int level, int variantId,
                                          const QVector<Defender> &defenders)
{
    if (level < 0 || level >= kLevelCount) {
        return false;
    }

    for (DefenderVariant &v : m_pools[level]) {
        if (v.id == variantId) {
            v.defenders = defenders;
            emit changed();
            return true;
        }
    }
    return false;
}

void DifficultyModel::clear()
{
    bool any = false;
    for (int level = 0; level < kLevelCount; ++level) {
        if (!m_pools[level].isEmpty()) {
            m_pools[level].clear();
            any = true;
        }
    }

    if (any) {
        emit changed();
    }
}

QJsonObject DifficultyModel::toJson() const
{
    QJsonObject root;
    QJsonArray pools;
    for (int level = 0; level < kLevelCount; ++level) {
        QJsonArray levelArray;
        for (const DefenderVariant &v : m_pools[level]) {
            QJsonArray defenders;
            for (const Defender &d : v.defenders) {
                defenders.append(QJsonObject{ { QStringLiteral("count"), d.count },
                                              { QStringLiteral("unit"), d.unit } });
            }
            levelArray.append(QJsonObject{ { QStringLiteral("id"), v.id },
                                           { QStringLiteral("defenders"), defenders } });
        }
        pools.append(levelArray);
    }
    root[QStringLiteral("pools")] = pools;
    root[QStringLiteral("nextVariantId")] = m_nextVariantId;
    return root;
}

void DifficultyModel::loadFrom(const QJsonObject &json)
{
    const QJsonArray pools = json.value(QStringLiteral("pools")).toArray();
    int maxId = 0;
    for (int level = 0; level < kLevelCount; ++level) {
        m_pools[level].clear();
        if (level >= pools.size()) {
            continue;
        }
        for (const QJsonValue &v : pools.at(level).toArray()) {
            const QJsonObject o = v.toObject();
            DefenderVariant variant;
            variant.id = o.value(QStringLiteral("id")).toInt();
            for (const QJsonValue &dv : o.value(QStringLiteral("defenders")).toArray()) {
                const QJsonObject dobj = dv.toObject();
                variant.defenders.append(
                    { dobj.value(QStringLiteral("count")).toInt(1),
                      dobj.value(QStringLiteral("unit")).toString(QStringLiteral("Default")) });
            }
            maxId = std::max(maxId, variant.id);
            m_pools[level].append(variant);
        }
    }
    m_nextVariantId = json.value(QStringLiteral("nextVariantId")).toInt(maxId + 1);

    emit changed();
}
