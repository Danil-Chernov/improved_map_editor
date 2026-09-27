/**
 * @file mainwindow.h
 * @brief Application main window hosting the editor stack.
 */

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>

#include "core/defender.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MapProject;
class QImage;
class QListWidget;

/**
 * @brief Top-level window. Owns the game-object project, wires it to the map
 *        canvas and the symmetry/inspector controls, and switches between the
 *        object and terrain editor pages.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    /**
     * @brief Builds the window and binds a fresh MapProject to the canvas.
     * @param[in] parent Parent widget, or nullptr.
     */
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    /**
     * @brief Applies the map-size spin box value to the project.
     * @param[in] value New grid edge length in cells.
     */
    void on_spinMapSize_valueChanged(int value);

    /** @brief Switches the canvas to Place mode. */
    void on_btnModePlace_clicked();

    /** @brief Switches the canvas to Select mode. */
    void on_btnModeSelect_clicked();

    /** @brief Switches the canvas to Move mode. */
    void on_btnModeMove_clicked();

    /** @brief Switches the canvas to StartPoint mode. */
    void on_btnModeStartPoint_clicked();

    /** @brief Switches the canvas to City mode. */
    void on_btnModeCity_clicked();

    /** @brief Switches the canvas to ResourcePatch mode. */
    void on_btnModeResourcePatch_clicked();

    /** @brief Switches the canvas to BuildingSlot mode. */
    void on_btnModeBuildingSlot_clicked();

    /** @brief Switches the canvas to ResourceSlot mode. */
    void on_btnModeResourceSlot_clicked();

    /** @brief Shows the game-object editor page. */
    void on_gameObjectEditorButton_clicked();

    /** @brief Shows the terrain editor page. */
    void on_landscapeEditorButton_clicked();

    /**
     * @brief Rebuilds the object inspector for the canvas selection.
     * @param[in] buildingId Id of the selected building, or 0 for none.
     */
    void onCanvasSelectionChanged(int buildingId);

    /**
     * @brief Reads every symmetry control and applies it to the project.
     */
    void onSymmetryControlsChanged();

    /**
     * @brief Appends a guard entry built from the defender controls.
     */
    void on_btnAddDefender_clicked();

    /**
     * @brief Removes the selected entry from the pending guard list.
     */
    void on_btnRemoveDefender_clicked();

    /**
     * @brief Applies the "new start point" group combo to the canvas.
     * @param[in] index Selected group, 0-7.
     */
    void on_cmbNewStartGroup_currentIndexChanged(int index);

    /**
     * @brief Tracks which start point the list selection refers to and syncs
     *        the group-edit combo to it.
     * @param[in] row Selected row, or -1 for no selection.
     */
    void on_listStartPoints_currentRowChanged(int row);

    /**
     * @brief Applies the group-edit combo to the selected start point.
     * @param[in] index New group, 0-7.
     */
    void on_cmbEditStartGroup_currentIndexChanged(int index);

    /** @brief Removes the selected start point. */
    void on_btnRemoveStartPoint_clicked();

    /** @brief Removes every start point. */
    void on_btnClearStartPoints_clicked();

    /** @brief Opens the guard-variant picker for the selected city. */
    void on_btnAssignCityGuards_clicked();

    /** @brief Merges the selected cities into the first one. */
    void on_btnMergeCities_clicked();

    /** @brief Removes the selected cities. */
    void on_btnDeleteCity_clicked();

    /**
     * @brief Writes the unused-start combo choices to the project and refreshes
     *        the status label.
     */
    void onUnusedStartsChanged();

    /**
     * @brief Pushes the effective building type (custom text overrides the
     *        combo) to the canvas for Place mode.
     */
    void applyBuildingType();

    /**
     * @brief Selects the mixed group new placements join.
     * @param[in] row Selected row, or -1.
     */
    void on_listMixedGroups_currentRowChanged(int row);

    /** @brief Prompts for a name and creates a mixed group. */
    void on_btnCreateMixedGroup_clicked();

    /** @brief Prompts for a new name and renames the selected mixed group. */
    void on_btnRenameMixedGroup_clicked();

    /** @brief Confirms, then deletes the selected mixed group and its buildings. */
    void on_btnDeleteMixedGroup_clicked();

    /** @brief Deletes the building selected in the group's building list. */
    void on_btnRemoveFromGroup_clicked();

    /** @brief Reassigns the selected building to the target group combo. */
    void on_btnMoveToGroup_clicked();

    /**
     * @brief Applies the chosen deposit size to new patches and updates the
     *        gatherers label.
     * @param[in] row Selected combo row.
     */
    void on_cmbPlainResSize_currentIndexChanged(int row);

    /** @brief Selects the resource group new patches join. */
    void on_listResourceGroups_currentRowChanged(int row);

    /** @brief Prompts for a name and creates a resource group. */
    void on_btnCreateResourceGroup_clicked();

    /** @brief Prompts for a new name and renames the selected resource group. */
    void on_btnRenameResourceGroup_clicked();

    /** @brief Confirms, then deletes the selected resource group and its patches. */
    void on_btnDeleteResourceGroup_clicked();

    /** @brief Deletes the patch selected in the group's patch list. */
    void on_btnRemoveResourcePatch_clicked();

    /** @brief Resets the project to an empty state. */
    void on_actionNewProject_triggered();

    /** @brief Loads a project from a chosen `.pmproj` file. */
    void on_actionOpenProject_triggered();

    /** @brief Saves the project to a chosen `.pmproj` file. */
    void on_actionSaveProject_triggered();

    /** @brief Reads map_xs from a chosen `.map` and applies it as the grid size. */
    void on_actionOpenMap_triggered();

    /** @brief Writes a standalone `.map` document for the current project. */
    void on_actionSaveMap_triggered();

    /** @brief Writes the raw `.map` XML fragments to a text file. */
    void on_actionExportXml_triggered();

    /** @brief Closes the window. */
    void on_actionQuit_triggered();

    /** @brief Selects the terrain layer edited by the brush. */
    void on_listTerrainLayers_currentRowChanged(int row);

    /** @brief Appends a terrain layer. */
    void on_btnAddTerrainLayer_clicked();

    /** @brief Removes the selected terrain layer. */
    void on_btnRemoveTerrainLayer_clicked();

    /** @brief Applies the style combo to the current terrain layer. */
    void on_cmbLayerStyle_currentIndexChanged(int index);

    /** @brief Applies the height spin box to the current terrain layer. */
    void on_spinLayerHeight_valueChanged(double value);

    /** @brief Applies the auto-sigma toggle to the current terrain layer. */
    void on_chkLayerAutoSigma_toggled(bool checked);

    /** @brief Applies the sigma spin box to the current terrain layer. */
    void on_spinLayerSigma_valueChanged(double value);

    /** @brief Applies the ridge-angle spin box to the current terrain layer. */
    void on_spinLayerRidgeAngle_valueChanged(double value);

    /** @brief Switches the terrain brush between layer and passage painting. */
    void on_radTerrainTargetPass_toggled(bool checked);

    /** @brief Toggles terrain erase mode. */
    void on_chkTerrainErase_toggled(bool checked);

    /** @brief Sets the terrain brush radius. */
    void on_spinTerrainRadius_valueChanged(int value);

    /** @brief Toggles horizontal terrain brush mirroring. */
    void on_chkTerrainSymX_toggled(bool checked);

    /** @brief Toggles vertical terrain brush mirroring. */
    void on_chkTerrainSymY_toggled(bool checked);

    /** @brief Clears every terrain layer mask. */
    void on_btnTerrainClearLayers_clicked();

    /** @brief Clears the terrain passage mask. */
    void on_btnTerrainClearPass_clicked();

    /** @brief Applies the terrain generation parameter widgets to the model. */
    void applyTerrainParams();

    /** @brief Generates a heightfield and writes it to a chosen .tga file. */
    void on_btnGenerateTga_clicked();

    /** @brief Toggles the terrain canvas between live colours and the generated TGA. */
    void on_chkTerrainShowTga_toggled(bool checked);

    /** @brief Toggles the object canvas's terrain background source. */
    void on_chkObjectShowTga_toggled(bool checked);

    /** @brief Opens the guard-variant picker for the selected building slot. */
    void on_btnAssignSlotGuards_clicked();

    /** @brief Removes the selected building slot. */
    void on_btnDeleteBuildingSlot_clicked();

    /** @brief Applies the rotation-type list selection to the project. */
    void on_listSlotRotationTypes_itemSelectionChanged();

    /** @brief Selects every rotation type. */
    void on_btnSelectAllSlotTypes_clicked();

    /** @brief Clears the rotation-type selection. */
    void on_btnClearSlotTypes_clicked();

    /** @brief Adds the typed name as a custom building type. */
    void on_btnAddCustomSlotType_clicked();

    /** @brief Removes the selected resource slot. */
    void on_btnDeleteResourceSlot_clicked();

    /**
     * @brief Tracks the selected resource slot and syncs the size list to it.
     * @param[in] row Selected row, or -1 for none.
     */
    void on_listResourceSlots_currentRowChanged(int row);

    /** @brief Applies the size-list selection to the selected resource slot. */
    void on_listResourceSizes_itemSelectionChanged();

    /**
     * @brief Selects the building for the row picked in the Move tab list.
     * @param[in] row Selected row, or -1 for no selection.
     */
    void on_listAllBuildings_currentRowChanged(int row);

    /** @brief Enters Move mode with the selected building picked up. */
    void on_btnMoveSelected_clicked();

    /** @brief Cancels a pending move. */
    void on_btnCancelMove_clicked();

private:
    /**
     * @brief Pushes project state that widgets do not observe (grid size,
     *        symmetry controls) back into the UI after a load.
     */
    void syncFromProject();

    /**
     * @brief Removes every widget currently in the inspector layout.
     */
    void clearInspector();

    /**
     * @brief Refreshes listDefenders from m_pendingDefenders and pushes the
     *        list to the canvas so it is attached to the next placed building.
     */
    void refreshDefenderList();

    /**
     * @brief Refreshes listStartPoints and the count label from the project.
     */
    void refreshStartPointsList();

    /**
     * @brief Refreshes listAllBuildings (Move tab) from the project.
     */
    void refreshAllBuildingsList();

    /**
     * @brief Rebuilds all three difficulty variant lists from the model.
     */
    void refreshVariantLists();

    /**
     * @brief Rebuilds listCities and the count label from the project.
     */
    void refreshCitiesList();

    /**
     * @brief Repopulates the three unused-start combos from the variant pools,
     *        restoring the stored per-level choice.
     */
    void refreshUnusedStartCombos();

    /**
     * @brief Sets lblUnusedStatus from the current combo choices.
     */
    void updateUnusedStatusLabel();

    /**
     * @brief Repopulates cmbBuildingType from the catalog plus the project's
     *        custom types, keeping the current selection.
     */
    void refreshBuildingTypeCombo();

    /**
     * @brief Rebuilds the mixed-group lists, move-target combo and info label
     *        from the project.
     */
    void refreshMixedGroups();

    /**
     * @brief Rebuilds the resource-group list, patch list, size combo and info
     *        labels from the project.
     */
    void refreshResourceGroups();

    /**
     * @brief Rebuilds listTerrainLayers from the terrain model.
     */
    void refreshTerrainLayers();

    /**
     * @brief Pushes the current terrain layer's properties into the panel.
     */
    void syncTerrainLayerProps();

    /**
     * @brief Pushes the terrain generation parameters into their widgets.
     */
    void syncTerrainParams();

    /**
     * @brief Shows a downscaled heightfield in the generation panel.
     * @param[in] heightfield The just-generated (or loaded) heightfield.
     */
    void updateTgaPreview(const QImage &heightfield);

    /**
     * @brief Rebuilds listBuildingSlots and the count label from the project.
     */
    void refreshBuildingSlotsList();

    /**
     * @brief Rebuilds the rotation-type list (catalog + custom) and restores
     *        the project's current selection.
     */
    void refreshSlotRotationTypes();

    /**
     * @brief Rebuilds listResourceSlots and re-syncs the size list to the
     *        still-selected slot.
     */
    void refreshResourceSlotsList();

    /**
     * @brief Creates a variant for @p level and opens the editor for it,
     *        discarding it again if the editor is cancelled.
     * @param[in] level Difficulty level index, 0-2.
     */
    void openAddVariant(int level);

    /**
     * @brief Opens the editor for the selected variant of @p level.
     * @param[in] level Difficulty level index, 0-2.
     */
    void openEditVariant(int level);

    /**
     * @brief Removes the selected variant of @p level.
     * @param[in] level Difficulty level index, 0-2.
     */
    void deleteSelectedVariant(int level);

    /**
     * @brief Id of the variant selected in @p level's list.
     * @param[in] level Difficulty level index, 0-2.
     * @return The variant id, or 0 when nothing is selected.
     */
    int selectedVariantId(int level) const;

    Ui::MainWindow *ui;
    MapProject *m_project;
    QVector<Defender> m_pendingDefenders;
    int m_selectedStartPointId;
    int m_selectedBuildingId;
    int m_selectedResourceSlotId;
    QListWidget *m_variantLists[3];
};

#endif // MAINWINDOW_H
