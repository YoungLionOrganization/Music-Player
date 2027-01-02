#include "Player.h"
#include "Plugins.h"

#include <QCoreApplication>
#include <QDataStream>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQuickItem>
#include <QQmlContext>
#include <QQmlEngine>
#include <QKeyEvent>
#include <QTemporaryDir>
#include <QThread>
#include <cmath>

namespace {
bool writeTone(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    constexpr int rate = 16000, frames = rate * 20;
    QDataStream out(&file);
    out.setByteOrder(QDataStream::LittleEndian);
    file.write("RIFF");
    out << quint32(36 + frames * 2);
    file.write("WAVEfmt ");
    out << quint32(16) << quint16(1) << quint16(1) << quint32(rate)
        << quint32(2 * rate) << quint16(2) << quint16(16);
    file.write("data");
    out << quint32(frames * 2);
    for (int i = 0; i < frames; ++i)
        out << qint16(8000 * std::sin(2 * 3.141592653589793 * 440 * i / rate));
    return out.status() == QDataStream::Ok && file.flush();
}

QUrl install(Plugins &plugins, const QTemporaryDir &dir, const QString &id, const QByteArray &body)
{
    const QString entry = id + ".qml";
    QFile qml(dir.filePath(entry)), manifest(dir.filePath(id + ".json"));
    const auto json = QJsonDocument(QJsonObject{{"id", id}, {"kind", "shell"},
                                                {"name", id}, {"entry", entry}}).toJson();
    if (!qml.open(QIODevice::WriteOnly) || qml.write(body) != body.size() ||
        !manifest.open(QIODevice::WriteOnly) || manifest.write(json) != json.size()) return {};
    qml.close();
    manifest.close();
    if (!plugins.loadManifest(QUrl::fromLocalFile(manifest.fileName()))) return {};
    return plugins.items().last().toMap().value("entry").toUrl();
}

template<class Predicate>
bool waitFor(Predicate ready)
{
    QElapsedTimer timer;
    timer.start();
    do {
        QCoreApplication::processEvents();
        if (ready()) return true;
        QThread::msleep(5);
    } while (timer.elapsed() < 4000);
    return false;
}
}

int verifyShellSession(Player &player, Plugins &plugins, QObject *window,
                       const QTemporaryDir &dir, const QString &compactManifest)
{
    const auto tone = QUrl::fromLocalFile(dir.filePath("tone.wav"));
    if (!writeTone(tone.toLocalFile()) || !plugins.loadManifest(QUrl::fromLocalFile(compactManifest)))
        return 1;
    const auto compact = plugins.items().last().toMap().value("entry").toUrl();
    const auto bundled = plugins.defaultShell();
    const auto absent = install(plugins, dir, "Gone", "import QtQuick\nItem {}");
    const auto broken = install(plugins, dir, "Broken",
        "import QtQuick\nItem { required property var player; required property var plugins; required property int missing }");
    const auto invisible = install(plugins, dir, "Invisible",
        "import QtQuick\nQtObject { required property var player; required property var plugins }");
    if (absent.isEmpty() || broken.isEmpty() || invisible.isEmpty() || !QFile::remove(absent.toLocalFile()))
        return 2;

    player.setVolume(0.375);
    player.setRepeat(1);
    player.enqueueMany({tone, tone});
    player.playAt(1);
    const auto queue = player.queue();
    const auto entry = player.entryId();
    const auto generation = player.entryGeneration();
    if (queue.size() != 2 || !entry) return 3;
    const auto outputs = player.findChildren<QAudioOutput *>();
    int decoded = 0;
    QObject observer;
    QObject::connect(&player, &Player::audioChanged, &observer, [&] {
        for (const auto &sample : player.waveform()) {
            if (std::abs(sample.toDouble()) > 0.1) {
                ++decoded;
                break;
            }
        }
    });
    auto verify = [&](const char *step, const QUrl &expected, qint64 before, bool paused = false) {
        const bool ready = waitFor([&] {
            return plugins.shell() == expected && window->property("shellReady").toBool() &&
                (expected != bundled || window->findChild<QQuickItem *>("defaultPlayerShell"));
        });
        if (!ready) {
            qCritical() << step << "shell mismatch, expected" << expected << "got" << plugins.shell();
            return false;
        }
        const int samplesBefore = decoded;
        player.setVisualizationActive(true);
        const bool progressed = paused ? player.position() == before : waitFor([&] {
            return decoded > samplesBefore && player.position() > before;
        });
        qInfo() << step << "position ms" << before << player.position() << "new nonzero waveform updates"
                << decoded - samplesBefore << "entry" << player.entryId() << "gain" << player.volume();
        return progressed && player.playing() == !paused && player.paused() == paused &&
            player.playRequested() == !paused && player.queue() == queue && player.index() == 1 &&
            player.source() == tone && player.entryId() == entry && player.entryGeneration() == generation &&
            player.repeat() == 1 && player.volume() == 0.375 && outputs.size() == 2 &&
            outputs[0]->volume() == 0.375f && outputs[1]->volume() == 0.f && player.error().isEmpty();
    };
    if (!verify("reference", bundled, 0)) return 3;
    auto *shell = window->findChild<QQuickItem *>("defaultPlayerShell");
    shell->setProperty("settingsOpen", true);
    auto *speed = shell->findChild<QQuickItem *>("playbackSpeed");
    if (!speed || !waitFor([&] { return speed->isVisible() && speed->isEnabled(); })) {
        qCritical() << "Playback speed control unavailable";
        return 10;
    }
    QKeyEvent faster(QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier);
    QCoreApplication::sendEvent(speed, &faster);
    if (player.property("preferredPlaybackRate").toDouble() != 1.25 ||
        player.property("playbackRate").toDouble() != 1.25 || player.entryGeneration() != generation)
        return 11;
    QKeyEvent normal(QEvent::KeyPress, Qt::Key_Left, Qt::NoModifier);
    QCoreApplication::sendEvent(speed, &normal);
    if (player.property("playbackRate").toDouble() != 1.) return 12;
    if (player.outputNames().size() > 1) {
        auto *output = qmlContext(speed)->objectForName("outputChoice");
        if (!output || !output->property("visible").toBool()) return 13;
        const auto before = player.position();
        const auto select = [&](Qt::Key key, int index) {
            QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier);
            QCoreApplication::sendEvent(output, &press);
            return player.outputIndex() == index && output->property("currentIndex").toInt() == index;
        };
        if (!select(Qt::Key_Down, 1) || !select(Qt::Key_Up, 0) ||
            !verify("output selector", bundled, before)) return 14;
    }
    shell->setProperty("settingsOpen", false);
    auto change = [&](const char *step, const QUrl &selection, const QUrl &expected) {
        const auto before = player.position();
        plugins.setShell(selection);
        return plugins.shell() == selection && verify(step, expected, before);
    };
    if (!change("compact", compact, compact) || !change("return", bundled, bundled)) return 4;
    if (!change("missing file", absent, bundled) || !change("creation failure", broken, bundled)) return 5;
    const auto before = player.position();
    plugins.setShell(broken);
    plugins.setShell(compact);
    const bool latest = verify("new choice", compact, before);
    const bool visual = change("nonvisual", invisible, bundled);
    player.pause();
    const auto paused = player.position();
    plugins.setShell(broken);
    if (!verify("paused recovery", bundled, paused, true) || !latest || !visual) return 6;

    // Repair the selected file in place and retry from the bundled queue delegate.
    const auto missing = QUrl::fromLocalFile(dir.filePath("missing.wav"));
    player.clearQueue();
    player.enqueue(missing);
    player.play();
    // Loader may still own hidden shells awaiting deferred deletion.
    QQuickItem *tracks = nullptr;
    for (auto *shell : window->findChildren<QQuickItem *>("defaultPlayerShell")) {
        if (!shell->window() || !shell->isVisible()) continue;
        shell->setProperty("section", 1);
        tracks = shell->findChild<QQuickItem *>("browserTracks");
        break;
    }
    if (!tracks) return 7;
    tracks->setProperty("currentIndex", 0);
    auto currentRow = [&] { return tracks->property("currentItem").value<QQuickItem *>(); };
    if (!waitFor([&] {
            auto *row = currentRow();
            return player.playbackFailed() && row && row->isVisible() &&
                   row->property("text").toString().startsWith("Retry ");
        })) {
        auto *row = currentRow();
        qCritical() << "Failed queue row did not offer Retry" << player.playbackState()
                    << "count" << tracks->property("count") << "visible" << tracks->isVisible()
                    << "current" << tracks->property("currentIndex") << "item" << row
                    << "text" << (row ? row->property("text") : QVariant());
        return 7;
    }
    const auto failed = player.entryId();
    if (!writeTone(missing.toLocalFile()) || !QMetaObject::invokeMethod(currentRow(), "click")) return 8;
    if (!waitFor([&] {
            auto *row = currentRow();
            return row && player.position() > 0 && player.error().isEmpty() &&
                   row->property("text").toString() == player.title();
        }) || player.entryId() != failed || player.queueSize() != 1) {
        qCritical() << "Queue retry did not restore the same row";
        return 9;
    }
    player.stop();

    // A live group can grow ahead of the row while its actions are open.
    player.clearQueue();
    player.setRepeat(0);
    if (!player.createPlaylist("Live") || !player.appendPlaylist("Live")) return 13;
    player.enqueueMany({tone, missing});
    tracks->setProperty("currentIndex", 1);
    auto *menu = qmlContext(tracks)->objectForName("queueTrackMenu");
    auto *next = qmlContext(tracks)->objectForName("nextTrack");
    if (!menu || !next || !waitFor([&] { return currentRow() && currentRow()->isVisible(); }) ||
        !QMetaObject::invokeMethod(menu, "openFor", Q_ARG(QVariant, QVariant::fromValue(currentRow())),
                                   Q_ARG(QVariant, QVariant(1)), Q_ARG(QVariant, player.queue().at(1))) ||
        !waitFor([&] { return menu->property("visible").toBool(); })) {
        qCritical() << "Cannot open queue actions" << menu << next;
        return 14;
    }
    if (!player.addToPlaylist("Live", {tone}) || player.index() != 1 ||
        menu->property("trackIndex").toInt() != -1 ||
        !waitFor([&] { return !menu->property("visible").toBool(); })) {
        qCritical() << "Stale queue action after group growth" << menu->property("trackIndex");
        return 15;
    }
    if (!next->property("enabled").toBool()) return 16;
    player.remove(2);
    if (next->property("enabled").toBool() || player.queueSize() != 2) return 17;

    // The group manager must not request a full snapshot on every queue edit.
    auto *dialog = qmlContext(tracks)->objectForName("queueGroupsDialog");
    if (!dialog || !QMetaObject::invokeMethod(dialog, "open")) return 24;
    auto *list = dialog->property("contentItem").value<QQuickItem *>();
    if (!list || list->property("model").toInt() != 2) {
        qCritical() << "Group manager did not use the group count";
        return 25;
    }
    list->setProperty("currentIndex", 0);
    const auto firstGroup = [&] {
        auto *item = list->property("currentItem").value<QQuickItem *>();
        return item ? item->property("groupData").toMap() : QVariantMap();
    };
    if (!waitFor([&] { return firstGroup().value("playlist") == "Live" &&
                               firstGroup().value("count").toInt() == 1; })) return 26;
    auto *row = list->property("currentItem").value<QQuickItem *>();
    auto *down = qmlContext(row)->objectForName("moveGroupDown");
    if (!down || !QMetaObject::invokeMethod(down, "click") ||
        !waitFor([&] { return firstGroup().value("linked") == false; })) return 27;
    const auto language = player.language();
    player.setLanguage("de");
    if (!waitFor([&] {
            auto *model = player.queueModel();
            return firstGroup().value("name") == "Einzelne Titel" &&
                   model->data(model->index(0, 0), QueueTrackModel::GroupRole) == "0|Einzelne Titel";
        })) return 31;
    player.setLanguage(language);
    player.moveQueueGroup(1, 0);
    if (!player.addToPlaylist("Live", {tone}) ||
        !waitFor([&] { return firstGroup().value("count").toInt() == 2; })) return 28;
    if (!player.removePlaylistTrack("Live", 1) ||
        !waitFor([&] { return firstGroup().value("count").toInt() == 1; })) return 29;
    if (!QMetaObject::invokeMethod(dialog, "close") ||
        !waitFor([&] { return !dialog->property("visible").toBool(); })) return 30;

    auto *clear = qmlContext(tracks)->objectForName("clearQueueButton");
    player.play();
    if (!clear || !clear->property("visible").toBool() || !clear->property("enabled").toBool() ||
        !waitFor([&] { return player.playing() && player.position() > 100; }) ||
        !QMetaObject::invokeMethod(clear, "click")) return 18;
    if (!waitFor([&] { return tracks->property("count").toInt() == 0 && !clear->property("enabled").toBool(); }) ||
        player.playRequested() || player.playing() || player.index() != -1 ||
        !player.queueGroups().isEmpty() || player.playlistTracks("Live").size() != 1) return 19;

    auto *previous = qmlContext(tracks)->objectForName("previousTrack");
    auto *playPause = qmlContext(tracks)->objectForName("playPause");
    const auto click = [](QObject *control) {
        return control && control->property("enabled").toBool() &&
               QMetaObject::invokeMethod(control, "click");
    };
    if (!previous || previous->property("enabled").toBool() || next->property("enabled").toBool())
        return 20;
    player.setTransitionMode(1);
    player.setTransitionDuration(1000);
    player.enqueueMany({tone, tone});
    const auto first = player.entryId();
    if (!click(next) || player.index() != 1 || player.playRequested() || !click(playPause) ||
        !waitFor([&] { return player.playing() && player.position() > 100; })) return 21;
    const auto second = player.entryId();
    if (!click(previous) || !player.transitioning() || previous->property("enabled").toBool() ||
        !click(next) || player.transitioning() || player.entryId() != second) return 22;
    if (!click(previous) || !waitFor([&] {
            return player.entryId() == first && player.playing() && player.position() > 100;
        }) || !click(playPause) || !player.paused()) return 23;
    auto *cancel = qmlContext(tracks)->objectForName("cancelQueueBuild");
    auto *open = qmlContext(tracks)->objectForName("openAudioFiles");
    const auto size = player.queueSize();
    if (!cancel || !open || !player.enqueueFiles({tone, tone}) ||
        !cancel->property("visible").toBool() || open->property("enabled").toBool() ||
        !click(cancel) || !waitFor([&] { return !player.queueBuilding(); }) ||
        cancel->property("visible").toBool() || !open->property("enabled").toBool() ||
        player.queueSize() != size || !player.paused() || player.entryId() != first) return 32;
    auto *picker = qmlContext(tracks)->objectForName("openTracks");
    if (!picker || !picker->setProperty("currentFiles", QVariant::fromValue(QList<QUrl>{tone, tone})) ||
        !QMetaObject::invokeMethod(picker, "accepted") || !player.queueBuilding() ||
        !waitFor([&] { return !player.queueBuilding(); }) || player.queueSize() != size + 2 ||
        !player.paused() || player.entryId() != first) return 33;

    // An immediate volume key after cancelling a blend must update the
    // slider's master value without jumping the quieter output to it.
    auto *volume = qmlContext(tracks)->objectForName("desktopVolume");
    player.setTransitionMode(2);
    player.setTransitionDuration(2000);
    if (!volume || !click(playPause) || !waitFor([&] { return player.position() > 100; }) ||
        !click(next) || !waitFor([&] {
            return player.entryId() == second && player.transitioning() && player.position() > 0;
        })) return 34;
    player.setTransitionMode(0);
    const auto gain = [&] { return outputs[0]->volume() + outputs[1]->volume(); };
    const float startGain = gain();
    const auto start = player.position();
    const auto master = player.volume();
    QKeyEvent louder(QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier);
    QCoreApplication::sendEvent(volume, &louder);
    if (player.volume() <= master || gain() != startGain || !waitFor([&] {
            return gain() == float(player.volume()) && player.position() > start;
        }) || player.entryId() != second || !player.playing()) return 35;
    qInfo() << "Volume key after cancellation" << startGain << gain() << start << player.position();

    auto *options = qmlContext(tracks)->objectForName("playbackOptions");
    auto *popup = qmlContext(tracks)->objectForName("playbackMenu");
    auto *mute = qobject_cast<QQuickItem *>(qmlContext(tracks)->objectForName("muteAction"));
    auto *activeShell = qmlContext(tracks)->objectForName("shell");
    if (!options || !popup || !mute || !activeShell) {
        qCritical() << "Playback menu mute action missing";
        return 36;
    }
    activeShell->setProperty("section", 0);
    player.pause();
    const auto held = player.position();
    const auto level = player.volume();
    for (const int width : {1024, 360}) {
        player.setLanguage(width == 1024 ? "en" : "tr");
        window->setProperty("width", width);
        if (!waitFor([&] { return activeShell->property("compact").toBool() == (width < 820)
                                   && options->property("visible").toBool(); })) return 37;
        for (bool muting : {true, false}) {
            if (!click(options) || !waitFor([&] {
                    return popup->property("opened").toBool() && mute->isVisible();
                })) return 38;
            const auto label = mute->property("text").toString();
            const QString expected = width == 1024 ? (muting ? "Mute" : "Unmute")
                                                   : (muting ? "Sesi kapat" : "Sesi aç");
            if (label != expected || mute->height() < 44) return 39;
            if (width == 1024) {
                mute->forceActiveFocus();
                for (auto type : {QEvent::KeyPress, QEvent::KeyRelease}) {
                    QKeyEvent key(type, Qt::Key_Space, Qt::NoModifier);
                    QCoreApplication::sendEvent(mute, &key);
                }
            } else if (!click(mute)) return 40;
            if (!waitFor([&] { return !popup->property("visible").toBool(); }) ||
                mute->property("text").toString() == label || player.volume() != (muting ? 0 : level) ||
                !player.paused() || player.entryId() != second || player.position() != held) return 41;
            qInfo() << "Playback menu" << width << label << player.volume();
        }
    }
    player.setLanguage(language);
    return 0;
}
