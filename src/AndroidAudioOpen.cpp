#include "AndroidAudioOpen.h"
#include "Player.h"

#include <QCoreApplication>
#include <QJniObject>
#include <QPointer>

namespace {
QPointer<Player> audioPlayer;
}

void enableAndroidAudioOpen(Player &player)
{
    audioPlayer = &player;
    QJniObject::callStaticMethod<void>("xyz/younglion/musicplayer/MusicPlayerActivity",
                                       "enableAudioOpening", "()V");
}

extern "C" JNIEXPORT void JNICALL
Java_xyz_younglion_musicplayer_MusicPlayerActivity_openAudio(JNIEnv *, jclass, jstring value)
{
    auto *app = QCoreApplication::instance();
    if (!app)
        return;

    const QUrl uri(QJniObject(value).toString(), QUrl::StrictMode);
    if (!uri.isValid() || uri.scheme() != u"content" || uri.authority().isEmpty())
        return;

    QMetaObject::invokeMethod(app, [uri] {
        if (!audioPlayer)
            return;
        const int index = audioPlayer->queueSize();
        audioPlayer->enqueue(uri);
        audioPlayer->playAt(index);
    }, Qt::QueuedConnection);
}

extern "C" JNIEXPORT void JNICALL
Java_xyz_younglion_musicplayer_MusicPlayerActivity_musicAccessResult(JNIEnv *, jclass, jboolean granted)
{
    auto *app = QCoreApplication::instance();
    if (!app) return;
    QMetaObject::invokeMethod(app, [granted] {
        if (audioPlayer) audioPlayer->deviceMusicPermissionResult(granted == JNI_TRUE);
    }, Qt::QueuedConnection);
}
