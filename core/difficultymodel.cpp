/**
 * @file difficultymodel.cpp
 * @brief Implementation of DifficultyModel.
 */

#include "difficultymodel.h"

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
