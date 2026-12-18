#pragma once
#include <QMainWindow>
#include "ui_mainwindow.h"
#include "controller.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void refresh();
    void refreshPlaylist();

private:
    int selectedTrack() const;
    int playlistTrack() const;

    Ui::MainWindow ui;
    PlayerController controller;
};
