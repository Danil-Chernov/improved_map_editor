/**
 * @file mainwindow.cpp
 * @brief Implementation of MainWindow.
 */

#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAbstractButton>
#include <QLabel>
#include <QLayoutItem>
#include <QStringList>

#include "core/building.h"
#include "core/buildingcatalog.h"
#include "core/defendercatalog.h"
#include "core/mapproject.h"
#include "core/startpoint.h"
#include "core/symmetrymodel.h"
#include "mapcanvas.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_project(new MapProject(this))
    , m_selectedStartPointId(0)
    , m_selectedBuildingId(0)
{
    ui->setupUi(this);

    ui->mapView->setProject(m_project);
    m_project->setMapSize(ui->spinMapSize->value());

    connect(ui->mapView, &MapCanvas::selectionChanged, this, &MainWindow::onCanvasSelectionChanged);

    const QList<QAbstractButton *> symmetryToggles = {
        ui->chkSymX, ui->chkSymY, ui->chkSymDiag1, ui->chkSymDiag2,
        ui->chkStepSymmetry, ui->chkRotational,
    };
    for (QAbstractButton *toggle : symmetryToggles) {
        connect(toggle, &QAbstractButton::toggled, this, &MainWindow::onSymmetryControlsChanged);
    }
    connect(ui->spinPlayerCount, &QSpinBox::valueChanged, this, &MainWindow::onSymmetryControlsChanged);

    for (const DefenderType &type : DefenderCatalog::all()) {
        ui->cmbDefenderType->addItem(type.nameRu);
    }
    m_pendingDefenders = {
        { 2, QStringLiteral("Default") },
        { 1, QStringLiteral("Berserker") },
    };
    refreshDefenderList();

    connect(m_project, &MapProject::changed, this, &MainWindow::refreshStartPointsList);
    connect(m_project, &MapProject::changed, this, &MainWindow::refreshAllBuildingsList);
    ui->mapView->setCurrentStartGroup(ui->cmbNewStartGroup->currentIndex());
    refreshStartPointsList();
    refreshAllBuildingsList();

    onSymmetryControlsChanged();
    onCanvasSelectionChanged(0);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_spinMapSize_valueChanged(int value)
{
    m_project->setMapSize(value);
}

void MainWindow::on_btnModePlace_clicked()
{
    ui->mapView->setMode(MapCanvas::Mode::Place);
}

void MainWindow::on_btnModeSelect_clicked()
{
    ui->mapView->setMode(MapCanvas::Mode::Select);
}

void MainWindow::on_btnModeMove_clicked()
{
    ui->mapView->setMode(MapCanvas::Mode::Move);
}

void MainWindow::on_btnModeStartPoint_clicked()
{
    ui->mapView->setMode(MapCanvas::Mode::StartPoint);
}

void MainWindow::on_gameObjectEditorButton_clicked()
{
    ui->editorStack->setCurrentWidget(ui->contentSplitter);
}

void MainWindow::on_landscapeEditorButton_clicked()
{
    ui->editorStack->setCurrentWidget(ui->pageTerrainEditor);
}

void MainWindow::clearInspector()
{
    QLayoutItem *item;
    while ((item = ui->objectInspectorLayout->takeAt(0)) != nullptr) {
        delete item->widget();
        delete item;
    }
}

void MainWindow::onCanvasSelectionChanged(int buildingId)
{
    m_selectedBuildingId = buildingId;
    clearInspector();

    const Building *b = buildingId != 0 ? m_project->building(buildingId) : nullptr;
    if (!b) {
        ui->objectInspectorLayout->addWidget(new QLabel(tr("Ничего не выбрано"), this));
        ui->lblMoveInfo->setText(tr("Ничего не выбрано"));
        return;
    }

    int groupCount = 0;
    if (b->symmetryGroupId >= 0) {
        for (const Building &other : m_project->buildings()) {
            if (other.symmetryGroupId == b->symmetryGroupId) {
                ++groupCount;
            }
        }
    }

    QString moveInfo = tr("#%1 · (%2, %3) · %4")
                           .arg(b->id)
                           .arg(b->cell.x())
                           .arg(b->cell.y())
                           .arg(BuildingCatalog::displayName(b->type));
    if (groupCount > 1) {
        moveInfo += tr(" · связано: %1").arg(groupCount);
    }
    ui->lblMoveInfo->setText(moveInfo);

    const QVector<Building> &buildings = m_project->buildings();
    for (int i = 0; i < buildings.size(); ++i) {
        if (buildings.at(i).id == buildingId) {
            ui->listAllBuildings->blockSignals(true);
            ui->listAllBuildings->setCurrentRow(i);
            ui->listAllBuildings->blockSignals(false);
            break;
        }
    }

    ui->objectInspectorLayout->addWidget(new QLabel(tr("ID: %1").arg(b->id), this));
    ui->objectInspectorLayout->addWidget(
        new QLabel(tr("Тип: %1").arg(BuildingCatalog::displayName(b->type)), this));
    ui->objectInspectorLayout->addWidget(
        new QLabel(tr("Клетка: (%1, %2)").arg(b->cell.x()).arg(b->cell.y()), this));
    ui->objectInspectorLayout->addWidget(new QLabel(
        b->symmetryGroupId >= 0 ? tr("Группа симметрии: %1").arg(b->symmetryGroupId)
                                 : tr("Группа симметрии: нет"),
        this));

    QStringList defenderLines;
    for (const Defender &d : b->defenders) {
        defenderLines << tr("%1 x %2").arg(d.count).arg(DefenderCatalog::displayName(d.unit));
    }
    ui->objectInspectorLayout->addWidget(new QLabel(
        defenderLines.isEmpty() ? tr("Защитники: нет")
                                 : tr("Защитники: %1").arg(defenderLines.join(QStringLiteral(", "))),
        this));
}

void MainWindow::onSymmetryControlsChanged()
{
    SymmetryModel symmetry;
    symmetry.mirrorX = ui->chkSymX->isChecked();
    symmetry.mirrorY = ui->chkSymY->isChecked();
    symmetry.mirrorDiag1 = ui->chkSymDiag1->isChecked();
    symmetry.mirrorDiag2 = ui->chkSymDiag2->isChecked();
    symmetry.stepMode = ui->chkStepSymmetry->isChecked();
    symmetry.rotational = ui->chkRotational->isChecked();
    symmetry.playerCount = ui->spinPlayerCount->value();

    m_project->setSymmetry(symmetry);
    ui->spinPlayerCount->setEnabled(symmetry.rotational);

    QStringList axes;
    if (symmetry.mirrorX) {
        axes << QStringLiteral("X");
    }
    if (symmetry.mirrorY) {
        axes << QStringLiteral("Y");
    }
    if (symmetry.mirrorDiag1) {
        axes << QStringLiteral("╲");
    }
    if (symmetry.mirrorDiag2) {
        axes << QStringLiteral("╱");
    }

    QStringList summary;
    if (!axes.isEmpty()) {
        QString axesText = tr("Оси: %1").arg(axes.join(QStringLiteral(", ")));
        if (symmetry.stepMode) {
            axesText += tr(" (пошагово)");
        }
        summary << axesText;
    }
    if (symmetry.rotational) {
        summary << tr("поворот на %1 игроков").arg(symmetry.playerCount);
    }

    ui->lblSymmetryStatus->setText(summary.isEmpty() ? tr("Симметрия выключена")
                                                      : summary.join(QStringLiteral("; ")));
}

void MainWindow::on_btnAddDefender_clicked()
{
    Defender defender;
    defender.count = ui->spinDefenderCount->value();

    const QString custom = ui->editCustomDefender->text().trimmed();
    if (!custom.isEmpty()) {
        defender.unit = custom;
    } else {
        const int index = ui->cmbDefenderType->currentIndex();
        const QVector<DefenderType> &types = DefenderCatalog::all();
        defender.unit = (index >= 0 && index < types.size()) ? types.at(index).id
                                                               : QStringLiteral("Default");
    }

    m_pendingDefenders.append(defender);
    ui->editCustomDefender->clear();
    refreshDefenderList();
}

void MainWindow::on_btnRemoveDefender_clicked()
{
    const int row = ui->listDefenders->currentRow();
    if (row < 0 || row >= m_pendingDefenders.size()) {
        return;
    }

    m_pendingDefenders.removeAt(row);
    refreshDefenderList();
}

void MainWindow::refreshDefenderList()
{
    ui->listDefenders->clear();
    for (const Defender &d : m_pendingDefenders) {
        ui->listDefenders->addItem(tr("%1 x %2").arg(d.count).arg(d.unit));
    }
    ui->mapView->setCurrentDefenders(m_pendingDefenders);
}

void MainWindow::on_cmbNewStartGroup_currentIndexChanged(int index)
{
    ui->mapView->setCurrentStartGroup(index);
}

void MainWindow::on_listStartPoints_currentRowChanged(int row)
{
    const QVector<StartPoint> &points = m_project->startPoints();
    if (row < 0 || row >= points.size()) {
        m_selectedStartPointId = 0;
        return;
    }

    const StartPoint &sp = points.at(row);
    m_selectedStartPointId = sp.id;

    ui->cmbEditStartGroup->blockSignals(true);
    ui->cmbEditStartGroup->setCurrentIndex(sp.group);
    ui->cmbEditStartGroup->blockSignals(false);
}

void MainWindow::on_cmbEditStartGroup_currentIndexChanged(int index)
{
    if (m_selectedStartPointId == 0 || index < 0) {
        return;
    }

    m_project->setStartPointGroup(m_selectedStartPointId, index);
}

void MainWindow::on_btnRemoveStartPoint_clicked()
{
    if (m_selectedStartPointId == 0) {
        return;
    }

    m_project->removeStartPoint(m_selectedStartPointId);
    m_selectedStartPointId = 0;
}

void MainWindow::on_btnClearStartPoints_clicked()
{
    m_project->clearStartPoints();
    m_selectedStartPointId = 0;
}

void MainWindow::refreshStartPointsList()
{
    const QVector<StartPoint> &points = m_project->startPoints();

    ui->listStartPoints->blockSignals(true);
    ui->listStartPoints->clear();
    if (points.isEmpty()) {
        ui->listStartPoints->addItem(tr("(нет стартовых точек)"));
    } else {
        for (const StartPoint &sp : points) {
            ui->listStartPoints->addItem(tr("S%1 · группа %2 · (%3, %4)")
                                             .arg(sp.id)
                                             .arg(sp.group)
                                             .arg(sp.cell.x())
                                             .arg(sp.cell.y()));
        }
    }
    ui->listStartPoints->blockSignals(false);

    ui->lblStartPointsInfo->setText(
        tr("Стартовых точек: %1 (макс. %2)").arg(points.size()).arg(MapProject::kMaxStartPoints));
}

void MainWindow::on_listAllBuildings_currentRowChanged(int row)
{
    const QVector<Building> &buildings = m_project->buildings();
    if (row < 0 || row >= buildings.size()) {
        return;
    }

    ui->mapView->setSelectedBuilding(buildings.at(row).id);
}

void MainWindow::on_btnMoveSelected_clicked()
{
    if (m_selectedBuildingId == 0) {
        ui->lblMoveInfo->setText(tr("Сначала выберите здание"));
        return;
    }

    ui->btnModeMove->setChecked(true);
    ui->mapView->beginMove(m_selectedBuildingId);
}

void MainWindow::on_btnCancelMove_clicked()
{
    ui->mapView->cancelMove();
}

void MainWindow::refreshAllBuildingsList()
{
    const QVector<Building> &buildings = m_project->buildings();

    ui->listAllBuildings->blockSignals(true);
    ui->listAllBuildings->clear();
    if (buildings.isEmpty()) {
        ui->listAllBuildings->addItem(tr("(нет зданий)"));
    } else {
        for (const Building &b : buildings) {
            QString row = tr("#%1 · (%2, %3) · %4")
                              .arg(b.id)
                              .arg(b.cell.x())
                              .arg(b.cell.y())
                              .arg(BuildingCatalog::displayName(b.type));
            if (b.symmetryGroupId >= 0) {
                row += tr(" · группа %1").arg(b.symmetryGroupId);
            }
            ui->listAllBuildings->addItem(row);
        }

        for (int i = 0; i < buildings.size(); ++i) {
            if (buildings.at(i).id == m_selectedBuildingId) {
                ui->listAllBuildings->setCurrentRow(i);
                break;
            }
        }
    }
    ui->listAllBuildings->blockSignals(false);
}
