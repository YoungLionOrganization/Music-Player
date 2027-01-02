#pragma once

#include <QAudioBufferOutput>
#include <QAudioOutput>
#include <QAudioDevice>
#include <QMediaDevices>
#include <QElapsedTimer>
#include <QMediaPlayer>
#include <QMediaMetaData>
#include <QSettings>
#include <QTimer>
#include <QThreadPool>
#include <QFileSystemWatcher>
#include <QFutureWatcher>
#include <QSet>
#include <QVector>
#include "TrackTransition.h"
#include "ShuffleOrder.h"
#include "QueueCheckpoint.h"
#include <QSqlDatabase>
#include <QVariantList>
#include <QVariantMap>
#include <functional>
#include <memory>
#include <atomic>
#include <QHash>
#include "PlaylistStore.h"
#include "TrackListModel.h"
#include "WaveformScope.h"
#include "LiveAnalysis.h"

class QNetworkReply;

struct LibraryImportControl {
    // 0 = collecting, 1 = writing, 2 = committing/readback, 3 = cancelled.
    std::atomic<int> phase{0};
    std::atomic<int> found{0};
    std::atomic<int> processed{0};
    // Used only by the import worker; discarded with its control object.
    QHash<QString,QVariantMap> providerTags;
    QHash<QString,QString> resonanceTitles;
    QString collectionError;
    QSet<QString> outputFolders, directories;
    QString changedFolder;
    int resonanceSkipped = 0;
    int resonanceInvalid = 0;
    bool resonanceMembershipChanged = false;
    bool resonanceTitlesChanged = false;
    bool cancelled() const { return phase.load() == 3; }
    void cancel() {
        int expected = phase.load();
        while (expected < 2 && !phase.compare_exchange_weak(expected, 3)) {}
    }
};

class Player final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList queue READ queue NOTIFY queueChanged)
    Q_PROPERTY(QAbstractItemModel* queueModel READ queueModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel* libraryModel READ libraryModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel* selectedPlaylistModel READ selectedPlaylistModel CONSTANT)
    Q_PROPERTY(bool queueBuilding READ queueBuilding NOTIFY queueBuildingChanged)
    Q_PROPERTY(int queueCount READ queueSize NOTIFY queueChanged)
    Q_PROPERTY(int queueGroupCount READ queueGroupCount NOTIFY queueChanged)
    Q_PROPERTY(QVariantList queueGroups READ queueGroups NOTIFY queueChanged)
    Q_PROPERTY(int libraryCount READ libraryCount NOTIFY libraryChanged)
    Q_PROPERTY(int selectedPlaylistCount READ selectedPlaylistCount NOTIFY selectedPlaylistCountChanged)
    Q_PROPERTY(QObject *localLink MEMBER localLink CONSTANT)
    Q_PROPERTY(QStringList playlists READ playlists NOTIFY playlistsChanged)
    Q_PROPERTY(QStringList editablePlaylists READ editablePlaylists NOTIFY playlistsChanged)
    Q_PROPERTY(QString resonancePlaylistName READ resonancePlaylistName CONSTANT)
    Q_PROPERTY(QVariantList playlistSummaries READ playlistSummaries NOTIFY playlistsChanged)
    Q_PROPERTY(bool playlistBusy READ playlistBusy NOTIFY playlistBusyChanged)
    Q_PROPERTY(QVariantList library READ library NOTIFY libraryChanged)
    Q_PROPERTY(QString watchRoot READ watchRoot NOTIFY watchRootChanged)
    Q_PROPERTY(int libraryField READ libraryField WRITE setLibraryField NOTIFY libraryFieldChanged)
    Q_PROPERTY(bool libraryBusy READ libraryBusy NOTIFY libraryBusyChanged)
    Q_PROPERTY(QString resonanceStatus READ resonanceStatus NOTIFY resonanceStatusChanged)
    Q_PROPERTY(bool metadataIndexing READ metadataIndexing NOTIFY metadataIndexingChanged)
    Q_PROPERTY(QString metadataIndexStatus READ metadataIndexStatus NOTIFY metadataIndexingChanged)
    Q_PROPERTY(QString libraryImportStatus READ libraryImportStatus NOTIFY libraryImportProgressChanged)
    Q_PROPERTY(bool libraryImportCancelable READ libraryImportCancelable NOTIFY libraryImportProgressChanged)
    Q_PROPERTY(QUrl activeSource READ source NOTIFY stateChanged)
    Q_PROPERTY(QUrl effectiveSource READ effectiveSource NOTIFY stateChanged)
    Q_PROPERTY(QString playbackState READ playbackStateName NOTIFY stateChanged)
    Q_PROPERTY(QString title READ title NOTIFY stateChanged)
    Q_PROPERTY(QString error READ error NOTIFY stateChanged)
    Q_PROPERTY(int index READ index NOTIFY stateChanged)
    Q_PROPERTY(bool canGoNext READ canGoNext NOTIFY stateChanged)
    Q_PROPERTY(bool canGoPrevious READ canGoPrevious NOTIFY stateChanged)
    Q_PROPERTY(int entryGeneration READ entryGeneration NOTIFY stateChanged)
    Q_PROPERTY(bool playRequested READ playRequested NOTIFY stateChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY stateChanged)
    Q_PROPERTY(bool seekable READ seekable NOTIFY stateChanged)
    Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)
    Q_PROPERTY(qint64 duration READ duration NOTIFY positionChanged)
    Q_PROPERTY(QStringList outputNames READ outputNames NOTIFY outputsChanged)
    Q_PROPERTY(int outputIndex READ outputIndex WRITE setOutputIndex NOTIFY outputsChanged)
    Q_PROPERTY(double preferredPlaybackRate READ preferredPlaybackRate WRITE setPreferredPlaybackRate NOTIFY stateChanged)
    Q_PROPERTY(double playbackRate READ playbackRate NOTIFY stateChanged)
    Q_PROPERTY(double minimumPlaybackRate READ minimumPlaybackRate NOTIFY stateChanged)
    Q_PROPERTY(double maximumPlaybackRate READ maximumPlaybackRate NOTIFY stateChanged)
    Q_PROPERTY(qreal volume READ volume WRITE setVolume NOTIFY stateChanged)
    Q_PROPERTY(QVariantList waveform READ waveform NOTIFY audioChanged)
    Q_PROPERTY(QVariantMap scopeFrame READ scopeFrame NOTIFY audioChanged)
    Q_PROPERTY(qint64 scopeSequence READ scopeSequence NOTIFY audioChanged)
    Q_PROPERTY(qreal scopeRms READ scopeRms NOTIFY audioChanged)
    Q_PROPERTY(QVariantMap spectrogramFrame READ spectrogramFrame NOTIFY audioChanged)
    Q_PROPERTY(QVariantMap stereoFrame READ stereoFrame NOTIFY audioChanged)
    Q_PROPERTY(int liveAnalysisMode READ liveAnalysisMode WRITE setLiveAnalysisMode NOTIFY liveAnalysisModeChanged)
    Q_PROPERTY(bool visualizationActive READ visualizationActive WRITE setVisualizationActive NOTIFY visualizationActiveChanged)
    Q_PROPERTY(QVariantList spectrum READ spectrum NOTIFY audioChanged)
    Q_PROPERTY(bool shuffle READ shuffle WRITE setShuffle NOTIFY stateChanged)
    Q_PROPERTY(int repeat READ repeat WRITE setRepeat NOTIFY stateChanged)
    Q_PROPERTY(int transitionMode READ transitionMode WRITE setTransitionMode NOTIFY transitionSettingsChanged)
    Q_PROPERTY(int transitionDuration READ transitionDuration WRITE setTransitionDuration NOTIFY transitionSettingsChanged)
    Q_PROPERTY(bool transitioning READ transitioning NOTIFY transitionSettingsChanged)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QVariantList availableLanguages READ availableLanguages NOTIFY uiRetranslated)
    Q_PROPERTY(bool autoTransitions READ autoTransitions WRITE setAutoTransitions NOTIFY transitionSettingsChanged)
    Q_PROPERTY(bool manualTransitions READ manualTransitions WRITE setManualTransitions NOTIFY transitionSettingsChanged)

public:
    enum class PlaybackState { Stopped, Loading, Playing, Paused, Buffering, Failed, Ended };
    Q_ENUM(PlaybackState)

    explicit Player(QObject *parent = nullptr);
    ~Player() override;
    QObject *localLink = nullptr;
    void linkImported(const QString &name,const QString &former) {
        if (!former.isEmpty() && former!=name) {
            bool renamed=false;
            for (auto &group : m_queueGroups) {
                if (group.playlist!=former) continue;
                group.playlist=name;
                renamed=true;
            }
            if (renamed) { emit queueChanged(); requestSave(); }
        }
        refreshLibrary();
        syncQueuedPlaylist(name);
        notifyPlaylistsChanged();
        emit stateChanged();
    }
    QVariantList queue() const;
    int queueGroupCount() const { return int(m_queueGroups.size()); }
    Q_INVOKABLE QVariantMap queueGroupAt(int group) const;
    QVariantList queueGroups() const;
    Q_INVOKABLE void removeQueueGroup(int group);
    Q_INVOKABLE void moveQueueGroup(int from, int to);
    Q_INVOKABLE void unlinkQueueGroup(int group);
    Q_INVOKABLE bool canMoveQueueTrack(int from, int to) const;
    Q_INVOKABLE bool canRemoveQueueTrack(int row) const;
    QAbstractItemModel *queueModel() { return &m_queueModel; }
    QAbstractItemModel *libraryModel() { return &m_libraryModel; }
    QAbstractItemModel *selectedPlaylistModel() { return &m_playlistModel; }
    int libraryCount() const { return m_libraryCount; }
    int selectedPlaylistCount() const { return m_playlistModel.rowCount(); }
    int libraryField() const { return m_libraryField; }
    void setLibraryField(int field);
    Q_INVOKABLE void setLibraryFilter(const QString &query);
    Q_INVOKABLE void selectPlaylistModel(const QString &name);
    QStringList playlists() const;
    QStringList editablePlaylists() const { return m_cachedEditablePlaylists; }
    Q_INVOKABLE bool readOnlyPlaylist(const QString &name) const {
        return isSmartPlaylist(name) || m_cachedMirrorPlaylists.contains(name);
    }
    QString resonancePlaylistName() const { return m_resonancePlaylistName; }
    Q_INVOKABLE bool isSmartPlaylist(const QString &name) const { return name == m_resonancePlaylistName; }
    QVariantList playlistSummaries() const;
    bool playlistBusy() const { return m_playlistBusy; }
    QVariantList library() const;
    bool libraryBusy() const { return m_libraryBusy; }
    QString libraryImportStatus() const;
    bool libraryImportCancelable() const;
    Q_INVOKABLE void cancelLibraryImport();
    QString title() const;
    QMediaMetaData activeTags() const { return m_media->metaData(); }
    QString error() const;
    int index() const { return m_index; }
    bool playRequested() const { return m_transport == PlaybackState::Playing; }
    void requireAudioFocus() { m_focusRequired = true; }
    qint64 focusRequest() const { return playRequested() ? m_focusSerial : 0; }
    void resolveAudioFocus(qint64 request, bool granted);
    void interruptAudioFocus(qint64 request);
    bool interrupted() const { return playRequested() && m_interrupted; }
    PlaybackState playbackState() const;
    QString playbackStateName() const;
    bool playbackFailed() const { return playbackState() == PlaybackState::Failed; }
    bool buffering() const { return playbackState() == PlaybackState::Buffering; }
    bool playing() const { return m_media->playbackState() == QMediaPlayer::PlayingState; }
    bool paused() const { return m_transport == PlaybackState::Paused; }
    // A provider retry changes the decoder URI but retains the logical queue URL.
    QUrl source() const { return m_queue.value(m_index); }
    QUrl effectiveSource() const { return m_media->source(); }
    int queueSize() const { return int(m_queue.size()); }
    quint64 entryId() const { return m_ids.value(m_index); }
    bool canGoNext() const {
        if (m_shuffle) return nextShuffleId() || (m_repeat == 1 && !pendingId() && !m_ids.isEmpty());
        return navigationIndex() + 1 < queueSize() || (!m_queue.isEmpty() && m_repeat == 1);
    }
    bool canGoPrevious() const {
        if (previousAtLimit()) return false;
        return seekable() || (m_shuffle ? pendingId() || m_order.previous() : navigationIndex() > 0);
    }
    int entryGeneration() const { return m_entryGeneration; }
    Q_INVOKABLE void seekEntry(int generation, qint64 position);
    void stop();
    bool seekable() const { return !m_retryRequired && m_media->isSeekable() && duration() > 0 && !unsafeMp3Seek(); }
    qint64 position() const { return m_media->position(); }
    qint64 duration() const;
    double preferredPlaybackRate() const { return m_preferredRate; }
    void setPreferredPlaybackRate(double rate);
    double playbackRate() const { return m_media->playbackRate(); }
    double minimumPlaybackRate() const { return m_variableRate ? MinRate : 1.; }
    double maximumPlaybackRate() const { return m_variableRate ? MaxRate : 1.; }
    qreal volume() const { return m_masterVolume; }
    QVariantList waveform() const { return m_waveform; }
    QVariantMap scopeFrame() const { return m_scopeFrame; }
    qint64 scopeSequence() const { return m_scopeSequence; }
    qreal scopeRms() const { return m_scopeFrame.value("rms").toDouble(); }
    QVariantMap spectrogramFrame() const { return m_spectrogramFrame; }
    QVariantMap stereoFrame() const { return m_stereoFrame; }
    int liveAnalysisMode() const { return m_liveAnalysisMode; }
    void setLiveAnalysisMode(int mode);
    bool visualizationActive() const { return m_visualizationActive; }
    void setVisualizationActive(bool active);
    QVariantList spectrum() const { return m_spectrum; }
    bool shuffle() const { return m_shuffle; }
    int repeat() const { return m_repeat; }
    int transitionMode() const { return m_transitionMode; }
    int transitionDuration() const { return m_transitionDuration; }
    bool transitioning() const { return m_pendingIndex >= 0 || m_fading; }
    void setTransitionMode(int mode);
    void setTransitionDuration(int milliseconds);
    bool autoTransitions() const { return m_autoTransitions; }
    bool manualTransitions() const { return m_manualTransitions; }
    void setAutoTransitions(bool enabled);
    void setManualTransitions(bool enabled);
    QString language() const { return m_language; }
    void setLanguage(const QString &code);
    QVariantList availableLanguages() const;
    void retranslate();

    Q_INVOKABLE void enqueue(QUrl url);
    Q_INVOKABLE void enqueueMany(const QVariantList &urls);
    bool queueBuilding() const { return bool(m_queueCancel); }
    Q_INVOKABLE bool enqueueFiles(const QList<QUrl> &files);
    Q_INVOKABLE void cancelQueueBuild();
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
    Q_INVOKABLE QString createFolderPlaylist(const QString &name, const QUrl &folder, bool recursive, bool liveLink = false);
    Q_INVOKABLE void createFolderPlaylistAsync(const QString &name, const QUrl &folder, bool recursive, bool liveLink = false);
    Q_INVOKABLE bool isFolderLinkedPlaylist(const QString &name) const;
    Q_INVOKABLE QString playlistLinkedFolder(const QString &name) const;
    Q_INVOKABLE bool unlinkFolderPlaylist(const QString &name);
    Q_INVOKABLE void refreshFolderPlaylists();
    Q_INVOKABLE void refreshFolderPlaylist(const QString &name);
    Q_INVOKABLE QString importPlaylist(const QString &name, const QUrl &file);
    Q_INVOKABLE bool exportPlaylist(const QString &name, const QUrl &file);
    QString watchRoot() const { return m_watchRoot; }
    Q_INVOKABLE void watchFolder(const QUrl &folder);
    Q_INVOKABLE void scanFolder(const QUrl &folder);
    QString resonanceStatus() const { return m_resonanceStatus; }
    Q_INVOKABLE void setResonanceHistory(const QUrl &file);
    Q_INVOKABLE void refreshResonanceHistory();
    Q_INVOKABLE void scanDeviceMusic();
    // Counts the live selection and its delivered text, without retaining a
    // second copy. Image bytes are for the worker's input, not Qt's GPU cache.
    struct DetailUsage {
        quint64 reads=0, releases=0, stale=0;
        qsizetype fieldBytes=0, lyricBytes=0, imageBytes=0;
        int leases=0, jobs=0;
    };
    DetailUsage detailUsage() const {
        auto result=m_detailUsage;
        result.jobs=int(m_detailJob)+int(detailsActive() && !m_metadataSource.isEmpty());
        return result;
    }
    bool retainDetails(const QUrl &url) {
        if (url.isEmpty() || url!=m_detailUrl) return false;
        ++m_detailUsage.leases;
        return true;
    }
    void releaseDetails(const QUrl &url) {
        if (url.isEmpty() || url!=m_detailUrl) return;
        if (m_detailUsage.leases>1) --m_detailUsage.leases;
        else closeTrackDetails();
    }
    bool detailsActive() const { return !m_detailUrl.isEmpty(); }
    Q_INVOKABLE void closeTrackDetails();
    Q_INVOKABLE void requestTrackMetadata(const QUrl &url);
    bool metadataIndexing() const { return m_metadataIndexing; }
    QString metadataIndexStatus() const;
    Q_INVOKABLE void startMetadataIndex();
    Q_INVOKABLE void cancelMetadataIndex();
    Q_INVOKABLE QVariantMap trackMetadata(const QUrl &url) const;
    Q_INVOKABLE QUrl trackArtwork(const QUrl &url) const;
    void deviceMusicPermissionResult(bool granted);
    Q_INVOKABLE bool addLibraryTracks(const QVariantList &urls);
    Q_INVOKABLE void addLibraryTracksAsync(const QVariantList &urls);
    Q_INVOKABLE void playAt(int index);
    Q_INVOKABLE void move(int from, int to);
    Q_INVOKABLE void remove(int index);
    Q_INVOKABLE void clearQueue();
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void play();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void seek(qint64 position);
    QStringList outputNames() const;
    int outputIndex() const;
    void setOutputIndex(int index);
    void setVolume(qreal volume);
    Q_INVOKABLE void toggleMute();
    void setShuffle(bool enabled);
    void setRepeat(int mode);
    void save();

signals:
    void activeTagsChanged();
    void outputsChanged();
    void queueChanged();
    void queueBuildingChanged();
    void libraryChanged();
    void libraryFieldChanged();
    void watchRootChanged();
    void libraryBusyChanged();
    void resonanceStatusChanged();
    void libraryImportProgressChanged();
    void libraryScanFinished(bool success);
    void trackDetailsClosed();
    void trackMetadataReady(const QUrl &url, const QVariantMap &metadata);
    void metadataIndexingChanged();
    void indexedSummaryChanged();
    void trackArtworkReady(const QUrl &url, const QUrl &artwork);
    void playlistsChanged();
    void selectedPlaylistCountChanged();
    void playlistBusyChanged();
    void folderPlaylistCreated(const QString &name);
    void stateChanged();
    void positionChanged();
    void audioChanged();
    void liveAnalysisModeChanged();
    void visualizationActiveChanged();
    void transitionSettingsChanged();
    void languageChanged();
    void uiRetranslated();

private:
    void select(int index, bool backward = false);
    void selectAfterRemoval(int fallback);
    void restorePosition();
    void refreshLibrary();
    void refreshPlaylistCache();
    void notifyPlaylistsChanged();
    void initializeResonanceDiscovery();
    void rebuildResonanceCandidates();
    void setResonanceStatus(const QString &status);
    void syncResonanceLibrary();
    QString resonanceTitle(const QUrl &url) const;
    QString displayLabel(const QUrl &url) const;
    void refreshLibraryModel();
    void queuePlaybackMetadata();
    void writePlaybackMetadata();
    bool m_metadataWriteScheduled = false, m_metadataWriteActive = false;
    void finishMetadataProbe(bool success);
    void nextMetadataProbe();
    void beginMetadataProbe(const QUrl &url);
    void deliverDetails(const QUrl &url, const QMediaMetaData &metadata);
    void startLibraryImport(std::function<QList<QUrl>(LibraryImportControl *)> collect, const QString &source = QStringLiteral("manual"));
    bool storeLibraryTracks(const QList<QUrl> &tracks);
    bool playlistError(const QString &message);
    // A committed row edit identifies duplicates that a URL snapshot cannot.
    struct PlaylistEdit {
        int from;
        int to; // Negative destination removes the row.
        bool matches(QList<QUrl> previous, const QList<QUrl> &tracks) const;
    };
    bool playlistEdited(const QString &name, PlaylistEdit edit = {-1, -1});
    void appendQueueGroup(const QString &playlist, int count);
    int queueGroupIndex(int row) const;
    void refreshQueueModel();
    void restoreQueueGroups(int storedCount, const QVariantList &stored);
    void syncQueuedPlaylist(const QString &name, PlaylistEdit edit = {-1, -1});
    void rebuildQueueGroups(const QString &playlist, int removedGroup, PlaylistEdit edit = {-1, -1});
    int resonancePlaylistCount() const;
    QVariantList resonancePlaylistRows(int first = 0, int limit = -1) const;
    bool storePlaylist(const QString &name, const QList<QUrl> &tracks, bool overwrite, bool allowEmpty = false);
    QList<QUrl> readPlaylist(const QString &name) const;
    void replaceQueue(const QList<QUrl> &tracks, int index, bool startPlaying, const QString &playlist = {});
    void analyze(const QAudioBuffer &buffer);
    void clearAnalysis();
    void tracePlayback(const char *event, const QAudioBuffer *pcm = nullptr) const;
    QElapsedTimer m_traceClock;
    bool m_firstPcm = false, m_firstPosition = false;
    void failPlayback(const QString &error);
    void connectDeck(QMediaPlayer *media, QAudioBufferOutput *tap);
    void syncSystemAudioOutput();
    void applyAudioOutput(bool pinnedDefault);
    void checkMp3Duration();
    bool unsafeMp3Seek() const;
    QFutureWatcher<qint64> *m_mp3Probe = nullptr;
    qint64 m_mp3Duration = 0; // -1 pending, 0 use backend, positive counted frame duration
    int navigationIndex() const { return m_pendingIndex >= 0 && !m_automatic ? m_pendingIndex : m_index; }
    quint64 pendingId() const { return m_automatic ? 0 : m_ids.value(m_pendingIndex); }
    bool previousAtLimit() const {
        // A pending return to row zero cannot go back further. Shuffle
        // consumes one history visit at handoff, so wait for it to commit.
        return m_pendingBackward && pendingId() && (m_shuffle || m_pendingIndex == 0);
    }
    void appendIds();
    void prepareFiles(const QList<QUrl> &files, int offset = -1);
    void finishAppend(int count);
    void cancelTransitionForEdit();
    void publishQueueEdit();
    void cancelAutomaticWrap();
    quint64 nextShuffleId() const {
        // Until a manual Previous commits, Next returns to the outgoing deck.
        return m_pendingBackward && pendingId() ? entryId() : m_order.next(pendingId());
    }
    int nextIndex();
    void navigate(int index, bool backward = false);
    // Playing records intent. Focus and decoder progress refine it in playbackState().
    PlaybackState m_transport = PlaybackState::Stopped;
    bool m_retryRequired = false;
    bool m_focusRequired = false, m_focusGranted = false, m_interrupted = false;
    qint64 m_focusSerial = 0;
    QSet<QUrl> m_failedSources;
    int m_entryGeneration = 0;
    bool m_automatic = false;
    bool beginTransition(int index, bool automatic, bool backward = false);
    void startIncoming();
    void activateIncoming();
    bool cancelTransition();
    void fallbackTransition();
    void tickTransition();
    void maybeTransition();
    void applyTransitionGains();
    QMediaPlayer *otherMedia() { return m_media == &m_deckA ? &m_deckB : &m_deckA; }
    QAudioOutput *otherAudio() { return m_audio == &m_outputA ? &m_outputB : &m_outputA; }
    QMediaDevices m_mediaDevices;
    QList<QAudioDevice> m_outputs;
    QByteArray m_outputId;
#ifdef MUSICPLAYER_PULSE
    std::unique_ptr<class PulseOutputWatch> m_outputWatch;
    void watchOutput();
#endif
    QAudioOutput m_outputA, m_outputB;
    QAudioBufferOutput m_tapA, m_tapB;
    QMediaPlayer m_deckA, m_deckB;
    QMediaPlayer m_metadataProbe;
    QTimer m_metadataTimeout;
    QUrl m_metadataSource, m_detailUrl;
    QString m_detailRevision;
    DetailUsage m_detailUsage;
    void releaseDetailPayload();
    bool m_detailJob = false;
    bool m_metadataIndexing = false;
    QString m_metadataCursor;
    int m_metadataIndexed = 0, m_metadataFailed = 0;
    quint64 m_metadataGeneration = 0;
    QMediaPlayer *m_media = &m_deckA;
    QAudioOutput *m_audio = &m_outputA;
    QTimer m_transitionTimer;
    void armPlaybackDeadline();
    void scheduleZeroStartRecovery();
    void scheduleIncomingZeroStartRecovery();
    void suspendPlayback();
    void recoverStream(bool checkServer);
    void finishStreamCheck(bool transient);
    void cancelStreamRetry();
    static constexpr int MaxStreamRetries = 2;
    QTimer m_streamRetry{this};
    QNetworkReply *m_streamProbe = nullptr;
    int m_streamAttempts = 0;
    qint64 m_streamPosition = 0;
    QTimer m_watchdog{this};
    qint64 m_watchdogPosition = 0;
    QTimer m_zeroStartTimer{this};
    QTimer m_incomingZeroStartTimer{this};
    bool m_zeroStartRecovered = false;
    bool m_incomingZeroStartRecovered = false;
    int m_zeroStartGeneration = 0;
    quint64 m_incomingZeroStartSerial = 0;
    QElapsedTimer m_transitionClock;
    QElapsedTimer m_pendingClock;
    static constexpr double MinRate = 0.5, MaxRate = 2.;
    double m_preferredRate = 1.;
    bool m_variableRate = true;
    void applyPlaybackRate();
    qreal m_masterVolume = 0.7;
    qreal m_unmutedVolume = 0.7;
    qreal m_progress = 0;
    qreal m_outgoingGain = 1;
    bool m_recovering = false;
    int m_transitionMode = 0, m_transitionDuration = 5000;
    int m_pendingIndex = -1, m_fadeLength = 0;
    bool m_fading = false, m_incomingStarted = false, m_transitionGuard = false;
    bool m_fadeOut = false;
    quint64 m_attemptedSuccessor = 0;
    quint64 m_manualFallback = 0;
    bool m_autoTransitions = true, m_manualTransitions = true;
    quint64 m_transitionSerial = 0;
    QSettings m_settings;
    QSqlDatabase m_libraryDb;
    PlaylistStore m_playlistStore;
    QStringList m_cachedPlaylists;
    QStringList m_cachedEditablePlaylists;
    QVariantList m_cachedPlaylistSummaries;
    QSet<QString> m_cachedMirrorPlaylists;
    QSet<QString> m_cachedFolderLinkedPlaylists;
    bool m_hasContentFolderLinks = false;
    QueueTrackModel m_queueModel;
    PagedTrackModel m_playlistModel, m_libraryModel;
    int m_libraryField = 0;
    QString m_libraryFilter;
    int m_libraryCount = 0;
    bool m_librarySearchIndexed = false;
    QString m_selectedPlaylist;
    QString m_resonancePlaylistName = QStringLiteral("YoungLion Resonance Studio");
    using QueueGroup = younglion::QueueGroup;
    QList<QueueGroup> m_queueGroups;
    QList<QUrl> m_queue;
    QList<quint64> m_ids;
    quint64 m_lastId = 0;
    struct QueueIndex {
        QHash<quint64, int> byId;
        QHash<QUrl, int> first;
        QList<int> omitted;
        void append(quint64 id, const QUrl &url, int row) {
            if (younglion::checkpoint::sessionOnly(url)) omitted.append(row);
            byId.insert(id, row);
            if (!first.contains(url)) first.insert(url, row);
        }
        void rebuild(const QList<quint64> &ids, const QList<QUrl> &urls) {
            omitted.clear();
            byId.clear();
            first.clear();
            byId.reserve(ids.size());
            for (int i = 0; i < ids.size(); ++i) append(ids.at(i), urls.at(i), i);
        }
    } m_queueIndex;
    std::shared_ptr<std::atomic_bool> m_queueCancel;
    younglion::ShuffleOrder m_order;
    bool m_pendingBackward = false;
    QVariantList m_waveform;
    QVariantMap m_scopeFrame;
    younglion::WaveformScope m_scope;
    younglion::WaveformScope::Frame m_scopeScratch;
    QElapsedTimer m_scopePublishClock;
    younglion::DisplayBudget m_displayBudget;
    QVector<float> m_monoScratch, m_analysisScratch, m_rightScratch;
    qint64 m_scopeSequence = 0;
    int m_scopeChannels = 0, m_scopeRate = 0;
    int m_spectrumWindowSize = 0, m_spectrumRate = 0;
    QVector<float> m_spectrumWindow;
    double m_spectrumCoefficients[32] = {};
    younglion::Spectrogram m_spectrogram;
    QVariantMap m_spectrogramFrame, m_stereoFrame;
    int m_liveAnalysisMode = 0;
    bool m_visualizationActive = true;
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
    QString m_language = QStringLiteral("system");
    bool m_playlistBusy = false;
    void scanChangedFolder();
    QFileSystemWatcher m_folderWatcher;
    QString m_watchRoot;
    QSet<QString> m_changedFolders;
    QTimer m_folderDebounce;
    QFileSystemWatcher m_playlistFolderWatcher;
    QTimer m_playlistFolderDebounce;
    QTimer m_playlistZeroByteRetry;
    QTimer m_androidFolderTimer;
    QHash<QString, QStringList> m_watchedPlaylistDirs;
    QSet<QString> m_dirtyLinkedPlaylists;
    bool m_playlistFolderScanActive = false;
    int m_playlistZeroByteRetries = 0;
    void rebuildPlaylistFolderWatchers();
    void queueLinkedPlaylistSync(const QString &name);
    void syncNextLinkedPlaylist();
    bool m_libraryBusy = false;
    std::shared_ptr<LibraryImportControl> m_importControl;
    QTimer m_importProgressTimer;
    QFileSystemWatcher m_resonanceWatcher, m_outputWatcher;
    QTimer m_resonanceDebounce;
    QStringList m_resonanceCandidates;
    QHash<QString,QPair<qint64,qint64>> m_resonanceFingerprints;
    QString m_resonanceStatus;
    bool m_resonanceDirty = false;
    bool largeQueue() const;
    void requestSave();
    void writeCheckpoint();
    void finishWrite();
    QThreadPool m_checkpointPool;
    QTimer m_saveTimer;
    QFutureWatcher<bool> *m_queueWrite = nullptr;
    bool m_savePending = false;
    bool m_queueDirty = true;
};
