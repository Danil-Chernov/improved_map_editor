/**
 * @file guardassigndialog.cpp
 * @brief Implementation of GuardAssignDialog.
 */

#include "guardassigndialog.h"
#include "ui_guardassigndialog.h"

#include <QListWidget>
#include <QPushButton>

#include "core/difficultymodel.h"
#include "defendervariantdialog.h"

GuardAssignDialog::GuardAssignDialog(const QString &title,
                                     DifficultyModel *difficulty,
                                     const QVector<QVector<int>> &currentByLevel,
                                     QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::GuardAssignDialog)
    , m_difficulty(difficulty)
{
    ui->setupUi(this);
    setWindowTitle(title);

    QPushButton *const addButtons[] = { ui->btnAddEasy, ui->btnAddMedium, ui->btnAddHard };
    for (int level = 0; level < DifficultyModel::kLevelCount; ++level) {
        populateLevel(level, level < currentByLevel.size() ? currentByLevel.at(level)
                                                            : QVector<int>{});
        connect(addButtons[level], &QPushButton::clicked, this, [this, level] { addVariant(level); });
    }
}

GuardAssignDialog::~GuardAssignDialog()
{
    delete ui;
}

QListWidget *GuardAssignDialog::listForLevel(int level) const
{
    switch (level) {
    case 0:
        return ui->listEasy;
    case 1:
        return ui->listMedium;
    case 2:
        return ui->listHard;
    default:
        return nullptr;
    }
}

void GuardAssignDialog::populateLevel(int level, const QVector<int> &selectedIds)
{
    QListWidget *list = listForLevel(level);
    if (list == nullptr) {
        return;
    }

    list->clear();
    const QVector<DefenderVariant> &variants = m_difficulty->variants(level);
    for (int i = 0; i < variants.size(); ++i) {
        const DefenderVariant &variant = variants.at(i);

        QStringList parts;
        for (const Defender &d : variant.defenders) {
            parts << tr("%1 x %2").arg(d.count).arg(d.unit);
        }
        const QString text = parts.isEmpty()
                                 ? tr("%1: (пусто)").arg(i + 1)
                                 : tr("%1: %2").arg(i + 1).arg(parts.join(QStringLiteral(", ")));

        QListWidgetItem *item = new QListWidgetItem(text, list);
        item->setData(Qt::UserRole, variant.id);
        item->setSelected(selectedIds.contains(variant.id));
    }
}

void GuardAssignDialog::addVariant(int level)
{
    const int id = m_difficulty->addVariant(level);
    if (id == 0) {
        return;
    }

    DefenderVariantDialog dialog(QVector<Defender>{}, this);
    if (dialog.exec() == QDialog::Accepted) {
        m_difficulty->setVariantDefenders(level, id, dialog.defenders());
    } else {
        m_difficulty->removeVariant(level, id);
        return;
    }

    QVector<int> selected = selectedVariantIds(level);
    selected.append(id);
    populateLevel(level, selected);
}

QVector<int> GuardAssignDialog::selectedVariantIds(int level) const
{
    QVector<int> ids;
    const QListWidget *list = listForLevel(level);
    if (list == nullptr) {
        return ids;
    }

    for (int i = 0; i < list->count(); ++i) {
        const QListWidgetItem *item = list->item(i);
        if (item->isSelected()) {
            ids.append(item->data(Qt::UserRole).toInt());
        }
    }
    return ids;
}
