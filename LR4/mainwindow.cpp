#include "mainwindow.h"
#include <QFileDialog>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QUrl>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QSlider>
#include <QListWidget>
#include <limits>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      controller(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
{
    ui.setupUi(this);
    ui.volumeSlider->setRange(0, 100);
    ui.volumeSlider->setValue(50);

    connect(ui.importButton, &QPushButton::clicked, this, [this]() {
        const QString path = QFileDialog::getOpenFileName(
            this, tr("Выбор трека"), QString(),
            tr("Аудиофайлы (*.mp3 *.wav *.ogg *.flac *.m4a *.aac)"));
        if (!path.isEmpty())
            controller.importTrack(path);
    });

    connect(ui.downloadButton, &QPushButton::clicked, this, [this]() {
        controller.download(QUrl(ui.urlEdit->text().trimmed()));
    });

    connect(ui.createButton, &QPushButton::clicked, this, [this]() {
        controller.createPlaylist(ui.nameEdit->text());
    });

    connect(ui.addButton, &QPushButton::clicked, this, [this]() {
        controller.addToPlaylist(ui.playlists->currentText(), selectedTrack());
    });

    connect(ui.playButton, &QPushButton::clicked, this, [this]() {
        const int tab = ui.tabs->currentIndex();
        const int index = tab == 1 ? playlistTrack() : (tab == 0 ? selectedTrack() : -1);
        controller.play(index);
    });

    connect(ui.pauseButton, &QPushButton::clicked,
            &controller, &PlayerController::pause);
    connect(ui.resumeButton, &QPushButton::clicked,
            &controller, &PlayerController::resume);
    connect(ui.volumeSlider, &QSlider::valueChanged,
            &controller, &PlayerController::volume);
    connect(ui.positionSlider, &QSlider::sliderMoved,
            &controller, &PlayerController::seek);

    connect(&controller, &PlayerController::durationChanged, this, [this](qint64 duration) {
        const qint64 maxValue = qMin(duration, qint64(std::numeric_limits<int>::max()));
        ui.positionSlider->setMaximum(int(maxValue));
    });

    connect(&controller, &PlayerController::positionChanged, this, [this](qint64 position) {
        if (!ui.positionSlider->isSliderDown()) {
            const qint64 maxValue = qMin(position, qint64(ui.positionSlider->maximum()));
            ui.positionSlider->setValue(int(maxValue));
        }
    });

    connect(&controller, &PlayerController::message,
            ui.statusLabel, &QLabel::setText);
    connect(&controller.library(), &Library::changed,
            this, &MainWindow::refresh);
    connect(ui.playlists, &QComboBox::currentTextChanged,
            this, &MainWindow::refreshPlaylist);

    refresh();
}

int MainWindow::selectedTrack() const
{
    return ui.trackList->currentRow();
}

int MainWindow::playlistTrack() const
{
    const QListWidgetItem *item = ui.playlistTracks->currentItem();
    if (!item)
        return -1;

    const QString path = item->data(Qt::UserRole).toString();
    const QList<Track> &tracks = controller.library().tracks();
    for (int i = 0; i < tracks.size(); ++i) {
        if (tracks.at(i).path == path)
            return i;
    }
    return -1;
}

void MainWindow::refresh()
{
    const int oldRow = selectedTrack();
    const QString oldPlaylist = ui.playlists->currentText();

    ui.trackList->clear();
    const QList<Track> &tracks = controller.library().tracks();
    for (const Track &track : tracks)
        ui.trackList->addItem(track.title);
    if (oldRow >= 0 && oldRow < ui.trackList->count())
        ui.trackList->setCurrentRow(oldRow);

    {
        const QSignalBlocker blocker(ui.playlists);
        ui.playlists->clear();
        ui.playlists->addItems(controller.library().playlists().keys());
        const int index = ui.playlists->findText(oldPlaylist);
        if (index >= 0)
            ui.playlists->setCurrentIndex(index);
    }

    refreshPlaylist();

    ui.historyList->clear();
    const QList<HistoryEntry> &history = controller.library().history();
    for (const HistoryEntry &entry : history) {
        const QString line = entry.time.toString(QStringLiteral("dd.MM.yyyy HH:mm:ss"))
            + QStringLiteral(" — ") + entry.title;
        ui.historyList->addItem(line);
    }
}

void MainWindow::refreshPlaylist()
{
    QString oldPath;
    const QListWidgetItem *selected = ui.playlistTracks->currentItem();
    if (selected)
        oldPath = selected->data(Qt::UserRole).toString();

    ui.playlistTracks->clear();
    const QStringList paths = controller.library().playlists().value(ui.playlists->currentText());
    const QList<Track> &tracks = controller.library().tracks();

    for (const QString &path : paths) {
        for (const Track &track : tracks) {
            if (track.path == path) {
                QListWidgetItem *item = new QListWidgetItem(track.title, ui.playlistTracks);
                item->setData(Qt::UserRole, path);
                if (path == oldPath)
                    ui.playlistTracks->setCurrentItem(item);
                break;
            }
        }
    }
}
