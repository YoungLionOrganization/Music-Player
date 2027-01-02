#include "Player.h"
#include "Mp3Duration.h"
#include "LibrarySearch.h"
#include "LibrarySources.h"
#include "TrackMetadata.h"
#include "ArtworkCache.h"
#include "LinkAssets.h"
#include "DetailFields.h"
#include "AppLocale.h"

#include <QAudioBuffer>
#include <QAudioDevice>
#include <QCoreApplication>
#ifdef MUSICPLAYER_PULSE
#include "PulseOutputWatch.h"
#include <QCryptographicHash>
#endif
#include <QGuiApplication>
#include <QDir>
#include <QDirIterator>
#include <QDebug>
#include <QLoggingCategory>
#include <QFileInfo>
#include <QSet>
#include <QFile>
#include <QSaveFile>
#include <QScopedValueRollback>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDateTime>
#include <QStringDecoder>
#include <QRegularExpression>
#include <QMap>
#include <QFutureWatcher>
#include <QPromise>
#include <QThreadPool>
#include <memory>
#include <algorithm>
#include <QMediaMetaData>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QMetaEnum>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTimer>
#include <QUuid>
#include <QPointer>

#include <cmath>
#ifdef Q_OS_ANDROID
#include <QJniObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QCache>
#include <QMutex>
#endif

Q_LOGGING_CATEGORY(playbackLog, "younglion.playback", QtWarningMsg)

namespace {
#ifdef Q_OS_ANDROID
QMutex folderObserverMutex;
QPointer<Player> s_folderObserverPlayer;
QMutex documentNamesMutex;
QCache<QString, QString> documentNames(50000);
QCache<QString, QString> documentIdentities(50000);

QString documentKey(const QUrl &url)
{
    return url.toString(QUrl::FullyEncoded);
}

void rememberDocumentName(const QUrl &url, const QString &name)
{
    if (name.isEmpty())
        return;
    QMutexLocker lock(&documentNamesMutex);
    documentNames.insert(documentKey(url), new QString(name));
}

QString documentIdentity(const QUrl &url)
{
    QMutexLocker lock(&documentNamesMutex);
    if (const auto *value = documentIdentities.object(documentKey(url))) return *value;
    return {};
}

void persistDocument(const QUrl &url)
{
    if (url.scheme() != "content")
        return;
    const auto context = QNativeInterface::QAndroidApplication::context();
    if (context.isValid())
        QJniObject::callStaticMethod<void>("xyz/younglion/musicplayer/AudioDocuments",
            "queueRead", "(Landroid/content/Context;Ljava/lang/String;)V",
            context.object(), QJniObject::fromString(documentKey(url)).object<jstring>());
}

QList<QUrl> decodeAndroidTracks(const QJniObject &result, LibraryImportControl *control)
{
    if (!result.isValid() || (control && control->cancelled()))
        return {};
    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(result.toString().toUtf8(), &error);
    if (error.error != QJsonParseError::NoError || !document.isArray()) {
        if (control) control->collectionError = Player::tr("Invalid audio provider response.");
        return {};
    }
    const auto rows = document.array();
    struct Entry { QUrl url; QString title; };
    QList<Entry> entries;
    entries.reserve(rows.size());
    for (const auto &value : rows) {
        if (control && control->cancelled()) return {};
        const auto row = value.toObject();
        const QUrl url(row.value("url").toString(), QUrl::StrictMode);
        if (!url.isValid() || url.scheme() != "content" || url.authority().isEmpty())
            continue;
        const auto title = row.value("title").toString();
        rememberDocumentName(url, title);
        const auto identity = row.value("identity").toString();
        if (!identity.isEmpty()) {
            QMutexLocker lock(&documentNamesMutex);
            documentIdentities.insert(documentKey(url),new QString(identity));
        }
        if (control && row.contains("duration")) {
            control->providerTags.insert(documentKey(url), QVariantMap{
                {"title",row.value("tagTitle").toString()},{"artist",row.value("artist").toString()},
                {"album",row.value("album").toString()},{"duration",row.value("duration").toVariant()},
                {"size",row.value("size").toVariant()},{"modified",row.value("modified").toVariant()}});
        }
        entries.append({url, title});
    }
    if (control && control->cancelled()) return {};
    std::sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
        const int order = QString::compare(a.title, b.title, Qt::CaseInsensitive);
        return order == 0 ? documentKey(a.url) < documentKey(b.url) : order < 0;
    });
    QList<QUrl> tracks;
    tracks.reserve(entries.size());
    for (const auto &entry : entries) {
        if (control && control->cancelled()) return {};
        tracks.append(entry.url);
    }
    return tracks;
}

QList<QUrl> androidFolderTracks(const QUrl &folder, bool recursive, LibraryImportControl *control)
{
    const auto context = QNativeInterface::QAndroidApplication::context();
    if (!context.isValid()) return {};
    return decodeAndroidTracks(QJniObject::callStaticObjectMethod(
        "xyz/younglion/musicplayer/AudioDocuments", "scan",
        "(Landroid/content/Context;Ljava/lang/String;ZJ)Ljava/lang/String;",
        context.object(), QJniObject::fromString(documentKey(folder)).object<jstring>(),
        jboolean(recursive), jlong(reinterpret_cast<quintptr>(control))), control);
}

QList<QUrl> androidDeviceTracks(LibraryImportControl *control)
{
    const auto context = QNativeInterface::QAndroidApplication::context();
    if (!context.isValid()) return {};
    return decodeAndroidTracks(QJniObject::callStaticObjectMethod(
        "xyz/younglion/musicplayer/AudioDocuments", "scanMediaStore",
        "(Landroid/content/Context;J)Ljava/lang/String;",
        context.object(), jlong(reinterpret_cast<quintptr>(control))), control);
}
#endif

bool accessibleFolder(const QUrl &folder)
{
#ifdef Q_OS_ANDROID
    // Do not query a SAF provider on the UI thread. The worker validates access.
    if (folder.scheme() == "content")
        return folder.isValid() && !folder.authority().isEmpty();
#endif
    return folder.isLocalFile() && QFileInfo(folder.toLocalFile()).isDir();
}

QString folderTitle(const QUrl &folder)
{
    if (folder.isLocalFile())
        return QFileInfo(QDir::cleanPath(folder.toLocalFile())).fileName();
    // External storage document IDs contain a path, but opaque provider IDs
    // are not necessarily human-readable. Use a neutral fallback there.
    const auto path = folder.path(QUrl::FullyDecoded);
    return path.section('/', -1).section(':', -1);
}

QString labelFor(const QUrl &url)
{
#ifdef Q_OS_ANDROID
    if (url.scheme() == "content") {
        {
            QMutexLocker lock(&documentNamesMutex);
            if (const auto *cached = documentNames.object(documentKey(url)))
                return *cached;
        }
        // Avoid a provider IPC for every row when restoring a large playlist.
        // Scans supply provider display names; external-storage IDs expose filenames.
        const auto name = url.path(QUrl::FullyDecoded).section('/', -1).section(':', -1);
        if (!name.isEmpty())
            return name;
    }
#endif
    if (url.isLocalFile() || url.scheme() == "content") {
        const auto name = url.fileName();
        if (!name.isEmpty())
            return name;
    }
    return url.toDisplayString(QUrl::RemoveUserInfo);
}

bool isStream(const QUrl &url)
{
    return (url.scheme() == "http" || url.scheme() == "https") && !url.host().isEmpty();
}

bool supported(const QUrl &url)
{
    if (!url.isValid() || url.isEmpty())
        return false;
    if (url.isLocalFile())
        return !url.toLocalFile().isEmpty() && !url.path().isEmpty();
#ifdef Q_OS_ANDROID
    if (url.scheme() == "content")
        return !url.authority().isEmpty();
#endif
    return isStream(url);
}

QList<QUrl> folderTracks(const QUrl &folder, bool recursive, LibraryImportControl *control = nullptr)
{
#ifdef Q_OS_ANDROID
    if (folder.scheme() == "content")
        return androidFolderTracks(folder, recursive, control);
#endif
    QList<QUrl> tracks;
    if (!folder.isLocalFile())
        return tracks;
    const QString root = QFileInfo(folder.toLocalFile()).canonicalFilePath();
    if (root.isEmpty() || !QFileInfo(root).isDir())
        return tracks;
    const QSet<QString> extensions{"mp3", "flac", "ogg", "oga", "opus", "wav", "wave",
                                   "m4a", "aac", "wma", "aiff", "aif", "alac", "mka", "ac3", "ape", "wv"};
    QSet<QString> seen;
    auto filters = QDir::Files | QDir::Readable | QDir::NoSymLinks;
    if (control && !control->changedFolder.isEmpty()) filters |= QDir::Dirs | QDir::NoDotAndDotDot;
    QDirIterator files(root, filters,
                       recursive ? QDirIterator::Subdirectories : QDirIterator::NoIteratorFlags);
    while (files.hasNext()) {
        if (control && control->cancelled()) return {};
        const QFileInfo info(files.next());
        if (filters.testFlag(QDir::Dirs) && info.isDir()) {
            if (control->directories.size() < 256) control->directories.insert(info.absoluteFilePath());
            continue;
        }
        if (!extensions.contains(info.suffix().toLower()))
            continue;
        const QString path = info.canonicalFilePath();
        if (path.isEmpty() || seen.contains(path))
            continue;
        seen.insert(path);
        tracks.append(QUrl::fromLocalFile(path));
        if (control) control->found.fetch_add(1);
    }
    std::sort(tracks.begin(), tracks.end(), [](const QUrl &a, const QUrl &b) {
        const QString left = a.toLocalFile(), right = b.toLocalFile();
        const int order = QString::compare(left, right, Qt::CaseInsensitive);
        return order == 0 ? left < right : order < 0;
    });
    return tracks;
}

QUrl canonicalFolderUrl(const QUrl &folder)
{
    if (folder.isLocalFile()) {
        const QString canonical = QFileInfo(folder.toLocalFile()).canonicalFilePath();
        return canonical.isEmpty() ? QUrl() : QUrl::fromLocalFile(canonical);
    }
#ifdef Q_OS_ANDROID
    if (folder.scheme() == "content" && folder.isValid() && !folder.authority().isEmpty()) {
        persistDocument(folder);
        return folder;
    }
#endif
    return {};
}

struct LinkedFolderScanResult {
    QList<QUrl> tracks;
    QSet<QString> directories;
    bool sawZeroByte = false;
};

LinkedFolderScanResult scanLinkedFolder(const QUrl &folder, bool recursive)
{
    LinkedFolderScanResult result;
#ifdef Q_OS_ANDROID
    if (folder.scheme() == "content") {
        result.tracks = androidFolderTracks(folder, recursive, nullptr);
        return result;
    }
#endif
    if (!folder.isLocalFile())
        return result;
    const QString root = QFileInfo(folder.toLocalFile()).canonicalFilePath();
    if (root.isEmpty() || !QFileInfo(root).isDir())
        return result;
    result.directories.insert(root);
    const QSet<QString> extensions{"mp3", "flac", "ogg", "oga", "opus", "wav", "wave",
                                   "m4a", "aac", "wma", "aiff", "aif", "alac", "mka", "ac3", "ape", "wv"};
    QSet<QString> seen;
    auto filters = QDir::Files | QDir::Readable | QDir::NoSymLinks;
    if (recursive) filters |= QDir::Dirs | QDir::NoDotAndDotDot;
    QDirIterator it(root, filters,
                    recursive ? QDirIterator::Subdirectories : QDirIterator::NoIteratorFlags);
    while (it.hasNext()) {
        const QFileInfo info(it.next());
        if (info.isDir()) {
            if (recursive && result.directories.size() < 256) {
                const QString canonicalDir = info.canonicalFilePath();
                if (!canonicalDir.isEmpty()) result.directories.insert(canonicalDir);
            }
            continue;
        }
        if (!extensions.contains(info.suffix().toLower()))
            continue;
        if (info.size() == 0) {
            result.sawZeroByte = true;
            continue;
        }
        const QString path = info.canonicalFilePath();
        if (path.isEmpty() || seen.contains(path))
            continue;
        seen.insert(path);
        result.tracks.append(QUrl::fromLocalFile(path));
    }
    std::sort(result.tracks.begin(), result.tracks.end(), [](const QUrl &a, const QUrl &b) {
        const QString left = a.toLocalFile(), right = b.toLocalFile();
        const int order = QString::compare(left, right, Qt::CaseInsensitive);
        return order == 0 ? left < right : order < 0;
    });
    return result;
}
}

#ifdef Q_OS_ANDROID
extern "C" JNIEXPORT jboolean JNICALL
Java_xyz_younglion_musicplayer_AudioDocuments_reportScanProgress(JNIEnv *, jclass, jlong handle, jint found)
{
    auto *control = reinterpret_cast<LibraryImportControl *>(static_cast<quintptr>(handle));
    if (!control) return JNI_TRUE;
    control->found.store(found);
    return control->cancelled() ? JNI_FALSE : JNI_TRUE;
}

extern "C" JNIEXPORT void JNICALL
Java_xyz_younglion_musicplayer_AudioDocuments_folderContentsChanged(JNIEnv *, jclass)
{
    QPointer<Player> target;
    {
        QMutexLocker lock(&folderObserverMutex);
        target = s_folderObserverPlayer;
    }
    if (target)
        QMetaObject::invokeMethod(target, "refreshFolderPlaylists", Qt::QueuedConnection);
}
#endif

#ifdef MUSICPLAYER_PULSE
static constexpr auto linuxOutputKey = "audio/linuxOutput";

static QByteArray outputFingerprint(const QByteArray &id)
{
    // Pulse sink names can contain a Bluetooth address. Store neither the
    // raw identifier nor a potentially ambiguous display name.
    return QCryptographicHash::hash(id, QCryptographicHash::Sha256);
}
#endif

Player::Player(QObject *parent)
    : QObject(parent), m_mediaDevices(this), m_outputA(this), m_outputB(this)
{
    m_traceClock.start();
#ifdef MUSICPLAYER_PULSE
    const auto savedOutput = m_settings.value(linuxOutputKey).toByteArray();
    if (!savedOutput.isEmpty()) {
        for (const auto &device : QMediaDevices::audioOutputs()) {
            if (!device.id().isEmpty() && outputFingerprint(device.id()) == savedOutput) {
                m_outputId = device.id();
                break;
            }
        }
        if (m_outputId.isEmpty()) m_settings.remove(linuxOutputKey);
        else watchOutput();
    }
#endif
    // A default-constructed QAudioOutput resolves the current default device,
    // but does not bind its device property to later system default changes.
    connect(&m_mediaDevices, &QMediaDevices::audioOutputsChanged,
            this, &Player::syncSystemAudioOutput);
    syncSystemAudioOutput();
    m_deckA.setAudioOutput(&m_outputA);
    m_deckB.setAudioOutput(&m_outputB);
    m_deckA.setAudioBufferOutput(&m_tapA);
    m_deckB.setAudioBufferOutput(&m_tapB);
    setPreferredPlaybackRate(m_settings.value("playback/rate", 1.).toDouble());
    const double storedVolume=m_settings.value("volume",0.7).toDouble();
    m_masterVolume=std::isfinite(storedVolume) ? qBound(0.0,storedVolume,1.0) : 0.7;
    const double unmuted = m_settings.value("playback/unmutedVolume").toDouble();
    if (m_masterVolume > 0) m_unmutedVolume = m_masterVolume;
    else if (unmuted > 0 && unmuted <= 1) m_unmutedVolume = unmuted;
    m_outputA.setVolume(m_masterVolume);
    m_outputB.setVolume(0);
    m_shuffle = m_settings.value("shuffle",false).toBool();
    m_repeat = qBound(0,m_settings.value("repeat",0).toInt(),2);
    m_transitionMode = qBound(0,m_settings.value("transition/mode",0).toInt(),3);
    m_transitionDuration = qBound(500,m_settings.value("transition/duration",5000).toInt(),12000);
    m_autoTransitions = m_settings.value("transition/automatic",true).toBool();
    m_manualTransitions = m_settings.value("transition/manual",true).toBool();
    m_language = AppLocale::normalizePreference(m_settings.value("Appearance/language", QStringLiteral("system")).toString());
    m_streamRetry.setSingleShot(true);
    m_streamRetry.setTimerType(Qt::PreciseTimer);
    connect(&m_streamRetry, &QTimer::timeout, this, [this] {
        if (playRequested() && !interrupted()) play();
    });
    m_watchdog.setObjectName("playbackWatchdog");
    m_watchdog.setSingleShot(true);
    m_watchdog.setTimerType(Qt::PreciseTimer);
    m_watchdog.setInterval(15000);
    connect(&m_watchdog, &QTimer::timeout, this, [this] {
        if (!playRequested() || (m_focusRequired && !m_focusGranted)) return;
        tracePlayback("stall");
        if (isStream(source()) && m_firstPosition) {
            recoverStream(false);
            return;
        }
        m_watchdog.stop();
        m_zeroStartTimer.stop();
        m_retryRequired = true;
        m_transport = PlaybackState::Failed;
        m_error = tr("Playback stopped responding. Press Play to retry.");
        suspendPlayback();
        cancelTransition();
        clearAnalysis();
        emit stateChanged();
        requestSave();
    });
    // Work around Qt 6.8.3 QTBUG-135307: MP3s with embedded attached_pic art
    // and positive encoder delay stall at BufferedMedia/position 0 with no PCM
    // because the demuxer drops the file on AV_NOPTS_VALUE underflow. A single
    // bounded seek to 0 recreates the demuxer past the attached_pic packet.
    for (auto *timer : {&m_zeroStartTimer, &m_incomingZeroStartTimer}) {
        timer->setSingleShot(true);
        timer->setTimerType(Qt::PreciseTimer);
        timer->setInterval(180);
    }
    connect(&m_zeroStartTimer, &QTimer::timeout, this, [this] {
        if (m_zeroStartGeneration != m_entryGeneration || m_zeroStartRecovered
            || !playRequested() || (m_focusRequired && !m_focusGranted) || interrupted()
            || !playing() || m_firstPcm || m_firstPosition || m_resume > 0
            || m_media->mediaStatus() != QMediaPlayer::BufferedMedia
            || m_media->position() != 0 || !m_media->isSeekable() || m_media->duration() <= 0)
            return;
        m_zeroStartRecovered = true;
        tracePlayback("recover-zero-start");
        m_media->setPosition(0);
    });
    connect(&m_incomingZeroStartTimer, &QTimer::timeout, this, [this] {
        auto *media = otherMedia();
        if (m_incomingZeroStartSerial != m_transitionSerial || m_incomingZeroStartRecovered
            || m_pendingIndex < 0 || m_pendingIndex >= m_queue.size() || !m_incomingStarted
            || media->source() != m_queue.at(m_pendingIndex)
            || media->mediaStatus() != QMediaPlayer::BufferedMedia
            || media->playbackState() != QMediaPlayer::PlayingState
            || media->position() != 0 || !media->isSeekable() || media->duration() <= 0)
            return;
        m_incomingZeroStartRecovered = true;
        media->setPosition(0);
    });
    m_transitionTimer.setTimerType(Qt::PreciseTimer);
    m_transitionTimer.setInterval(10);
    connect(&m_transitionTimer,&QTimer::timeout,this,&Player::tickTransition);
    connectDeck(&m_deckA,&m_tapA);
    connectDeck(&m_deckB,&m_tapB);
    m_queueModel.setLabel([this](const QUrl &url) { return displayLabel(url); });
    connect(this, &Player::queueChanged, this, [this] {
        m_queueDirty = true;
        refreshQueueModel();
    });
    connect(this, &Player::playlistsChanged, this, [this] {
        selectPlaylistModel(m_selectedPlaylist);
    });
    connect(qApp, &QCoreApplication::aboutToQuit, this, [this] { save(); m_settings.sync(); });
    if (auto *gui = qobject_cast<QGuiApplication *>(QCoreApplication::instance())) {
        connect(gui, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
            if (state == Qt::ApplicationActive) {
                // Some platforms suspend device notifications in background.
                syncSystemAudioOutput();
                refreshFolderPlaylists();
#ifdef Q_OS_ANDROID
                if (m_hasContentFolderLinks && !m_androidFolderTimer.isActive()) m_androidFolderTimer.start();
#endif
            } else {
                m_androidFolderTimer.stop();
                if (state == Qt::ApplicationSuspended) closeTrackDetails();
                save();
                m_settings.sync();
            }
        });
    }
    // A lifecycle flush must never queue behind a provider scan.
    m_checkpointPool.setMaxThreadCount(1);
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(25);
    connect(&m_saveTimer, &QTimer::timeout, this, &Player::writeCheckpoint);
    auto *checkpoint = new QTimer(this);
    checkpoint->setInterval(10000);
    connect(checkpoint, &QTimer::timeout, this, &Player::requestSave);
    checkpoint->start();
    m_importProgressTimer.setInterval(125);
    connect(&m_importProgressTimer, &QTimer::timeout, this, &Player::libraryImportProgressChanged);

    const auto data = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(data);
    if (!m_playlistStore.open(QDir(data).filePath("playlists.sqlite"), m_settings.value("playlists").toMap(), labelFor, supported))
        m_error = tr("The playlist database could not be opened or migrated. Existing settings were retained.");
    m_resonancePlaylistName = m_settings.value("resonance/playlistName", m_resonancePlaylistName).toString();
    if (m_resonancePlaylistName.isEmpty()) m_resonancePlaylistName = QStringLiteral("YoungLion Resonance Studio");
    while (m_playlistStore.contains(m_resonancePlaylistName)) m_resonancePlaylistName += QStringLiteral(" (automatic)");
    m_settings.setValue("resonance/playlistName", m_resonancePlaylistName);
    m_libraryDb = QSqlDatabase::addDatabase("QSQLITE", "music-library");
    m_libraryDb.setDatabaseName(QDir(data).filePath("library.sqlite"));
    if (m_libraryDb.open()) {
        QSqlQuery schema(m_libraryDb);
        schema.exec("PRAGMA journal_mode=WAL");
        schema.finish();
        schema.exec("CREATE TABLE IF NOT EXISTS tracks (url TEXT PRIMARY KEY, title TEXT NOT NULL)");
        schema.exec("CREATE INDEX IF NOT EXISTS tracks_title_order ON tracks(title COLLATE NOCASE, url)");
        schema.finish();
        m_librarySearchIndexed = younglion::installLibrarySearch(m_libraryDb);
        if (!m_librarySearchIndexed && !younglion::disableLibrarySearch(m_libraryDb)) {
            m_error = tr("The optional search index could not be disabled.");
            m_libraryDb.close();
        }
        if (m_libraryDb.isOpen() && (!younglion::installLibrarySources(m_libraryDb) || !younglion::installMetadata(m_libraryDb))) {
            m_error = tr("Unable to migrate library source tracking.");
            m_libraryDb.close();
        }
        refreshLibrary();
    }
    refreshPlaylistCache();
    m_metadataTimeout.setSingleShot(true);
    m_metadataTimeout.setInterval(5000);
    connect(&m_metadataTimeout, &QTimer::timeout, this, [this] { finishMetadataProbe(false); });
    connect(&m_metadataProbe, &QMediaPlayer::mediaStatusChanged, this, [this](auto status) {
        if (m_metadataSource.isEmpty()) return;
        if (status == QMediaPlayer::LoadedMedia || status == QMediaPlayer::BufferedMedia)
            QTimer::singleShot(0, this, [this, generation=m_metadataGeneration] {
                if (m_metadataGeneration == generation) finishMetadataProbe(true);
            });
        else if (status == QMediaPlayer::InvalidMedia)
            QTimer::singleShot(0, this, [this, generation=m_metadataGeneration] {
                if (m_metadataGeneration == generation) finishMetadataProbe(false);
            });
    });
    const bool legacy = !m_settings.contains("queueCheckpoint") &&
                        (m_settings.contains("queue") || m_settings.contains("queueGroups"));
    const auto checkpointState = younglion::checkpoint::read(m_settings);
    const auto storedQueue = checkpointState.value("queue").toStringList();
    bool validIndex = false;
    const int storedIndex = checkpointState.value("index", -1).toInt(&validIndex);
    int restoredIndex = -1;
    int nextAvailable = -1;
    for (qsizetype i = 0; i < storedQueue.size(); ++i) {
        const QUrl url(storedQueue.at(i), QUrl::StrictMode);
        if (!supported(url) || younglion::checkpoint::sessionOnly(url))
            continue;
        if (validIndex && i == storedIndex)
            restoredIndex = int(m_queue.size());
        if (nextAvailable < 0 && i >= storedIndex)
            nextAvailable = int(m_queue.size());
        m_queue.append(url);
    }
    appendIds();
    if (!m_queue.isEmpty()) {
        // Filtering unsupported entries must not shift the saved selection
        // to a different song or apply its saved seek offset to that song.
        const int track = restoredIndex >= 0 ? restoredIndex
            : (nextAvailable >= 0 ? nextAvailable : int(m_queue.size()) - 1);
        select(track);
        if (restoredIndex >= 0) {
            const auto offset = checkpointState.value("position", 0).toLongLong();
            if (offset > 0) m_resume = offset;
            restorePosition();
        }
    }
    restoreQueueGroups(int(storedQueue.size()), checkpointState.value("queueGroups").toList());
    if (storedQueue.size() != m_queue.size()) {
        // Remove unsafe legacy rows before handing control to a shell.
        save();
        m_settings.sync();
    } else if (legacy) {
        requestSave();
    }
    refreshQueueModel();
    const auto restoredGroups = m_queueGroups;
    QSet<QString> restoredPlaylists;
    for (const auto &group : restoredGroups)
        if (!group.playlist.isEmpty()) restoredPlaylists.insert(group.playlist);
    for (const auto &name : restoredPlaylists) syncQueuedPlaylist(name);
    initializeResonanceDiscovery();
    m_folderDebounce.setSingleShot(true);
    m_folderDebounce.setInterval(350);
    connect(&m_folderWatcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString &path) {
        if (!m_folderWatcher.directories().contains(path)) return;
        m_changedFolders.insert(path);
        m_folderDebounce.start();
    });
    connect(&m_folderDebounce, &QTimer::timeout, this, &Player::scanChangedFolder);
    connect(this, &Player::libraryBusyChanged, this, [this] {
        if (!m_libraryBusy && !m_changedFolders.isEmpty()) m_folderDebounce.start();
    });
    const auto watched = m_settings.value("library/watchRoot").toString();
    if (!watched.isEmpty() && m_libraryDb.isOpen() && QFileInfo(watched).canonicalFilePath() == watched)
        watchFolder(QUrl::fromLocalFile(watched));

    m_playlistFolderDebounce.setSingleShot(true);
    m_playlistFolderDebounce.setInterval(350);
    connect(&m_playlistFolderDebounce, &QTimer::timeout, this, &Player::syncNextLinkedPlaylist);
    m_playlistZeroByteRetry.setSingleShot(true);
    m_playlistZeroByteRetry.setInterval(1500);
    connect(&m_playlistZeroByteRetry, &QTimer::timeout, this, &Player::syncNextLinkedPlaylist);
    m_androidFolderTimer.setInterval(30000);
    connect(&m_androidFolderTimer, &QTimer::timeout, this, &Player::refreshFolderPlaylists);
    connect(&m_playlistFolderWatcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString &path) {
        m_playlistZeroByteRetries = 0;
        const auto direct = m_watchedPlaylistDirs.value(path);
        for (const auto &name : direct)
            queueLinkedPlaylistSync(name);
        const QString cleanPath = QDir::cleanPath(path);
        for (const auto &link : m_playlistStore.folderLinks()) {
            if (!link.recursive || !link.folder.isLocalFile()) continue;
            const QString root = QDir::cleanPath(link.folder.toLocalFile());
            if (!root.isEmpty() && (cleanPath == root || cleanPath.startsWith(root + '/')))
                queueLinkedPlaylistSync(link.playlist);
        }
    });
#ifdef Q_OS_ANDROID
    {
        QMutexLocker lock(&folderObserverMutex);
        s_folderObserverPlayer = this;
    }
#endif
    rebuildPlaylistFolderWatchers();
    QTimer::singleShot(0, this, &Player::refreshFolderPlaylists);
}

Player::~Player()
{
    cancelQueueBuild();
    if (m_queueWrite || m_savePending || largeQueue()) save();
    cancelStreamRetry();
#ifdef Q_OS_ANDROID
    {
        QMutexLocker lock(&folderObserverMutex);
        if (s_folderObserverPlayer == this) s_folderObserverPlayer.clear();
    }
    const auto context = QNativeInterface::QAndroidApplication::context();
    if (context.isValid())
        QJniObject::callStaticMethod<void>("xyz/younglion/musicplayer/AudioDocuments",
            "clearFolderWatchers", "(Landroid/content/Context;)V", context.object());
#endif
    m_playlistFolderDebounce.stop();
    m_playlistZeroByteRetry.stop();
    m_androidFolderTimer.stop();
    m_zeroStartTimer.stop();
    m_incomingZeroStartTimer.stop();
    if (m_mp3Probe) m_mp3Probe->cancel();
    if (m_importControl) m_importControl->cancel();
    m_transitionTimer.stop();
    m_deckA.disconnect(this);
    m_deckB.disconnect(this);
    m_tapA.disconnect(this);
    m_tapB.disconnect(this);
    m_deckA.stop();
    m_deckB.stop();
}

QStringList Player::outputNames() const
{
    QStringList names{tr("System default")};
    for (const auto &device : m_outputs) names.append(device.description());
    return names;
}

int Player::outputIndex() const
{
    for (int i = 0; i < m_outputs.size(); ++i)
        if (!m_outputId.isEmpty() && m_outputs[i].id() == m_outputId) return i + 1;
    return 0;
}

void Player::setOutputIndex(int index)
{
    if (index < 0 || index > m_outputs.size()) return;
    m_outputId = index ? m_outputs.at(index - 1).id() : QByteArray();
#ifdef MUSICPLAYER_PULSE
    if (m_outputId.isEmpty()) m_settings.remove(linuxOutputKey);
    else m_settings.setValue(linuxOutputKey, outputFingerprint(m_outputId));
    watchOutput();
#endif
    applyAudioOutput(false);
}

#ifdef MUSICPLAYER_PULSE
void Player::watchOutput()
{
    m_outputWatch.reset();
    if (m_outputId.isEmpty()) return;
    m_outputWatch = std::make_unique<PulseOutputWatch>(m_outputId, [this] {
        const auto removed = m_outputId;
        m_outputs.removeIf([&](const QAudioDevice &device) { return device.id() == removed; });
        setOutputIndex(0);
    });
}
#endif

void Player::syncSystemAudioOutput()
{
    // A row number is valid only for the snapshot shown to the user. Track
    // the selected ID through reorderings and fall back on disconnection.
    const int previous = outputIndex();
    const bool pinnedDefault = previous && m_outputs.at(previous - 1).isDefault();
    m_outputs = QMediaDevices::audioOutputs();
    applyAudioOutput(pinnedDefault);
}

void Player::applyAudioOutput(bool pinnedDefault)
{
    const int selected = outputIndex();
    if (!selected && !m_outputId.isEmpty()) {
        m_outputId.clear();
#ifdef MUSICPLAYER_PULSE
        m_settings.remove(linuxOutputKey);
        m_outputWatch.reset();
#endif
    }
    const auto device = selected ? m_outputs[selected - 1] : QMediaDevices::defaultAudioOutput();

    // Switch only the output route, never the media source, position, volume,
    // active deck or queue. Both decks must follow the same route
    // so an incoming crossfade cannot play through the previous device.
    for (auto *output : {&m_outputA, &m_outputB}) {
        if (!device.isNull() && output->device().id() != device.id())
            output->setDevice(device);
    }
#if defined(Q_OS_LINUX) && !defined(Q_OS_ANDROID)
    // PulseAudio can move a stream away from the former default even
    // when Qt still reports our pinned device. Rebind the sinks only.
    if (pinnedDefault && selected && !device.isDefault()) {
        for (auto *deck : {&m_deckA, &m_deckB}) {
            auto *output = deck->audioOutput();
            deck->setAudioOutput(nullptr);
            deck->setAudioOutput(output);
        }
    }
#else
    Q_UNUSED(pinnedDefault)
#endif
    emit outputsChanged();
}

qint64 Player::duration() const
{
    if (m_mp3Duration < 0) return 0;
    if (m_mp3Duration > 0 && m_media->duration() > 0) return m_mp3Duration;
    return m_media->duration();
}

bool Player::unsafeMp3Seek() const
{
    // Frame counting corrects length, but cannot repair the decoder's byte
    // mapping. Allow for encoder padding and small rounding differences.
    return m_mp3Duration > 0 && qAbs(m_media->duration() - m_mp3Duration) > 150;
}

void Player::checkMp3Duration()
{
    const auto url = source();
    m_mp3Duration = url.isLocalFile() && url.path().endsWith(".mp3", Qt::CaseInsensitive) ? -1 : 0;
    if (m_mp3Probe) {
        // Coalesce rapid skips. The finished handler starts only the latest selection.
        m_mp3Probe->cancel();
        return;
    }
    if (m_mp3Duration == 0) return;

    auto *watcher = m_mp3Probe = new QFutureWatcher<qint64>(this);
    connect(watcher, &QFutureWatcher<qint64>::finished, this,
            [this, watcher, generation=m_entryGeneration] {
        m_mp3Probe = nullptr;
        watcher->deleteLater();
        if (generation != m_entryGeneration || watcher->isCanceled()) {
            if (m_mp3Duration < 0) checkMp3Duration();
            return;
        }
        m_mp3Duration = watcher->result();
        restorePosition();
        if (playing()) queuePlaybackMetadata();
        emit positionChanged();
        emit stateChanged();
    });
    auto job = std::make_shared<QPromise<qint64>>();
    job->start();
    watcher->setFuture(job->future());
    QThreadPool::globalInstance()->start([job, path=url.toLocalFile()] {
        job->addResult(younglion::unindexedMp3Duration(path, *job));
        job->finish();
    });
}

void Player::restorePosition()
{
    if (m_media->duration() > 0 && unsafeMp3Seek()) m_resume = -1;
    // Qt can announce seekability while the decoder is still loading.
    if (m_resume <= 0 || !seekable() || duration() <= 0) return;
    switch (m_media->mediaStatus()) {
    case QMediaPlayer::LoadedMedia:
    case QMediaPlayer::BufferedMedia:
    case QMediaPlayer::BufferingMedia:
        // A completed or shortened track has no playable offset at the saved point.
        if (m_resume >= duration()) m_resume = -1;
        else seek(m_resume);
        break;
    default:
        break;
    }
}

void Player::tracePlayback(const char *event, const QAudioBuffer *pcm) const
{
    if (!playbackLog().isInfoEnabled()) return;
    const auto url = source();
    const char *kind = url.isLocalFile() ? "file"
        : url.scheme() == "content" ? (url.host() == "media" ? "MediaStore" : "document")
        : url.isEmpty() ? "none" : "stream";
    qCInfo(playbackLog) << event << "ms" << m_traceClock.elapsed()
        << kind << "entry" << m_index << "generation" << m_entryGeneration
        << "deck" << (m_media == &m_deckA ? "A" : "B")
        << "intent" << (playRequested() ? 2 : paused() ? 1 : 0) << "focusRequest" << focusRequest()
        << "session" << playbackState()
        << "granted" << (m_focusRequired && playRequested() && m_focusGranted)
        << m_media->mediaStatus() << m_media->playbackState()
        << "duration" << duration() << "seekable" << seekable()
        << "route" << !m_audio->device().isNull()
        << "position" << position() << "frames" << (pcm ? pcm->frameCount() : 0)
        << "rate" << (pcm ? pcm->format().sampleRate() : 0)
        << "channels" << (pcm ? pcm->format().channelCount() : 0);
}

static bool videoOnlyFile(const QMediaPlayer *media)
{
    // Attached artwork can coexist with audio. A video clock alone is not audio progress.
    return media->hasVideo() && !media->hasAudio() && media->source().isLocalFile();
}

void Player::failPlayback(const QString &error)
{
    cancelTransition();
    m_transport = PlaybackState::Failed;
    m_watchdog.stop();
    m_zeroStartTimer.stop();
    m_retryRequired = true;
    // Stop on the failed occurrence after any provider fallback is exhausted.
    // Only an explicit command may retry or move past it, even under repeat.
    m_error = isStream(source()) ? tr("Stream unavailable. Press Play to retry.") : error;
    if (source().isLocalFile() || source().scheme() == "content")
        m_queueModel.setFailed(m_index, entryId(), true);
    clearAnalysis();
    emit stateChanged();
}

void Player::connectDeck(QMediaPlayer *media, QAudioBufferOutput *tap)
{
    connect(media,&QMediaPlayer::positionChanged,this,[this,media] {
        if (m_transitionGuard) return;
        if (media!=m_media) {
            // Some multimedia backends do not expose decoded PCM taps.
            // A progressing, playing incoming deck is an alternate readiness signal.
            if (m_pendingIndex>=0 && m_pendingIndex<m_queue.size() && m_incomingStarted &&
                media->source()==m_queue.at(m_pendingIndex) && media->position()>0 && !videoOnlyFile(media)
                && media->playbackState()==QMediaPlayer::PlayingState)
                activateIncoming();
            return;
        }
        if (m_watchdog.isActive()) {
            const auto current = position();
            if (current > m_watchdogPosition) m_watchdog.start();
            m_watchdogPosition = current;
            // FFmpeg jumps to duration on a truncated HTTP response. Retain
            // the last advancing position before that synthetic final tick.
            if (current > 0 && (duration() <= 0 || current < duration()) && isStream(media->source()))
                m_streamPosition = current;
        }
        if (!m_firstPosition && position() > 0 && playing()) {
            m_firstPosition = true;
            m_zeroStartTimer.stop();
            if (playRequested()) m_queueModel.setFailed(m_index, entryId(), false);
            tracePlayback("first-position");
            emit stateChanged();
        }
        emit positionChanged();
        maybeTransition();
    });
    connect(media,&QMediaPlayer::durationChanged,this,[this,media] {
        if (media!=m_media || m_transitionGuard) return;
        restorePosition();
        if (playing()) queuePlaybackMetadata();
        emit positionChanged(); emit stateChanged();
    });
    connect(media,&QMediaPlayer::seekableChanged,this,[this,media](bool seekable) {
        if (media!=m_media || m_transitionGuard) return;
        if (seekable) restorePosition();
        emit stateChanged();
    });
    connect(media,&QMediaPlayer::playbackStateChanged,this,[this,media] {
        if (media==m_media && !m_transitionGuard) {
            tracePlayback("state");
            if (media->playbackState() == QMediaPlayer::PlayingState) queuePlaybackMetadata();
            emit stateChanged();
        }
    });
    connect(media,&QMediaPlayer::metaDataChanged,this,[this,media] {
        if (media==m_media && !m_transitionGuard) {
            if (playing()) queuePlaybackMetadata();
            emit activeTagsChanged();
            emit stateChanged();
        }
    });
    connect(media,&QMediaPlayer::errorOccurred,this,[this,media](auto kind,const QString &error) {
        if (m_transitionGuard) return;
        if (media!=m_media) {
            if (m_pendingIndex>=0) QTimer::singleShot(0,this,[this,media,serial=m_transitionSerial] {
                if (serial==m_transitionSerial && media!=m_media && m_pendingIndex>=0) fallbackTransition();
            });
            return;
        }
        if (isStream(media->source())) {
            if (media->source() != source() || !playRequested() || interrupted()) return;
            if (kind == QMediaPlayer::NetworkError || kind == QMediaPlayer::ResourceError) {
                recoverStream(true);
                return;
            }
            cancelStreamRetry();
        }
        if (media->source().scheme() == "content" && m_index >= 0 && m_libraryDb.isOpen()) {
            const auto failed = media->source();
            if (m_failedSources.contains(failed)) return;
            m_failedSources.insert(failed);
            const auto alternate = younglion::alternateSource(m_libraryDb, source(), m_failedSources);
            if (!alternate.isEmpty()) {
                // Unwind the decoder error signal before opening another provider.
                QTimer::singleShot(0, this, [this, failed, alternate, generation=m_entryGeneration] {
                    if (generation != m_entryGeneration || m_media->source() != failed) return;
                    ++m_entryGeneration;
                    m_firstPcm = m_firstPosition = false;
                    m_zeroStartRecovered = false;
                    m_zeroStartTimer.stop();
                    m_watchdog.stop();
                    m_media->setSource(alternate);
                    if (playRequested() && (!m_focusRequired || m_focusGranted)) {
                        armPlaybackDeadline();
                        m_media->play();
                    }
                    emit stateChanged();
                });
                return;
            }
        }
        failPlayback(error);
    });
    connect(media,&QMediaPlayer::mediaStatusChanged,this,[this,media](auto status) {
        if (m_transitionGuard) return;
        if (media!=m_media) {
            if (m_pendingIndex>=0 && m_pendingIndex<m_queue.size()
                && (status==QMediaPlayer::InvalidMedia
                    || (status==QMediaPlayer::LoadedMedia && media->source()==m_queue.at(m_pendingIndex)
                        && (!media->isSeekable() || media->duration()<=0 || videoOnlyFile(media)))))
                QTimer::singleShot(0,this,[this,media,serial=m_transitionSerial] {
                    if (serial==m_transitionSerial && media!=m_media && m_pendingIndex>=0) fallbackTransition();
                });
            else if (m_pendingIndex>=0 && status==QMediaPlayer::BufferedMedia)
                scheduleIncomingZeroStartRecovery();
            return;
        }
        tracePlayback("status");
        if ((status == QMediaPlayer::LoadedMedia || status == QMediaPlayer::BufferedMedia ||
             status == QMediaPlayer::EndOfMedia) && videoOnlyFile(media) && playRequested()) {
            // Let Qt finish its load before stopping, and ignore a retired selection.
            QTimer::singleShot(0, this, [this, media, generation = m_entryGeneration] {
                if (media != m_media || generation != m_entryGeneration || !playRequested() ||
                    !videoOnlyFile(media)) return;
                m_transitionGuard = true;
                media->stop();
                m_transitionGuard = false;
                failPlayback(tr("This file has no audio track."));
            });
            return;
        }
        restorePosition();
        if (status==QMediaPlayer::BufferedMedia)
            scheduleZeroStartRecovery();
        if (status!=QMediaPlayer::EndOfMedia) {
            emit stateChanged();
            return;
        }
        if (m_pendingIndex>=0) return; // incoming deck owns the next entry
        if (isStream(media->source()) && (m_retryRequired || (m_streamPosition > 0 &&
            (duration() <= 0 || duration() - m_streamPosition > 1000)))) {
            recoverStream(false);
            return;
        }
        if (m_fading) {
            // The incoming track ended early. Never briefly restore the
            // retired deck to full gain before selecting the next source.
            otherAudio()->setVolume(0);
        }
        // Retiring the overlap notifies controllers synchronously. A new
        // selection can reuse this deck and even the same source URL.
        const auto endedGeneration = m_entryGeneration;
        // The ended decoder's deadline must not suppress an explicit replay.
        m_watchdog.stop();
        const bool unchanged = cancelTransition();
        if (media != m_media || endedGeneration != m_entryGeneration || !playRequested() || interrupted()) return;
        if (!unchanged) {
            // A replay or seek kept the same occurrence. A seek alone leaves Qt stopped.
            if (!playing()) play();
            return;
        }
        const int target = m_repeat == 2 ? m_index : nextIndex();
        if (target >= 0) navigate(target);
        else {
            m_transport = PlaybackState::Ended;
            requestSave();
            emit stateChanged();
        }
    });
    connect(tap,&QAudioBufferOutput::audioBufferReceived,this,[this,media](const QAudioBuffer &buffer) {
        if (m_transitionGuard) return;
        if (media!=m_media && m_pendingIndex>=0 && m_pendingIndex<m_queue.size() &&
            m_incomingStarted && media->source()==m_queue.at(m_pendingIndex) &&
            buffer.isValid() && media->playbackState()==QMediaPlayer::PlayingState)
            activateIncoming();
        if (media==m_media) {
            // A queued buffer from the retired source can arrive during the next load.
            if (buffer.isValid() && !playing()) return;
            if (buffer.isValid()) m_zeroStartTimer.stop();
            if (buffer.isValid() && m_watchdog.isActive()) m_watchdog.start();
            if (!m_firstPcm && buffer.isValid()) {
                m_firstPcm = true;
                if (playRequested()) m_queueModel.setFailed(m_index, entryId(), false);
                tracePlayback("first-pcm", &buffer);
            }
            analyze(buffer);
        }
    });
}

void Player::cancelTransitionForEdit()
{
    // Pending indices refer to the old order. Retiring an unfinished
    // automatic load for an edit is neither a failure nor a user skip.
    if (m_automatic && m_pendingIndex >= 0) m_attemptedSuccessor = 0;
    cancelTransition();
}

void Player::publishQueueEdit()
{
    emit queueChanged();
    // Checking now avoids losing the last eligible interval between position
    // updates. Explicit navigation and unrelated notifications stay separate.
    if (transitioning()) return;
    // A moved manual destination still owns the skip, even if another row
    // now qualifies for automatic preparation.
    if (m_manualFallback && m_attemptedSuccessor == m_manualFallback &&
        m_queueIndex.byId.contains(m_manualFallback)) return;
    if (m_attemptedSuccessor && m_ids.value(nextIndex()) != m_attemptedSuccessor)
        m_attemptedSuccessor = 0;
    maybeTransition();
}

void Player::cancelAutomaticWrap()
{
    // A new turn belongs to this cycle. Retire only a speculative automatic
    // wrap, leaving manual requests and in-cycle handoffs intact.
    if (m_automatic &&
        m_pendingIndex >= 0 && (m_shuffle ? !m_order.next() : m_pendingIndex == 0)) {
        cancelTransitionForEdit();
    }
}

void Player::appendIds()
{
    if (m_ids.size() < m_queue.size()) cancelAutomaticWrap();
    while (m_ids.size() < m_queue.size()) {
        const int row = int(m_ids.size());
        m_ids.append(++m_lastId);
        m_queueIndex.append(m_lastId, m_queue.at(row), row);
        if (m_shuffle) m_order.append(m_lastId);
    }
}

int Player::nextIndex()
{
    const int current = navigationIndex();
    if (m_queue.isEmpty()) return -1;
    if (m_shuffle) {
        auto id = nextShuffleId();
        if (!id && m_repeat == 1 && !pendingId()) id = m_order.wrap(m_ids, m_order.current());
        return m_queueIndex.byId.value(id, -1);
    }
    if (current+1<m_queue.size()) return current+1;
    return m_repeat==1 ? 0 : -1;
}

static bool isTransitionEligibleUrl(const QUrl &url)
{
    return url.isLocalFile() || younglion::transitionSchemeEligible(url.scheme().toStdString());
}

// Decoder positions are in media milliseconds. The gain ramps and their
// configured durations use elapsed time, including on the incoming deck.
static qint64 wallMilliseconds(qint64 mediaMs, double rate)
{
    return qRound64(qMax<qint64>(0, mediaMs) / rate);
}

bool Player::beginTransition(int index,bool automatic,bool backward)
{
    const auto enabled = [&] { return m_transitionMode && (automatic ? m_autoTransitions : m_manualTransitions); };
    if (!enabled() || !playing() || m_media->mediaStatus()==QMediaPlayer::EndOfMedia || index<0 || index>=m_queue.size()
        || index==m_index || !isTransitionEligibleUrl(source()) || !isTransitionEligibleUrl(m_queue.at(index))
        || !seekable() || duration()<=0) return false;
    const auto target = m_ids.at(index);
    const auto generation = m_entryGeneration;
    // Retirement notifies controllers before we can reuse the deck. A newer
    // decision also consumes this request, so callers must not fall back to select().
    if (!cancelTransition() || generation != m_entryGeneration || transitioning() ||
        !playing() || !playRequested() || interrupted() || !enabled()) return true;

    index = m_queueIndex.byId.value(target, -1);
    if (index < 0) return true;
    // A failed preload or explicit cancellation consumes this occurrence's
    // attempt. A different occurrence can still use the remaining window.
    m_attemptedSuccessor = target;
    m_automatic = automatic;
    m_pendingBackward = backward;
    m_pendingIndex=index;
    m_fadeLength=m_transitionDuration;
    if (automatic) m_fadeLength=int(qMin(qint64(m_fadeLength),wallMilliseconds(duration()-position(), playbackRate())));
    m_recovering = false;
    m_outgoingGain = m_masterVolume > 0 ? m_audio->volume() / m_masterVolume : 1;
    m_progress=0;
    m_fadeOut=m_transitionMode==int(younglion::TransitionMode::Fade);
    m_incomingStarted=false;
    m_incomingZeroStartTimer.stop();
    m_incomingZeroStartRecovered=false;
    m_transitionGuard=true;
    otherAudio()->setVolume(0);
    otherMedia()->setSource(m_queue.at(index));
    applyPlaybackRate();
    m_transitionGuard=false;
    m_pendingClock.start();
    m_transitionClock.start();
    m_transitionTimer.start();
    if (!m_fadeOut) startIncoming();
    emit stateChanged();
    emit transitionSettingsChanged();
    return true;
}

void Player::startIncoming()
{
    if (m_pendingIndex<0 || m_incomingStarted) return;
    m_incomingStarted=true;
    m_pendingClock.restart();
    otherMedia()->play();
    scheduleIncomingZeroStartRecovery();
}

void Player::activateIncoming()
{
    if (m_pendingIndex<0 || !m_incomingStarted) return;
    auto *incoming=otherMedia();
    auto *output=otherAudio();
    if (!m_fadeOut)
        m_fadeLength=int(qBound(qint64(40),wallMilliseconds(duration()-position(), playbackRate()),qint64(m_fadeLength)));
    // A short incoming track must reach its intended gain before it ends,
    // especially when the user selects it during a long manual transition.
    if (incoming->duration()>0) {
        const qint64 remaining=wallMilliseconds(incoming->duration()-incoming->position(), incoming->playbackRate());
        const qint64 limit=m_fadeOut ? 2*qMin(remaining,qint64(m_fadeLength)) : remaining;
        m_fadeLength=int(qBound(qint64(40),limit,qint64(m_fadeLength)));
    }
    ++m_entryGeneration;
    m_firstPcm = m_firstPosition = false;
    m_zeroStartTimer.stop();
    m_incomingZeroStartTimer.stop();
    m_zeroStartRecovered = true;
    m_incomingZeroStartRecovered = false;
    m_failedSources.clear();
    m_index=m_pendingIndex;
    if (m_shuffle) m_order.select(m_ids, entryId(), m_pendingBackward);
    m_pendingIndex=-1;
    m_resume=-1;
    m_error.clear();
    m_media=incoming;
    checkMp3Duration();
    armPlaybackDeadline();
    queuePlaybackMetadata();
    m_audio=output;
    m_fading=true;
    m_progress=m_fadeOut ? 0.5 : 0;
    m_transitionClock.restart();
    m_attemptedSuccessor = 0;
    clearAnalysis(); // Never merge raw PCM from two different sources.
    applyTransitionGains();
    emit positionChanged(); emit stateChanged(); emit transitionSettingsChanged();
    requestSave();
}

void Player::applyTransitionGains()
{
    if (!transitioning()) { m_audio->setVolume(m_masterVolume); return; }
    const auto gains=younglion::masterGains(younglion::transitionGains(younglion::TransitionMode(m_transitionMode),m_progress),m_masterVolume);
    auto *outgoing = m_fading ? otherAudio() : m_audio;
    auto *incoming = m_fading ? m_audio : otherAudio();
    const younglion::TransitionGains target{gains.outgoing * m_outgoingGain, m_fading ? gains.incoming : 0.0};
    const younglion::TransitionGains current{outgoing->volume(),incoming->volume()};
    // QAudioOutput already skips identical float values. An absolute
    // tolerance here would suppress quiet changes, including a mute.
    if (younglion::outgoingFirst(current,target)) {
        outgoing->setVolume(target.outgoing);
        incoming->setVolume(target.incoming);
    } else {
        incoming->setVolume(target.incoming);
        outgoing->setVolume(target.outgoing);
    }
}

void Player::tickTransition()
{
    if (m_recovering) {
        // Bound the gain step even after a delayed timer tick.
        const float target = float(m_masterVolume);
        // A subnormal master can round its own step to zero.
        const float step = 0.1f * target;
        const float gain = step > 0 ? qMin(target, m_audio->volume() + step) : target;
        m_audio->setVolume(gain);
        if (gain == target) {
            m_recovering = false;
            m_transitionTimer.stop();
        }
        return;
    }
    if (m_pendingIndex>=0) {
        if (m_fadeOut && !m_incomingStarted) {
            if (otherMedia()->mediaStatus() == QMediaPlayer::LoadingMedia) {
                m_transitionClock.restart();
                if (m_pendingClock.elapsed() > 3500) fallbackTransition();
                return;
            }
            // Preload for the whole window, but only the first half of a
            // sequential fade belongs to the outgoing deck.
            if (m_automatic && wallMilliseconds(duration() - position(), playbackRate()) > m_fadeLength / 2
                && m_media->mediaStatus() != QMediaPlayer::EndOfMedia) {
                m_transitionClock.restart();
                return;
            }
            m_progress=qMin(0.5,double(m_transitionClock.elapsed())/m_fadeLength);
            applyTransitionGains();
            if (m_progress>=0.5 || m_media->mediaStatus()==QMediaPlayer::EndOfMedia) {
                m_progress=0.5; applyTransitionGains(); startIncoming();
            }
        }
        if (m_incomingStarted && m_pendingClock.elapsed()>3500) fallbackTransition();
        return;
    }
    if (!m_fading) { m_transitionTimer.stop(); return; }
    m_progress=qMin(1.0,(m_fadeOut ? 0.5 : 0.0)+double(m_transitionClock.elapsed())/m_fadeLength);
    applyTransitionGains();
    if (m_progress>=1.0) cancelTransition();
}

bool Player::cancelTransition()
{
    const bool was=transitioning();
    if (!was && otherMedia()->source().isEmpty() && otherMedia()->playbackState()==QMediaPlayer::StoppedState) {
        if (otherAudio()->volume()!=0) otherAudio()->setVolume(0);
        if (m_recovering && playing()) return true;
        m_recovering = false;
        m_transitionTimer.stop();
        m_audio->setVolume(m_masterVolume);
        return true;
    }
    const auto serial = ++m_transitionSerial;
    m_transitionTimer.stop();
    m_incomingZeroStartTimer.stop();
    m_incomingZeroStartRecovered=false;
    m_pendingIndex=-1; m_fading=false; m_fadeOut=false; m_incomingStarted=false;
    m_progress=0;
    m_transitionGuard=true;
    otherAudio()->setVolume(0);
    otherMedia()->stop();
    otherMedia()->setSource(QUrl());
    m_recovering = playing() && m_audio->volume() < float(m_masterVolume);
    if (m_recovering) m_transitionTimer.start();
    else m_audio->setVolume(m_masterVolume);
    m_transitionGuard=false;
    if (was) { emit transitionSettingsChanged(); emit stateChanged(); }
    return serial == m_transitionSerial;
}

void Player::fallbackTransition()
{
    const auto target = m_ids.value(m_pendingIndex);
    const auto generation = m_entryGeneration;
    const bool backward = m_pendingBackward;
    const bool speculative = m_automatic && m_media->mediaStatus() != QMediaPlayer::EndOfMedia;

    // Retire the failed preparation while the outgoing entry is still intact.
    // Reselecting the outgoing occurrence changes only the command serial.
    {
        QScopedValueRollback<quint64> fallback(m_manualFallback, m_automatic ? 0 : target);
        if (!cancelTransition()) return;
    }
    if (speculative || !target || generation != m_entryGeneration || transitioning() ||
        !playRequested() || interrupted() || m_attemptedSuccessor != target) return;

    const int index = m_queueIndex.byId.value(target, -1);
    if (index < 0) return;
    m_audio->setVolume(0);
    m_transitionGuard = true;
    m_media->stop();
    m_transitionGuard = false;
    select(index, backward);
    if (playRequested() && !interrupted() && entryId() == target) play();
    requestSave();
}

void Player::maybeTransition()
{
    if (!playRequested() || !m_transitionMode || !m_autoTransitions || transitioning() || m_attemptedSuccessor || !playing()
        || m_repeat==2 || !seekable() || duration()<1000 || !isTransitionEligibleUrl(source())) return;
    // Short tracks get a shorter transition instead of losing the feature.
    const qint64 window=qMin(qint64(m_transitionDuration),wallMilliseconds(duration()/2, playbackRate()));
    const qint64 remaining = wallMilliseconds(duration() - position(), playbackRate());
    if (remaining > window || remaining < 250) return;
    const int index=nextIndex();
    if (index>=0) beginTransition(index,true);
}

void Player::setTransitionMode(int mode)
{
    mode=qBound(0,mode,3);
    if (mode==m_transitionMode) return;
    cancelTransition(); m_transitionMode=mode; m_attemptedSuccessor = 0;
    m_settings.setValue("transition/mode",mode); emit transitionSettingsChanged();
}

void Player::setTransitionDuration(int milliseconds)
{
    milliseconds=qBound(500,milliseconds,12000);
    if (milliseconds==m_transitionDuration) return;
    cancelTransition(); m_transitionDuration=milliseconds; m_attemptedSuccessor = 0;
    m_settings.setValue("transition/duration",milliseconds); emit transitionSettingsChanged();
}

void Player::setAutoTransitions(bool enabled)
{
    if (enabled==m_autoTransitions) return;
    if (transitioning() && m_automatic) cancelTransition();
    if (!transitioning()) m_attemptedSuccessor = 0;
    m_autoTransitions = enabled;
    m_settings.setValue("transition/automatic",enabled); emit transitionSettingsChanged();
}

void Player::setManualTransitions(bool enabled)
{
    if (enabled==m_manualTransitions) return;
    if (transitioning() && !m_automatic) cancelTransition();
    m_manualTransitions = enabled;
    m_settings.setValue("transition/manual",enabled); emit transitionSettingsChanged();
}

void Player::setLanguage(const QString &code)
{
    const QString normalized = AppLocale::normalizePreference(code);
    if (normalized == m_language) return;
    m_language = normalized;
    m_settings.setValue("Appearance/language", m_language);
    m_settings.sync();
    emit languageChanged();
}

QVariantList Player::availableLanguages() const
{
    return {
        QVariantMap{{"code", QStringLiteral("system")}, {"label", tr("System default")}},
        QVariantMap{{"code", QStringLiteral("en")}, {"label", QStringLiteral("English")}},
        QVariantMap{{"code", QStringLiteral("az")}, {"label", QStringLiteral("Azərbaycanca")}},
        QVariantMap{{"code", QStringLiteral("tr")}, {"label", QStringLiteral("Türkçe")}},
        QVariantMap{{"code", QStringLiteral("ru")}, {"label", QStringLiteral("Русский")}},
        QVariantMap{{"code", QStringLiteral("de")}, {"label", QStringLiteral("Deutsch")}}
    };
}

void Player::retranslate()
{
    refreshQueueModel();
    emit outputsChanged();
    emit queueChanged();
    notifyPlaylistsChanged();
    emit metadataIndexingChanged();
    emit libraryImportProgressChanged();
    emit stateChanged();
    emit uiRetranslated();
}

Player::PlaybackState Player::playbackState() const
{
    if (m_index < 0) return PlaybackState::Stopped;
    if (!playRequested()) return m_transport;
    if (interrupted()) return PlaybackState::Paused;
    if (m_streamProbe || m_streamRetry.isActive()) return PlaybackState::Buffering;

    const auto status = m_media->mediaStatus();
    if ((m_focusRequired && !m_focusGranted) || status == QMediaPlayer::LoadingMedia ||
        status == QMediaPlayer::NoMedia)
        return PlaybackState::Loading;
    // Qt can continue playback while filling the buffer in BufferingMedia.
    if (!playing() || !m_firstPosition || status == QMediaPlayer::StalledMedia)
        return PlaybackState::Buffering;
    return PlaybackState::Playing;
}

QString Player::playbackStateName() const
{
    return QString::fromLatin1(QMetaEnum::fromType<PlaybackState>().valueToKey(int(playbackState())));
}

void Player::stop()
{
    ++m_transitionSerial;
    cancelStreamRetry();
    m_watchdog.stop();
    m_streamPosition = 0;
    m_zeroStartTimer.stop();
    closeTrackDetails();
    m_transport = PlaybackState::Stopped;
    m_media->stop();
    cancelTransition();
    m_attemptedSuccessor = 0;
    m_resume=-1;
    emit stateChanged();
    clearAnalysis();
    requestSave();
}

QString Player::title() const
{
    const auto studioTitle = resonanceTitle(m_media->source());
    if (!studioTitle.isEmpty()) return studioTitle;
    const auto metadata = m_media->metaData().stringValue(QMediaMetaData::Title);
    if (!metadata.isEmpty()) return metadata;
    if (source().scheme() == "content" && m_libraryDb.isOpen()) {
        QSqlQuery q(m_libraryDb);
        q.prepare("SELECT title FROM tracks WHERE url=?");
        q.addBindValue(source().toString(QUrl::FullyEncoded));
        if (q.exec() && q.next() && !q.value(0).toString().isEmpty()) return q.value(0).toString();
    }
    return labelFor(source());
}

void Player::queuePlaybackMetadata()
{
    if (!m_libraryDb.isOpen() || m_metadataWriteScheduled) return;
    m_metadataWriteScheduled = true;
    if (!m_metadataWriteActive)
        QTimer::singleShot(0, this, &Player::writePlaybackMetadata);
}

void Player::writePlaybackMetadata()
{
    // Coalesce decoder events into one active write and one refresh of the
    // current selection. Never retain an image or a decoder on the worker.
    m_metadataWriteScheduled = false;
    const auto url = source();
    if (!url.isLocalFile() && url.scheme() != "content") return;
    const auto length = duration();
    const auto tags = m_media->metaData();
    QMediaMetaData summary;
    for (auto key : {QMediaMetaData::Title, QMediaMetaData::ContributingArtist, QMediaMetaData::AlbumTitle})
        if (tags.value(key).isValid()) summary.insert(key, tags.value(key));
    if (length <= 0 && summary.isEmpty()) return;

    m_metadataWriteActive = true;
    auto *watcher = new QFutureWatcher<bool>(this);
    connect(watcher, &QFutureWatcher<bool>::finished, this, [this, watcher] {
        m_metadataWriteActive = false;
        if (!watcher->result()) qWarning("Could not cache playback metadata");
        else {
            if (m_libraryField) refreshLibraryModel();
            emit indexedSummaryChanged();
        }
        watcher->deleteLater();
        if (m_metadataWriteScheduled) writePlaybackMetadata();
    });
    auto promise = std::make_shared<QPromise<bool>>();
    promise->start();
    watcher->setFuture(promise->future());
    QThreadPool::globalInstance()->start([promise, path=m_libraryDb.databaseName(), url, summary, length] {
        const auto name = QUuid::createUuid().toString();
        bool stored = false;
        {
            auto db = QSqlDatabase::addDatabase("QSQLITE", name);
            db.setDatabaseName(path);
            db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=5000");
            stored = db.open() && younglion::storeMetadata(db, url, summary, length);
        }
        QSqlDatabase::removeDatabase(name);
        promise->addResult(stored);
        promise->finish();
    });
}

QVariantMap Player::trackMetadata(const QUrl &url) const
{
    auto metadata = younglion::cachedMetadata(m_libraryDb,url);
    const auto shared=m_playlistStore.linkSummary(url);
    for (auto key : {"title","artist","album"})
        if (metadata.value(key).toString().isEmpty() && !shared.value(key).toString().isEmpty())
            metadata.insert(key,shared.value(key));
    const auto studioTitle = resonanceTitle(url);
    if (!studioTitle.isEmpty()) {
        metadata.insert("title", studioTitle);
        metadata.insert("origin", QStringLiteral("YoungLion Resonance Studio"));
    }
    return metadata;
}

QUrl Player::trackArtwork(const QUrl &url) const
{
    return younglion::ArtworkCache::lookup(url);
}

static qsizetype detailTextBytes(const QVariant &field)
{
    qsizetype bytes=0;
    switch (field.typeId()) {
    case QMetaType::QString: return field.toString().size()*qsizetype(sizeof(QChar));
    case QMetaType::QVariantMap:
        for (const auto &value : field.toMap()) bytes+=detailTextBytes(value);
        break;
    case QMetaType::QVariantList:
        for (const auto &value : field.toList()) bytes+=detailTextBytes(value);
        break;
    }
    return bytes;
}

void Player::releaseDetailPayload()
{
    if (m_detailUsage.leases) ++m_detailUsage.releases;
    m_detailUsage.leases=0;
    m_detailUsage.fieldBytes=m_detailUsage.lyricBytes=0;
}

void Player::deliverDetails(const QUrl &url, const QMediaMetaData &metadata)
{
    if (url != m_detailUrl) return;
    auto fields = trackMetadata(url);
    fields.insert("genre", metadata.stringValue(QMediaMetaData::Genre).left(512));
    fields.insert("composer", metadata.stringValue(QMediaMetaData::Composer).left(512));
    fields.insert("copyright", metadata.stringValue(QMediaMetaData::Copyright).left(512));
    fields.insert("albumArtist", metadata.stringValue(QMediaMetaData::AlbumArtist).left(512));
    fields.insert("codec", metadata.stringValue(QMediaMetaData::AudioCodec).left(128));
    fields.insert("trackNumber", metadata.value(QMediaMetaData::TrackNumber).toInt());
    fields.insert("bitRate", metadata.value(QMediaMetaData::AudioBitRate).toInt());
    const auto revision = m_detailRevision;
    auto image = metadata.value(QMediaMetaData::CoverArtImage).value<QImage>();
    // Qt FFmpeg exposes attached MP3 pictures as thumbnails.
    if (image.isNull()) image = metadata.value(QMediaMetaData::ThumbnailImage).value<QImage>();
    auto promise = std::make_shared<QPromise<QVariantMap>>();
    auto *watcher = new QFutureWatcher<QVariantMap>(this);
    ++m_detailUsage.reads;
    m_detailUsage.imageBytes=image.sizeInBytes();
    m_detailJob = true;
    connect(watcher, &QFutureWatcher<QVariantMap>::finished, this,
            [this, watcher, url, revision, generation=m_metadataGeneration] {
        watcher->deleteLater();
        m_detailJob = false;
        m_detailUsage.imageBytes=0;
        if (generation != m_metadataGeneration || url != m_detailUrl) {
            ++m_detailUsage.stale;
            // At most one worker and one replacement URL, even during rapid A-B-A.
            if (detailsActive()) beginMetadataProbe(m_detailUrl);
            return;
        }
        if (revision != younglion::ArtworkCache::path(url)) {
            closeTrackDetails();
            return;
        }
        auto result = watcher->future().takeResult();
        const auto artwork = result.take("artwork").toUrl();
        if (!artwork.isEmpty()) emit trackArtworkReady(url, artwork);
        if (generation == m_metadataGeneration) {
            m_detailUsage.fieldBytes=detailTextBytes(result);
            m_detailUsage.lyricBytes=detailTextBytes(result.value("lyrics"));
            emit trackMetadataReady(url, result);
        }
    });
    promise->start();
    watcher->setFuture(promise->future());
    const auto refs=m_playlistStore.assetReferences(url);
    QThreadPool::globalInstance()->start([promise, revision, url, refs, fields=std::move(fields),
                                         image=std::move(image)]() mutable {
        younglion::addLocalDetails(url, fields);
        if (!refs.isEmpty()) {
            const auto root=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
            if (fields.value("lyrics").toString().isEmpty()) {
                const auto text=QString::fromUtf8(younglion::link::readAsset(root,refs.value("lyrics").toString(),"lyrics"));
                if (!text.isEmpty()) {
                    fields.insert("lyrics",text);
                    fields.insert("timedLyrics",younglion::lyricCues(text,fields.value("duration").toLongLong()));
                }
            }
            if (image.isNull()) {
                const auto cover=younglion::link::readAsset(root,refs.value("cover").toString(),"cover");
                if (!cover.isEmpty()) image=younglion::link::boundedCover(cover,384);
            }
        }
        if (!image.isNull())
            fields.insert("artwork", younglion::ArtworkCache::store(revision, std::move(image)));
        promise->addResult(std::move(fields));
        promise->finish();
    });
}

QString Player::metadataIndexStatus() const
{
    return tr("Metadata: %1 indexed, %2 unreadable").arg(m_metadataIndexed).arg(m_metadataFailed);
}

void Player::startMetadataIndex()
{
    if (m_metadataIndexing || m_libraryBusy || !m_libraryDb.isOpen()) return;
    if (detailsActive() || !m_metadataSource.isEmpty()) return;
    m_metadataIndexing = true;
    m_metadataCursor = QStringLiteral("");
    m_metadataIndexed = m_metadataFailed = 0;
    emit metadataIndexingChanged();
    QTimer::singleShot(0,this,&Player::nextMetadataProbe);
}

void Player::cancelMetadataIndex()
{
    if (!m_metadataIndexing) return;
    m_metadataIndexing = false;
    ++m_metadataGeneration;
    m_metadataSource = QUrl();
    m_metadataTimeout.stop();
    m_metadataProbe.setSource(QUrl());
    emit metadataIndexingChanged();
}

void Player::nextMetadataProbe()
{
    if (!m_metadataIndexing || !m_metadataSource.isEmpty()) return;
    // Keyset iteration keeps the query and working set bounded. The scan
    // fingerprints let us skip already-indexed, unchanged local tracks.
    QSqlQuery q(m_libraryDb);
    q.prepare("SELECT t.url FROM tracks t JOIN library_fingerprints f ON f.url=t.url "
              "LEFT JOIN track_metadata m ON m.url=t.url WHERE t.url>? AND "
              "(m.url IS NULL OR m.size<>f.size OR m.modified<>f.modified) ORDER BY t.url LIMIT 1");
    q.addBindValue(m_metadataCursor);
    if (!q.exec()) {
        cancelMetadataIndex();
        playlistError(tr("Metadata index query failed."));
        return;
    }
    if (!q.next()) {
        m_metadataIndexing = false;
        if (m_libraryField) refreshLibraryModel();
        emit metadataIndexingChanged();
        return;
    }
    m_metadataCursor = q.value(0).toString();
    q.finish();
    const QUrl url(m_metadataCursor);
    if (!url.isLocalFile() || !QFileInfo(url.toLocalFile()).isReadable()) {
        ++m_metadataFailed;
        emit metadataIndexingChanged();
        QTimer::singleShot(0,this,&Player::nextMetadataProbe);
        return;
    }
    beginMetadataProbe(url);
}

void Player::closeTrackDetails()
{
    if (!detailsActive()) return;
    ++m_metadataGeneration;
    releaseDetailPayload();
    m_detailUrl = QUrl();
    m_detailRevision.clear();
    m_metadataSource = QUrl();
    m_metadataTimeout.stop();
    m_metadataProbe.setSource(QUrl());
    emit trackDetailsClosed();
}

void Player::requestTrackMetadata(const QUrl &url)
{
    cancelMetadataIndex();
    ++m_metadataGeneration;
    m_metadataTimeout.stop();
    m_metadataSource = QUrl();
    m_metadataProbe.setSource(QUrl());
    releaseDetailPayload();
    m_detailUrl = QUrl();
    if (!supported(url) || (!url.isLocalFile() && url.scheme() != "content")) {
        emit trackMetadataReady(url, {});
        return;
    }
    m_detailUrl = url;
    m_detailUsage.leases=1;
    m_detailRevision = younglion::ArtworkCache::path(url);
    if (!m_detailJob) beginMetadataProbe(url);
}

void Player::beginMetadataProbe(const QUrl &url)
{
    ++m_metadataGeneration;
    m_metadataSource = QUrl();
    m_metadataProbe.setSource(QUrl());
    m_metadataSource = url;
    m_metadataTimeout.start();
    m_metadataProbe.setSource(url);
}

void Player::finishMetadataProbe(bool success)
{
    if (m_metadataSource.isEmpty()) return;
    const auto url = m_metadataSource;
    ++m_metadataGeneration;
    m_metadataSource = QUrl();
    m_metadataTimeout.stop();
    if (!m_metadataIndexing && m_detailRevision != younglion::ArtworkCache::path(url)) {
        closeTrackDetails();
        return;
    }
    QMediaMetaData tags;
    bool stored = false;
    if (success && m_metadataProbe.source() == url) {
        tags = m_metadataProbe.metaData();
        stored = younglion::storeMetadata(m_libraryDb,url,tags,m_metadataProbe.duration());
    }
    m_metadataProbe.setSource(QUrl());
    if (m_metadataIndexing) {
        if (stored) ++m_metadataIndexed;
        else ++m_metadataFailed;
        emit metadataIndexingChanged();
        // Yield between tracks; never schedule an unbounded set of decoders.
        QTimer::singleShot(25,this,&Player::nextMetadataProbe);
    } else {
        if (stored) emit indexedSummaryChanged();
        deliverDetails(url, tags);
    }
}

void Player::setLibraryField(int field)
{
    if (field < 0 || field > 2 || field == m_libraryField) return;
    m_libraryField = field;
    refreshLibraryModel();
    emit libraryFieldChanged();
}

void Player::setLibraryFilter(const QString &query)
{
    const auto normalized = query.trimmed();
    if (m_libraryFilter == normalized) return;
    m_libraryFilter = normalized;
    refreshLibraryModel();
}

void Player::selectPlaylistModel(const QString &name)
{
    m_selectedPlaylist = name;
    const int count = isSmartPlaylist(name) ? resonancePlaylistCount() : (name.isEmpty() ? 0 : m_playlistStore.size(name));
    m_playlistModel.setSource(count, [this, name](int first, int limit) {
        return isSmartPlaylist(name) ? resonancePlaylistRows(first, limit) : m_playlistStore.page(name, first, limit);
    });
    emit selectedPlaylistCountChanged();
}

QVariantList Player::queue() const
{
    QVariantList rows;
    rows.reserve(m_queue.size());
    for (const auto &url : m_queue)
        rows.append(QVariantMap{{"title", displayLabel(url)}, {"url", url}});
    return rows;
}

QVariantMap Player::queueGroupAt(int group) const
{
    if (group < 0 || group >= queueGroupCount()) return {};
    const auto &item = m_queueGroups.at(group);
    return {{"playlist", item.playlist}, {"name", item.playlist.isEmpty() ? tr("Individual tracks") : item.playlist},
            {"count", item.count}, {"linked", !item.playlist.isEmpty()}};
}

QVariantList Player::queueGroups() const
{
    QVariantList rows;
    rows.reserve(queueGroupCount());
    for (int i = 0; i < queueGroupCount(); ++i) rows.append(queueGroupAt(i));
    return rows;
}

void Player::appendQueueGroup(const QString &playlist, int count)
{
    if (playlist.isEmpty()) {
        if (count <= 0) return;
        if (!m_queueGroups.isEmpty() && m_queueGroups.last().playlist.isEmpty()) {
            m_queueGroups.last().count += count;
            return;
        }
    }
    m_queueGroups.append(QueueGroup{playlist,count});
}

int Player::queueGroupIndex(int row) const
{
    if (row < 0 || row >= m_queue.size()) return -1;
    if (m_queueModel.hasOccurrences(m_ids)) return m_queueModel.groupIndex(row);
    // A stateChanged observer can run before queueChanged publishes the new rows.
    int end = 0;
    for (int i = 0; i < m_queueGroups.size(); ++i) {
        end += m_queueGroups.at(i).count;
        if (row < end) return i;
    }
    return -1;
}

bool Player::canRemoveQueueTrack(int row) const
{
    const int group = queueGroupIndex(row);
    return group >= 0 && m_queueGroups.at(group).playlist.isEmpty();
}

bool Player::canMoveQueueTrack(int from, int to) const
{
    const int group = queueGroupIndex(from);
    return group >= 0 && group == queueGroupIndex(to) && m_queueGroups.at(group).playlist.isEmpty();
}

void Player::refreshQueueModel()
{
    QStringList names;
    QList<int> ends;
    names.reserve(queueGroupCount());
    ends.reserve(queueGroupCount());
    const auto manual = tr("Individual tracks");
    int end = 0;
    for (const auto &group : std::as_const(m_queueGroups)) {
        end += group.count;
        // Equal ends preserve empty links in the group numbering.
        names.append(group.playlist.isEmpty() ? manual : group.playlist);
        ends.append(end);
    }
    m_queueModel.setUrls(m_queue, m_ids, names, ends);
}

void Player::restoreQueueGroups(int storedCount, const QVariantList &stored)
{
    m_queueGroups.clear();
    // Old releases stored only a flat queue. Invalid or partially filtered
    // snapshots are safely treated as manual tracks, not guessed memberships.
    if (storedCount == m_queue.size()) {
        qint64 sum = 0;
        bool valid = !stored.isEmpty();
        for (const auto &value : stored) {
            const auto row = value.toMap();
            bool ok = false;
            const int count = row.value("count").toInt(&ok);
            const auto name = row.value("playlist").toString();
            if (!ok || count < 0 || (count == 0 && name.isEmpty()) || sum + count > storedCount) {
                valid = false;
                break;
            }
            sum += count;
            m_queueGroups.append(QueueGroup{name,count});
        }
        if (valid && sum == storedCount) return;
    }
    m_queueGroups.clear();
    appendQueueGroup({}, int(m_queue.size()));
}

bool Player::PlaylistEdit::matches(QList<QUrl> previous, const QList<QUrl> &tracks) const
{
    if (from < 0 || from >= previous.size() || to >= previous.size()) return false;
    if (to < 0) previous.removeAt(from);
    else previous.move(from, to);
    return previous == tracks;
}

void Player::syncQueuedPlaylist(const QString &name, PlaylistEdit edit)
{
    if (name.isEmpty()) return;
    bool linked = false;
    for (const auto &group : m_queueGroups)
        if (group.playlist == name) { linked = true; break; }
    if (linked) rebuildQueueGroups(name, -1, edit);
}

void Player::rebuildQueueGroups(const QString &playlist, int removedGroup, PlaylistEdit edit)
{
    const bool sourceExists = removedGroup >= 0 || isSmartPlaylist(playlist) || m_playlistStore.contains(playlist);
    const auto replacement = removedGroup < 0 && sourceExists ? readPlaylist(playlist) : QList<QUrl>();
    QList<QUrl> next;
    next.reserve(m_queue.size());
    QList<quint64> ids;
    QList<QueueGroup> groups;
    groups.reserve(m_queueGroups.size());
    int oldStart = 0, fallback = -1;
    bool changed = false;
    for (int i = 0; i < m_queueGroups.size(); ++i) {
        const auto &group = m_queueGroups.at(i);
        const bool target = removedGroup >= 0 ? i == removedGroup : group.playlist == playlist;
        const bool drop = target && (removedGroup >= 0 || !sourceExists);
        const auto previous = m_queue.mid(oldStart, group.count);
        const auto tracks = target ? (drop ? QList<QUrl>() : replacement) : previous;
        if (target && (drop || tracks != previous)) changed = true;
        if (target && m_index >= oldStart && m_index < oldStart + group.count)
            fallback = int(next.size()) + qMin(m_index - oldStart, qMax(0, int(tracks.size()) - 1));
        if (!drop) groups.append(QueueGroup{group.playlist,int(tracks.size())});
        if (!target) {
            ids.append(m_ids.mid(oldStart, group.count));
        } else if (!drop && edit.matches(previous, tracks)) {
            auto groupIds = m_ids.mid(oldStart, group.count);
            if (edit.to < 0) groupIds.removeAt(edit.from);
            else groupIds.move(edit.from, edit.to);
            ids.append(groupIds);
        } else if (!drop) {
            // Whole snapshots and stale edits require matching by URL within this group.
            QHash<QUrl, QList<quint64>> occurrences;
            for (int j = 0; j < group.count; ++j)
                occurrences[previous[j]].append(m_ids.at(oldStart + j));
            for (const auto &url : tracks) {
                auto &matches = occurrences[url];
                ids.append(matches.isEmpty() ? ++m_lastId : matches.takeFirst());
            }
        }
        next.append(tracks);
        oldStart += group.count;
    }
    if (!changed && ids == m_ids) return;
    const auto active = entryId();
    // Pending crossfade indices refer to the old flattened queue. Cancel only
    // when the queue actually changes; the active decoder/position is retained
    // if its exact occurrence still exists.
    cancelTransitionForEdit();
    m_queue = std::move(next);
    m_queueGroups = std::move(groups);
    if (m_shuffle) m_order.reconcile(m_ids, ids);
    m_ids = std::move(ids);
    m_queueIndex.rebuild(m_ids, m_queue);
    const int newIndex = m_queueIndex.byId.value(active, -1);
    if (newIndex >= 0) {
        m_index = newIndex;
        emit stateChanged();
    } else {
        selectAfterRemoval(fallback);
    }
    publishQueueEdit();
    requestSave();
}

void Player::removeQueueGroup(int group)
{
    if (group < 0 || group >= m_queueGroups.size()) return;
    rebuildQueueGroups({}, group);
}

void Player::moveQueueGroup(int from, int to)
{
    if (from < 0 || to < 0 || from >= m_queueGroups.size() || to >= m_queueGroups.size() || from == to) return;
    const int activeGroup = queueGroupIndex(m_index);
    int activeOffset = m_index;
    QList<QList<QUrl>> segments;
    QList<QList<quint64>> idSegments;
    int offset = 0;
    for (int i = 0; i < m_queueGroups.size(); ++i) {
        if (i == activeGroup) activeOffset -= offset;
        idSegments.append(m_ids.mid(offset, m_queueGroups.at(i).count));
        segments.append(m_queue.mid(offset, m_queueGroups.at(i).count));
        offset += m_queueGroups.at(i).count;
    }
    int nextActive = activeGroup;
    if (activeGroup == from) nextActive = to;
    else if (from < activeGroup && activeGroup <= to) --nextActive;
    else if (to <= activeGroup && activeGroup < from) ++nextActive;
    cancelTransitionForEdit();
    segments.move(from,to);
    idSegments.move(from,to);
    m_ids.clear();
    m_queueGroups.move(from,to);
    QList<QUrl> next;
    next.reserve(m_queue.size());
    for (int i = 0; i < segments.size(); ++i) {
        if (i == nextActive) m_index = int(next.size()) + activeOffset;
        next.append(segments.at(i));
        m_ids.append(idSegments.at(i));
    }
    m_queue = std::move(next);
    m_queueIndex.rebuild(m_ids, m_queue);
    publishQueueEdit();
    emit stateChanged();
    requestSave();
}

void Player::unlinkQueueGroup(int group)
{
    if (group < 0 || group >= m_queueGroups.size() || m_queueGroups.at(group).playlist.isEmpty()) return;
    if (m_queueGroups.at(group).count == 0) m_queueGroups.removeAt(group);
    else m_queueGroups[group].playlist.clear();
    emit queueChanged();
    requestSave();
}

void Player::enqueue(QUrl url)
{
    enqueueMany({QVariant::fromValue(url)});
}

void Player::enqueueMany(const QVariantList &urls)
{
    QList<QUrl> accepted;
    accepted.reserve(urls.size());
    for (const auto &value : urls) {
        const QUrl url = value.toUrl();
        if (!supported(url))
            continue;
#ifdef Q_OS_ANDROID
        persistDocument(url);
#endif
        accepted.append(url);
    }
    if (!accepted.isEmpty()) {
        m_queue.append(accepted);
        appendIds();
    }
    finishAppend(int(accepted.size()));
}

bool Player::enqueueFiles(const QList<QUrl> &files)
{
    if (queueBuilding() || files.isEmpty()) return false;
    if (files.size() == 1) {
        enqueue(files.first());
        return true;
    }
    m_queueCancel = std::make_shared<std::atomic_bool>(false);
    prepareFiles(files);
    emit queueBuildingChanged();
    return true;
}

void Player::cancelQueueBuild()
{
    if (m_queueCancel) m_queueCancel->store(true);
}

void Player::prepareFiles(const QList<QUrl> &files, int offset)
{
    // Only implicitly shared values cross threads. The worker owns the copies
    // it modifies and never touches the model, settings or transport.
    struct Batch {
        QList<QUrl> urls;
        QList<quint64> ids;
        QueueIndex index;
        quint64 lastId;
    };
    auto batch = std::make_shared<Batch>(Batch{m_queue, m_ids, m_queueIndex, m_lastId});
    auto *watcher = new QFutureWatcher<void>(this);
    connect(watcher, &QFutureWatcher<void>::finished, this,
            [this, watcher, batch, base = m_ids, last = m_lastId] {
        watcher->deleteLater();
        const int count = int(batch->urls.size() - base.size());
        // Retiring a wrap can emit signals and trigger another edit.
        if (count && !m_queueCancel->load()) cancelAutomaticWrap();
        if (!m_queueCancel->load()) {
            // Edits won the race. Rebase only the validated suffix on the
            // latest queue without repeating Android grant requests.
            if (!base.isSharedWith(m_ids) || last != m_lastId) {
                prepareFiles(batch->urls, int(base.size()));
                return;
            }
            const int start = queueSize();
            if (count) {
                m_queue = std::move(batch->urls);
                m_ids = std::move(batch->ids);
                m_queueIndex = std::move(batch->index);
                m_lastId = batch->lastId;
                if (m_shuffle)
                    for (int i = start; i < queueSize(); ++i) m_order.append(m_ids.at(i));
            }
            finishAppend(count);
        }
        m_queueCancel.reset();
        emit queueBuildingChanged();
    });
    auto job = std::make_shared<QPromise<void>>();
    job->start();
    watcher->setFuture(job->future());
    QThreadPool::globalInstance()->start([files, offset, batch, job, cancel = m_queueCancel] {
        for (qsizetype i = qMax(0, offset); i < files.size() && !cancel->load(); ++i) {
            const auto &url = files.at(i);
            if (offset < 0) {
                if (!supported(url)) continue;
#ifdef Q_OS_ANDROID
                persistDocument(url);
#endif
            }
            batch->index.append(++batch->lastId, url, int(batch->urls.size()));
            batch->urls.append(url);
            batch->ids.append(batch->lastId);
        }
        job->finish();
    });
}

void Player::finishAppend(int count)
{
    if (!count) {
        m_error = tr("Select a local file or enter an HTTP or HTTPS stream URL.");
        emit stateChanged();
        return;
    }
    m_error.clear();
    appendQueueGroup({}, count);
    if (m_index < 0)
        select(0);
    else
        emit stateChanged();
    publishQueueEdit();
    requestSave();
}

void Player::enqueueStream(const QString &address)
{
    const QUrl url(address.trimmed(), QUrl::StrictMode);
    if (!url.isValid() || url.host().isEmpty()
        || (url.scheme() != "http" && url.scheme() != "https")) {
        m_error = tr("Enter a valid HTTP or HTTPS stream URL.");
        emit stateChanged();
        return;
    }
    enqueue(url);
}

void Player::refreshPlaylistCache()
{
    QStringList names;
    QStringList editable;
    QVariantList summaries = m_playlistStore.summaries();
    QSet<QString> mirrors;
    QSet<QString> folderLinked;
    bool hasContentLinks = false;

    names.reserve(summaries.size() + 1);
    editable.reserve(summaries.size());
    names.append(m_resonancePlaylistName);
    for (const auto &entry : std::as_const(summaries)) {
        const auto map = entry.toMap();
        const QString name = map.value("name").toString();
        names.append(name);
        if (map.value("mirror").toBool())
            mirrors.insert(name);
        else
            editable.append(name);
        if (map.value("folderLinked").toBool()) {
            folderLinked.insert(name);
            if (QUrl(map.value("folderUrl").toString()).scheme() == QLatin1String("content"))
                hasContentLinks = true;
        }
    }
    summaries.prepend(QVariantMap{{"name", m_resonancePlaylistName},
                                  {"count", resonancePlaylistCount()},
                                  {"smart", true},
                                  {"folderLinked", false}});
    m_cachedPlaylists = std::move(names);
    m_cachedEditablePlaylists = std::move(editable);
    m_cachedPlaylistSummaries = std::move(summaries);
    m_cachedMirrorPlaylists = std::move(mirrors);
    m_cachedFolderLinkedPlaylists = std::move(folderLinked);
    m_hasContentFolderLinks = hasContentLinks;
}

void Player::notifyPlaylistsChanged()
{
    refreshPlaylistCache();
    emit playlistsChanged();
}

QStringList Player::playlists() const
{
    return m_cachedPlaylists;
}

QVariantList Player::playlistSummaries() const
{
    return m_cachedPlaylistSummaries;
}

int Player::resonancePlaylistCount() const
{
    if (!m_libraryDb.isOpen()) return 0;
    QSqlQuery q(m_libraryDb);
    return q.exec("SELECT COUNT(*) FROM resonance_playlist p JOIN tracks t ON t.url=p.url") && q.next()
        ? q.value(0).toInt() : 0;
}

QVariantList Player::resonancePlaylistRows(int first, int limit) const
{
    QVariantList rows;
    if (!m_libraryDb.isOpen()) return rows;
    QSqlQuery q(m_libraryDb);
    q.prepare("SELECT t.url,t.title FROM resonance_playlist p JOIN tracks t ON t.url=p.url ORDER BY p.position LIMIT ? OFFSET ?");
    q.addBindValue(limit);
    q.addBindValue(first);
    if (q.exec()) while (q.next())
        rows.append(QVariantMap{{"url",QUrl(q.value(0).toString())},{"title",q.value(1)}});
    return rows;
}

bool Player::playlistError(const QString &message)
{
    m_error = message;
    emit stateChanged();
    return false;
}

bool Player::playlistEdited(const QString &name, PlaylistEdit edit)
{
    m_error.clear();
    syncQueuedPlaylist(name, edit);
    notifyPlaylistsChanged();
    emit libraryChanged(); // Retain compatibility with existing extensions.
    emit stateChanged();
    return true;
}

QList<QUrl> Player::readPlaylist(const QString &name) const
{
    QList<QUrl> result;
    const auto rows = playlistTracks(name);
    result.reserve(rows.size());
    for (const auto &row : rows) {
        const auto map = row.toMap();
        const auto url = map.value("url").toUrl();
        if (supported(url)) {
#ifdef Q_OS_ANDROID
            if (url.scheme() == "content") rememberDocumentName(url, map.value("title").toString());
#endif
            result.append(url);
        }
    }
    return result;
}

QVariantList Player::playlistTracks(const QString &name) const
{
    return isSmartPlaylist(name) ? resonancePlaylistRows() : m_playlistStore.rows(name);
}

bool Player::storePlaylist(const QString &name, const QList<QUrl> &tracks, bool overwrite, bool allowEmpty)
{
    const auto title = name.trimmed();
    if (title.isEmpty())
        return playlistError(tr("Enter a playlist name."));
    if (isSmartPlaylist(title))
        return playlistError(tr("This automatic playlist is read-only."));
    if (tracks.isEmpty() && !allowEmpty)
        return playlistError(tr("The playlist has no supported tracks."));
    if (!overwrite && m_playlistStore.contains(title))
        return playlistError(tr("A playlist with this name already exists."));
    if (!m_playlistStore.store(title, tracks, overwrite, labelFor))
        return playlistError(tr("The playlist could not be saved."));
    return playlistEdited(title);
}

bool Player::savePlaylist(const QString &name)
{
    return storePlaylist(name, m_queue, false);
}

bool Player::createPlaylist(const QString &name)
{
    return storePlaylist(name, {}, false, true);
}

bool Player::addToPlaylist(const QString &name, const QVariantList &urls)
{
    if (isSmartPlaylist(name)) return playlistError(tr("This automatic playlist is read-only."));
    QList<QUrl> tracks;
    tracks.reserve(urls.size());
    for (const auto &value : urls) {
        const auto url = value.toUrl();
        if (supported(url)) {
#ifdef Q_OS_ANDROID
            persistDocument(url);
#endif
            tracks.append(url);
        }
    }
    if (tracks.isEmpty())
        return playlistError(tr("No supported tracks were selected."));
    if (!m_playlistStore.append(name, tracks, labelFor))
        return playlistError(tr("The playlist could not be updated."));
    return playlistEdited(name);
}

bool Player::removePlaylistTrack(const QString &name, int index)
{
    if (isSmartPlaylist(name)) return playlistError(tr("This automatic playlist is read-only."));
    if (!m_playlistStore.removeTrack(name, index))
        return playlistError(tr("Select an existing track."));
    return playlistEdited(name, {index, -1});
}

bool Player::movePlaylistTrack(const QString &name, int from, int to)
{
    if (isSmartPlaylist(name)) return playlistError(tr("This automatic playlist is read-only."));
    if (!m_playlistStore.moveTrack(name, from, to))
        return playlistError(tr("Select a valid track position."));
    return playlistEdited(name, {from, to});
}

void Player::replaceQueue(const QList<QUrl> &tracks, int index, bool startPlaying, const QString &playlist)
{
    cancelQueueBuild();
    // Both cancellation and stop can notify controllers synchronously.
    if (!startPlaying) m_transport = PlaybackState::Stopped;
    cancelTransition();
    m_media->stop();
    m_queue = tracks;
    m_ids.clear();
    m_queueIndex = {};
    m_order.reset({}, 0);
    appendIds();
    m_queueGroups.clear();
    appendQueueGroup(playlist, int(tracks.size()));
    select(index);
    emit queueChanged();
    if (startPlaying)
        play();
    requestSave();
}

bool Player::playPlaylistAt(const QString &name, int index)
{
    const auto tracks = readPlaylist(name);
    if (index < 0 || index >= tracks.size())
        return playlistError(tr("Select an existing track."));
    replaceQueue(tracks, index, true, name);
    return true;
}

void Player::playLibraryTrack(const QUrl &url)
{
    if (!supported(url) || !m_libraryDb.isOpen()) return;
    QSqlQuery read(m_libraryDb);
    read.prepare("SELECT title FROM tracks WHERE url=?");
    read.addBindValue(url.toString(QUrl::FullyEncoded));
    if (!read.exec()) {
        playlistError(read.lastError().text());
        return;
    }
    if (!read.next()) return;
#ifdef Q_OS_ANDROID
    if (url.scheme() == "content") rememberDocumentName(url, read.value(0).toString());
#endif
    read.finish();
    // Playing a single library track is not a request to enqueue the library.
    // Keep explicitly queued tracks; select an existing entry or append just
    // the requested track. A cleared queue therefore stays a single-track queue.
    int index = m_queueIndex.first.value(url, -1);
    if (index < 0) {
        index = m_queue.size();
        m_queue.append(url);
        appendIds();
        appendQueueGroup({}, 1);
        emit queueChanged();
        playAt(index);
    } else {
        playAt(index);
    }
}

bool Player::updatePlaylist(const QString &name)
{
    if (!playlists().contains(name))
        return playlistError(tr("Select an existing playlist."));
    return storePlaylist(name, m_queue, true);
}

bool Player::appendPlaylist(const QString &name)
{
    if (!isSmartPlaylist(name) && !m_playlistStore.contains(name))
        return playlistError(tr("Select an existing playlist."));
    const auto tracks = readPlaylist(name);
    m_error.clear();
    m_queue.append(tracks);
    appendIds();
    appendQueueGroup(name, int(tracks.size()));
    if (m_index < 0 && !m_queue.isEmpty())
        select(0);
    publishQueueEdit();
    emit stateChanged();
    requestSave();
    return true;
}

bool Player::loadPlaylist(const QString &name, bool startPlaying)
{
    if (!isSmartPlaylist(name) && !m_playlistStore.contains(name))
        return playlistError(tr("Select an existing playlist."));
    const auto tracks = readPlaylist(name);
    replaceQueue(tracks, tracks.isEmpty() ? -1 : 0, startPlaying, name);
    return true;
}

bool Player::renamePlaylist(const QString &name, const QString &newName)
{
    const QString title = newName.trimmed();
    if (isSmartPlaylist(name) || isSmartPlaylist(title)) return playlistError(tr("This automatic playlist is read-only."));
    if (!m_playlistStore.contains(name) || title.isEmpty())
        return playlistError(tr("Select a playlist and enter a new name."));
    if (title == name)
        return true;
    if (!m_playlistStore.rename(name, title))
        return playlistError(tr("The playlist could not be renamed."));
    bool linked = false;
    for (auto &group : m_queueGroups) {
        if (group.playlist == name) { group.playlist = title; linked = true; }
    }
    if (linked) { emit queueChanged(); requestSave(); }
    if (m_dirtyLinkedPlaylists.remove(name)) m_dirtyLinkedPlaylists.insert(title);
    rebuildPlaylistFolderWatchers();
    return playlistEdited(title);
}

bool Player::removePlaylist(const QString &name)
{
    if (isSmartPlaylist(name)) return playlistError(tr("This automatic playlist is read-only."));
    if (!m_playlistStore.remove(name))
        return playlistError(tr("Select an existing playlist."));
    m_dirtyLinkedPlaylists.remove(name);
    rebuildPlaylistFolderWatchers();
    return playlistEdited(name);
}

QString Player::createFolderPlaylist(const QString &name, const QUrl &folder, bool recursive, bool liveLink)
{
    if (!accessibleFolder(folder)) {
        playlistError(tr("Select an accessible local music folder."));
        return {};
    }
    QString title = name.trimmed();
    if (title.isEmpty())
        title = folderTitle(folder);
    if (title.isEmpty())
        title = tr("Music folder");
    const auto tracks = folderTracks(folder, recursive);
    if (!storePlaylist(title, tracks, false, liveLink))
        return {};
    if (liveLink) {
        const auto canonical = canonicalFolderUrl(folder);
        if (canonical.isValid()) {
            m_playlistStore.setFolderLink(title, canonical, recursive, tracks);
            rebuildPlaylistFolderWatchers();
            notifyPlaylistsChanged();
        }
    }
    return title;
}

void Player::createFolderPlaylistAsync(const QString &name, const QUrl &folder, bool recursive, bool liveLink)
{
    if (m_playlistBusy)
        return;
    if (!accessibleFolder(folder)) {
        playlistError(tr("Select an accessible local music folder."));
        emit folderPlaylistCreated(QString());
        return;
    }
    QString title = name.trimmed();
    if (title.isEmpty())
        title = folderTitle(folder);
    if (title.isEmpty())
        title = tr("Music folder");
    if (playlists().contains(title)) {
        playlistError(tr("A playlist with this name already exists."));
        emit folderPlaylistCreated(QString());
        return;
    }

    m_playlistBusy = true;
    emit playlistBusyChanged();
    auto promise = std::make_shared<QPromise<QList<QUrl>>>();
    auto *watcher = new QFutureWatcher<QList<QUrl>>(this);
    connect(watcher, &QFutureWatcher<QList<QUrl>>::finished, this, [this, watcher, title, folder, recursive, liveLink] {
        const auto future = watcher->future();
        const auto tracks = future.resultCount() > 0 ? future.result() : QList<QUrl>();
        watcher->deleteLater();
        const bool saved = storePlaylist(title, tracks, false, liveLink);
        if (saved && liveLink) {
            const auto canonical = canonicalFolderUrl(folder);
            if (canonical.isValid()) {
                m_playlistStore.setFolderLink(title, canonical, recursive, tracks);
                rebuildPlaylistFolderWatchers();
                notifyPlaylistsChanged();
            }
        }
        m_playlistBusy = false;
        emit playlistBusyChanged();
        emit folderPlaylistCreated(saved ? title : QString());
    });
    promise->start();
    watcher->setFuture(promise->future());
    // Only filesystem data crosses the thread boundary. QSettings and the
    // playback queue are touched exclusively by the application thread.
    QThreadPool::globalInstance()->start([promise, folder, recursive] {
        promise->addResult(folderTracks(folder, recursive));
        promise->finish();
    });
}

bool Player::isFolderLinkedPlaylist(const QString &name) const
{
    return !name.isEmpty() && !isSmartPlaylist(name) && m_cachedFolderLinkedPlaylists.contains(name);
}

QString Player::playlistLinkedFolder(const QString &name) const
{
    if (name.isEmpty() || isSmartPlaylist(name)) return {};
    const auto link = m_playlistStore.folderLink(name);
    if (!link.folder.isValid()) return {};
    return link.folder.isLocalFile() ? link.folder.toLocalFile() : link.folder.toDisplayString();
}

bool Player::unlinkFolderPlaylist(const QString &name)
{
    if (isSmartPlaylist(name)) return playlistError(tr("This automatic playlist is read-only."));
    if (!m_playlistStore.clearFolderLink(name)) return false;
    m_dirtyLinkedPlaylists.remove(name);
    rebuildPlaylistFolderWatchers();
    notifyPlaylistsChanged();
    emit stateChanged();
    return true;
}

void Player::refreshFolderPlaylists()
{
    for (const auto &link : m_playlistStore.folderLinks())
        queueLinkedPlaylistSync(link.playlist);
}

void Player::refreshFolderPlaylist(const QString &name)
{
    if (!isFolderLinkedPlaylist(name)) return;
    m_playlistZeroByteRetries = 0;
    queueLinkedPlaylistSync(name);
}

void Player::rebuildPlaylistFolderWatchers()
{
    const auto existing = m_playlistFolderWatcher.directories();
    if (!existing.isEmpty()) m_playlistFolderWatcher.removePaths(existing);
    m_watchedPlaylistDirs.clear();

    constexpr int maxWatches = 256;
    QSet<QString> registered;
    QJsonArray contentUrls;
    for (const auto &link : m_playlistStore.folderLinks()) {
        if (link.folder.isLocalFile()) {
            const QString root = QFileInfo(link.folder.toLocalFile()).canonicalFilePath();
            if (root.isEmpty() || !QFileInfo(root).isDir() || !QFileInfo(root).isReadable()) continue;
            QStringList dirs{root};
            if (link.recursive) {
                QDirIterator it(root, QDir::Dirs | QDir::Readable | QDir::NoDotAndDotDot | QDir::NoSymLinks,
                                QDirIterator::Subdirectories);
                while (it.hasNext() && registered.size() + dirs.size() < maxWatches) {
                    const QString sub = QFileInfo(it.next()).canonicalFilePath();
                    if (!sub.isEmpty()) dirs.append(sub);
                }
            }
            for (const auto &dir : dirs) {
                auto &owners = m_watchedPlaylistDirs[dir];
                if (!owners.contains(link.playlist)) owners.append(link.playlist);
                if (!registered.contains(dir) && registered.size() < maxWatches && m_playlistFolderWatcher.addPath(dir))
                    registered.insert(dir);
            }
        } else if (link.folder.scheme() == "content") {
            contentUrls.append(link.folder.toString(QUrl::FullyEncoded));
        }
    }
#ifdef Q_OS_ANDROID
    const auto context = QNativeInterface::QAndroidApplication::context();
    if (context.isValid()) {
        const auto json = QString::fromUtf8(QJsonDocument(contentUrls).toJson(QJsonDocument::Compact));
        QJniObject::callStaticMethod<void>("xyz/younglion/musicplayer/AudioDocuments",
            "watchFolders", "(Landroid/content/Context;Ljava/lang/String;)V",
            context.object(), QJniObject::fromString(json).object<jstring>());
    }
    const auto *gui = qobject_cast<QGuiApplication *>(QCoreApplication::instance());
    const bool active = !gui || gui->applicationState() == Qt::ApplicationActive;
    if (!contentUrls.isEmpty() && active) {
        if (!m_androidFolderTimer.isActive()) m_androidFolderTimer.start();
    } else {
        m_androidFolderTimer.stop();
    }
#endif
}

void Player::queueLinkedPlaylistSync(const QString &name)
{
    if (name.isEmpty() || !m_playlistStore.hasFolderLink(name)) return;
    m_dirtyLinkedPlaylists.insert(name);
    if (!m_playlistFolderScanActive && !m_playlistFolderDebounce.isActive())
        m_playlistFolderDebounce.start();
}

void Player::syncNextLinkedPlaylist()
{
    if (m_playlistFolderScanActive || m_dirtyLinkedPlaylists.isEmpty()) return;
    const QString name = *m_dirtyLinkedPlaylists.cbegin();
    m_dirtyLinkedPlaylists.remove(name);
    const auto link = m_playlistStore.folderLink(name);
    if (!link.folder.isValid() || !accessibleFolder(link.folder)) {
        if (!m_dirtyLinkedPlaylists.isEmpty()) m_playlistFolderDebounce.start();
        return;
    }
    m_playlistFolderScanActive = true;
    auto promise = std::make_shared<QPromise<LinkedFolderScanResult>>();
    auto *watcher = new QFutureWatcher<LinkedFolderScanResult>(this);
    connect(watcher, &QFutureWatcher<LinkedFolderScanResult>::finished, this, [this, watcher, name, link] {
        const auto future = watcher->future();
        const auto result = future.resultCount() > 0 ? future.result() : LinkedFolderScanResult{};
        watcher->deleteLater();
        m_playlistFolderScanActive = false;
        const auto current = m_playlistStore.folderLink(name);
        if (current.folder.isValid() && current.folder == link.folder && current.recursive == link.recursive) {
            constexpr int maxWatches = 256;
            const auto watchedNow = m_playlistFolderWatcher.directories();
            QSet<QString> watchedSet(watchedNow.cbegin(), watchedNow.cend());
            for (const auto &dir : result.directories) {
                auto &owners = m_watchedPlaylistDirs[dir];
                if (!owners.contains(name)) owners.append(name);
                if (!watchedSet.contains(dir) && watchedSet.size() < maxWatches && m_playlistFolderWatcher.addPath(dir))
                    watchedSet.insert(dir);
            }
            int added = 0;
            if (m_playlistStore.syncFolderLink(name, result.tracks, labelFor, added) && added > 0)
                playlistEdited(name);
            if (result.sawZeroByte && m_playlistZeroByteRetries < 3) {
                ++m_playlistZeroByteRetries;
                m_dirtyLinkedPlaylists.insert(name);
                m_playlistZeroByteRetry.start();
                return;
            }
        }
        if (!m_dirtyLinkedPlaylists.isEmpty()) m_playlistFolderDebounce.start();
    });
    promise->start();
    watcher->setFuture(promise->future());
    QThreadPool::globalInstance()->start([promise, link] {
        promise->addResult(scanLinkedFolder(link.folder, link.recursive));
        promise->finish();
    });
}


QString Player::importPlaylist(const QString &name, const QUrl &file)
{
    constexpr qint64 maxSize = 8 * 1024 * 1024;
    if (!file.isLocalFile()) {
        playlistError(tr("Select a local M3U, M3U8 or PLS playlist file."));
        return {};
    }
    const QFileInfo info(file.toLocalFile());
    const QString suffix = info.suffix().toLower();
    if (suffix != "m3u" && suffix != "m3u8" && suffix != "pls") {
        playlistError(tr("This playlist format is not supported."));
        return {};
    }
    QFile input(info.absoluteFilePath());
    if (!input.open(QIODevice::ReadOnly) || input.size() > maxSize) {
        playlistError(tr("Cannot read playlist file (maximum 8 MiB)."));
        return {};
    }
    const QByteArray bytes = input.read(maxSize + 1);
    if (bytes.size() > maxSize || input.error() != QFileDevice::NoError) {
        playlistError(tr("Cannot read playlist file (maximum 8 MiB)."));
        return {};
    }
    QStringDecoder utf8(QStringDecoder::Utf8);
    QString contents = utf8(bytes);
    if (utf8.hasError()) {
        if (suffix == "m3u8") {
            playlistError(tr("The M3U8 file is not valid UTF-8."));
            return {};
        }
        contents = QString::fromLocal8Bit(bytes);
    }
    if (contents.startsWith(QChar(0xfeff)))
        contents.remove(0, 1);
    QStringList entries;
    QMap<int, QString> plsEntries;
    const QRegularExpression plsFile(QStringLiteral("^File([1-9][0-9]*)\\s*=\\s*(.*)$"),
                                     QRegularExpression::CaseInsensitiveOption);
    for (QString line : contents.split('\n')) {
        line = line.trimmed();
        if (line.isEmpty())
            continue;
        if (line.startsWith("#EXT-X-", Qt::CaseInsensitive)) {
            playlistError(tr("This is an HLS stream manifest. Enter its HTTP or HTTPS URL as a stream instead."));
            return {};
        }
        if (suffix == "pls") {
            const auto match = plsFile.match(line);
            if (match.hasMatch()) {
                bool ok = false;
                const int index = match.captured(1).toInt(&ok);
                if (ok)
                    plsEntries.insert(index, match.captured(2));
            }
        } else if (!line.startsWith('#')) {
            entries.append(line);
        }
    }
    if (suffix == "pls")
        entries = plsEntries.values();
    if (entries.size() > 100000) {
        playlistError(tr("This playlist exceeds the 100,000 entry limit."));
        return {};
    }
    const QDir base(info.absolutePath());
    const QRegularExpression scheme(QStringLiteral("^[A-Za-z][A-Za-z0-9+.-]*:"));
    const QRegularExpression windowsDrive(QStringLiteral("^[A-Za-z]:[/\\\\]"));
    QList<QUrl> tracks;
    for (const QString &entry : entries) {
        if (entry.isEmpty() || entry.contains(QChar(0)))
            continue;
        QUrl url;
        if (windowsDrive.match(entry).hasMatch()) {
#ifdef Q_OS_WIN
            url = QUrl::fromLocalFile(QDir::fromNativeSeparators(entry));
#else
            continue; // A Windows drive letter is not a local path on Unix.
#endif
        } else if (scheme.match(entry).hasMatch()) {
            url = QUrl(entry, QUrl::StrictMode);
        } else {
            QString path = QDir::fromNativeSeparators(entry);
#ifndef Q_OS_WIN
            // Preserve real Unix filenames containing backslashes. For moved
            // playlists, also understand Windows-style relative separators.
            if (!QFileInfo::exists(base.absoluteFilePath(path)) && path.contains('\\'))
                path.replace('\\', '/');
#endif
            url = QUrl::fromLocalFile(QDir::cleanPath(base.absoluteFilePath(path)));
        }
        if (url.isLocalFile()) {
            const QString canonical = QFileInfo(url.toLocalFile()).canonicalFilePath();
            if (!canonical.isEmpty())
                url = QUrl::fromLocalFile(canonical);
        }
        if (supported(url))
            tracks.append(url);
    }
    const QString title = name.trimmed().isEmpty() ? info.completeBaseName() : name.trimmed();
    return storePlaylist(title, tracks, false) ? title : QString();
}

bool Player::exportPlaylist(const QString &name, const QUrl &file)
{
    const auto tracks = readPlaylist(name);
    if (tracks.isEmpty() || !file.isLocalFile())
        return playlistError(tr("Select a nonempty playlist and a local destination."));
    QString path = file.toLocalFile();
    if (QFileInfo(path).suffix().isEmpty())
        path += ".m3u8";
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix != "m3u8" && suffix != "m3u")
        return playlistError(tr("Export requires a .m3u8 or .m3u filename."));
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly))
        return playlistError(tr("The playlist file could not be opened for writing."));
    const QDir base(QFileInfo(path).absolutePath());
    QByteArray bytes("#EXTM3U\n");
    for (const QUrl &url : tracks) {
        QString line = url.toString(QUrl::FullyEncoded);
        if (url.isLocalFile()) {
            QString relative = base.relativeFilePath(url.toLocalFile());
            if (relative.startsWith('#')
                || QRegularExpression(QStringLiteral("^[A-Za-z][A-Za-z0-9+.-]*:")).match(relative).hasMatch())
                relative.prepend("./");
            // A URL escapes newlines and other characters that cannot occur in a line-based path.
            if (!relative.contains('\n') && !relative.contains('\r') && relative == relative.trimmed()
                && !relative.contains(QChar(0)))
                line = relative;
        }
        bytes += line.toUtf8() + '\n';
    }
    if (output.write(bytes) != bytes.size() || !output.commit())
        return playlistError(tr("The playlist file could not be saved."));
    m_error.clear();
    emit stateChanged();
    return true;
}

namespace {
QList<QUrl> selectedLibraryTracks(const QVariantList &urls, LibraryImportControl *control = nullptr)
{
    QList<QUrl> tracks;
    tracks.reserve(urls.size());
    for (const auto &value : urls) {
        if (control && control->cancelled()) return {};
        const auto url = value.toUrl();
#ifdef Q_OS_ANDROID
        if (url.scheme() == "content" && supported(url)) {
            persistDocument(url);
            tracks.append(url);
            if (control) control->found.fetch_add(1);
            continue;
        }
#endif
        if (!url.isLocalFile())
            continue;
        const QFileInfo info(url.toLocalFile());
        const auto path = info.canonicalFilePath();
        if (info.isFile() && info.isReadable() && !path.isEmpty()) {
            tracks.append(QUrl::fromLocalFile(path));
            if (control) control->found.fetch_add(1);
        }
    }
    return tracks;
}

struct LibraryResult {
    int count = 0;
    QString error;
};

QString writeLibrary(QSqlDatabase &db, const QList<QUrl> &tracks, LibraryImportControl *control = nullptr, const QString &source = QStringLiteral("manual"))
{
    if (!db.transaction())
        return db.lastError().text();
    QSqlQuery insert(db), membership(db), fingerprint(db), identityRead(db), identityWrite(db), alias(db), tags(db);
    QSet<QString> seen;
    // Skip writes only for a known local root. Other roots still need their
    // own membership, and Studio and provider titles can change independently.
    QSqlQuery known(db);
    bool rescan = QUrl(source).isLocalFile();
    if (rescan) {
        known.prepare("SELECT 1 FROM library_sources WHERE source=? LIMIT 1");
        known.addBindValue(source);
        rescan = known.exec() && known.next();
        known.finish();
        if (rescan)
            rescan = known.prepare("SELECT 1 FROM library_sources s JOIN library_fingerprints f USING(url) "
                                   "JOIN tracks t USING(url) WHERE s.source=? AND s.url=? "
                                   "AND f.size=? AND f.modified=?");
    }
    if (!tags.prepare("INSERT INTO track_metadata(url,size,modified,title,artist,album,duration) VALUES(?,?,?,?,?,?,?) "
                      "ON CONFLICT(url) DO UPDATE SET size=excluded.size,modified=excluded.modified,title=excluded.title,artist=excluded.artist,album=excluded.album,duration=excluded.duration "
                      "WHERE size<>excluded.size OR modified<>excluded.modified") ||
        !identityRead.prepare("SELECT i.url FROM library_identities i JOIN tracks t ON t.url=i.url WHERE i.identity=?") ||
        !alias.prepare("INSERT OR REPLACE INTO library_aliases(uri,identity) VALUES(?,?)") ||
        !identityWrite.prepare("INSERT OR IGNORE INTO library_identities(identity,url) VALUES(?,?)") ||
        !membership.prepare("INSERT OR IGNORE INTO library_sources(url,source) VALUES(?,?)") ||
        !fingerprint.prepare("INSERT INTO library_fingerprints(url,size,modified) VALUES(?,?,?) ON CONFLICT(url) DO UPDATE SET size=excluded.size, modified=excluded.modified WHERE size<>excluded.size OR modified<>excluded.modified") ||
        !insert.prepare("INSERT INTO tracks(url,title) VALUES(?,?) ON CONFLICT(url) DO UPDATE SET title=excluded.title "
                         "WHERE title<>excluded.title AND (? OR NOT EXISTS(SELECT 1 FROM library_sources "
                         "WHERE url=tracks.url AND source='resonance-studio'))")) {
        db.rollback();
        return insert.lastError().text();
    }
    for (const auto &url : tracks) {
        if (control && control->cancelled()) { db.rollback(); return QStringLiteral("cancelled"); }
        const auto original = url.toString(QUrl::FullyEncoded);
        auto key = original;
        QString identity;
#ifdef Q_OS_ANDROID
        if (url.scheme() == "content") identity = documentIdentity(url);
#endif
        if (!identity.isEmpty()) {
            identityRead.bindValue(0,identity);
            if (!identityRead.exec()) { db.rollback(); return identityRead.lastError().text(); }
            if (identityRead.next()) key = identityRead.value(0).toString();
            identityRead.finish();
        }
        seen.insert(key);
        const QFileInfo file(url.toLocalFile());
        if (rescan && url.isLocalFile()) {
            known.bindValue(0, source);
            known.bindValue(1, key);
            known.bindValue(2, file.size());
            known.bindValue(3, file.lastModified().toMSecsSinceEpoch());
            const bool unchanged = known.exec() && known.next();
            known.finish();
            if (unchanged) {
                if (control) control->processed.fetch_add(1);
                continue;
            }
        }
        insert.bindValue(0, key);
        const auto studioTitle = control ? control->resonanceTitles.value(original) : QString();
        insert.bindValue(1, studioTitle.isEmpty() ? labelFor(url) : studioTitle);
        insert.bindValue(2, source == QStringLiteral("resonance-studio") ? 1 : 0);
        if (!insert.exec()) {
            db.rollback();
            return insert.lastError().text();
        }
        if (control && source == QStringLiteral("resonance-studio") && insert.numRowsAffected() > 0)
            control->resonanceTitlesChanged = true;
        if (!identity.isEmpty()) {
            identityWrite.bindValue(0,identity);
            identityWrite.bindValue(1,key);
            alias.bindValue(0, original);
            alias.bindValue(1, identity);
            if (!alias.exec()) { db.rollback(); return alias.lastError().text(); }
            if (!identityWrite.exec()) { db.rollback(); return identityWrite.lastError().text(); }
        }
        if (!younglion::bindSource(membership,key,source)) {
            db.rollback(); return membership.lastError().text();
        }
        if (url.isLocalFile()) {
            fingerprint.bindValue(0,key);
            fingerprint.bindValue(1,file.size());
            fingerprint.bindValue(2,file.lastModified().toMSecsSinceEpoch());
            if (!fingerprint.exec()) { db.rollback(); return fingerprint.lastError().text(); }
        }
        if (control) {
            const auto it = control->providerTags.constFind(original);
            if (it != control->providerTags.cend()) {
                const auto &row = it.value();
                tags.bindValue(0,key);
                tags.bindValue(1,row.value("size").toLongLong());
                tags.bindValue(2,row.value("modified").toLongLong());
                tags.bindValue(3,row.value("title"));
                tags.bindValue(4,row.value("artist"));
                tags.bindValue(5,row.value("album"));
                tags.bindValue(6,row.value("duration").toLongLong());
                if (!tags.exec()) { db.rollback(); return tags.lastError().text(); }
            }
            control->processed.fetch_add(1);
        }
    }
    tags.finish();
    insert.finish();
    membership.finish();
    fingerprint.finish();
    identityRead.finish();
    identityWrite.finish();
    alias.finish();
    if (source == QStringLiteral("resonance-studio") && control &&
        !younglion::replaceResonancePlaylist(db, tracks, control->resonanceInvalid == 0, control->resonanceMembershipChanged)) {
        db.rollback(); return QStringLiteral("Unable to update the Resonance smart playlist.");
    }
    if (source != QStringLiteral("manual") && !younglion::reconcileMissingLocal(db, source, seen, control ? control->changedFolder : QString())) {
        db.rollback(); return QStringLiteral("Library reconciliation failed.");
    }
    if (control) {
        int writing = 1;
        if (!control->phase.compare_exchange_strong(writing, 2)) {
            db.rollback();
            return QStringLiteral("cancelled");
        }
    }
    if (!db.commit()) {
        db.rollback();
        return db.lastError().text();
    }
    return {};
}

LibraryResult countLibrary(QSqlDatabase &db)
{
    LibraryResult result;
    QSqlQuery read(db);
    if (!read.exec("SELECT COUNT(*) FROM tracks") || !read.next()) {
        result.error = read.lastError().text();
        if (result.error.isEmpty()) result.error = QStringLiteral("Unable to count library tracks.");
    } else {
        result.count = read.value(0).toInt();
    }
    return result;
}

QVariantList libraryRows(const QSqlDatabase &db, const QString &filter, int first = 0, int limit = -1, bool indexed = false)
{
    QVariantList rows;
    if (!db.isOpen()) return rows;
    QSqlQuery q(db);
    q.prepare(QStringLiteral("SELECT url, title FROM tracks") + younglion::librarySearchWhere(filter, indexed) +
              QStringLiteral(" ORDER BY title COLLATE NOCASE, url LIMIT ? OFFSET ?"));
    younglion::bindLibrarySearch(q, filter, indexed);
    q.addBindValue(limit);
    q.addBindValue(first);
    if (!q.exec()) return rows;
    while (q.next()) {
        const QUrl url(q.value(0).toString());
#ifdef Q_OS_ANDROID
        if (url.scheme() == "content") rememberDocumentName(url, q.value(1).toString());
#endif
        rows.append(QVariantMap{{"url", url}, {"title", q.value(1)}});
    }
    return rows;
}

}

bool Player::addLibraryTracks(const QVariantList &urls)
{
    if (m_libraryBusy || !m_libraryDb.isOpen())
        return playlistError(tr("The music library is busy or unavailable."));
    return storeLibraryTracks(selectedLibraryTracks(urls));
}

void Player::addLibraryTracksAsync(const QVariantList &urls)
{
    startLibraryImport([urls](LibraryImportControl *control) { return selectedLibraryTracks(urls, control); });
}

bool Player::storeLibraryTracks(const QList<QUrl> &tracks)
{
    if (!m_libraryDb.isOpen())
        return playlistError(tr("The music library is unavailable."));
    if (tracks.isEmpty())
        return playlistError(tr("No supported audio files were found."));
    const auto error = writeLibrary(m_libraryDb, tracks);
    if (!error.isEmpty())
        return playlistError(error);
    m_error.clear();
    refreshLibrary();
    emit stateChanged();
    return true;
}

QString Player::resonanceTitle(const QUrl &url) const
{
    if (!m_libraryDb.isOpen() || !url.isLocalFile()) return {};
    QSqlQuery q(m_libraryDb);
    q.prepare("SELECT t.title FROM tracks t JOIN library_sources s ON t.url=s.url "
              "WHERE t.url=? AND s.source='resonance-studio'");
    q.addBindValue(url.toString(QUrl::FullyEncoded));
    return q.exec() && q.next() ? q.value(0).toString() : QString();
}

QString Player::displayLabel(const QUrl &url) const
{
    const auto title = resonanceTitle(url);
    return title.isEmpty() ? labelFor(url) : title;
}

void Player::setResonanceStatus(const QString &status)
{
    if (m_resonanceStatus == status) return;
    m_resonanceStatus = status;
    emit resonanceStatusChanged();
}

void Player::rebuildResonanceCandidates()
{
    m_resonanceCandidates.clear();
    const auto add = [this](const QString &path) {
        if (path.isEmpty()) return;
        const auto absolute = QDir::cleanPath(QFileInfo(path).absoluteFilePath());
        if (!m_resonanceCandidates.contains(absolute)) m_resonanceCandidates.append(absolute);
    };
    const auto configured = m_settings.value("resonance/history").toString();
    const auto override = configured.isEmpty() ? qEnvironmentVariable("YOUNGLION_RESONANCE_HISTORY") : configured;
    if (!override.isEmpty()) {
        add(override);
        return;
    }
#if !defined(Q_OS_ANDROID) && !defined(Q_OS_IOS)
    if (QStandardPaths::isTestModeEnabled()) return;
    // Qt app data paths differ by platform and package confinement. Include
    // former application names as well as the current native Studio name.
    const QStringList names{"Resonance Studio", "YoungLion Resonance Studio",
                            "ResonanceStudio", "resonance-studio"};
    const auto own = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!own.isEmpty())
        for (const auto &name : names)
            add(QDir(QFileInfo(own).absolutePath()).filePath(name + "/history.json"));

    QStringList roots = QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
    roots += QStandardPaths::standardLocations(QStandardPaths::GenericConfigLocation);
    const auto addRoot = [&roots](const QString &root) {
        if (!root.isEmpty() && !roots.contains(root)) roots.append(root);
    };
    addRoot(qEnvironmentVariable("XDG_DATA_HOME"));
    addRoot(qEnvironmentVariable("XDG_CONFIG_HOME"));
    addRoot(qEnvironmentVariable("APPDATA"));
    addRoot(qEnvironmentVariable("LOCALAPPDATA"));
    for (const auto &home : QStringList{QDir::homePath(), qEnvironmentVariable("HOME"),
                                       qEnvironmentVariable("SNAP_REAL_HOME")}) {
        if (home.isEmpty()) continue;
        const QDir dir(home);
#ifdef Q_OS_WIN
        addRoot(dir.filePath("AppData/Roaming"));
        addRoot(dir.filePath("AppData/Local"));
#elif defined(Q_OS_MACOS)
        addRoot(dir.filePath("Library/Application Support"));
#else
        addRoot(dir.filePath(".local/share"));
        addRoot(dir.filePath(".config"));
        // Flatpak's XDG_DATA_HOME is private; the permitted host path is separate.
        addRoot(dir.filePath(".var/app/xyz.younglion.resonancestudio/data"));
        addRoot(dir.filePath(".var/app/xyz.younglion.resonance-studio/data"));
#endif
    }
    for (const auto &root : roots) {
        if (root.isEmpty()) continue;
        for (const auto &name : names) {
            add(QDir(root).filePath("YoungLion/" + name + "/history.json"));
            add(QDir(root).filePath(name + "/history.json"));
        }
    }
#endif
}

void Player::setResonanceHistory(const QUrl &file)
{
    if (!file.isEmpty() && (!file.isLocalFile() || !QFileInfo(file.toLocalFile()).isFile())) {
        setResonanceStatus(tr("Select a readable local Resonance history.json file."));
        return;
    }
    if (file.isEmpty()) m_settings.remove("resonance/history");
    else m_settings.setValue("resonance/history", QFileInfo(file.toLocalFile()).absoluteFilePath());
    m_settings.sync();
    refreshResonanceHistory();
}

void Player::refreshResonanceHistory()
{
    if (!m_libraryDb.isOpen()) return;
    rebuildResonanceCandidates();
    m_resonanceDirty = true;
    m_resonanceDebounce.start();
}

void Player::initializeResonanceDiscovery()
{
    if (!m_libraryDb.isOpen()) return;
    rebuildResonanceCandidates();
    m_resonanceDebounce.setSingleShot(true);
    m_resonanceDebounce.setInterval(180);
    connect(&m_resonanceDebounce, &QTimer::timeout, this, &Player::syncResonanceLibrary);
    connect(&m_resonanceWatcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString &path) {
        // Windows can report a same-size, same-timestamp atomic replacement
        // only through its directory watch. Re-read on relevant directory
        // notifications; identical snapshots are already a no-op in SQLite.
        for (const auto &candidate : m_resonanceCandidates)
            if (QFileInfo(candidate).absolutePath() == path) {
                m_resonanceDirty = true;
                break;
            }
        m_resonanceDebounce.start();
    });
    connect(&m_outputWatcher, &QFileSystemWatcher::directoryChanged, this, [this] {
        m_resonanceDirty = true;
        m_resonanceDebounce.start();
    });
    connect(&m_resonanceWatcher, &QFileSystemWatcher::fileChanged, this, [this] {
        m_resonanceDirty = true;
        m_resonanceDebounce.start();
    });
    connect(this, &Player::libraryBusyChanged, this, [this] {
        if (!m_libraryBusy && m_resonanceDirty) m_resonanceDebounce.start();
    });
    // An application foreground event can reveal a newly accessible mount or
    // a filesystem watcher lost during suspension. This is not a polling loop.
    if (auto *gui = qobject_cast<QGuiApplication *>(QCoreApplication::instance()))
        connect(gui, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
            if (state == Qt::ApplicationActive) m_resonanceDebounce.start();
        });
    QTimer::singleShot(0, this, &Player::syncResonanceLibrary);
}

void Player::syncResonanceLibrary()
{
    QStringList manifests;
    QSet<QString> desired;
    QHash<QString,QPair<qint64,qint64>> fingerprints;
    for (const auto &candidate : m_resonanceCandidates) {
        const QFileInfo info(candidate);
        auto parent = info.absolutePath();
        while (!QFileInfo(parent).isDir()) {
            const auto next = QFileInfo(parent).absolutePath();
            if (next == parent) break;
            parent = next;
        }
        if (QFileInfo(parent).isDir() && !QDir(parent).isRoot()) desired.insert(parent);
        if (info.isFile() && info.isReadable()) {
            manifests.append(candidate);
            desired.insert(candidate);
            fingerprints.insert(candidate, qMakePair(info.size(), info.lastModified().toMSecsSinceEpoch()));
        }
    }
    const auto oldPaths = m_resonanceWatcher.files() + m_resonanceWatcher.directories();
    for (const auto &manifest : manifests)
        if (!oldPaths.contains(manifest)) m_resonanceDirty = true;
    for (const auto &path : oldPaths)
        if (!desired.contains(path)) m_resonanceWatcher.removePath(path);
    for (const auto &path : desired)
        if (!oldPaths.contains(path) && !m_resonanceWatcher.addPath(path))
            qDebug() << "Unable to watch Resonance path:" << path;
    if (manifests.isEmpty()) {
        const auto folders = m_outputWatcher.directories();
        if (!folders.isEmpty()) m_outputWatcher.removePaths(folders);
        m_resonanceFingerprints.clear();
        m_resonanceDirty = false;
        setResonanceStatus(tr("Resonance Studio history not found or inaccessible."));
        return;
    }
    if (fingerprints != m_resonanceFingerprints) m_resonanceDirty = true;
    if (!m_resonanceDirty || m_libraryBusy) return;
    m_resonanceFingerprints = fingerprints;
    m_resonanceDirty = false;
    setResonanceStatus(tr("Reading Resonance Studio history…"));
    startLibraryImport([manifests](LibraryImportControl *control) {
        QList<QUrl> tracks;
        QSet<QString> seen;
        int readable = 0;
        for (const auto &manifest : manifests) {
            if (control->cancelled()) break;
            QFile file(manifest);
            QJsonParseError error;
            constexpr qint64 maxHistoryBytes = 16 * 1024 * 1024;
            const auto bytes = file.open(QIODevice::ReadOnly) ? file.read(maxHistoryBytes + 1) : QByteArray();
            file.close(); // Release the Windows rename lock before parsing records.
            const auto document = bytes.size() <= maxHistoryBytes
                ? QJsonDocument::fromJson(bytes, &error) : QJsonDocument();
            if (!document.isArray()) {
                ++control->resonanceInvalid;
                continue;
            }
            ++readable;
            const QDir base(QFileInfo(manifest).absolutePath());
            for (const auto &entry : document.array()) {
                if (control->cancelled()) break;
                const auto record = entry.toObject();
                // Legacy Studio histories publish only completed entries.
                // Respect explicit completion fields when a producer supplies them.
                if ((record.contains("status") && record.value("status").toString() != "completed")
                    || (record.contains("completed") && !record.value("completed").toBool())) {
                    ++control->resonanceSkipped;
                    continue;
                }
                auto path = record.value("path").toString();
                if (path.isEmpty()) { ++control->resonanceSkipped; continue; }
                if (path.startsWith("file:", Qt::CaseInsensitive)) path = QUrl(path).toLocalFile();
                if (path.startsWith("~/")) path = QDir::home().filePath(path.mid(2));
                if (path.isEmpty()) { ++control->resonanceSkipped; continue; }
                const QFileInfo audio(base.absoluteFilePath(path));
                static const QSet<QString> extensions{"wav","mp3","flac","ogg","opus","m4a","aac","aiff","aif","wma","alac","mp4"};
                if (!extensions.contains(audio.suffix().toLower())) {
                    ++control->resonanceSkipped;
                    continue;
                }
                // Watch published output directories only, never a recursive scan.
                if (control->outputFolders.size() < 64 && !audio.absoluteDir().isRoot()
                    && audio.absolutePath() != base.absolutePath() && audio.absoluteDir().exists())
                    control->outputFolders.insert(audio.absolutePath());
                if (!audio.isFile() || !audio.isReadable()) {
                    ++control->resonanceSkipped;
                    continue;
                }
                const auto canonical = audio.canonicalFilePath();
                if (canonical.isEmpty()) { ++control->resonanceSkipped; continue; }
                if (seen.contains(canonical)) continue;
                seen.insert(canonical);
                const auto url = QUrl::fromLocalFile(canonical);
                auto title = record.value("title").toString().trimmed();
                if (title.isEmpty()) title = audio.completeBaseName();
                control->resonanceTitles.insert(url.toString(QUrl::FullyEncoded), title);
                tracks.append(url);
            }
        }
        if (!readable) control->collectionError = Player::tr("No readable Resonance history manifest");
        return tracks;
    }, QStringLiteral("resonance-studio"));
}

void Player::watchFolder(const QUrl &folder)
{
    const QString path = folder.isLocalFile() ? QFileInfo(folder.toLocalFile()).canonicalFilePath() : QString();
    if (!folder.isEmpty() && (path.isEmpty() || QDir(path).isRoot() || !accessibleFolder(folder))) {
        playlistError(tr("Choose an accessible local music directory."));
        return;
    }
    m_folderDebounce.stop();
    m_changedFolders.clear();
    const auto paths = m_folderWatcher.directories();
    if (!paths.isEmpty()) m_folderWatcher.removePaths(paths);
    m_watchRoot = path;
    m_settings.setValue("library/watchRoot", path);
    emit watchRootChanged();
    if (path.isEmpty()) return;
    m_folderWatcher.addPath(path);
    m_changedFolders.insert(path);
    scanChangedFolder();
}

void Player::scanChangedFolder()
{
    if (m_libraryBusy || m_changedFolders.isEmpty()) return;
    const QString path = *m_changedFolders.cbegin();
    m_changedFolders.remove(path);
    // An event can outlive its directory. Never follow a replacement symlink.
    if (QFileInfo(path).canonicalFilePath() != path || !QFileInfo(path).isDir()) {
        if (!m_changedFolders.isEmpty()) m_folderDebounce.start();
        return;
    }
    const auto source = QUrl::fromLocalFile(m_watchRoot).toString(QUrl::FullyEncoded);
    startLibraryImport([path](LibraryImportControl *control) {
        control->changedFolder = path;
        control->directories.insert(path);
        return folderTracks(QUrl::fromLocalFile(path), true, control);
    }, source);
}

void Player::scanFolder(const QUrl &folder)
{
    if (m_libraryBusy)
        return;
    if (!accessibleFolder(folder)) {
        playlistError(tr("Select an accessible music folder."));
        emit libraryScanFinished(false);
        return;
    }
    const auto source = folder.isLocalFile()
        ? QUrl::fromLocalFile(QFileInfo(folder.toLocalFile()).canonicalFilePath()).toString(QUrl::FullyEncoded)
        : folder.toString(QUrl::FullyEncoded);
    startLibraryImport([folder](LibraryImportControl *control) { return folderTracks(folder, true, control); }, source);
}

void Player::scanDeviceMusic()
{
#ifdef Q_OS_ANDROID
    if (m_libraryBusy) return;
    const auto context = QNativeInterface::QAndroidApplication::context();
    if (context.isValid()) {
        QJniObject::callStaticMethod<void>("xyz/younglion/musicplayer/MusicPlayerActivity",
            "requestMusicAccess", "(Landroid/content/Context;)V", context.object());
        return;
    }
#endif
    playlistError(tr("Device music discovery is unavailable."));
    emit libraryScanFinished(false);
}

void Player::deviceMusicPermissionResult(bool granted)
{
#ifdef Q_OS_ANDROID
    if (m_libraryBusy) return;
    if (granted) {
        startLibraryImport([](LibraryImportControl *control) { return androidDeviceTracks(control); });
        return;
    }
#else
    Q_UNUSED(granted);
#endif
    playlistError(tr("Music access was not granted. You can still select a folder or individual files."));
    emit libraryScanFinished(false);
}

QString Player::libraryImportStatus() const
{
    if (!m_importControl) return {};
    const int phase = m_importControl->phase.load();
    const int found = m_importControl->found.load();
    if (phase == 3) return tr("Cancelling import…");
    if (phase == 2) return tr("Finalizing library…");
    if (phase == 1) return tr("Saving %1 / %2 tracks").arg(m_importControl->processed.load()).arg(found);
    return tr("Found %1 tracks…").arg(found);
}

bool Player::libraryImportCancelable() const
{
    return m_importControl && m_importControl->phase.load() < 2;
}

void Player::cancelLibraryImport()
{
    if (m_importControl) m_importControl->cancel();
    emit libraryImportProgressChanged();
}

void Player::startLibraryImport(std::function<QList<QUrl>(LibraryImportControl *)> collect, const QString &source)
{
    if (m_libraryBusy)
        return;
    if (!m_libraryDb.isOpen()) {
        playlistError(tr("The music library is unavailable."));
        emit libraryScanFinished(false);
        return;
    }
    cancelMetadataIndex();
    const auto databasePath = m_libraryDb.databaseName();
    const auto emptyError = tr("No supported audio files were found, or the folder is inaccessible.");
    const auto workerError = tr("The library import did not complete.");
    const auto cancelError = tr("Music import cancelled. The existing library was preserved.");
    m_importControl = std::make_shared<LibraryImportControl>();
    const auto control = m_importControl;
    m_libraryBusy = true;
    m_importProgressTimer.start();
    emit libraryBusyChanged();
    emit libraryImportProgressChanged();
    auto promise = std::make_shared<QPromise<LibraryResult>>();
    auto *watcher = new QFutureWatcher<LibraryResult>(this);
    connect(watcher, &QFutureWatcher<LibraryResult>::finished, this, [this, watcher, workerError, source, control] {
        const auto future = watcher->future();
        auto result = future.resultCount() > 0 ? future.result() : LibraryResult{0, workerError};
        watcher->deleteLater();
        const bool success = result.error.isEmpty();
        if (success) {
            if (!control->changedFolder.isEmpty() && QUrl(source).toLocalFile() == m_watchRoot) {
                const auto existing = m_folderWatcher.directories();
                int count = int(existing.size());
                for (const auto &path : control->directories) {
                    if (count >= 256) break;
                    if (!existing.contains(path) && m_folderWatcher.addPath(path)) ++count;
                }
                if (count >= 256 || !m_folderWatcher.directories().contains(m_watchRoot))
                    qWarning("Directory watch coverage limited. Use manual scan to refresh.");
            }
            m_libraryCount = result.count;
            refreshLibraryModel();
            m_error.clear();
            emit libraryChanged();
            if (source == QStringLiteral("resonance-studio")) {
                const auto old = m_outputWatcher.directories();
                for (const auto &path : old)
                    if (!control->outputFolders.contains(path)) m_outputWatcher.removePath(path);
                for (const auto &path : control->outputFolders)
                    if (!old.contains(path) && m_outputWatcher.addPath(path))
                        m_resonanceDirty = true; // Cover changes between enumeration and registration.
                if (control->resonanceMembershipChanged) syncQueuedPlaylist(m_resonancePlaylistName);
                if (control->resonanceTitlesChanged) m_queueModel.refreshLabels();
                if (control->resonanceMembershipChanged || control->resonanceTitlesChanged) notifyPlaylistsChanged();
                setResonanceStatus(tr("Resonance Studio: %1 tracks, %2 unavailable, %3 invalid histories.")
                    .arg(control->found.load()).arg(control->resonanceSkipped).arg(control->resonanceInvalid));
            }
            emit stateChanged();
        } else if (source == QStringLiteral("resonance-studio")) {
            // A corrupt or inaccessible external manifest must not disrupt playback.
            qWarning() << "Resonance library import:" << result.error;
            setResonanceStatus(tr("Resonance Studio import failed: %1").arg(result.error));
        } else {
            playlistError(result.error);
        }
        m_importProgressTimer.stop();
        m_importControl.reset();
        m_libraryBusy = false;
        emit libraryBusyChanged();
        emit libraryImportProgressChanged();
        emit libraryScanFinished(success);
    });
    promise->start();
    watcher->setFuture(promise->future());
    QThreadPool::globalInstance()->start([promise, databasePath, collect = std::move(collect), emptyError, cancelError, control, source] {
        QElapsedTimer elapsed;
        elapsed.start();
        LibraryResult result;
        const auto tracks = collect(control.get());
        const auto collectMs = elapsed.elapsed();
        control->found.store(int(tracks.size()));
        int collecting = 0;
        if (!control->phase.compare_exchange_strong(collecting, 1)) {
            result.error = cancelError;
        } else if (!control->collectionError.isEmpty()) {
            result.error = control->collectionError;
        } else if (tracks.isEmpty() && source != QStringLiteral("resonance-studio") && !(QUrl(source).isLocalFile() && QFileInfo(QUrl(source).toLocalFile()).isDir() && QFileInfo(QUrl(source).toLocalFile()).isReadable())) {
            result.error = emptyError;
        } else {
            // SQLite connections belong to the thread that creates them.
            const auto connection = QStringLiteral("library-import-") + QUuid::createUuid().toString();
            {
                auto db = QSqlDatabase::addDatabase("QSQLITE", connection);
                db.setDatabaseName(databasePath);
                if (!db.open()) {
                    result.error = db.lastError().text();
                } else {
                    result.error = writeLibrary(db, tracks, control.get(), source);
                    if (result.error.isEmpty())
                        result = countLibrary(db);
                    db.close();
                }
            }
            QSqlDatabase::removeDatabase(connection);
        }
        if (control->cancelled()) result.error = cancelError;
        qInfo().nospace() << "YLPerf library_import tracks=" << tracks.size()
            << " collect_ms=" << collectMs << " total_ms=" << elapsed.elapsed()
            << " success=" << result.error.isEmpty();
        promise->addResult(std::move(result));
        promise->finish();
    });
}

QVariantList Player::library() const
{
    // Legacy plugin API: materialize only on explicit request.
    return libraryRows(m_libraryDb, {});
}

void Player::refreshLibraryModel()
{
    if (!m_libraryDb.isOpen()) return;
    const auto filter = m_libraryFilter;
    if (m_libraryField) {
        // Only cached summary fields participate. Exclude stale local tags
        // after a rescan and never request a decoder from a page callback.
        const auto field = m_libraryField == 1 ? QStringLiteral("m.artist") : QStringLiteral("m.album");
        auto from = QStringLiteral(" FROM track_metadata m JOIN tracks t ON t.url=m.url "
            "LEFT JOIN library_fingerprints f ON f.url=m.url WHERE %1 IS NOT NULL AND %1<>'' "
            "AND (f.url IS NULL OR (f.size=m.size AND f.modified=m.modified))").arg(field);
        if (!filter.isEmpty()) from += QStringLiteral(" AND instr(lower(%1),lower(?))>0").arg(field);
        QSqlQuery count(m_libraryDb);
        count.prepare(QStringLiteral("SELECT count(*)") + from);
        if (!filter.isEmpty()) count.addBindValue(filter);
        if (!count.exec() || !count.next()) {
            playlistError(tr("Library search failed."));
            return;
        }
        const auto sql = QStringLiteral("SELECT t.url,t.title,%1").arg(field) + from +
            QStringLiteral(" ORDER BY %1 COLLATE NOCASE,t.url LIMIT ? OFFSET ?").arg(field);
        m_libraryModel.setSource(count.value(0).toInt(), [this, sql, filter](int first, int limit) {
            QSqlQuery page(m_libraryDb);
            page.prepare(sql);
            if (!filter.isEmpty()) page.addBindValue(filter);
            page.addBindValue(limit);
            page.addBindValue(first);
            QVariantList rows;
            if (!page.exec()) return rows;
            while (page.next()) {
                const auto label = page.value(2).toString() + QStringLiteral(" — ") + page.value(1).toString();
                rows.append(QVariantMap{{"url", QUrl(page.value(0).toString())}, {"title", label}});
            }
            return rows;
        });
        return;
    }
    int count = m_libraryCount;
    bool indexed = m_librarySearchIndexed;
    if (!filter.isEmpty()) {
        auto searchCount = [&](bool useIndex) {
            QSqlQuery q(m_libraryDb);
            q.prepare(QStringLiteral("SELECT COUNT(*) FROM tracks") + younglion::librarySearchWhere(filter, useIndex));
            younglion::bindLibrarySearch(q, filter, useIndex);
            return q.exec() && q.next() ? q.value(0).toInt() : -1;
        };
        count = searchCount(indexed);
        if (count < 0 && indexed) {
            indexed = false;
            count = searchCount(false);
        }
        if (count < 0) {
            playlistError(tr("Library search failed."));
            return;
        }
    }
    m_libraryModel.setSource(count, [this, filter, indexed](int first, int limit) {
        return libraryRows(m_libraryDb, filter, first, limit, indexed);
    });
}

void Player::refreshLibrary()
{
    auto result = countLibrary(m_libraryDb);
    if (!result.error.isEmpty()) {
        playlistError(result.error);
        return;
    }
    m_libraryCount = result.count;
    refreshLibraryModel();
    refreshPlaylistCache();
    emit libraryChanged();
}

void Player::select(int index, bool backward)
{
    cancelStreamRetry();
    m_watchdog.stop();
    m_streamAttempts = 0;
    m_streamPosition = 0;
    m_zeroStartTimer.stop();
    m_zeroStartRecovered = false;
    m_retryRequired = false;
    cancelTransition();
    // setSource stops the old deck synchronously. Retire it before publishing
    // the next occurrence, including when both entries share the same URL.
    m_transitionGuard = true;
    m_media->stop();
    m_transitionGuard = false;
    m_attemptedSuccessor = 0;
    ++m_entryGeneration;
    m_firstPcm = m_firstPosition = false;
    if (index < 0 || (!playRequested() && !paused())) m_transport = PlaybackState::Stopped;
    m_index = index;
    m_failedSources.clear();
    if (m_shuffle) m_order.select(m_ids, entryId(), backward);
    m_resume = -1;
    m_error.clear();
    clearAnalysis();
    checkMp3Duration();
    if (source() != effectiveSource()) m_media->setSource(source());
    applyPlaybackRate();
    emit positionChanged();
    emit stateChanged();
}

void Player::playAt(int index)
{
    if (index < 0 || index >= m_queue.size())
        return;
    if (index != m_index) {
        if (beginTransition(index,false)) return;
        select(index);
    } else {
        // Selecting the outgoing occurrence can also supersede a replacement.
        ++m_transitionSerial;
        if (transitioning()) cancelTransition();
        if (!m_retryRequired && m_media->mediaStatus() == QMediaPlayer::EndOfMedia) seek(0);
    }
    play();
    requestSave();
}

void Player::move(int from, int to)
{
    if (from == to || !canMoveQueueTrack(from, to)) return;
    cancelTransitionForEdit();
    m_queue.move(from, to);
    m_ids.move(from, to);
    m_queueIndex.rebuild(m_ids, m_queue);
    if (m_index == from)
        m_index = to;
    else if (from < m_index && m_index <= to)
        --m_index;
    else if (to <= m_index && m_index < from)
        ++m_index;
    publishQueueEdit();
    emit stateChanged();
    requestSave();
}

void Player::selectAfterRemoval(int fallback)
{
    int target = m_queue.isEmpty() ? -1 : qBound(0, fallback, int(m_queue.size()) - 1);
    // The old row can now name an unrelated occurrence. Use the reconciled
    // order for both individual edits and changes to linked groups.
    if (m_shuffle && m_index >= 0 && !m_queue.isEmpty()) {
        const int next = nextIndex();
        if (next >= 0) {
            target = next;
        } else {
            // Leave the last surviving selection available for explicit Play.
            if (playRequested()) m_transport = PlaybackState::Stopped;
            if (m_order.current()) target = m_queueIndex.byId.value(m_order.current(), -1);
        }
    }
    select(target);
    if (playRequested()) play();
}

void Player::remove(int index)
{
    if (!canRemoveQueueTrack(index)) return;
    const int group = queueGroupIndex(index);
    cancelTransitionForEdit();
    m_queue.removeAt(index);
    const auto before = m_ids;
    m_ids.removeAt(index);
    m_queueIndex.rebuild(m_ids, m_queue);
    if (m_shuffle) m_order.reconcile(before, m_ids);
    if (--m_queueGroups[group].count == 0) m_queueGroups.removeAt(group);
    if (index == m_index) {
        selectAfterRemoval(index);
    } else {
        if (index < m_index) --m_index;
        emit stateChanged();
    }
    publishQueueEdit();
    requestSave();
}

void Player::clearQueue()
{
    cancelQueueBuild();
    closeTrackDetails();
    // Restore may have filtered every saved row. Flush that empty snapshot
    // without publishing a second selection or queue change.
    if (m_queue.isEmpty() && m_queueGroups.isEmpty()) {
        if (m_queueDirty || m_savePending || m_queueWrite) save();
    } else {
        replaceQueue({}, -1, false);
        if (m_savePending || m_queueWrite) save();
    }
    m_settings.sync();
}

void Player::toggle()
{
    playRequested() ? pause() : play();
}

QString Player::error() const
{
    if (m_streamRetry.isActive())
        return tr("Reconnecting… (%1/%2)").arg(m_streamAttempts).arg(MaxStreamRetries);
    return m_error;
}

void Player::cancelStreamRetry()
{
    m_streamRetry.stop();
    if (m_streamProbe) {
        // abort() can emit finished synchronously.
        m_streamProbe->disconnect(this);
        m_streamProbe->abort();
        m_streamProbe = nullptr;
    }
}

void Player::finishStreamCheck(bool transient)
{
    if (transient && m_streamAttempts < MaxStreamRetries) {
        m_streamRetry.start(1000 << m_streamAttempts);
        ++m_streamAttempts;
        tracePlayback("stream-backoff");
    } else {
        m_transport = PlaybackState::Failed;
        m_error = tr("Stream unavailable. Press Play to retry.");
    }
    emit stateChanged();
}

void Player::recoverStream(bool checkServer)
{
    if (!playRequested() || interrupted() || m_streamProbe || m_streamRetry.isActive()) return;
    m_watchdog.stop();
    m_zeroStartTimer.stop();
    if (m_streamPosition > 0 && seekable()) m_resume = m_streamPosition;
    m_retryRequired = true;
    suspendPlayback();
    cancelTransition();
    clearAnalysis();
    if (!checkServer || m_streamAttempts >= MaxStreamRetries) {
        finishStreamCheck(true);
        return;
    }

    // FFmpeg maps both HTTP 401 and a dropped connection to ResourceError.
    // Check only the original endpoint, without following redirects or sharing
    // credentials/cookies with other requests. Bound even a slow header drip.
    QNetworkRequest request(source().adjusted(QUrl::RemoveUserInfo));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    auto *network = new QNetworkAccessManager(this);
    auto *reply = network->head(request);
    m_streamProbe = reply;
    connect(reply, &QNetworkReply::finished, network, &QObject::deleteLater);
    QTimer::singleShot(2500, reply, &QNetworkReply::abort);
    connect(reply, &QNetworkReply::finished, this, [this, reply, generation=m_entryGeneration] {
        if (reply != m_streamProbe || generation != m_entryGeneration) return;
        m_streamProbe = nullptr;
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        // Some live servers support GET only. A rejected HEAD says nothing
        // about the availability of a stream that already delivered audio.
        const bool getOnly = (code == 405 || code == 501) && (m_firstPcm || m_firstPosition);
        const bool transient = code ? getOnly || (code >= 200 && code < 300) || code == 408 || code == 429 ||
                                      code == 500 || code == 502 || code == 503 || code == 504
                                    : reply->error() != QNetworkReply::SslHandshakeFailedError &&
                                      reply->error() != QNetworkReply::AuthenticationRequiredError;
        finishStreamCheck(transient);
    });
    emit stateChanged();
}

void Player::armPlaybackDeadline()
{
    m_watchdogPosition = position();
    m_watchdog.start();
}

void Player::scheduleZeroStartRecovery()
{
    if (isStream(source()) || m_zeroStartRecovered || m_zeroStartTimer.isActive()
        || !playRequested() || (m_focusRequired && !m_focusGranted) || interrupted()
        || !playing() || m_firstPcm || m_firstPosition || m_resume > 0
        || m_media->mediaStatus() != QMediaPlayer::BufferedMedia
        || m_media->position() != 0 || !m_media->isSeekable() || m_media->duration() <= 0)
        return;
    m_zeroStartGeneration = m_entryGeneration;
    m_zeroStartTimer.start();
}

void Player::scheduleIncomingZeroStartRecovery()
{
    auto *media = otherMedia();
    if (m_incomingZeroStartRecovered || m_incomingZeroStartTimer.isActive()
        || m_pendingIndex < 0 || m_pendingIndex >= m_queue.size() || !m_incomingStarted
        || media->source() != m_queue.at(m_pendingIndex)
        || media->mediaStatus() != QMediaPlayer::BufferedMedia
        || media->playbackState() != QMediaPlayer::PlayingState
        || media->position() != 0 || !media->isSeekable() || media->duration() <= 0)
        return;
    m_incomingZeroStartSerial = m_transitionSerial;
    m_incomingZeroStartTimer.start();
}

void Player::suspendPlayback()
{
    // Even an immediate resume must not revive an interrupted replacement.
    ++m_transitionSerial;
    // Qt can queue Play during LoadingMedia while reporting StoppedState.
    // Cancel that request before late data arrives, even without a playing deck.
    if (m_media->mediaStatus() == QMediaPlayer::LoadingMedia)
        m_media->stop();
    else if (playing())
        m_media->pause();
}

void Player::play()
{
    if (m_index < 0) return;
    // Repeated media-control requests are not evidence of decoder progress.
    if (m_streamProbe || m_streamRetry.isActive() || (playRequested() && m_watchdog.isActive())) return;
    if (!playRequested()) m_streamAttempts = 0;
    if (m_focusRequired && !playRequested()) {
        ++m_focusSerial;
        m_interrupted = false;
        m_focusGranted = false;
        m_error.clear();
        QTimer::singleShot(10000, this, [this, request=m_focusSerial] {
            if (!m_focusGranted && !m_interrupted) resolveAudioFocus(request, false);
        });
    }
    m_transport = PlaybackState::Playing;
    m_firstPcm = m_firstPosition = false;
    tracePlayback("play");
    if (m_focusRequired && !m_focusGranted) {
        emit stateChanged();
        return;
    }
    if (m_retryRequired || m_media->mediaStatus() == QMediaPlayer::InvalidMedia) {
        m_retryRequired = false;
        m_streamPosition = 0;
        // A retry must reopen even when the selected URL hasn't changed.
        ++m_entryGeneration;
        m_zeroStartTimer.stop();
        m_zeroStartRecovered = false;
        m_error.clear();
        m_failedSources.clear();
        checkMp3Duration();
        // Clearing an ended deck can emit LoadedMedia for the old source.
        // Only the replacement decoder may consume the saved offset.
        m_transitionGuard = true;
        m_media->setSource({});
        m_transitionGuard = false;
        m_media->setSource(m_queue.at(m_index));
    }
    armPlaybackDeadline();
    m_media->play();
    scheduleZeroStartRecovery();
    // Qt can defer Play without a playbackStateChanged signal while loading.
    emit stateChanged();
}

void Player::interruptAudioFocus(qint64 request)
{
    if (!request || request != focusRequest() || !m_focusGranted) return;
    cancelStreamRetry();
    m_watchdog.stop();
    m_zeroStartTimer.stop();
    m_interrupted = true;
    m_focusGranted = false;
    tracePlayback("focus-interrupted");
    // Retain the existing request and user intent until gain or explicit pause.
    suspendPlayback();
    cancelTransition();
    m_attemptedSuccessor = 0;
    emit stateChanged();
    requestSave();
}

void Player::resolveAudioFocus(qint64 request, bool granted)
{
    if (!request || request != focusRequest()) return;
    tracePlayback(granted ? "focus-grant" : "focus-denied-or-lost");
    if (!granted) {
        if (!m_focusGranted && !m_interrupted) m_error = tr("Audio focus unavailable. Press Play to retry.");
        pause();
    } else if (!m_focusGranted) {
        m_interrupted = false;
        m_focusGranted = true;
        play();
    }
}

void Player::pause()
{
    if (m_index < 0) return;
    cancelStreamRetry();
    m_watchdog.stop();
    m_zeroStartTimer.stop();
    m_transport = PlaybackState::Paused;
    tracePlayback("pause");
    suspendPlayback();
    cancelTransition();
    m_attemptedSuccessor = 0;
    emit stateChanged();
    requestSave();
}

void Player::navigate(int index, bool backward)
{
    if (index < 0 || index >= m_queue.size()) return;
    if (playRequested() && index != m_index) {
        if (beginTransition(index, false, backward)) return;
    }
    // A reversal during preparation keeps the still-active entry and its offset.
    if (m_pendingIndex >= 0 && index == m_index && !m_automatic) {
        cancelTransition();
        return;
    }
    select(index, backward);
    if (playRequested()) play();
    requestSave();
}

void Player::next()
{
    navigate(nextIndex());
}

void Player::previous()
{
    if (previousAtLimit()) return;
    const int current = navigationIndex();
    if (current == m_index && seekable() && position() > 3000
        && m_media->mediaStatus() != QMediaPlayer::EndOfMedia)
        seek(0);
    else if (m_shuffle && pendingId())
        cancelTransition();
    else if (m_shuffle && m_order.previous())
        navigate(m_queueIndex.byId.value(m_order.previous(), -1), true);
    else if (!m_shuffle && current > 0)
        navigate(current - 1, true);
    else if (current != m_index)
        cancelTransition();
    else
        seek(0);
}

void Player::seekEntry(int generation, qint64 position)
{
    if (generation == m_entryGeneration) seek(position);
}

void Player::seek(qint64 position)
{
    if (m_retryRequired && isStream(source())) return; // The retired deck has no valid timeline.
    tracePlayback("seek");
    // An explicit seek (including Previous on the first entry) supersedes
    // a pending restore even before Qt advertises seekability.
    m_resume = -1;
    if (seekable()) {
        m_zeroStartTimer.stop();
        m_zeroStartRecovered = true;
        ++m_transitionSerial; // Also cancel a replacement waiting for retirement notifications.
        cancelTransition();
        m_attemptedSuccessor = 0;
        clearAnalysis();
        const auto target = qBound(qint64(0), position, duration());
        if (isStream(source())) m_streamPosition = target;
        m_media->setPosition(target);
        if (m_transport == PlaybackState::Ended) {
            m_transport = PlaybackState::Stopped;
            emit stateChanged();
        }
    }
}

void Player::setPreferredPlaybackRate(double rate)
{
    if (!std::isfinite(rate) || rate < MinRate || rate > MaxRate || rate == m_preferredRate) return;
    m_preferredRate = rate;
    m_settings.setValue("playback/rate", rate);
    applyPlaybackRate();
    emit stateChanged();
}

void Player::applyPlaybackRate()
{
    // Never carry a recording's speed onto a live connection. Keep the
    // preference for the next recording, including after a backend refusal.
    m_variableRate = !isStream(source());
    const double rate = m_variableRate ? m_preferredRate : 1.;
    m_deckA.setPlaybackRate(rate);
    m_deckB.setPlaybackRate(rate);
    if (!qFuzzyCompare(m_deckA.playbackRate(), rate) || !qFuzzyCompare(m_deckB.playbackRate(), rate)) {
        m_variableRate = false;
        m_deckA.setPlaybackRate(1.);
        m_deckB.setPlaybackRate(1.);
    }
}

void Player::toggleMute()
{
    setVolume(m_masterVolume > 0 ? 0 : m_unmutedVolume);
}

void Player::setVolume(qreal volume)
{
    if (!std::isfinite(volume))
        return;
    const auto previous = m_masterVolume;
    m_masterVolume = qBound(0.0, volume, 1.0);
    if (m_masterVolume > 0) m_unmutedVolume = m_masterVolume;
    if (m_recovering) {
        // A controller may echo the master setting during cancellation.
        // Only the recovery timer may raise the surviving deck's gain.
        if (m_masterVolume < previous)
            m_audio->setVolume(m_audio->volume() * (m_masterVolume / previous));
    } else {
        applyTransitionGains();
    }
    emit stateChanged();
    requestSave();
}

void Player::setShuffle(bool enabled)
{
    cancelTransition(); m_attemptedSuccessor = 0;
    if (enabled != m_shuffle) {
        m_shuffle = enabled;
        if (enabled) m_order.reset(m_ids, entryId());
        else m_order.reset({}, 0);
    }
    emit stateChanged();
    requestSave();
}

void Player::setRepeat(int mode)
{
    cancelTransition(); m_attemptedSuccessor = 0;
    m_repeat = qBound(0, mode, 2);
    emit stateChanged();
    requestSave();
}

bool Player::largeQueue() const
{
    // Include empty linked groups even if the track list is short.
    return m_queue.size() >= 256 || m_queueGroups.size() >= 256;
}

void Player::requestSave()
{
    if (!largeQueue() && !m_queueWrite && !m_saveTimer.isActive()) {
        save();
        return;
    }
    // Do not restart the timer on every edit. While a write is active the
    // player itself holds the latest state, without a backlog of snapshots.
    m_savePending = true;
    if (!m_queueWrite && !m_saveTimer.isActive()) m_saveTimer.start();
}

void Player::finishWrite()
{
    if (!m_queueWrite) return;
    m_queueWrite->waitForFinished();
    if (!m_queueWrite->result()) {
        m_queueDirty = true;
        qWarning("Could not save queue checkpoint");
    }
    m_queueWrite->deleteLater();
    m_queueWrite = nullptr;
}

void Player::save()
{
    // Explicit checkpoints, clear and lifecycle boundaries must not be
    // overtaken by an earlier write, even when the event loop has stopped.
    m_saveTimer.stop();
    finishWrite();
    writeCheckpoint();
    finishWrite();
}

void Player::writeCheckpoint()
{
    m_savePending = false;
    const auto offset = m_resume < 0 ? position() : m_resume;
    const auto store = [dirty = m_queueDirty, queue = m_queue, groups = m_queueGroups,
                        omitted = m_queueIndex.omitted, index = m_index, resume = unsafeMp3Seek() ? 0 : offset,
                        gain = volume(), unmuted = m_unmutedVolume,
                        shuffled = shuffle(), mode = repeat()](QSettings &settings) {
        younglion::checkpoint::write(settings, queue, groups, omitted, dirty, index, resume);
        settings.setValue("volume", gain);
        settings.setValue("playback/unmutedVolume", unmuted);
        settings.setValue("shuffle", shuffled);
        settings.setValue("repeat", mode);
    };
    m_queueDirty = false;
    if (!largeQueue()) {
        store(m_settings);
        return;
    }

    auto *watcher = m_queueWrite = new QFutureWatcher<bool>(this);
    connect(watcher, &QFutureWatcher<bool>::finished, this, [this, watcher] {
        if (m_queueWrite != watcher) return; // Already drained by save().
        finishWrite();
        if (m_savePending) requestSave();
    });
    auto promise = std::make_shared<QPromise<bool>>();
    promise->start();
    watcher->setFuture(promise->future());
    m_checkpointPool.start([store, promise] {
        QSettings settings;
        store(settings);
        settings.sync();
        promise->addResult(settings.status() == QSettings::NoError);
        promise->finish();
    });
}

void Player::setVisualizationActive(bool active)
{
    if (m_visualizationActive == active)
        return;
    m_visualizationActive = active;
    if (!active) {
        m_monoScratch = {};
        m_analysisScratch = {};
        m_rightScratch = {};
        m_displayBudget = {};
        clearAnalysis();
    }
    emit visualizationActiveChanged();
}

void Player::setLiveAnalysisMode(int mode)
{
    mode = qBound(0, mode, 2);
    if (m_liveAnalysisMode == mode)
        return;
    m_liveAnalysisMode = mode;
    m_spectrogram.reset();
    m_spectrogramFrame.clear();
    m_stereoFrame.clear();
    m_analysisRate = m_analysisChannels = 0;
    m_spectrogramSequence = 0;
    ++m_analysisGeneration;
    emit liveAnalysisModeChanged();
}

void Player::clearAnalysis()
{
    m_waveform.clear();
    m_scope.reset();
    m_scopeFrame.clear();
    ++m_scopeSequence;
    m_scopePublishClock.invalidate();
    m_scopeChannels = m_scopeRate = 0;
    m_spectrogram.reset();
    m_spectrogramFrame.clear();
    m_stereoFrame.clear();
    m_analysisRate = m_analysisChannels = 0;
    m_spectrogramSequence = 0;
    ++m_analysisGeneration;
    m_spectrum.clear();
    emit audioChanged();
}

void Player::analyze(const QAudioBuffer &buffer)
{
    if (!m_visualizationActive)
        return;
    if (!buffer.isValid()) {
        clearAnalysis();
        return;
    }
    const auto format = buffer.format();
    const int frames = qMin(buffer.frameCount(), 2048);
    if (frames < 2 || format.sampleRate() < 1 || format.channelCount() < 1 || format.bytesPerSample() < 1)
        return;
    const int channels = format.channelCount();
    const int bytes = format.bytesPerSample();
    const auto *samples = buffer.constData<char>();
    auto &mono = m_monoScratch;
    mono.resize(frames);
    for (int frame = 0; frame < frames; ++frame) {
        float sum = 0;
        for (int channel = 0; channel < channels; ++channel)
            sum += format.normalizedSampleValue(samples + (qsizetype(frame) * channels + channel) * bytes);
        mono[frame] = sum / channels;
    }

    // Keep collecting PCM at decoder cadence, but avoid a temporary
    // downmix buffer and duplicate decoding of the first spectrum samples.
    if (m_scopeRate != format.sampleRate() || m_scopeChannels != channels) {
        m_scope.reset();
        m_scopeFrame.clear();
        ++m_scopeSequence;
        m_scopePublishClock.invalidate();
        m_scopeRate = format.sampleRate();
        m_scopeChannels = channels;
    }
    m_scope.appendGenerated(buffer.frameCount(), format.sampleRate(), [&](int frame) {
        if (frame < frames)
            return mono.at(frame);
        float sum = 0;
        for (int channel = 0; channel < channels; ++channel)
            sum += format.normalizedSampleValue(samples + (qsizetype(frame) * channels + channel) * bytes);
        return sum / channels;
    });
    if (m_liveAnalysisMode != 0) {
        // Use actual decoded samples for both new visualizers. Bound work
        // per callback even for unusually large decoder buffers.
        const int rate = format.sampleRate();
        if (rate != m_analysisRate || channels != m_analysisChannels) {
            m_spectrogram.reset();
            m_spectrogramSequence = 0;
            ++m_analysisGeneration;
            m_analysisRate = rate;
            m_analysisChannels = channels;
        }
        const int analysisCount = qMin(buffer.frameCount(), qMax(4096, qMin(32768, rate / 4)));
        if (analysisCount < buffer.frameCount()) {
            m_spectrogram.reset();
            m_spectrogramSequence = 0;
            ++m_analysisGeneration;
        }
        m_analysisScratch.resize(analysisCount);
        if (m_liveAnalysisMode == 2) m_rightScratch.resize(analysisCount);
        int leftIndex = format.channelOffset(QAudioFormat::FrontLeft);
        int rightIndex = format.channelOffset(QAudioFormat::FrontRight);
        if (leftIndex < 0 || rightIndex < 0 || leftIndex >= channels || rightIndex >= channels) {
            leftIndex = 0;
            rightIndex = channels > 1 ? 1 : 0;
        }
        const int offset = buffer.frameCount() - analysisCount;
        for (int i = 0; i < analysisCount; ++i) {
            const auto *frame = samples + qsizetype(offset + i) * channels * bytes;
            if (m_liveAnalysisMode == 1) {
                float sum = 0;
                for (int channel = 0; channel < channels; ++channel)
                    sum += format.normalizedSampleValue(frame + qsizetype(channel) * bytes);
                m_analysisScratch[i] = sum / channels;
            } else {
                m_analysisScratch[i] = format.normalizedSampleValue(frame + qsizetype(leftIndex) * bytes);
                m_rightScratch[i] = format.normalizedSampleValue(frame + qsizetype(rightIndex) * bytes);
            }
        }
        if (m_liveAnalysisMode == 1) {
            QVariantList rows;
            m_spectrogram.append(m_analysisScratch.constData(), analysisCount, rate, [&](const younglion::Spectrogram::Row &row) {
                QVariantList values;
                values.reserve(younglion::Spectrogram::bandCount);
                for (float db : row)
                    values.append(db);
                rows.append(QVariant(values));
                ++m_spectrogramSequence;
            });
            m_spectrogramFrame = {{"rows", rows}, {"sequence", m_spectrogramSequence}, {"generation", m_analysisGeneration},
                                 {"maximumHz", m_spectrogram.maxFrequency()}, {"interval", m_spectrogram.interval()}};
        } else {
            const int stereoCount = qMin(analysisCount, qMax(2, rate / 25));
            const auto stereo = younglion::StereoScope::from(m_analysisScratch.constData() + analysisCount - stereoCount,
                m_rightScratch.constData() + analysisCount - stereoCount, stereoCount);
            QVariantList sides, mids;
            sides.reserve(qsizetype(stereo.points.size()));
            mids.reserve(qsizetype(stereo.points.size()));
            for (const auto &point : stereo.points) {
                sides.append(point.side);
                mids.append(point.mid);
            }
            m_stereoFrame = {{"side", sides}, {"mid", mids}, {"correlation", stereo.correlation},
                            {"leftPeak", stereo.leftPeak}, {"rightPeak", stereo.rightPeak},
                            {"balance", stereo.balance}, {"hasSignal", stereo.hasSignal},
                            {"correlationValid", stereo.correlationValid}, {"generation", m_analysisGeneration},
                            {"mono", channels == 1}};
        }
    }

    // The display consumes at most 30 scope frames per second. Keep
    // collecting every audio buffer so throttling does not break history.
#ifdef Q_OS_ANDROID
    constexpr int publishInterval = 50;
#else
    constexpr int publishInterval = 33;
#endif
    const bool publishFrame = !m_scopePublishClock.isValid() || m_scopePublishClock.elapsed() >= m_displayBudget.interval(publishInterval);
    QElapsedTimer cost;
    if (publishFrame) {
        cost.start();
        m_waveform.clear();
        m_waveform.reserve(96);
        for (int i = 0; i < 96; ++i)
            m_waveform.append(mono.at(i * (frames - 1) / 95));
        m_scope.frame(m_scopeScratch);
        const auto &scope = m_scopeScratch;
        QVariantList lower, upper, trace;
        lower.reserve(qsizetype(scope.points.size()));
        upper.reserve(qsizetype(scope.points.size()));
        trace.reserve(qsizetype(scope.points.size()));
        for (const auto &point : scope.points) {
            lower.append(point.minimum);
            upper.append(point.maximum);
            trace.append(point.mean);
        }
        m_scopeFrame = {{"minimum", lower}, {"maximum", upper}, {"trace", trace},
                        {"peak", scope.peak}, {"rms", scope.rms}, {"milliseconds", scope.milliseconds},
                        {"triggered", scope.triggered}, {"sequence", ++m_scopeSequence}};
        m_scopePublishClock.start();
    }

    // The spectrum is display data; computing it for every PCM callback
    // wastes CPU when decoder cadence exceeds the visual refresh rate.
    if (!publishFrame) {
        if (m_liveAnalysisMode != 0)
            emit audioChanged(); // Waterfall rows must not be lost.
        return;
    }
    if (m_spectrumWindowSize != frames || m_spectrumRate != format.sampleRate()) {
        const double pi = std::acos(-1.0);
        m_spectrumWindowSize = frames;
        m_spectrumRate = format.sampleRate();
        m_spectrumWindow.resize(frames);
        for (int frame = 0; frame < frames; ++frame)
            m_spectrumWindow[frame] = float(0.5 - 0.5 * std::cos(2 * pi * frame / (frames - 1)));
        const double top = qMin(16000.0, format.sampleRate() * 0.45);
        for (int band = 0; band < 32; ++band) {
            const double frequency = 40 * std::pow(top / 40, band / 31.0);
            m_spectrumCoefficients[band] = 2 * std::cos(2 * pi * frequency / format.sampleRate());
        }
    }
    for (int frame = 0; frame < frames; ++frame)
        mono[frame] *= m_spectrumWindow.at(frame);
    m_spectrum.clear();
    m_spectrum.reserve(32);
    for (int band = 0; band < 32; ++band) {
        const double coefficient = m_spectrumCoefficients[band];
        double previous = 0;
        double older = 0;
        for (const float value : mono) {
            const double current = value + coefficient * previous - older;
            older = previous;
            previous = current;
        }
        const double power = previous * previous + older * older - coefficient * previous * older;
        m_spectrum.append(qBound(0.0, std::sqrt(qMax(0.0, power)) * 8 / frames, 1.0));
    }
    m_displayBudget.observe(cost.nsecsElapsed() / 1000);
    emit audioChanged();
}
