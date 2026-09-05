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

private:
    /**
     * @brief Removes every widget currently in the inspector layout.
     */
    void clearInspector();

    /**
     * @brief Refreshes listDefenders from m_pendingDefenders and pushes the
     *        list to the canvas so it is attached to the next placed building.
     */
    void refreshDefenderList();

    Ui::MainWindow *ui;
    MapProject *m_project;
    QVector<Defender> m_pendingDefenders;
};

#endif // MAINWINDOW_H
