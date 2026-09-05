/**
 * @file defendervariantdialog.h
 * @brief Modal editor for one guard composition (list of Defender entries).
 */

#ifndef DEFENDERVARIANTDIALOG_H
#define DEFENDERVARIANTDIALOG_H

#include <QDialog>
#include <QVector>

#include "core/defender.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class DefenderVariantDialog;
}
QT_END_NAMESPACE

/**
 * @brief Lets the user build a guard list by picking a unit type (or typing a
 *        custom one), a count, and adding it; existing entries can be removed.
 *
 * Used to edit a DifficultyModel variant, and later the guard lists assigned
 * to cities and slots.
 */
class DefenderVariantDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @brief Builds the dialog pre-filled with @p initial.
     * @param[in] initial Guard list to start from; may be empty.
     * @param[in] parent Parent widget, or nullptr.
     */
    explicit DefenderVariantDialog(const QVector<Defender> &initial, QWidget *parent = nullptr);
    ~DefenderVariantDialog() override;

    /**
     * @brief The edited guard list.
     * @return The current entries; meaningful after the dialog is accepted.
     */
    QVector<Defender> defenders() const;

private slots:
    /** @brief Appends an entry from the type/custom/count controls. */
    void on_btnAdd_clicked();

    /** @brief Removes the selected entry. */
    void on_btnRemove_clicked();

private:
    /** @brief Rewrites the list widget from m_defenders. */
    void refreshList();

    Ui::DefenderVariantDialog *ui;
    QVector<Defender> m_defenders;
};

#endif // DEFENDERVARIANTDIALOG_H
