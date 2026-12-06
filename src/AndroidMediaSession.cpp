#include "AndroidMediaSession.h"
#include "Player.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QJniObject>

namespace {
constexpr auto javaClass = "xyz/younglion/musicplayer/PlaybackService";

// Accessed only on the Qt application thread.
Player *currentPlayer = nullptr;

enum Command { Play = 1, Pause, Previous, Next, Seek, Stop };
}

extern "C" JNIEXPORT void JNICALL
Java_xyz_younglion_musicplayer_PlaybackService_nativeCommand(JNIEnv *, jclass, jint command, jlong position)
{
    if (auto *application = QCoreApplication::instance()) {
        QMetaObject::invokeMethod(application, [command, position] {
            auto *player = currentPlayer;
            if (!player)
                return;
            switch (command) {
            case Play: player->play(); break;
            case Pause: player->pause(); break;
            case Previous: player->previous(); break;
            case Next: player->next(); break;
            case Seek: player->seek(position); break;
            case Stop: player->stop(); break;
            }
        }, Qt::QueuedConnection);
    }
}

AndroidMediaSession::AndroidMediaSession(Player &player)
    : m_player(player)
{
    currentPlayer = &m_player;
    const auto context = QNativeInterface::QAndroidApplication::context();
    QJniObject::callStaticMethod<void>(javaClass, "install", "(Landroid/content/Context;)V", context.object());
    connect(&player, &Player::stateChanged, this, [this] { publish(true); });
    connect(&player, &Player::queueChanged, this, [this] { publish(true); });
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

void AndroidMediaSession::publish(bool force)
{
    const qint64 position = m_player.position();
    const qint64 duration = m_player.duration();
    if (!force && m_lastDuration == duration && m_lastUpdate.isValid()
        && m_lastUpdate.elapsed() < 1000 && qAbs(position - m_lastPosition) < 1000) {
        return;
    }

    m_lastPosition = position;
    m_lastDuration = duration;
    m_lastUpdate.start();

    const auto title = QJniObject::fromString(m_player.title());
    const jint state = m_player.playing() ? 3 : m_player.paused() ? 2 : 1;
    QJniObject::callStaticMethod<void>(javaClass, "update", "(Ljava/lang/String;IJJZZZZ)V",
        title.object(), state, jlong(position), jlong(duration), jboolean(m_player.index() >= 0),
        jboolean(m_player.seekable()), jboolean(m_player.index() > 0 || m_player.seekable()),
        jboolean(m_player.canGoNext()));
}
