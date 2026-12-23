#include "AndroidMediaSession.h"
#include "Player.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QJniObject>

namespace {
constexpr auto javaClass = "xyz/younglion/musicplayer/PlaybackService";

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
    // Publish BUFFERING during startup and between decks. Android can promote
    // the service and grant focus without claiming elapsed playback.
    const int state = m_player.playbackFailed() ? 7 : m_player.interrupted() ? 2
        : m_player.buffering() ? 6 : request ? 3 : m_player.paused() ? 2 : 1;
    const bool hasTrack = m_player.index() >= 0;
    const bool seekable = m_player.seekable();
    const bool previous = m_player.canGoPrevious();
    const bool next = m_player.canGoNext();
    // Android extrapolates playback position from its monotonic clock. A
    // normal tick doesn't need a JNI call; a seek or state change still does.
    const qint64 elapsed = m_lastUpdate.isValid() ? m_lastUpdate.elapsed() : 0;
    const qint64 predicted = m_lastPosition + (m_lastState == 3 ? elapsed : 0);
    const auto source = m_player.source();
    const bool controlsChanged = request != m_lastRequest || generation != m_lastGeneration ||
        source != m_lastSource || state != m_lastState || duration != m_lastDuration ||
        hasTrack != m_lastHasTrack || seekable != m_lastSeekable ||
        previous != m_lastPrevious || next != m_lastNext;
    const bool positionChanged = state == 3 ? qAbs(position - predicted) >= 1000 : position != m_lastPosition;
    if (!force && m_lastUpdate.isValid() && !controlsChanged && !positionChanged &&
        (state != 3 || elapsed < 5000)) return;

    const auto title = (force || controlsChanged || !m_lastUpdate.isValid()) ? m_player.title() : m_lastTitle;
    if (m_lastUpdate.isValid() && !controlsChanged && !positionChanged && title == m_lastTitle &&
        (state != 3 || elapsed < 5000)) return;
    m_lastRequest = request;
    m_lastGeneration = generation;
    m_lastTitle = title;
    m_lastSource = source;
    m_lastState = state;
    m_lastHasTrack = hasTrack;
    m_lastSeekable = seekable;
    m_lastPrevious = previous;
    m_lastNext = next;
    m_lastPosition = position;
    m_lastDuration = duration;
    m_lastUpdate.start();

    const auto javaTitle = QJniObject::fromString(title);
    QJniObject::callStaticMethod<void>(javaClass, "update", "(Ljava/lang/String;IJJZZZZJI)V",
        javaTitle.object(), jint(state), jlong(position), jlong(duration), jboolean(hasTrack),
        jboolean(seekable), jboolean(previous), jboolean(next), jlong(request), jint(generation));
}
