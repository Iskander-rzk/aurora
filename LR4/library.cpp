#include "library.h"
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

bool Library::supported(const QString &path)
{
    const QStringList extensions = QStringList()
        << QStringLiteral("mp3") << QStringLiteral("wav")
        << QStringLiteral("ogg") << QStringLiteral("flac")
        << QStringLiteral("m4a") << QStringLiteral("aac");
    return extensions.contains(QFileInfo(path).suffix().toLower());
}

bool Library::addTrack(const QString &path)
{
    const QFileInfo info(path);
    if (!info.isFile() || !info.isReadable() || !supported(path))
        return false;

    const QString fullPath = info.canonicalFilePath();
    for (const Track &track : m_tracks) {
        if (track.path == fullPath)
            return false;
    }

    Track track;
    track.title = info.completeBaseName();
    track.path = fullPath;
    m_tracks.append(track);
    emit changed();
    return true;
}

bool Library::createPlaylist(const QString &name)
{
    const QString key = name.trimmed();
    if (key.isEmpty() || m_playlists.contains(key))
        return false;

    m_playlists.insert(key, QStringList());
    emit changed();
    return true;
}

bool Library::addToPlaylist(const QString &name, int index)
{
    if (!m_playlists.contains(name) || index < 0 || index >= m_tracks.size())
        return false;

    QStringList &list = m_playlists[name];
    const QString path = m_tracks.at(index).path;
    if (list.contains(path))
        return false;

    list.append(path);
    emit changed();
    return true;
}

bool Library::recordPlay(int index)
{
    if (index < 0 || index >= m_tracks.size())
        return false;

    HistoryEntry entry;
    entry.title = m_tracks.at(index).title;
    entry.time = QDateTime::currentDateTime();
    m_history.append(entry);
    emit changed();
    return true;
}

bool Library::save(const QString &file) const
{
    QJsonArray tracksArray;
    QJsonArray historyArray;
    QJsonObject playlistsObject;

    for (const Track &track : m_tracks) {
        QJsonObject item;
        item.insert(QStringLiteral("title"), track.title);
        item.insert(QStringLiteral("path"), track.path);
        tracksArray.append(item);
    }

    for (auto it = m_playlists.constBegin(); it != m_playlists.constEnd(); ++it)
        playlistsObject.insert(it.key(), QJsonArray::fromStringList(it.value()));

    for (const HistoryEntry &entry : m_history) {
        QJsonObject item;
        item.insert(QStringLiteral("title"), entry.title);
        item.insert(QStringLiteral("time"), entry.time.toString(Qt::ISODate));
        historyArray.append(item);
    }

    QJsonObject root;
    root.insert(QStringLiteral("tracks"), tracksArray);
    root.insert(QStringLiteral("playlists"), playlistsObject);
    root.insert(QStringLiteral("history"), historyArray);

    QSaveFile out(file);
    if (!out.open(QIODevice::WriteOnly))
        return false;

    const QByteArray data = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (out.write(data) != data.size())
        return false;
    return out.commit();
}

bool Library::load(const QString &file)
{
    if (!QFile::exists(file))
        return true;

    QFile in(file);
    if (!in.open(QIODevice::ReadOnly))
        return false;

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(in.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
        return false;

    const QJsonObject root = document.object();
    if (!root.value(QStringLiteral("tracks")).isArray()
        || !root.value(QStringLiteral("playlists")).isObject()
        || !root.value(QStringLiteral("history")).isArray())
        return false;

    QList<Track> tracks;
    QMap<QString, QStringList> playlists;
    QList<HistoryEntry> history;

    const QJsonArray trackArray = root.value(QStringLiteral("tracks")).toArray();
    for (const QJsonValue &value : trackArray) {
        const QJsonObject item = value.toObject();
        Track track;
        track.title = item.value(QStringLiteral("title")).toString();
        track.path = item.value(QStringLiteral("path")).toString();
        tracks.append(track);
    }

    const QJsonObject playlistObject = root.value(QStringLiteral("playlists")).toObject();
    for (auto it = playlistObject.constBegin(); it != playlistObject.constEnd(); ++it) {
        QStringList paths;
        const QJsonArray values = it.value().toArray();
        for (const QJsonValue &value : values)
            paths.append(value.toString());
        playlists.insert(it.key(), paths);
    }

    const QJsonArray historyArray = root.value(QStringLiteral("history")).toArray();
    for (const QJsonValue &value : historyArray) {
        const QJsonObject item = value.toObject();
        HistoryEntry entry;
        entry.title = item.value(QStringLiteral("title")).toString();
        entry.time = QDateTime::fromString(item.value(QStringLiteral("time")).toString(), Qt::ISODate);
        history.append(entry);
    }

    m_tracks = tracks;
    m_playlists = playlists;
    m_history = history;
    emit changed();
    return true;
}
