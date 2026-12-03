#pragma once

#include <QAudioBufferOutput>
#include <QAudioOutput>
#include <QElapsedTimer>
#include <QMediaPlayer>
#include <QSettings>
#include <QSqlDatabase>
#include <QVariantList>
#include <QVariantMap>
#include "WaveformScope.h"
#include "LiveAnalysis.h"

class Player final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList queue READ queue NOTIFY queueChanged)
    Q_PROPERTY(QStringList playlists READ playlists NOTIFY playlistsChanged)
    Q_PROPERTY(QVariantList playlistSummaries READ playlistSummaries NOTIFY playlistsChanged)
    Q_PROPERTY(bool playlistBusy READ playlistBusy NOTIFY playlistBusyChanged)
    Q_PROPERTY(QVariantList library READ library NOTIFY libraryChanged)
    Q_PROPERTY(QString title READ title NOTIFY stateChanged)
    Q_PROPERTY(QString error READ error NOTIFY stateChanged)
    Q_PROPERTY(int index READ index NOTIFY stateChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY stateChanged)
    Q_PROPERTY(bool seekable READ seekable NOTIFY stateChanged)
    Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)
    Q_PROPERTY(qint64 duration READ duration NOTIFY positionChanged)
    Q_PROPERTY(qreal volume READ volume WRITE setVolume NOTIFY stateChanged)
    Q_PROPERTY(QVariantList waveform READ waveform NOTIFY audioChanged)
    Q_PROPERTY(QVariantMap scopeFrame READ scopeFrame NOTIFY audioChanged)
    Q_PROPERTY(qint64 scopeSequence READ scopeSequence NOTIFY audioChanged)
    Q_PROPERTY(qreal scopeRms READ scopeRms NOTIFY audioChanged)
    Q_PROPERTY(QVariantMap spectrogramFrame READ spectrogramFrame NOTIFY audioChanged)
    Q_PROPERTY(QVariantMap stereoFrame READ stereoFrame NOTIFY audioChanged)
    Q_PROPERTY(int liveAnalysisMode READ liveAnalysisMode WRITE setLiveAnalysisMode NOTIFY liveAnalysisModeChanged)
    Q_PROPERTY(QVariantList spectrum READ spectrum NOTIFY audioChanged)
    Q_PROPERTY(bool shuffle READ shuffle WRITE setShuffle NOTIFY stateChanged)
    Q_PROPERTY(int repeat READ repeat WRITE setRepeat NOTIFY stateChanged)

public:
    explicit Player(QObject *parent = nullptr);
    QVariantList queue() const;
    QStringList playlists() const;
    QVariantList playlistSummaries() const;
    bool playlistBusy() const { return m_playlistBusy; }
    QVariantList library() const { return m_library; }
    QString title() const;
    QString error() const { return m_error; }
    int index() const { return m_index; }
    bool playing() const { return m_media.playbackState() == QMediaPlayer::PlayingState; }
    bool paused() const { return m_media.playbackState() == QMediaPlayer::PausedState; }
    QUrl source() const { return m_media.source(); }
    int queueSize() const { return int(m_queue.size()); }
    bool canGoNext() const { return !m_queue.isEmpty() && (m_index + 1 < queueSize() || m_repeat == 1 || (m_shuffle && queueSize() > 1)); }
    void stop() { m_resume = -1; m_media.stop(); clearAnalysis(); }
    bool seekable() const { return m_media.isSeekable(); }
    qint64 position() const { return m_media.position(); }
    qint64 duration() const { return m_media.duration(); }
    qreal volume() const { return m_audio.volume(); }
    QVariantList waveform() const { return m_waveform; }
    QVariantMap scopeFrame() const { return m_scopeFrame; }
    qint64 scopeSequence() const { return m_scopeSequence; }
    qreal scopeRms() const { return m_scopeFrame.value("rms").toDouble(); }
    QVariantMap spectrogramFrame() const { return m_spectrogramFrame; }
    QVariantMap stereoFrame() const { return m_stereoFrame; }
    int liveAnalysisMode() const { return m_liveAnalysisMode; }
    void setLiveAnalysisMode(int mode);
    QVariantList spectrum() const { return m_spectrum; }
    bool shuffle() const { return m_shuffle; }
    int repeat() const { return m_repeat; }

    Q_INVOKABLE void enqueue(QUrl url);
    Q_INVOKABLE void enqueueStream(const QString &address);
    Q_INVOKABLE bool savePlaylist(const QString &name);
    Q_INVOKABLE bool createPlaylist(const QString &name);
    Q_INVOKABLE bool addToPlaylist(const QString &name, const QVariantList &urls);
    Q_INVOKABLE bool removePlaylistTrack(const QString &name, int index);
    Q_INVOKABLE bool movePlaylistTrack(const QString &name, int from, int to);
    Q_INVOKABLE bool playPlaylistAt(const QString &name, int index);
    Q_INVOKABLE void playLibraryTrack(const QUrl &url);
    Q_INVOKABLE bool updatePlaylist(const QString &name);
    Q_INVOKABLE bool appendPlaylist(const QString &name);
    Q_INVOKABLE bool loadPlaylist(const QString &name, bool startPlaying);
    Q_INVOKABLE bool renamePlaylist(const QString &name, const QString &newName);
    Q_INVOKABLE bool removePlaylist(const QString &name);
    Q_INVOKABLE QVariantList playlistTracks(const QString &name) const;
    Q_INVOKABLE QString createFolderPlaylist(const QString &name, const QUrl &folder, bool recursive);
    Q_INVOKABLE void createFolderPlaylistAsync(const QString &name, const QUrl &folder, bool recursive);
    Q_INVOKABLE QString importPlaylist(const QString &name, const QUrl &file);
    Q_INVOKABLE bool exportPlaylist(const QString &name, const QUrl &file);
    Q_INVOKABLE void scanFolder(const QUrl &folder);
    Q_INVOKABLE bool addLibraryTracks(const QVariantList &urls);
    Q_INVOKABLE void playAt(int index);
    Q_INVOKABLE void move(int from, int to);
    Q_INVOKABLE void remove(int index);
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void play();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void seek(qint64 position);
    void setVolume(qreal volume);
    void setShuffle(bool enabled);
    void setRepeat(int mode);
    void save();

signals:
    void queueChanged();
    void libraryChanged();
    void playlistsChanged();
    void playlistBusyChanged();
    void folderPlaylistCreated(const QString &name);
    void stateChanged();
    void positionChanged();
    void audioChanged();
    void liveAnalysisModeChanged();

private:
    void select(int index);
    void refreshLibrary();
    bool playlistError(const QString &message);
    bool storePlaylist(const QString &name, const QList<QUrl> &tracks, bool overwrite, bool allowEmpty = false);
    QList<QUrl> readPlaylist(const QString &name) const;
    void replaceQueue(const QList<QUrl> &tracks, int index, bool startPlaying);
    void analyze(const QAudioBuffer &buffer);
    void clearAnalysis();
    QAudioOutput m_audio;
    QAudioBufferOutput m_tap;
    QMediaPlayer m_media;
    QSettings m_settings;
    QSqlDatabase m_libraryDb;
    QList<QUrl> m_queue;
    QVariantList m_library;
    QVariantList m_waveform;
    QVariantMap m_scopeFrame;
    younglion::WaveformScope m_scope;
    younglion::WaveformScope::Frame m_scopeScratch;
    QElapsedTimer m_scopePublishClock;
    qint64 m_scopeSequence = 0;
    int m_scopeChannels = 0, m_scopeRate = 0;
    younglion::Spectrogram m_spectrogram;
    QVariantMap m_spectrogramFrame, m_stereoFrame;
    int m_liveAnalysisMode = 0;
    int m_analysisRate = 0;
    int m_analysisChannels = 0;
    qint64 m_spectrogramSequence = 0;
    qint64 m_analysisGeneration = 0;
    QVariantList m_spectrum;
    QString m_error;
    qint64 m_resume = -1;
    int m_index = -1;
    int m_repeat = 0;
    bool m_shuffle = false;
    bool m_playlistBusy = false;
};
