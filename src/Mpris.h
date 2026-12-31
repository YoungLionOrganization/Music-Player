#pragma once

#include <QDBusAbstractAdaptor>
#include <QDBusVariant>
#include <QDBusObjectPath>
#include <QUrl>
#include <QVariantMap>

class Player;

class MprisRoot final : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2")
    Q_PROPERTY(QString Identity READ identity CONSTANT)
    Q_PROPERTY(QString DesktopEntry READ desktopEntry CONSTANT)
    Q_PROPERTY(bool CanQuit READ no CONSTANT)
    Q_PROPERTY(bool CanRaise READ no CONSTANT)
    Q_PROPERTY(bool HasTrackList READ no CONSTANT)
    Q_PROPERTY(QStringList SupportedUriSchemes READ schemes CONSTANT)
    Q_PROPERTY(QStringList SupportedMimeTypes READ mimeTypes CONSTANT)

public:
    explicit MprisRoot(QObject *parent) : QDBusAbstractAdaptor(parent) {}
    QString identity() const { return "YoungLion Music Player"; }
    QString desktopEntry() const { return "xyz.younglion.musicplayer"; }
    bool no() const { return false; }
    QStringList schemes() const { return {"file", "http", "https"}; }
    QStringList mimeTypes() const { return {"audio/mpeg", "audio/flac", "audio/ogg", "audio/wav"}; }
};

class MprisPlayer final : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
    Q_PROPERTY(QString PlaybackStatus READ playbackStatus)
    Q_PROPERTY(QVariantMap Metadata READ metadata)
    Q_PROPERTY(qlonglong Position READ position)
    Q_PROPERTY(double Volume READ volume WRITE setVolume)
    Q_PROPERTY(double Rate READ rate WRITE setRate)
    Q_PROPERTY(double MinimumRate READ minimumRate)
    Q_PROPERTY(double MaximumRate READ maximumRate)
    Q_PROPERTY(bool CanControl READ yes CONSTANT)
    Q_PROPERTY(bool CanPlay READ hasTrack)
    Q_PROPERTY(bool CanPause READ hasTrack)
    Q_PROPERTY(bool CanGoNext READ canGoNext)
    Q_PROPERTY(bool CanGoPrevious READ canGoPrevious)
    Q_PROPERTY(bool CanSeek READ canSeek)

public:
    MprisPlayer(QObject *host, Player *player);
    QString playbackStatus() const;
    QVariantMap metadata() const;
    qlonglong position() const;
    double volume() const;
    void setVolume(double volume);
    double rate() const;
    double minimumRate() const;
    double maximumRate() const;
    void setRate(double value);
    bool yes() const { return true; }
    bool hasTrack() const;
    bool canGoNext() const;
    bool canGoPrevious() const;
    bool canSeek() const;

public slots:
    void Play();
    void Pause();
    void PlayPause();
    void Next();
    void Previous();
    void Stop();
    void Seek(qlonglong offset);
    void SetPosition(const QDBusObjectPath &track, qlonglong position);
    void OpenUri(const QString &uri);

private:
    QDBusObjectPath trackId() const;
    void publish();
    Player *m_player;
};
