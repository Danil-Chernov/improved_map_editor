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
#include "core/mapproject.h"
#include "core/symmetrymodel.h"
#include "mapcanvas.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_project(new MapProject(this))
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
    clearInspector();

    const Building *b = buildingId != 0 ? m_project->building(buildingId) : nullptr;
    if (!b) {
        ui->objectInspectorLayout->addWidget(new QLabel(tr("Ничего не выбрано"), this));
        return;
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
