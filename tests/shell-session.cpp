#include "Player.h"
#include "Plugins.h"

#include <QCoreApplication>
#include <QDataStream>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQuickItem>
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
    return verify("paused recovery", bundled, paused, true) && latest && visual ? 0 : 6;
}
