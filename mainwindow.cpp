/**
 * @file mainwindow.cpp
 * @brief Implementation of MainWindow.
 */

#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QApplication>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QImage>
#include <QInputDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLayoutItem>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QStringList>
#include <QTextStream>
#include <QToolButton>

#include "core/building.h"
#include "core/buildingcatalog.h"
#include "core/buildingslot.h"
#include "core/city.h"
#include "core/defendercatalog.h"
#include "core/difficultymodel.h"
#include "core/mapproject.h"
#include "core/mapxmlwriter.h"
#include "core/resourcepatch.h"
#include "core/resourceslot.h"
#include "core/terrainheightfield.h"
#include "core/terrainmodel.h"
#include "core/terrainstylecatalog.h"
#include "core/tgawriter.h"
#include "core/startpoint.h"
#include "core/symmetrymodel.h"
#include "defendervariantdialog.h"
#include "guardassigndialog.h"
#include "mapcanvas.h"
#include "terraincanvas.h"

namespace {

/**
 * @brief Renders the per-level guard assignment counts as a status tag.
 * @param[in] variantsByLevel Assigned variant ids indexed by level (0-2).
 * @return " [E:.. M:.. H:..]" when every level has at least one variant,
 *         " [частично E:.. M:.. H:..]" when only some do, else " [без охраны]".
 */
QString guardStatusTag(const QVector<QVector<int>> &variantsByLevel)
{
    const int easy = variantsByLevel.value(0).size();
    const int medium = variantsByLevel.value(1).size();
    const int hard = variantsByLevel.value(2).size();

    if (easy > 0 && medium > 0 && hard > 0) {
        return QObject::tr(" [E:%1 M:%2 H:%3]").arg(easy).arg(medium).arg(hard);
    }
    if (easy > 0 || medium > 0 || hard > 0) {
        return QObject::tr(" [частично E:%1 M:%2 H:%3]").arg(easy).arg(medium).arg(hard);
    }
    return QObject::tr(" [без охраны]");
}

}  // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_project(new MapProject(this))
    , m_selectedStartPointId(0)
    , m_selectedBuildingId(0)
    , m_selectedResourceSlotId(0)
{
    ui->setupUi(this);

    // Splitters: the canvas takes the slack, the tool panels keep their size.
    ui->contentSplitter->setStretchFactor(0, 1);
    ui->contentSplitter->setStretchFactor(1, 0);
    ui->contentSplitter->setChildrenCollapsible(false);
    ui->contentSplitter->setSizes({ 760, 300 });
    ui->terrainSplitter->setStretchFactor(0, 1);
    ui->terrainSplitter->setStretchFactor(1, 0);
    ui->terrainSplitter->setChildrenCollapsible(false);
    ui->terrainSplitter->setSizes({ 760, 320 });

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

    m_variantLists[0] = ui->listVariantsEasy;
    m_variantLists[1] = ui->listVariantsMedium;
    m_variantLists[2] = ui->listVariantsHard;

    QPushButton *const addButtons[] = {
        ui->btnAddVariantEasy, ui->btnAddVariantMedium, ui->btnAddVariantHard,
    };
    QPushButton *const editButtons[] = {
        ui->btnEditVariantEasy, ui->btnEditVariantMedium, ui->btnEditVariantHard,
    };
    QPushButton *const deleteButtons[] = {
        ui->btnDeleteVariantEasy, ui->btnDeleteVariantMedium, ui->btnDeleteVariantHard,
    };
    for (int level = 0; level < DifficultyModel::kLevelCount; ++level) {
        connect(addButtons[level], &QPushButton::clicked, this,
                [this, level] { openAddVariant(level); });
        connect(editButtons[level], &QPushButton::clicked, this,
                [this, level] { openEditVariant(level); });
        connect(deleteButtons[level], &QPushButton::clicked, this,
                [this, level] { deleteSelectedVariant(level); });
    }
    connect(m_project->difficulty(), &DifficultyModel::changed, this,
            &MainWindow::refreshVariantLists);
    refreshVariantLists();

    connect(m_project, &MapProject::changed, this, &MainWindow::refreshCitiesList);
    connect(m_project, &MapProject::changed, this, &MainWindow::refreshBuildingSlotsList);
    connect(m_project, &MapProject::changed, this, &MainWindow::refreshSlotRotationTypes);
    refreshCitiesList();
    refreshBuildingSlotsList();
    refreshSlotRotationTypes();

    for (int sz = ResourceSlot::kMinSize; sz <= ResourceSlot::kMaxSize; ++sz) {
        ui->listResourceSizes->addItem(QString::number(sz));
    }
    connect(m_project, &MapProject::changed, this, &MainWindow::refreshResourceSlotsList);
    refreshResourceSlotsList();

    const QList<QComboBox *> unusedCombos = {
        ui->cmbUnusedEasy, ui->cmbUnusedMedium, ui->cmbUnusedHard,
    };
    for (QComboBox *combo : unusedCombos) {
        connect(combo, &QComboBox::currentIndexChanged, this, &MainWindow::onUnusedStartsChanged);
    }
    connect(m_project->difficulty(), &DifficultyModel::changed, this,
            &MainWindow::refreshUnusedStartCombos);
    refreshUnusedStartCombos();

    connect(m_project, &MapProject::changed, this, &MainWindow::refreshBuildingTypeCombo);
    connect(ui->cmbBuildingType, &QComboBox::currentIndexChanged, this,
            &MainWindow::applyBuildingType);
    connect(ui->editCustomBuildingType, &QLineEdit::textChanged, this,
            &MainWindow::applyBuildingType);
    connect(ui->editBuildingName, &QLineEdit::textChanged, this,
            [this](const QString &text) { ui->mapView->setCurrentName(text); });

    const QList<QToolButton *> colorButtons = {
        ui->btnColor0, ui->btnColor1, ui->btnColor2, ui->btnColor3,
        ui->btnColor4, ui->btnColor5, ui->btnColor6, ui->btnColor7,
    };
    for (int i = 0; i < colorButtons.size(); ++i) {
        connect(colorButtons.at(i), &QToolButton::toggled, this, [this, i](bool on) {
            if (on) {
                ui->mapView->setCurrentColor(i);
            }
        });
    }

    refreshBuildingTypeCombo();
    applyBuildingType();
    ui->mapView->setCurrentName(ui->editBuildingName->text());

    connect(m_project, &MapProject::changed, this, &MainWindow::refreshMixedGroups);
    refreshMixedGroups();

    ui->terrainView->setProject(m_project);
    {
        // Populate before the current-index slot can rewrite layer 0's style.
        const QSignalBlocker styleBlocker(ui->cmbLayerStyle);
        for (const TerrainStyle &style : TerrainStyleCatalog::all()) {
            ui->cmbLayerStyle->addItem(style.nameRu, style.id);
        }
    }
    connect(m_project->terrain(), &TerrainModel::changed, this, &MainWindow::refreshTerrainLayers);
    refreshTerrainLayers();
    syncTerrainLayerProps();
    syncTerrainParams();
    for (QDoubleSpinBox *spin : {ui->spinBaseSigma, ui->spinSlopeK, ui->spinRidgeStrength}) {
        connect(spin, &QDoubleSpinBox::valueChanged, this, &MainWindow::applyTerrainParams);
    }
    connect(ui->spinMaxHeight, &QSpinBox::valueChanged, this, &MainWindow::applyTerrainParams);
    connect(ui->chkWavyBorders, &QCheckBox::toggled, this, &MainWindow::applyTerrainParams);
    connect(ui->chkGlobalNoise, &QCheckBox::toggled, this, &MainWindow::applyTerrainParams);

    for (int sz = ResourcePatch::kMinSize; sz <= ResourcePatch::kMaxSize; ++sz) {
        ui->cmbPlainResSize->addItem(QString::number(sz), sz);
    }
    connect(m_project, &MapProject::changed, this, &MainWindow::refreshResourceGroups);
    refreshResourceGroups();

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

void MainWindow::on_btnModeCity_clicked()
{
    ui->mapView->setMode(MapCanvas::Mode::City);
}

void MainWindow::on_btnModeResourcePatch_clicked()
{
    ui->mapView->setMode(MapCanvas::Mode::ResourcePatch);
}

void MainWindow::on_btnModeBuildingSlot_clicked()
{
    ui->mapView->setMode(MapCanvas::Mode::BuildingSlot);
}

void MainWindow::on_btnModeResourceSlot_clicked()
{
    ui->mapView->setMode(MapCanvas::Mode::ResourceSlot);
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
    if (!b->name.isEmpty()) {
        ui->objectInspectorLayout->addWidget(new QLabel(tr("Имя: %1").arg(b->name), this));
    }
    ui->objectInspectorLayout->addWidget(
        new QLabel(tr("Тип: %1").arg(BuildingCatalog::displayName(b->type)), this));
    ui->objectInspectorLayout->addWidget(
        new QLabel(tr("Клетка: (%1, %2)").arg(b->cell.x()).arg(b->cell.y()), this));
    ui->objectInspectorLayout->addWidget(new QLabel(
        b->symmetryGroupId >= 0 ? tr("Группа симметрии: %1").arg(b->symmetryGroupId)
                                 : tr("Группа симметрии: нет"),
        this));
    if (!b->mixedGroup.isEmpty()) {
        ui->objectInspectorLayout->addWidget(
            new QLabel(tr("Mixed-группа: %1").arg(b->mixedGroup), this));
    }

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

int MainWindow::selectedVariantId(int level) const
{
    const QListWidgetItem *item = m_variantLists[level]->currentItem();
    return item != nullptr ? item->data(Qt::UserRole).toInt() : 0;
}

void MainWindow::refreshVariantLists()
{
    const DifficultyModel *difficulty = m_project->difficulty();

    for (int level = 0; level < DifficultyModel::kLevelCount; ++level) {
        QListWidget *list = m_variantLists[level];
        const int keepId = selectedVariantId(level);

        list->blockSignals(true);
        list->clear();

        const QVector<DefenderVariant> &variants = difficulty->variants(level);
        for (int i = 0; i < variants.size(); ++i) {
            const DefenderVariant &variant = variants.at(i);

            QStringList parts;
            for (const Defender &d : variant.defenders) {
                parts << tr("%1 x %2").arg(d.count).arg(d.unit);
            }

            const QString text = parts.isEmpty()
                                     ? tr("Вариант %1: (пусто)").arg(i + 1)
                                     : tr("Вариант %1: %2")
                                           .arg(i + 1)
                                           .arg(parts.join(QStringLiteral(", ")));

            QListWidgetItem *item = new QListWidgetItem(text, list);
            item->setData(Qt::UserRole, variant.id);
            if (variant.id == keepId) {
                list->setCurrentItem(item);
            }
        }

        list->blockSignals(false);
    }
}

void MainWindow::openAddVariant(int level)
{
    DifficultyModel *difficulty = m_project->difficulty();
    const int id = difficulty->addVariant(level);
    if (id == 0) {
        return;
    }

    DefenderVariantDialog dialog(QVector<Defender>{}, this);
    if (dialog.exec() == QDialog::Accepted) {
        difficulty->setVariantDefenders(level, id, dialog.defenders());
    } else {
        difficulty->removeVariant(level, id);
    }
}

void MainWindow::openEditVariant(int level)
{
    const int id = selectedVariantId(level);
    if (id == 0) {
        return;
    }

    DifficultyModel *difficulty = m_project->difficulty();
    const DefenderVariant *variant = difficulty->variant(level, id);
    if (variant == nullptr) {
        return;
    }

    DefenderVariantDialog dialog(variant->defenders, this);
    if (dialog.exec() == QDialog::Accepted) {
        difficulty->setVariantDefenders(level, id, dialog.defenders());
    }
}

void MainWindow::deleteSelectedVariant(int level)
{
    const int id = selectedVariantId(level);
    if (id != 0) {
        m_project->difficulty()->removeVariant(level, id);
    }
}

void MainWindow::refreshCitiesList()
{
    const QVector<City> &cities = m_project->cities();

    ui->listCities->blockSignals(true);
    ui->listCities->clear();
    for (const City &c : cities) {
        const QString where =
            c.cells.size() == 1
                ? tr("(%1, %2)").arg(c.cells.first().x()).arg(c.cells.first().y())
                : tr("%1 точек").arg(c.cells.size());

        QListWidgetItem *item = new QListWidgetItem(
            tr("#%1 · %2%3").arg(c.id).arg(where).arg(guardStatusTag(c.variantsByLevel)),
            ui->listCities);
        item->setData(Qt::UserRole, c.id);
    }
    ui->listCities->blockSignals(false);

    ui->lblCitiesInfo->setText(tr("Городов: %1").arg(cities.size()));
}

void MainWindow::on_btnAssignCityGuards_clicked()
{
    const QList<QListWidgetItem *> selected = ui->listCities->selectedItems();
    if (selected.size() != 1) {
        ui->lblCitiesInfo->setText(tr("Выберите один город для назначения охраны"));
        return;
    }

    const int cityId = selected.first()->data(Qt::UserRole).toInt();
    const City *c = m_project->city(cityId);
    if (c == nullptr) {
        return;
    }

    GuardAssignDialog dialog(tr("Охрана города #%1").arg(cityId), m_project->difficulty(),
                             c->variantsByLevel, this);
    if (dialog.exec() == QDialog::Accepted) {
        for (int level = 0; level < City::kLevelCount; ++level) {
            m_project->setCityVariants(cityId, level, dialog.selectedVariantIds(level));
        }
    }
}

void MainWindow::on_btnMergeCities_clicked()
{
    QVector<int> ids;
    for (const QListWidgetItem *item : ui->listCities->selectedItems()) {
        ids.append(item->data(Qt::UserRole).toInt());
    }

    if (ids.size() < 2) {
        ui->lblCitiesInfo->setText(tr("Выберите минимум два города"));
        return;
    }

    m_project->mergeCities(ids);
}

void MainWindow::on_btnDeleteCity_clicked()
{
    QVector<int> ids;
    for (const QListWidgetItem *item : ui->listCities->selectedItems()) {
        ids.append(item->data(Qt::UserRole).toInt());
    }

    for (int id : ids) {
        m_project->removeCity(id);
    }
}

void MainWindow::refreshBuildingSlotsList()
{
    const QVector<BuildingSlot> &slotList = m_project->buildingSlots();

    ui->listBuildingSlots->blockSignals(true);
    ui->listBuildingSlots->clear();
    for (const BuildingSlot &s : slotList) {
        const QString where =
            s.cells.size() == 1
                ? tr("(%1, %2)").arg(s.cells.first().x()).arg(s.cells.first().y())
                : tr("%1 точек").arg(s.cells.size());

        QListWidgetItem *item = new QListWidgetItem(
            tr("#%1 · %2%3").arg(s.id).arg(where).arg(guardStatusTag(s.variantsByLevel)),
            ui->listBuildingSlots);
        item->setData(Qt::UserRole, s.id);
    }
    ui->listBuildingSlots->blockSignals(false);

    ui->lblBuildingSlotsInfo->setText(tr("Слотов: %1").arg(slotList.size()));
}

void MainWindow::refreshSlotRotationTypes()
{
    const QStringList selected = m_project->slotRotationTypes();

    ui->listSlotRotationTypes->blockSignals(true);
    ui->listSlotRotationTypes->clear();

    for (const BuildingType &type : BuildingCatalog::all()) {
        QListWidgetItem *item = new QListWidgetItem(type.nameRu, ui->listSlotRotationTypes);
        item->setData(Qt::UserRole, type.id);
        item->setSelected(selected.contains(type.id));
    }
    for (const QString &custom : m_project->customBuildingTypes()) {
        QListWidgetItem *item = new QListWidgetItem(custom, ui->listSlotRotationTypes);
        item->setData(Qt::UserRole, custom);
        item->setSelected(selected.contains(custom));
    }

    ui->listSlotRotationTypes->blockSignals(false);
}

void MainWindow::on_btnAssignSlotGuards_clicked()
{
    const QList<QListWidgetItem *> selected = ui->listBuildingSlots->selectedItems();
    if (selected.size() != 1) {
        ui->lblBuildingSlotsInfo->setText(tr("Выберите один слот для назначения охраны"));
        return;
    }

    const int slotId = selected.first()->data(Qt::UserRole).toInt();
    const BuildingSlot *slot = m_project->buildingSlot(slotId);
    if (slot == nullptr) {
        return;
    }

    GuardAssignDialog dialog(tr("Охрана слота #%1").arg(slotId), m_project->difficulty(),
                             slot->variantsByLevel, this);
    if (dialog.exec() == QDialog::Accepted) {
        for (int level = 0; level < BuildingSlot::kLevelCount; ++level) {
            m_project->setBuildingSlotVariants(slotId, level, dialog.selectedVariantIds(level));
        }
    }
}

void MainWindow::on_btnDeleteBuildingSlot_clicked()
{
    const QList<QListWidgetItem *> selected = ui->listBuildingSlots->selectedItems();
    if (selected.isEmpty()) {
        return;
    }

    m_project->removeBuildingSlot(selected.first()->data(Qt::UserRole).toInt());
}

void MainWindow::on_listSlotRotationTypes_itemSelectionChanged()
{
    QStringList typeIds;
    for (const QListWidgetItem *item : ui->listSlotRotationTypes->selectedItems()) {
        typeIds << item->data(Qt::UserRole).toString();
    }
    m_project->setSlotRotationTypes(typeIds);
}

void MainWindow::on_btnSelectAllSlotTypes_clicked()
{
    ui->listSlotRotationTypes->selectAll();
}

void MainWindow::on_btnClearSlotTypes_clicked()
{
    ui->listSlotRotationTypes->clearSelection();
}

void MainWindow::on_btnAddCustomSlotType_clicked()
{
    m_project->addCustomBuildingType(ui->editCustomSlotType->text());
    ui->editCustomSlotType->clear();
}

void MainWindow::refreshResourceSlotsList()
{
    const QVector<ResourceSlot> &slotList = m_project->resourceSlots();

    ui->listResourceSlots->blockSignals(true);
    ui->listResourceSlots->clear();
    for (const ResourceSlot &s : slotList) {
        const QString where =
            s.cells.size() == 1
                ? tr("(%1, %2)").arg(s.cells.first().x()).arg(s.cells.first().y())
                : tr("%1 точек").arg(s.cells.size());

        QString sizeTag;
        if (s.sizes.isEmpty()) {
            sizeTag = tr(" [размеры не заданы]");
        } else {
            QStringList nums;
            for (int sz : s.sizes) {
                nums << QString::number(sz);
            }
            sizeTag = tr(" [размеры: %1]").arg(nums.join(QStringLiteral(", ")));
        }

        QListWidgetItem *item = new QListWidgetItem(
            tr("#%1 · %2%3").arg(s.id).arg(where).arg(sizeTag), ui->listResourceSlots);
        item->setData(Qt::UserRole, s.id);
    }
    ui->listResourceSlots->blockSignals(false);

    ui->lblResourceSlotsInfo->setText(tr("Слотов: %1").arg(slotList.size()));

    int rowToSelect = -1;
    for (int i = 0; i < slotList.size(); ++i) {
        if (slotList.at(i).id == m_selectedResourceSlotId) {
            rowToSelect = i;
            break;
        }
    }

    if (rowToSelect >= 0) {
        ui->listResourceSlots->setCurrentRow(rowToSelect);
    } else {
        m_selectedResourceSlotId = 0;
        ui->listResourceSizes->blockSignals(true);
        ui->listResourceSizes->clearSelection();
        ui->listResourceSizes->blockSignals(false);
    }
}

void MainWindow::on_btnDeleteResourceSlot_clicked()
{
    const QList<QListWidgetItem *> selected = ui->listResourceSlots->selectedItems();
    if (selected.isEmpty()) {
        return;
    }

    m_project->removeResourceSlot(selected.first()->data(Qt::UserRole).toInt());
}

void MainWindow::on_listResourceSlots_currentRowChanged(int row)
{
    const QVector<ResourceSlot> &slotList = m_project->resourceSlots();
    m_selectedResourceSlotId =
        (row >= 0 && row < slotList.size()) ? slotList.at(row).id : 0;

    const ResourceSlot *slot =
        m_selectedResourceSlotId != 0 ? m_project->resourceSlot(m_selectedResourceSlotId) : nullptr;

    ui->listResourceSizes->blockSignals(true);
    for (int i = 0; i < ui->listResourceSizes->count(); ++i) {
        QListWidgetItem *item = ui->listResourceSizes->item(i);
        item->setSelected(slot != nullptr && slot->sizes.contains(item->text().toInt()));
    }
    ui->listResourceSizes->blockSignals(false);
}

void MainWindow::on_listResourceSizes_itemSelectionChanged()
{
    if (m_selectedResourceSlotId == 0) {
        return;
    }

    QVector<int> sizes;
    for (const QListWidgetItem *item : ui->listResourceSizes->selectedItems()) {
        sizes << item->text().toInt();
    }
    m_project->setResourceSlotSizes(m_selectedResourceSlotId, sizes);
}

void MainWindow::refreshUnusedStartCombos()
{
    QComboBox *const combos[] = { ui->cmbUnusedEasy, ui->cmbUnusedMedium, ui->cmbUnusedHard };

    for (int level = 0; level < DifficultyModel::kLevelCount; ++level) {
        QComboBox *combo = combos[level];
        const int keep = m_project->unusedStartVariant(level);

        combo->blockSignals(true);
        combo->clear();
        combo->addItem(tr("(не выбрано)"), 0);

        const QVector<DefenderVariant> &variants = m_project->difficulty()->variants(level);
        for (int i = 0; i < variants.size(); ++i) {
            QStringList parts;
            for (const Defender &d : variants.at(i).defenders) {
                parts << tr("%1 x %2").arg(d.count).arg(d.unit);
            }
            combo->addItem(parts.isEmpty()
                               ? tr("%1: (пусто)").arg(i + 1)
                               : tr("%1: %2").arg(i + 1).arg(parts.join(QStringLiteral(", "))),
                           variants.at(i).id);
        }

        const int index = combo->findData(keep);
        combo->setCurrentIndex(index >= 0 ? index : 0);
        combo->blockSignals(false);

        if (index < 0 && keep != 0) {
            m_project->setUnusedStartVariant(level, 0);
        }
    }

    updateUnusedStatusLabel();
}

void MainWindow::onUnusedStartsChanged()
{
    QComboBox *const combos[] = { ui->cmbUnusedEasy, ui->cmbUnusedMedium, ui->cmbUnusedHard };
    for (int level = 0; level < DifficultyModel::kLevelCount; ++level) {
        m_project->setUnusedStartVariant(level, combos[level]->currentData().toInt());
    }
    updateUnusedStatusLabel();
}

void MainWindow::refreshBuildingTypeCombo()
{
    const QString keep = ui->cmbBuildingType->currentData().toString();

    ui->cmbBuildingType->blockSignals(true);
    ui->cmbBuildingType->clear();
    for (const BuildingType &type : BuildingCatalog::all()) {
        ui->cmbBuildingType->addItem(type.nameRu, type.id);
    }
    for (const QString &custom : m_project->customBuildingTypes()) {
        ui->cmbBuildingType->addItem(custom, custom);
    }

    const int index = ui->cmbBuildingType->findData(keep.isEmpty() ? QVariant() : QVariant(keep));
    ui->cmbBuildingType->setCurrentIndex(index >= 0 ? index : 0);
    ui->cmbBuildingType->blockSignals(false);
}

void MainWindow::applyBuildingType()
{
    const QString custom = ui->editCustomBuildingType->text().trimmed();
    const QString type = custom.isEmpty() ? ui->cmbBuildingType->currentData().toString() : custom;
    ui->mapView->setCurrentType(type.isEmpty() ? QStringLiteral("SmallCity") : type);
}

void MainWindow::refreshMixedGroups()
{
    const QStringList &groups = m_project->mixedGroups();
    const QString current = m_project->currentMixedGroup();

    ui->listMixedGroups->blockSignals(true);
    ui->listMixedGroups->clear();
    ui->listMixedGroups->addItems(groups);
    const int currentRow = groups.indexOf(current);
    ui->listMixedGroups->setCurrentRow(currentRow >= 0 ? currentRow : 0);
    ui->listMixedGroups->blockSignals(false);

    ui->cmbMoveTargetGroup->blockSignals(true);
    const QString keepTarget = ui->cmbMoveTargetGroup->currentText();
    ui->cmbMoveTargetGroup->clear();
    for (const QString &group : groups) {
        if (group != current) {
            ui->cmbMoveTargetGroup->addItem(group);
        }
    }
    const int targetIndex = ui->cmbMoveTargetGroup->findText(keepTarget);
    if (targetIndex >= 0) {
        ui->cmbMoveTargetGroup->setCurrentIndex(targetIndex);
    }
    ui->cmbMoveTargetGroup->blockSignals(false);

    ui->listGroupBuildings->clear();
    int count = 0;
    for (const Building &b : m_project->buildings()) {
        if (b.mixedGroup != current) {
            continue;
        }
        ++count;
        QListWidgetItem *item = new QListWidgetItem(
            tr("#%1 · (%2, %3) · %4")
                .arg(b.id)
                .arg(b.cell.x())
                .arg(b.cell.y())
                .arg(BuildingCatalog::displayName(b.type)),
            ui->listGroupBuildings);
        item->setData(Qt::UserRole, b.id);
    }

    ui->lblMixedGroupInfo->setText(tr("Группа «%1» · зданий: %2").arg(current).arg(count));
}

void MainWindow::on_listMixedGroups_currentRowChanged(int row)
{
    const QStringList &groups = m_project->mixedGroups();
    if (row >= 0 && row < groups.size()) {
        m_project->setCurrentMixedGroup(groups.at(row));
    }
}

void MainWindow::on_btnCreateMixedGroup_clicked()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Новая mixed-группа"), tr("Имя группы:"),
                                               QLineEdit::Normal, tr("New_Group"), &ok);
    if (ok && !name.trimmed().isEmpty() && !m_project->createMixedGroup(name)) {
        QMessageBox::warning(this, tr("Mixed-группы"),
                             tr("Группа «%1» уже существует.").arg(name.trimmed()));
    }
}

void MainWindow::on_btnRenameMixedGroup_clicked()
{
    const QListWidgetItem *current = ui->listMixedGroups->currentItem();
    if (current == nullptr) {
        return;
    }

    const QString oldName = current->text();
    bool ok = false;
    const QString newName = QInputDialog::getText(this, tr("Переименовать группу"), tr("Новое имя:"),
                                                  QLineEdit::Normal, oldName, &ok);
    if (ok && !newName.trimmed().isEmpty() && newName != oldName
        && !m_project->renameMixedGroup(oldName, newName)) {
        QMessageBox::warning(this, tr("Mixed-группы"), tr("Имя «%1» уже занято.").arg(newName.trimmed()));
    }
}

void MainWindow::on_btnDeleteMixedGroup_clicked()
{
    const QListWidgetItem *current = ui->listMixedGroups->currentItem();
    if (current == nullptr) {
        return;
    }

    const QString name = current->text();
    const auto answer = QMessageBox::question(
        this, tr("Удаление группы"), tr("Удалить группу «%1» и все её здания?").arg(name));
    if (answer == QMessageBox::Yes && !m_project->removeMixedGroup(name)) {
        QMessageBox::warning(this, tr("Mixed-группы"), tr("Нельзя удалить последнюю группу."));
    }
}

void MainWindow::on_btnRemoveFromGroup_clicked()
{
    const QListWidgetItem *item = ui->listGroupBuildings->currentItem();
    if (item != nullptr) {
        m_project->removeBuilding(item->data(Qt::UserRole).toInt());
    }
}

void MainWindow::on_btnMoveToGroup_clicked()
{
    const QListWidgetItem *item = ui->listGroupBuildings->currentItem();
    const QString target = ui->cmbMoveTargetGroup->currentText();
    if (item != nullptr && !target.isEmpty()) {
        m_project->setBuildingMixedGroup(item->data(Qt::UserRole).toInt(), target);
    }
}

void MainWindow::refreshResourceGroups()
{
    const QStringList &groups = m_project->resourceGroups();
    const QString current = m_project->currentResourceGroup();

    ui->listResourceGroups->blockSignals(true);
    ui->listResourceGroups->clear();
    ui->listResourceGroups->addItems(groups);
    const int currentRow = groups.indexOf(current);
    ui->listResourceGroups->setCurrentRow(currentRow >= 0 ? currentRow : 0);
    ui->listResourceGroups->blockSignals(false);

    ui->cmbPlainResSize->blockSignals(true);
    const int sizeIndex = ui->cmbPlainResSize->findData(m_project->currentResourceSize());
    if (sizeIndex >= 0) {
        ui->cmbPlainResSize->setCurrentIndex(sizeIndex);
    }
    ui->cmbPlainResSize->blockSignals(false);
    ui->lblPlainResGatherers->setText(tr("Сборщиков: %1").arg(m_project->currentResourceSize()));

    ui->listResourcePatches->clear();
    int count = 0;
    for (const ResourcePatch &p : m_project->resourcePatches()) {
        if (p.group != current) {
            continue;
        }
        ++count;
        QListWidgetItem *item = new QListWidgetItem(
            tr("#%1 · (%2, %3) · разм. %4").arg(p.id).arg(p.cell.x()).arg(p.cell.y()).arg(p.size),
            ui->listResourcePatches);
        item->setData(Qt::UserRole, p.id);
    }

    ui->lblResourceGroupInfo->setText(tr("Группа «%1» · залежей: %2").arg(current).arg(count));
}

void MainWindow::on_cmbPlainResSize_currentIndexChanged(int row)
{
    Q_UNUSED(row);
    m_project->setCurrentResourceSize(ui->cmbPlainResSize->currentData().toInt());
}

void MainWindow::on_listResourceGroups_currentRowChanged(int row)
{
    const QStringList &groups = m_project->resourceGroups();
    if (row >= 0 && row < groups.size()) {
        m_project->setCurrentResourceGroup(groups.at(row));
    }
}

void MainWindow::on_btnCreateResourceGroup_clicked()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Новая группа ресурсов"), tr("Имя группы:"),
                                               QLineEdit::Normal, tr("Resource_Group"), &ok);
    if (ok && !name.trimmed().isEmpty() && !m_project->createResourceGroup(name)) {
        QMessageBox::warning(this, tr("Группы ресурсов"),
                             tr("Группа «%1» уже существует.").arg(name.trimmed()));
    }
}

void MainWindow::on_btnRenameResourceGroup_clicked()
{
    const QListWidgetItem *current = ui->listResourceGroups->currentItem();
    if (current == nullptr) {
        return;
    }

    const QString oldName = current->text();
    bool ok = false;
    const QString newName = QInputDialog::getText(this, tr("Переименовать группу"), tr("Новое имя:"),
                                                  QLineEdit::Normal, oldName, &ok);
    if (ok && !newName.trimmed().isEmpty() && newName != oldName
        && !m_project->renameResourceGroup(oldName, newName)) {
        QMessageBox::warning(this, tr("Группы ресурсов"),
                             tr("Имя «%1» уже занято.").arg(newName.trimmed()));
    }
}

void MainWindow::on_btnDeleteResourceGroup_clicked()
{
    const QListWidgetItem *current = ui->listResourceGroups->currentItem();
    if (current == nullptr) {
        return;
    }

    const QString name = current->text();
    const auto answer = QMessageBox::question(
        this, tr("Удаление группы"), tr("Удалить группу «%1» и все её залежи?").arg(name));
    if (answer == QMessageBox::Yes && !m_project->removeResourceGroup(name)) {
        QMessageBox::warning(this, tr("Группы ресурсов"), tr("Нельзя удалить последнюю группу."));
    }
}

void MainWindow::on_btnRemoveResourcePatch_clicked()
{
    const QListWidgetItem *item = ui->listResourcePatches->currentItem();
    if (item != nullptr) {
        m_project->removeResourcePatch(item->data(Qt::UserRole).toInt());
    }
}

namespace {

/**
 * @brief Writes @p text to @p path as UTF-8.
 * @param[in] path Destination file path.
 * @param[in] text Content to write.
 * @return true on success.
 */
bool writeTextFile(const QString &path, const QString &text)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    const QByteArray bytes = text.toUtf8();
    return file.write(bytes) == bytes.size();
}

}  // namespace

void MainWindow::syncFromProject()
{
    const QSignalBlocker sizeBlocker(ui->spinMapSize);
    ui->spinMapSize->setValue(m_project->mapSize());

    const SymmetryModel &s = m_project->symmetry();
    const QList<QCheckBox *> toggles = { ui->chkSymX,          ui->chkSymY,
                                         ui->chkSymDiag1,      ui->chkSymDiag2,
                                         ui->chkStepSymmetry,  ui->chkRotational };
    for (QCheckBox *box : toggles) {
        box->blockSignals(true);
    }
    ui->chkSymX->setChecked(s.mirrorX);
    ui->chkSymY->setChecked(s.mirrorY);
    ui->chkSymDiag1->setChecked(s.mirrorDiag1);
    ui->chkSymDiag2->setChecked(s.mirrorDiag2);
    ui->chkStepSymmetry->setChecked(s.stepMode);
    ui->chkRotational->setChecked(s.rotational);
    for (QCheckBox *box : toggles) {
        box->blockSignals(false);
    }
    {
        const QSignalBlocker playerBlocker(ui->spinPlayerCount);
        ui->spinPlayerCount->setValue(s.playerCount);
    }

    onSymmetryControlsChanged();
    syncTerrainLayerProps();
    syncTerrainParams();

    // Any previously generated preview belongs to whatever project was open
    // before; drop it rather than show a stale heightfield. The canvases
    // already fall back to the live drawing once lastHeightfield() is null,
    // but reset the checkboxes too so their state does not lie about it.
    ui->lblTgaPreview->setPixmap(QPixmap());
    ui->lblTgaPreview->setText(tr("Превью появится здесь после генерации"));
    ui->chkTerrainShowTga->setChecked(false);
    ui->chkObjectShowTga->setChecked(false);
}

void MainWindow::on_actionNewProject_triggered()
{
    m_project->loadFrom(MapProject().toJson());
    syncFromProject();
    statusBar()->showMessage(tr("Новый проект"), 3000);
}

void MainWindow::on_actionOpenProject_triggered()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Открыть проект"), QString(),
                                                      tr("Проект (*.pmproj)"));
    if (path.isEmpty()) {
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, tr("Открытие проекта"), tr("Не удалось прочитать файл."));
        return;
    }

    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()
        || !m_project->loadFrom(doc.object())) {
        QMessageBox::warning(this, tr("Открытие проекта"), tr("Файл не является проектом редактора."));
        return;
    }
    syncFromProject();
    statusBar()->showMessage(tr("Загружено: %1").arg(path), 5000);
}

void MainWindow::on_actionSaveProject_triggered()
{
    QString path = QFileDialog::getSaveFileName(this, tr("Сохранить проект"), QString(),
                                                tr("Проект (*.pmproj)"));
    if (path.isEmpty()) {
        return;
    }
    if (!path.endsWith(QStringLiteral(".pmproj"), Qt::CaseInsensitive)) {
        path += QStringLiteral(".pmproj");
    }

    if (writeTextFile(path, QString::fromUtf8(QJsonDocument(m_project->toJson()).toJson()))) {
        statusBar()->showMessage(tr("Сохранено: %1").arg(path), 5000);
    } else {
        QMessageBox::warning(this, tr("Сохранение проекта"), tr("Не удалось записать файл."));
    }
}

void MainWindow::on_actionOpenMap_triggered()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Открыть карту"), QString(),
                                                      tr("Карты Rise of Legends (*.map)"));
    if (path.isEmpty()) {
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, tr("Открытие карты"), tr("Не удалось прочитать файл."));
        return;
    }

    const QString text = QString::fromUtf8(file.readAll());
    const QRegularExpressionMatch match =
        QRegularExpression(QStringLiteral("map_xs=\"(\\d+)\"")).match(text);
    if (match.hasMatch()) {
        ui->spinMapSize->setValue(match.captured(1).toInt());
        statusBar()->showMessage(tr("Размер карты из файла: %1").arg(match.captured(1)), 5000);
    } else {
        QMessageBox::information(this, tr("Открытие карты"),
                                 tr("В файле не найден map_xs — размер карты не изменён."));
    }
}

void MainWindow::on_actionSaveMap_triggered()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("Сохранить как .map"), QString(),
                                                      tr("Карты Rise of Legends (*.map)"));
    if (path.isEmpty()) {
        return;
    }

    QString content;
    QFile existing(path);
    if (existing.exists() && existing.open(QIODevice::ReadOnly)) {
        bool ok = false;
        const QString injected =
            MapXmlWriter::injectIntoMap(QString::fromUtf8(existing.readAll()), *m_project, &ok);
        if (ok) {
            content = injected;
        } else {
            const auto answer = QMessageBox::question(
                this, tr("Сохранение карты"),
                tr("В файле не найден блок Mixed Groups. Перезаписать файл новой картой?"));
            if (answer != QMessageBox::Yes) {
                return;
            }
            content = MapXmlWriter::standaloneMapDocument(*m_project);
        }
    } else {
        content = MapXmlWriter::standaloneMapDocument(*m_project);
    }

    if (writeTextFile(path, content)) {
        statusBar()->showMessage(tr("Сохранено: %1").arg(path), 5000);
    } else {
        QMessageBox::warning(this, tr("Сохранение карты"), tr("Не удалось записать файл."));
    }
}

void MainWindow::on_actionExportXml_triggered()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("Экспорт XML"), QString(),
                                                      tr("Текст (*.txt)"));
    if (path.isEmpty()) {
        return;
    }

    if (writeTextFile(path, MapXmlWriter::fullFragment(*m_project))) {
        statusBar()->showMessage(tr("Экспортировано: %1").arg(path), 5000);
    } else {
        QMessageBox::warning(this, tr("Экспорт XML"), tr("Не удалось записать файл."));
    }
}

void MainWindow::on_actionQuit_triggered()
{
    close();
}

// ---------------------------------------------------------------------------
// Terrain editor
// ---------------------------------------------------------------------------

void MainWindow::refreshTerrainLayers()
{
    TerrainModel *terrain = m_project->terrain();

    ui->listTerrainLayers->blockSignals(true);
    ui->listTerrainLayers->clear();
    for (const TerrainLayer &layer : terrain->layers()) {
        ui->listTerrainLayers->addItem(
            tr("%1 · %2").arg(layer.name, TerrainStyleCatalog::displayName(layer.style)));
    }
    ui->listTerrainLayers->setCurrentRow(terrain->currentLayer());
    ui->listTerrainLayers->blockSignals(false);
}

void MainWindow::syncTerrainLayerProps()
{
    const TerrainModel *terrain = m_project->terrain();
    const int index = terrain->currentLayer();
    if (index < 0 || index >= terrain->layers().size()) {
        return;
    }
    const TerrainLayer &layer = terrain->layers().at(index);

    const QList<QWidget *> guarded = { ui->cmbLayerStyle, ui->spinLayerHeight, ui->chkLayerAutoSigma,
                                       ui->spinLayerSigma, ui->spinLayerRidgeAngle };
    for (QWidget *w : guarded) {
        w->blockSignals(true);
    }

    const int styleRow = ui->cmbLayerStyle->findData(layer.style);
    ui->cmbLayerStyle->setCurrentIndex(styleRow >= 0 ? styleRow : 0);
    ui->spinLayerHeight->setValue(layer.height);
    ui->chkLayerAutoSigma->setChecked(layer.autoSigma);
    ui->spinLayerSigma->setValue(layer.sigma);
    ui->spinLayerSigma->setEnabled(!layer.autoSigma);
    ui->spinLayerRidgeAngle->setValue(layer.ridgeAngle);

    for (QWidget *w : guarded) {
        w->blockSignals(false);
    }
}

void MainWindow::on_listTerrainLayers_currentRowChanged(int row)
{
    if (row < 0) {
        return;
    }
    m_project->terrain()->setCurrentLayer(row);
    syncTerrainLayerProps();
}

void MainWindow::on_btnAddTerrainLayer_clicked()
{
    m_project->terrain()->addLayer();
    syncTerrainLayerProps();
}

void MainWindow::on_btnRemoveTerrainLayer_clicked()
{
    m_project->terrain()->removeLayer(ui->listTerrainLayers->currentRow());
    syncTerrainLayerProps();
}

void MainWindow::on_cmbLayerStyle_currentIndexChanged(int index)
{
    Q_UNUSED(index);
    m_project->terrain()->setLayerStyle(m_project->terrain()->currentLayer(),
                                        ui->cmbLayerStyle->currentData().toString());
}

void MainWindow::on_spinLayerHeight_valueChanged(double value)
{
    m_project->terrain()->setLayerHeight(m_project->terrain()->currentLayer(), value);
}

void MainWindow::on_chkLayerAutoSigma_toggled(bool checked)
{
    m_project->terrain()->setLayerAutoSigma(m_project->terrain()->currentLayer(), checked);
    ui->spinLayerSigma->setEnabled(!checked);
}

void MainWindow::on_spinLayerSigma_valueChanged(double value)
{
    m_project->terrain()->setLayerSigma(m_project->terrain()->currentLayer(), value);
}

void MainWindow::on_spinLayerRidgeAngle_valueChanged(double value)
{
    m_project->terrain()->setLayerRidgeAngle(m_project->terrain()->currentLayer(), value);
}

void MainWindow::on_radTerrainTargetPass_toggled(bool checked)
{
    ui->terrainView->setPaintTarget(checked ? TerrainCanvas::PaintTarget::Pass
                                            : TerrainCanvas::PaintTarget::Layer);
}

void MainWindow::on_chkTerrainErase_toggled(bool checked)
{
    ui->terrainView->setErase(checked);
}

void MainWindow::on_spinTerrainRadius_valueChanged(int value)
{
    ui->terrainView->setBrushRadius(value);
}

void MainWindow::on_chkTerrainSymX_toggled(bool checked)
{
    ui->terrainView->setSymmetryX(checked);
}

void MainWindow::on_chkTerrainSymY_toggled(bool checked)
{
    ui->terrainView->setSymmetryY(checked);
}

void MainWindow::on_btnTerrainClearLayers_clicked()
{
    m_project->terrain()->clearLayers();
}

void MainWindow::on_btnTerrainClearPass_clicked()
{
    m_project->terrain()->clearPass();
}

void MainWindow::syncTerrainParams()
{
    const TerrainGenerationParams &p = m_project->terrain()->params();
    const QList<QWidget *> guarded = { ui->spinBaseSigma, ui->spinSlopeK, ui->spinRidgeStrength,
                                       ui->spinMaxHeight, ui->chkWavyBorders, ui->chkGlobalNoise };
    for (QWidget *w : guarded) {
        w->blockSignals(true);
    }
    ui->spinBaseSigma->setValue(p.baseSigma);
    ui->spinSlopeK->setValue(p.slopeExpansionK);
    ui->spinRidgeStrength->setValue(p.ridgeStrength);
    ui->spinMaxHeight->setValue(p.maxHeight);
    ui->chkWavyBorders->setChecked(p.wavyBorders);
    ui->chkGlobalNoise->setChecked(p.globalNoise);
    for (QWidget *w : guarded) {
        w->blockSignals(false);
    }
}

void MainWindow::applyTerrainParams()
{
    TerrainGenerationParams p;
    p.baseSigma = ui->spinBaseSigma->value();
    p.slopeExpansionK = ui->spinSlopeK->value();
    p.ridgeStrength = ui->spinRidgeStrength->value();
    p.maxHeight = ui->spinMaxHeight->value();
    p.wavyBorders = ui->chkWavyBorders->isChecked();
    p.globalNoise = ui->chkGlobalNoise->isChecked();
    m_project->terrain()->setParams(p);
}

void MainWindow::on_btnGenerateTga_clicked()
{
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Сохранить карту высот"), QString(), tr("Targa (*.tga)"));
    if (path.isEmpty()) {
        return;
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);
    const QImage heightfield =
        TerrainHeightField::generate(*m_project->terrain(), m_project->mapSize());
    const bool ok = TgaWriter::write32(path, heightfield);
    QApplication::restoreOverrideCursor();

    updateTgaPreview(heightfield);
    m_project->setLastHeightfield(heightfield);

    if (ok) {
        statusBar()->showMessage(
            tr("Карта высот сохранена: %1 (%2×%2)").arg(path).arg(heightfield.width()), 5000);
    } else {
        QMessageBox::warning(this, tr("Генерация TGA"),
                             tr("Не удалось записать файл:\n%1").arg(path));
    }
}

void MainWindow::on_chkTerrainShowTga_toggled(bool checked)
{
    ui->terrainView->setShowGeneratedTga(checked);
}

void MainWindow::on_chkObjectShowTga_toggled(bool checked)
{
    ui->mapView->setShowGeneratedTga(checked);
}

void MainWindow::updateTgaPreview(const QImage &heightfield)
{
    // A downscaled preview is plenty to sanity-check the result without
    // reopening the exported file in another program.
    constexpr int kPreviewSize = 256;
    const QPixmap pixmap = QPixmap::fromImage(
        heightfield.scaled(kPreviewSize, kPreviewSize, Qt::KeepAspectRatio,
                           Qt::SmoothTransformation));
    ui->lblTgaPreview->setPixmap(pixmap);
}

void MainWindow::updateUnusedStatusLabel()
{
    QComboBox *const combos[] = { ui->cmbUnusedEasy, ui->cmbUnusedMedium, ui->cmbUnusedHard };

    QStringList parts;
    for (int level = 0; level < DifficultyModel::kLevelCount; ++level) {
        if (combos[level]->currentData().toInt() != 0) {
            parts << tr("%1 — %2").arg(DifficultyModel::levelName(level)).arg(combos[level]->currentText());
        }
    }

    ui->lblUnusedStatus->setText(parts.isEmpty()
                                     ? tr("Охрана не назначена")
                                     : tr("Назначено: %1").arg(parts.join(QStringLiteral("; "))));
}
