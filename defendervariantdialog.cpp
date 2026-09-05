/**
 * @file defendervariantdialog.cpp
 * @brief Implementation of DefenderVariantDialog.
 */

#include "defendervariantdialog.h"
#include "ui_defendervariantdialog.h"

#include "core/defendercatalog.h"

DefenderVariantDialog::DefenderVariantDialog(const QVector<Defender> &initial, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::DefenderVariantDialog)
    , m_defenders(initial)
{
    ui->setupUi(this);

    for (const DefenderType &type : DefenderCatalog::all()) {
        ui->cmbType->addItem(type.nameRu);
    }

    refreshList();
}

DefenderVariantDialog::~DefenderVariantDialog()
{
    delete ui;
}

QVector<Defender> DefenderVariantDialog::defenders() const
{
    return m_defenders;
}

void DefenderVariantDialog::on_btnAdd_clicked()
{
    Defender defender;
    defender.count = ui->spinCount->value();

    const QString custom = ui->editCustom->text().trimmed();
    if (!custom.isEmpty()) {
        defender.unit = custom;
    } else {
        const int index = ui->cmbType->currentIndex();
        const QVector<DefenderType> &types = DefenderCatalog::all();
        defender.unit = (index >= 0 && index < types.size()) ? types.at(index).id
                                                               : QStringLiteral("Default");
    }

    m_defenders.append(defender);
    ui->editCustom->clear();
    refreshList();
}

void DefenderVariantDialog::on_btnRemove_clicked()
{
    const int row = ui->listDefenders->currentRow();
    if (row < 0 || row >= m_defenders.size()) {
        return;
    }

    m_defenders.removeAt(row);
    refreshList();
}

void DefenderVariantDialog::refreshList()
{
    ui->listDefenders->clear();
    for (const Defender &d : m_defenders) {
        ui->listDefenders->addItem(tr("%1 x %2").arg(d.count).arg(d.unit));
    }
}
