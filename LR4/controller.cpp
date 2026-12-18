#include "controller.h"
#include <QDir>
#include <QFileInfo>
#include <QMediaContent>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QUuid>

PlayerController::PlayerController(const QString &directory, QObject *parent)
    : QObject(parent), m_dir(directory), m_pending(-1), m_storageOk(true)
{
    QDir().mkpath(m_dir + QStringLiteral("/downloads"));
    m_storageOk = m_library.load(m_dir + QStringLiteral("/library.json"));
    m_player.setVolume(50);

    connect(&m_library, &Library::changed, this, [this]() {
        if (!m_storageOk || !m_library.save(m_dir + QStringLiteral("/library.json")))
            emit message(tr("Не удалось сохранить библиотеку"));
    });

    connect(&m_player, &QMediaPlayer::positionChanged,
            this, &PlayerController::positionChanged);
    connect(&m_player, &QMediaPlayer::durationChanged,
            this, &PlayerController::durationChanged);
    connect(&m_player, &QMediaPlayer::stateChanged, this,
            [this](QMediaPlayer::State state) {
        if (state == QMediaPlayer::PlayingState && m_pending >= 0) {
            const int index = m_pending;
            m_pending = -1;
            m_library.recordPlay(index);
            if (index < m_library.tracks().size())
                emit message(tr("Воспроизводится: %1").arg(m_library.tracks().at(index).title));
        }
    });

    connect(&m_player,
            static_cast<void (QMediaPlayer::*)(QMediaPlayer::Error)>(&QMediaPlayer::error),
            this, [this](QMediaPlayer::Error) {
        m_pending = -1;
        emit message(tr("Ошибка воспроизведения: %1").arg(m_player.errorString()));
    });
}

void PlayerController::importTrack(const QString &path)
{
    if (!m_library.addTrack(path))
        emit message(tr("Файл недоступен, формат не поддерживается или трек уже добавлен"));
    else
        emit message(tr("Трек добавлен в библиотеку"));
}

void PlayerController::createPlaylist(const QString &name)
{
    if (!m_library.createPlaylist(name))
        emit message(tr("Пустое или повторное имя плейлиста"));
    else
        emit message(tr("Плейлист создан"));
}

void PlayerController::addToPlaylist(const QString &name, int index)
{
    if (!m_library.addToPlaylist(name, index))
        emit message(tr("Выберите трек и плейлист; повтор запрещён"));
    else
        emit message(tr("Трек добавлен в плейлист"));
}

void PlayerController::play(int index)
{
    if (index < 0 || index >= m_library.tracks().size()) {
        emit message(tr("Выберите трек"));
        return;
    }

    const Track &track = m_library.tracks().at(index);
    if (!QFileInfo(track.path).isFile()) {
        emit message(tr("Файл отсутствует"));
        return;
    }

    m_pending = -1;
    m_player.stop();
    m_player.setMedia(QMediaContent(QUrl::fromLocalFile(track.path)));
    m_pending = index;
    m_player.play();
}

void PlayerController::pause()
{
    m_player.pause();
}

void PlayerController::resume()
{
    if (!m_player.currentMedia().isNull())
        m_player.play();
}

void PlayerController::seek(qint64 position)
{
    m_player.setPosition(position);
}

void PlayerController::volume(int value)
{
    m_player.setVolume(qBound(0, value, 100));
}

void PlayerController::download(const QUrl &url)
{
    if (!url.isValid() || url.host().isEmpty()
        || (url.scheme() != QStringLiteral("https") && url.scheme() != QStringLiteral("http"))
        || !Library::supported(url.path())) {
        emit message(tr("Нужна прямая HTTP(S)-ссылка на аудиофайл"));
        return;
    }

    const QString name = QFileInfo(url.path()).fileName();
    if (name.isEmpty()) {
        emit message(tr("В ссылке не указано имя файла"));
        return;
    }

    const QString folder = m_dir + QStringLiteral("/downloads/")
        + QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (!QDir().mkpath(folder)) {
        emit message(tr("Не удалось создать каталог"));
        return;
    }

    const QString path = folder + QLatin1Char('/') + name;
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    QNetworkReply *reply = m_network.get(request);
    emit message(tr("Загрузка…"));

    connect(reply, &QNetworkReply::finished, this, [this, reply, path]() {
        if (reply->error() != QNetworkReply::NoError) {
            emit message(tr("Ошибка загрузки: %1").arg(reply->errorString()));
        } else {
            const QByteArray data = reply->readAll();
            QSaveFile out(path);
            if (data.isEmpty() || !out.open(QIODevice::WriteOnly)
                || out.write(data) != data.size() || !out.commit()) {
                emit message(tr("Не удалось записать файл"));
            } else if (m_library.addTrack(path)) {
                emit message(tr("Трек загружен"));
            } else {
                emit message(tr("Не удалось добавить трек"));
            }
        }
        reply->deleteLater();
    });
}
