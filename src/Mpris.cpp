#include "Mpris.h"
#include "Player.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QCryptographicHash>

namespace {
constexpr auto path = "/org/mpris/MediaPlayer2";
}

MprisPlayer::MprisPlayer(QObject *host, Player *player)
    : QDBusAbstractAdaptor(host), m_player(player)
{
    connect(player, &Player::stateChanged, this, &MprisPlayer::publish);
    connect(player, &Player::queueChanged, this, &MprisPlayer::publish);
}

QString MprisPlayer::playbackStatus() const
{
    if (m_player->playing())
        return "Playing";
    return m_player->paused() ? "Paused" : "Stopped";
}

QDBusObjectPath MprisPlayer::trackId() const
{
    if (!hasTrack())
        return QDBusObjectPath("/org/mpris/MediaPlayer2/TrackList/NoTrack");
    const auto hash = QCryptographicHash::hash(m_player->source().toEncoded(), QCryptographicHash::Sha256).toHex();
    return QDBusObjectPath(QStringLiteral("/xyz/younglion/track/t") + QString::fromLatin1(hash) + "_" + QString::number(m_player->entryGeneration()));
}

QVariantMap MprisPlayer::metadata() const
{
    if (!hasTrack())
        return {};
    return {{"mpris:trackid", QVariant::fromValue(trackId())},
            {"mpris:length", m_player->duration() * 1000},
            {"xesam:title", m_player->title()}};
}

qlonglong MprisPlayer::position() const { return m_player->position() * 1000; }
double MprisPlayer::volume() const { return m_player->volume(); }
void MprisPlayer::setVolume(double value) { m_player->setVolume(value); }
bool MprisPlayer::hasTrack() const { return m_player->index() >= 0; }
bool MprisPlayer::canGoPrevious() const { return m_player->canGoPrevious(); }
bool MprisPlayer::canGoNext() const { return m_player->canGoNext(); }
bool MprisPlayer::canSeek() const { return m_player->seekable(); }
void MprisPlayer::Play() { m_player->play(); }
void MprisPlayer::Pause() { m_player->pause(); }
void MprisPlayer::PlayPause() { m_player->toggle(); }
void MprisPlayer::Next() { m_player->next(); }
void MprisPlayer::Previous() { m_player->previous(); }
void MprisPlayer::Stop() { m_player->stop(); }
void MprisPlayer::Seek(qlonglong offset) { m_player->seek(m_player->position() + offset / 1000); }

void MprisPlayer::SetPosition(const QDBusObjectPath &track, qlonglong position)
{
    if (hasTrack() && canSeek() && track == trackId() && position >= 0
        && position / 1000 <= m_player->duration())
        m_player->seek(position / 1000);
}

void MprisPlayer::OpenUri(const QString &uri)
{
    const auto count = m_player->queueSize();
    m_player->enqueue(QUrl(uri, QUrl::StrictMode));
    if (count < m_player->queueSize())
        m_player->playAt(count);
}

void MprisPlayer::publish()
{
    const QVariantMap values{{"PlaybackStatus", playbackStatus()}, {"Metadata", metadata()},
                             {"Volume", volume()}, {"CanPlay", hasTrack()}, {"CanPause", hasTrack()},
                             {"CanGoNext", canGoNext()}, {"CanGoPrevious", canGoPrevious()}, {"CanSeek", canSeek()}};
    auto signal = QDBusMessage::createSignal(path, "org.freedesktop.DBus.Properties", "PropertiesChanged");
    signal.setArguments({QStringLiteral("org.mpris.MediaPlayer2.Player"), values, QStringList()});
    QDBusConnection::sessionBus().send(signal);
}
