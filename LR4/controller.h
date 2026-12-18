#pragma once
#include "library.h"
#include <QMediaPlayer>
#include <QNetworkAccessManager>
#include <QUrl>

class PlayerController : public QObject {
    Q_OBJECT
public:
    explicit PlayerController(const QString &directory, QObject *parent = nullptr);
    Library &library() { return m_library; }
    const Library &library() const { return m_library; }

public slots:
    void importTrack(const QString &path);
    void createPlaylist(const QString &name);
    void addToPlaylist(const QString &name, int index);
    void play(int index);
    void pause();
    void resume();
    void download(const QUrl &url);
    void seek(qint64 position);
    void volume(int value);

signals:
    void message(const QString &text);
    void positionChanged(qint64 position);
    void durationChanged(qint64 duration);

private:
    Library m_library;
    QMediaPlayer m_player;
    QNetworkAccessManager m_network;
    QString m_dir;
    int m_pending;
    bool m_storageOk;
};
