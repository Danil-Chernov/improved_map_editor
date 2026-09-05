/**
 * @file guardassigndialog.h
 * @brief Modal picker for an entity's guard variants across the three levels.
 */

#ifndef GUARDASSIGNDIALOG_H
#define GUARDASSIGNDIALOG_H

#include <QDialog>
#include <QVector>

class DifficultyModel;
class QListWidget;

QT_BEGIN_NAMESPACE
namespace Ui {
class GuardAssignDialog;
}
QT_END_NAMESPACE

/**
 * @brief Lets the user pick, per difficulty level, which DifficultyModel
 *        variants guard an entity (multi-select), and create new variants
 *        inline. Shared by cities and building slots.
 *
 * Ported from the MATLAB `assignCityDefenders` / `assignSlotDefenders` modals.
 */
class GuardAssignDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @brief Builds the dialog for one entity's assignment.
     * @param[in] title Window title (e.g. "Охрана города #3").
     * @param[in] difficulty Variant pools to choose from and add to; not owned.
     * @param[in] currentByLevel Currently assigned variant ids, indexed by
     *            level (0-2); shorter/longer input is tolerated.
     * @param[in] parent Parent widget, or nullptr.
     */
    GuardAssignDialog(const QString &title,
                      DifficultyModel *difficulty,
                      const QVector<QVector<int>> &currentByLevel,
                      QWidget *parent = nullptr);
    ~GuardAssignDialog() override;

    /**
     * @brief Variant ids selected for a level.
     * @param[in] level Difficulty level index, 0-2.
     * @return The selected ids, in list order.
     */
    QVector<int> selectedVariantIds(int level) const;

private:
    /**
     * @brief Repopulates one level's list, restoring the given selection.
     * @param[in] level Difficulty level index, 0-2.
     * @param[in] selectedIds Variant ids to re-select if still present.
     */
    void populateLevel(int level, const QVector<int> &selectedIds);

    /**
     * @brief Creates a variant for @p level via the defender editor and
     *        selects it, or discards it if the editor is cancelled.
     * @param[in] level Difficulty level index, 0-2.
     */
    void addVariant(int level);

    /**
     * @brief The list widget for a level.
     * @param[in] level Difficulty level index, 0-2.
     * @return The widget, or nullptr if out of range.
     */
    QListWidget *listForLevel(int level) const;

    Ui::GuardAssignDialog *ui;
    DifficultyModel *m_difficulty;
};

#endif // GUARDASSIGNDIALOG_H
