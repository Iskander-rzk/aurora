#pragma once
#include <QObject>
#include <QStringList>
#include <QList>
#include <QMap>
#include <QDateTime>

struct Track {
    QString title;
    QString path;
};

struct HistoryEntry {
    QString title;
    QDateTime time;
};

class Library : public QObject {
    Q_OBJECT
public:
    explicit Library(QObject *parent = nullptr) : QObject(parent) {}

    const QList<Track> &tracks() const { return m_tracks; }
    const QMap<QString, QStringList> &playlists() const { return m_playlists; }
    const QList<HistoryEntry> &history() const { return m_history; }

    static bool supported(const QString &path);
    bool addTrack(const QString &path);
    bool createPlaylist(const QString &name);
    bool addToPlaylist(const QString &name, int index);
    bool recordPlay(int index);
    bool load(const QString &file);
    bool save(const QString &file) const;

signals:
    void changed();

private:
    QList<Track> m_tracks;
    QMap<QString, QStringList> m_playlists;
    QList<HistoryEntry> m_history;
};
