/**
 * @file difficultymodel.h
 * @brief Pools of guard-composition variants per difficulty level.
 */

#ifndef DIFFICULTYMODEL_H
#define DIFFICULTYMODEL_H

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QVector>

#include "defendervariant.h"

/**
 * @brief The Easy/Medium/Hard variant pools used by the auto-generator.
 *
 * Ported from the MATLAB `difficultyDefenders` cell array. Each of the three
 * levels owns an ordered list of DefenderVariant entries; other auto-generator
 * entities pick one variant per level by its stable id. Depends only on Qt
 * Core and is unit tested without a GUI.
 */
class DifficultyModel : public QObject
{
    Q_OBJECT

public:
    /** @brief Number of difficulty levels (Easy, Medium, Hard). */
    static constexpr int kLevelCount = 3;

    /**
     * @brief Constructs a model with three empty variant pools.
     * @param[in] parent Owning QObject, or nullptr.
     */
    explicit DifficultyModel(QObject *parent = nullptr);

    /**
     * @brief Game-facing name of a difficulty level.
     * @param[in] level Level index, 0-2.
     * @return "Easy", "Medium" or "Hard"; an empty string if out of range.
     */
    static QString levelName(int level);

    /**
     * @brief The variant pool for a level.
     * @param[in] level Level index, 0-2.
     * @return Reference to the pool, or a shared empty list if out of range.
     */
    const QVector<DefenderVariant> &variants(int level) const;

    /**
     * @brief Finds a variant by id within a level.
     * @param[in] level Level index, 0-2.
     * @param[in] variantId Identifier returned by addVariant().
     * @return Pointer to the variant, or nullptr when nothing matches.
     */
    const DefenderVariant *variant(int level, int variantId) const;

    /**
     * @brief Serialises the three pools to a JSON object.
     * @return A JSON object accepted by loadFrom().
     */
    QJsonObject toJson() const;

    /**
     * @brief Replaces the pools from a toJson() object.
     * @param[in] json The pools JSON; missing data yields empty pools.
     */
    void loadFrom(const QJsonObject &json);

public slots:
    /**
     * @brief Appends an empty variant to a level's pool.
     * @param[in] level Level index, 0-2.
     * @return The new variant's id, or 0 when @p level is out of range.
     */
    int addVariant(int level);

    /**
     * @brief Removes a variant from a level's pool.
     * @param[in] level Level index, 0-2.
     * @param[in] variantId Identifier of the variant to remove.
     * @return true if a variant was removed.
     */
    bool removeVariant(int level, int variantId);

    /**
     * @brief Replaces the guard list of a variant.
     * @param[in] level Level index, 0-2.
     * @param[in] variantId Identifier of the variant to update.
     * @param[in] defenders New guard list.
     * @return true if the variant was found and updated.
     */
    bool setVariantDefenders(int level, int variantId, const QVector<Defender> &defenders);

    /**
     * @brief Empties all three variant pools.
     */
    void clear();

signals:
    /**
     * @brief Emitted after any pool changes.
     */
    void changed();

private:
    QVector<DefenderVariant> m_pools[kLevelCount];
    int m_nextVariantId;
};

#endif // DIFFICULTYMODEL_H
