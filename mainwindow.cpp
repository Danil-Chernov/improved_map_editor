/**
 * @file mainwindow.cpp
 * @brief Implementation of MainWindow.
 */

#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "mapcanvas.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->mapView->setMapSize(ui->spinMapSize->value());
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_spinMapSize_valueChanged(int value)
{
    ui->mapView->setMapSize(value);
}
