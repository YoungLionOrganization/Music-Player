#include "AndroidMediaSession.h"
#include "Player.h"
#include "SessionMetadata.h"
#include <QJniEnvironment>
#include <QFutureWatcher>
#include <QPromise>
#include <QThreadPool>

#include <QCoreApplication>
#include <QGuiApplication>
#include <QJniObject>

namespace {
constexpr auto javaClass = "xyz/younglion/musicplayer/PlaybackService";

// android.media.session.PlaybackState constants. Only PLAYING advances the clock.
int androidPlaybackState(Player::PlaybackState state)
{
    using State = Player::PlaybackState;
    switch (state) {
    case State::Ended:
    case State::Stopped: return 1;
    case State::Paused: return 2;
    case State::Playing: return 3;
    case State::Loading:
    case State::Buffering: return 6;
    case State::Failed: return 7;
    }
    Q_UNREACHABLE();
}

// Accessed only on the Qt application thread.
Player *currentPlayer = nullptr;

enum Command { Play = 1, Pause, Previous, Next, Seek, Stop, FocusGranted, FocusDenied, FocusInterrupted };
}

extern "C" JNIEXPORT void JNICALL
Java_xyz_younglion_musicplayer_PlaybackService_nativeCommand(JNIEnv *, jclass, jint command, jlong position, jint generation)
{
    if (auto *application = QCoreApplication::instance()) {
        QMetaObject::invokeMethod(application, [command, position, generation] {
            auto *player = currentPlayer;
            if (!player)
                return;
            switch (command) {
            case Play: player->play(); break;
            case Pause: player->pause(); break;
            case Previous: player->previous(); break;
            case Next: player->next(); break;
            case Seek: player->seekEntry(generation, position); break;
            case FocusGranted: player->resolveAudioFocus(position, true); break;
            case FocusInterrupted: player->interruptAudioFocus(position); break;
            case FocusDenied: player->resolveAudioFocus(position, false); break;
            case Stop: player->stop(); break;
            }
        }, Qt::QueuedConnection);
    }
}

AndroidMediaSession::AndroidMediaSession(Player &player)
    : m_player(player)
{
    currentPlayer = &m_player;
    player.requireAudioFocus();
    const auto context = QNativeInterface::QAndroidApplication::context();
    QJniObject::callStaticMethod<void>(javaClass, "install", "(Landroid/content/Context;)V", context.object());
    // Several Player signals can describe one logical change. Batch them
    // once per event-loop turn before crossing JNI and the Android looper.
    m_publishTimer.setSingleShot(true);
    m_publishTimer.setInterval(0);
    connect(&m_publishTimer, &QTimer::timeout, this, [this] { publish(true); });
    connect(&player, &Player::stateChanged, this, &AndroidMediaSession::schedulePublish);
    connect(&player, &Player::activeTagsChanged, this, [this] {
        m_detailsDirty = true;
        schedulePublish();
    });
    connect(&player, &Player::queueChanged, this, &AndroidMediaSession::schedulePublish);
    connect(&player, &Player::positionChanged, this, [this] { publish(); });
    if (auto *gui = qobject_cast<QGuiApplication *>(QCoreApplication::instance())) {
        connect(gui, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
            if (state == Qt::ApplicationActive) {
                QJniObject::callStaticMethod<void>(javaClass, "activityResumed", "()V");
                publish(true);
            }
        });
    }
    publish(true);
}

AndroidMediaSession::~AndroidMediaSession()
{
    currentPlayer = nullptr;
    QJniObject::callStaticMethod<void>(javaClass, "close", "()V");
}

void AndroidMediaSession::schedulePublish()
{
    if (!m_publishTimer.isActive()) m_publishTimer.start();
}

void AndroidMediaSession::publish(bool force)
{
    const qint64 position = m_player.position();
    const qint64 duration = m_player.duration();
    const auto request = m_player.focusRequest();
    const auto generation = m_player.entryGeneration();
    const int state = androidPlaybackState(m_player.playbackState());
    const float speed = state == 3 ? float(m_player.playbackRate()) : 0.f;
    const bool hasTrack = m_player.index() >= 0;
    const bool seekable = m_player.seekable();
    const bool previous = m_player.canGoPrevious();
    const bool next = m_player.canGoNext();
    // Android extrapolates playback position from its monotonic clock. A
    // normal tick doesn't need a JNI call; a seek or state change still does.
    const qint64 elapsed = m_lastUpdate.isValid() ? m_lastUpdate.elapsed() : 0;
    const qint64 predicted = m_lastPosition + qRound64(elapsed * double(m_lastSpeed));
    const auto source = m_player.source();
    const bool controlsChanged = request != m_lastRequest || generation != m_lastGeneration ||
        source != m_lastSource || state != m_lastState || speed != m_lastSpeed || duration != m_lastDuration ||
        hasTrack != m_lastHasTrack || seekable != m_lastSeekable ||
        previous != m_lastPrevious || next != m_lastNext;
    const bool positionChanged = state == 3 ? qAbs(position - predicted) >= 1000 : position != m_lastPosition;
    if (!force && m_lastUpdate.isValid() && !controlsChanged && !positionChanged &&
        (state != 3 || elapsed < 5000)) return;

    const auto title = (force || controlsChanged || !m_lastUpdate.isValid()) ? m_player.title() : m_lastTitle;
    if (generation != m_lastGeneration || source != m_lastSource || (request && !m_lastRequest))
        m_detailsDirty = true;
    if (!m_detailsDirty && m_lastUpdate.isValid() && !controlsChanged && !positionChanged && title == m_lastTitle &&
        (state != 3 || elapsed < 5000)) return;
    m_lastRequest = request;
    m_lastGeneration = generation;
    m_lastTitle = title;
    m_lastSource = source;
    m_lastState = state;
    m_lastSpeed = speed;
    m_lastHasTrack = hasTrack;
    m_lastSeekable = seekable;
    m_lastPrevious = previous;
    m_lastNext = next;
    m_lastPosition = position;
    m_lastDuration = duration;
    m_lastUpdate.start();

    const auto javaTitle = QJniObject::fromString(title);
    QJniObject::callStaticMethod<void>(javaClass, "update", "(Ljava/lang/String;IJJFZZZZJI)V",
        javaTitle.object(), jint(state), jlong(position), jlong(duration), jfloat(speed), jboolean(hasTrack),
        jboolean(seekable), jboolean(previous), jboolean(next), jlong(request), jint(generation));
    refreshDetails();
}

void AndroidMediaSession::refreshDetails()
{
    // Java must receive the matching entry before any asynchronous artwork.
    if (m_loadingDetails || !m_detailsDirty || m_player.index() < 0 ||
        m_player.entryGeneration() != m_lastGeneration || m_player.source() != m_lastSource ||
        (!m_player.focusRequest() && !m_player.paused())) return;
    m_loadingDetails = true;
    m_detailsDirty = false;
    const auto generation = m_player.entryGeneration();
    const auto tags = m_player.activeTags();
    const auto summary = m_player.trackMetadata(m_player.source());
    auto *watcher = new QFutureWatcher<younglion::SessionMetadata>(this);
    connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher, generation] {
        m_loadingDetails = false;
        watcher->deleteLater();
        if (m_detailsDirty || generation != m_player.entryGeneration() || m_player.index() < 0) {
            refreshDetails();
            return;
        }
        const auto details = watcher->result();
        const auto &image = details.artwork;
        QJniEnvironment env;
        jintArray pixels = nullptr;
        if (!image.isNull()) {
            const int count = image.width() * image.height();
            pixels = env->NewIntArray(count);
            if (pixels)
                env->SetIntArrayRegion(pixels, 0, count, reinterpret_cast<const jint *>(image.constBits()));
            else
                env.checkAndClearExceptions();
        }
        QJniObject::callStaticMethod<void>(javaClass, "updateDetails",
            "(ILjava/lang/String;Ljava/lang/String;[III)V", jint(generation),
            QJniObject::fromString(details.artist).object(), QJniObject::fromString(details.album).object(),
            pixels, jint(image.width()), jint(image.height()));
        if (pixels) env->DeleteLocalRef(pixels);
    });
    auto promise = std::make_shared<QPromise<younglion::SessionMetadata>>();
    promise->start();
    watcher->setFuture(promise->future());
    QThreadPool::globalInstance()->start([promise, tags, summary] {
        promise->addResult(younglion::sessionMetadata(tags, summary));
        promise->finish();
    });
}
