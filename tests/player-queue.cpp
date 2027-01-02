#include "Player.h"
#include "LibrarySearch.h"
#include "LibrarySources.h"
#include "TrackMetadata.h"
#include "ArtworkCache.h"
#include "SessionMetadata.h"

#include <QCoreApplication>
#include <QAudioDevice>
#include <QMediaDevices>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QElapsedTimer>
#include <QThread>
#include <QThreadPool>
#include <QTcpServer>
#include <QTcpSocket>
#include <QGuiApplication>
#include <QSettings>
#include <QSemaphore>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QEventLoop>
#include <QTimer>
#include <cmath>
#include <limits>
#include <memory>
#include <cstdio>
#include <cstdlib>
#include <QDataStream>

namespace {
bool check(bool condition, const char *message)
{
    // Qt's default Windows logger can send qCritical to the debugger
    // instead of the CTest console. Always emit the assertion to stderr.
    if (!condition) {
        std::fprintf(stderr, "%s\n", message);
        std::fflush(stderr);
    }
    return condition;
}

// Valid, quiet PCM fixtures for anything that reaches QMediaPlayer. Empty
// files are appropriate only for large enumeration tests, not playback.
bool writeWave(const QString &path, double seconds = 1)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        std::fprintf(stderr, "Cannot create WAV fixture: %s\n", qPrintable(file.errorString()));
        return false;
    }
    QDataStream out(&file);
    out.setByteOrder(QDataStream::LittleEndian);
    constexpr quint32 sampleRate = 16000;
    const quint32 bytes = 2 * quint32(sampleRate * seconds);
    out.writeRawData("RIFF",4);
    out << quint32(36+bytes);
    out.writeRawData("WAVEfmt ",8);
    out << quint32(16) << quint16(1) << quint16(1) << sampleRate
        << quint32(sampleRate*2) << quint16(2) << quint16(16);
    out.writeRawData("data",4);
    out << bytes;
    if (seconds > 1) {
        for (quint32 i = 0; i < bytes / 2; ++i)
            out << qint16(6000 * std::sin(i * 0.17));
        return out.status() == QDataStream::Ok && file.flush();
    }
    const QByteArray silence(bytes, char(0));
    return out.writeRawData(silence.constData(),silence.size()) == silence.size()
        && out.status() == QDataStream::Ok && file.flush();
}
template<class Predicate>
bool waitFor(Predicate ready, int timeout = 4000)
{
    QElapsedTimer clock;
    clock.start();
    // A successful attempt may have committed a file. Never repeat it.
    while (!ready()) {
        if (clock.elapsed() >= timeout) return false;
        QCoreApplication::processEvents();
        QThread::msleep(5);
    }
    return true;
}

// Simulate a transient replacement failure without relying on OS-specific sharing
// flags. The first commit cannot replace a directory. Release it on the next event.
bool publicationRetry(const QTemporaryDir &data)
{
    const auto path = data.filePath("blocked.json");
    if (!QDir().mkdir(path)) return false;
    int failures = 0;
    int commits = 0;
    QTimer::singleShot(0, [path] { QDir().rmdir(path); });
    const bool published = waitFor([&] {
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write("[]") != 2 || !file.commit()) {
            ++failures;
            return false;
        }
        ++commits;
        return true;
    }, 1500);
    QFile result(path);
    return published && failures > 0 && commits == 1 &&
           result.open(QIODevice::ReadOnly) && result.readAll() == "[]";
}

bool restoreCase(const QTemporaryDir &data, const QString &scenario)
{
    const auto tone = QUrl::fromLocalFile(data.filePath("tone.wav"));
    if (!writeWave(tone.toLocalFile())) return false;
    QSettings settings;
    const auto url = tone.toString(QUrl::FullyEncoded);
    settings.setValue("queue", QStringList{scenario == "filtered" ? QString("https://") : url, url});
    settings.setValue("index", scenario == "invalid-index" ? QVariant("invalid") : QVariant(0));
    settings.setValue("position", scenario == "past-end" ? 5000 : 420);
    Player player;
    if (scenario == "previous") player.previous();
    if (scenario == "stop") player.stop();
    if (scenario == "next") player.next();
    if (!check(waitFor([&] { return player.seekable(); }), "Restored WAV did not load")) return false;
    player.save();
    qInfo() << scenario << "index" << player.index() << "position" << player.position();
    return check(player.index() == (scenario == "next" ? 1 : 0) && player.source() == tone &&
                 !player.playRequested() && !player.playing() && player.position() == 0 &&
                 settings.value("position").toLongLong() == 0,
                 "Obsolete or invalid resume point survived restoration");
}

bool session(const QString &phase, const QString &path)
{
    const auto url = QUrl::fromLocalFile(path);
    const auto other = QUrl::fromLocalFile(QFileInfo(path).dir().filePath("other.wav"));
    QSettings settings;
    Player player;
    if (phase == "write") {
        if (!writeWave(other.toLocalFile())) return false;
        player.enqueue(url);
        if (!player.savePlaylist("Independent")) return false;
        player.enqueueMany({url, other});
        player.next();
        if (!waitFor([&] { return player.seekable(); })) return false;
        player.setVolume(0.375);
        player.setShuffle(true);
        player.setRepeat(2);
        player.setTransitionMode(2);
        player.setTransitionDuration(1700);
        player.setAutoTransitions(false);
        player.setManualTransitions(false);
        player.seek(2500);
        player.save();
        settings.sync();
        return check(player.index() == 1 && player.position() == 2500 &&
                     settings.status() == QSettings::NoError, "Could not save session");
    }

    player.save(); // A lifecycle checkpoint can arrive before the decoder is ready.
    if (!check(settings.value("position").toLongLong() == 2500, "Checkpoint lost pending offset"))
        return false;
    const auto rows = player.queue();
    if (!check(rows.size() == 3 && rows[0].toMap().value("url").toUrl() == url &&
               rows[1].toMap().value("url").toUrl() == url && rows[2].toMap().value("url").toUrl() == other &&
               player.index() == 1 && player.source() == url, "Wrong queue occurrence after restart")) return false;
    if (!check(qAbs(player.volume() - 0.375) < 0.001 && player.shuffle() && player.repeat() == 2 &&
               player.transitionMode() == 2 && player.transitionDuration() == 1700 &&
               !player.autoTransitions() && !player.manualTransitions(), "Session settings changed")) return false;
    if (!check(waitFor([&] { return player.position() == 2500; }) &&
               !waitFor([&] { return player.playRequested() || player.playing() || player.position() != 2500; }, 400),
               "Cold restart moved or lost the saved position")) return false;
    player.play();
    if (!check(waitFor([&] { return player.position() < 2300 || player.position() >= 3200; }) &&
               player.position() >= 3200, "Playback rewound or stalled after restoration"))
        return false;
    player.pause();
    qInfo() << QFileInfo(path).suffix() << "restored ms 2500, paused ms" << player.position();
    const auto playlist = player.playlistTracks("Independent");
    return check(player.index() == 1 && playlist.size() == 1 &&
                 playlist.first().toMap().value("url").toUrl() == url,
                 "Session changed selection or independent playlist");
}

bool mp3Timeline(const QTemporaryDir &data, const QUrl &url, qint64 expected, const QString &kind)
{
    const bool unsafe = kind == "over" || kind == "under";
    QSettings settings;
    settings.setValue("queue", QStringList{url.toString(QUrl::FullyEncoded)});
    settings.setValue("index", 0);
    settings.setValue("position", 900);
    Player player;
    if (!check(waitFor([&] { return player.duration() > 0; }), "No MP3 duration")) return false;
    qInfo() << kind << "decoded ms" << expected << "player ms" << player.duration();
    if (!check(qAbs(player.duration() - expected) < 100, "MP3 duration disagrees with PCM")) return false;
    if (!unsafe)
        return check(waitFor([&] { return player.seekable() && player.position() == 900; }) &&
                     !player.playRequested(), "Ordinary MP3 lost its saved seek");

    const auto next = QUrl::fromLocalFile(data.filePath("next.wav"));
    if (!writeWave(next.toLocalFile())) return false;
    player.enqueue(next);
    player.setTransitionMode(2);
    player.setAutoTransitions(true);
    if (!check(!player.seekable() && player.position() == 0 && !player.playRequested(),
               "Restored an unsafe MP3 offset")) return false;
    player.play();
    if (!check(waitFor([&] { return player.position() > 100; }), "MP3 did not advance")) return false;
    player.pause();
    const auto paused = player.position();
    player.seekEntry(player.entryGeneration(), 2000);
    if (!check(player.position() == paused && settings.value("position").toLongLong() == 0,
               "Unsafe MP3 seek was applied or saved")) return false;
    player.play();
    if (!check(waitFor([&] { return player.position() > paused; }), "MP3 did not resume")) return false;
    if (kind == "under") {
        QElapsedTimer elapsed;
        elapsed.start();
        if (!check(waitFor([&] { return player.index() == 1; }, 10000) &&
                   elapsed.elapsed() + paused >= expected - 500,
                   "Underestimated MP3 advanced the queue early or stalled")) return false;
    }
    player.setTransitionMode(0);
    player.playAt(0);
    player.playAt(1);
    return check(waitFor([&] { return player.source() == next && player.seekable() &&
                                       player.duration() == 1000 && player.position() > 100; }),
                 "Superseded MP3 timeline leaked into the next WAV");
}

// Each format runs in a fresh session with one local queue entry.
bool decodeLocal(const QUrl &url, bool malformed)
{
    Player player;
    player.enqueue(url);
    player.play();
    using State = Player::PlaybackState;
    if (malformed)
        return check(waitFor([&] { return player.playbackState() == State::Failed; }) &&
                     !player.error().isEmpty() && !player.playRequested() && !player.playing() &&
                     player.position() == 0, "Malformed audio did not produce a decoder failure");

    const auto advanced = [&](qint64 offset) {
        const bool ready = waitFor([&] {
            return player.playbackFailed() ||
                   (player.playbackState() == State::Playing && player.position() > offset + 100);
        });
        if (player.playbackFailed() || !player.error().isEmpty()) {
            qCritical() << "Decoder failed" << player.error();
            return false;
        }
        return check(ready, "Decoder did not advance");
    };
    if (!advanced(0)) return false;
    player.pause();
    const auto before = player.position();
    if (!check(player.seekable() && qAbs(player.duration() - 3000) <= 150 && before < 1500,
               "Unexpected duration, position or seekability")) return false;
    player.seekEntry(player.entryGeneration(), 1500);
    if (!check(player.playbackState() == State::Paused && player.position() == 1500,
               "Paused seek missed its target or resumed playback")) return false;
    player.play();
    if (!advanced(1500)) return false;
    qInfo() << "Duration ms" << player.duration() << "before seek" << before
            << "resumed at" << player.position();
    return true;
}

bool taggedDetails(const QTemporaryDir &data, const QString &ffmpeg)
{
    const auto path = data.filePath("tagged.mp3");
    if (QProcess::execute(ffmpeg, {"-loglevel", "error", "-f", "lavfi", "-i",
            "sine=frequency=440:duration=1", "-f", "lavfi", "-i", "color=c=red:s=512x512:d=0.04",
            "-map", "0:a", "-map", "1:v", "-c:v", "mjpeg", "-id3v2_version", "3",
            "-metadata", "genre=Rock", "-metadata", "track=3", "-metadata", "copyright=Fixture", "-disposition:v", "attached_pic", path}) != 0)
        return false;
    Player player;
    const auto url = QUrl::fromLocalFile(path);
    QVariantMap fields;
    QObject::connect(&player, &Player::trackMetadataReady, [&](QUrl, QVariantMap result) {
        fields = result;
    });
    player.requestTrackMetadata(url);
    if (!waitFor([&] { return !fields.isEmpty(); })) return false;
    const auto artwork = player.trackArtwork(url);
    QMediaMetaData tags;
    tags.insert(QMediaMetaData::ContributingArtist, QStringList{"Performer"});
    tags.insert(QMediaMetaData::ThumbnailImage, QImage(artwork.toLocalFile()));
    const auto session = younglion::sessionMetadata(tags, {{"album","Collection"}});
    const auto empty = younglion::sessionMetadata({}, {});
    if (!check(session.artist == "Performer" && session.album == "Collection" &&
               !session.artwork.isNull() && session.artwork.width() <= 256 &&
               session.artwork.format() == QImage::Format_ARGB32 && empty.artwork.isNull() &&
               empty.artist.isEmpty() && empty.album.isEmpty(), "Missing or stale session metadata")) return false;
    const QImage image(artwork.toLocalFile());
    player.closeTrackDetails();
    if (fields.value("trackNumber").toInt() != 3 || fields.value("codec").toString().isEmpty())
        return check(false, "Missing embedded track number or audio codec");
    return check(fields.value("genre").toString() == "Rock" && !image.isNull()
                 && image.width() <= younglion::ArtworkCache::maxEdge,
                 "Tagged MP3 missing genre or bounded embedded artwork");
}

bool mp3ArtworkRecovery(const QTemporaryDir &data, const QString &ffmpeg)
{
    const auto coverJpg = data.filePath("cover.jpg");
    const auto coverPng = data.filePath("cover.png");
    if (QProcess::execute(ffmpeg, {"-y", "-loglevel", "error", "-f", "lavfi", "-i",
            "color=c=red:s=200x200:d=1", "-frames:v", "1", coverJpg}) != 0)
        return check(false, "Failed to generate JPEG cover fixture");
    if (QProcess::execute(ffmpeg, {"-y", "-loglevel", "error", "-f", "lavfi", "-i",
            "color=c=blue:s=200x200:d=1", "-frames:v", "1", coverPng}) != 0)
        return check(false, "Failed to generate PNG cover fixture");

    const auto makeArtMp3 = [&](const QString &name, int freq, const QString &dur,
                                const QString &cover, const QString &vcodec,
                                const QStringList &acodecArgs, const QString &id3Ver) {
        const auto out = data.filePath(name);
        QStringList args{"-y", "-loglevel", "error", "-f", "lavfi", "-i",
            QString("sine=frequency=%1:duration=%2").arg(freq).arg(dur),
            "-i", cover, "-map", "0:a", "-map", "1:v"};
        args << acodecArgs << "-c:v" << vcodec << "-disposition:v:0" << "attached_pic"
             << "-id3v2_version" << id3Ver << out;
        return QProcess::execute(ffmpeg, args) == 0 ? QUrl::fromLocalFile(out) : QUrl();
    };

    const auto artA = makeArtMp3("art-a.mp3", 440, "1.3", coverJpg, "mjpeg",
                                 {"-c:a", "libmp3lame", "-b:a", "192k"}, "3");
    const auto artB = makeArtMp3("art-b.mp3", 660, "3.5", coverPng, "png",
                                 {"-c:a", "libmp3lame", "-q:a", "2"}, "4");
    const auto artC = makeArtMp3("art-c.mp3", 880, "3.5", coverJpg, "mjpeg",
                                 {"-c:a", "libmp3lame", "-b:a", "192k"}, "3");
    if (!artA.isValid() || !artB.isValid() || !artC.isValid())
        return check(false, "Failed to generate MP3 attached_pic fixtures");

    bool ok = true;
    Player player;
    player.setVisualizationActive(true);
    bool nonzeroRms = false;
    QObject::connect(&player, &Player::audioChanged, [&] {
        if (player.scopeRms() > 0.001) nonzeroRms = true;
    });

    // 1. Cold start on VBR ID3v2.4 PNG attached_pic MP3 without manual seek, plus pause/resume.
    player.setTransitionMode(0);
    player.enqueueMany({artB, artC, artA});
    player.play();
    ok &= check(waitFor([&] { return player.position() > 250 && nonzeroRms; }, 2500),
                "Cold start on MP3 with embedded artwork stalled at 0:00");
    player.pause();
    const qint64 pausedAt = player.position();
    player.play();
    ok &= check(waitFor([&] { return player.position() > pausedAt + 150; }, 2500),
                "Pause/resume on MP3 with embedded artwork failed to advance");

    // 2. Manual Next (transitions Off) onto CBR ID3v2.3 JPEG attached_pic MP3.
    player.next();
    ok &= check(waitFor([&] { return player.index() == 1 && player.position() > 250; }, 2500),
                "Manual Next onto MP3 with embedded artwork stalled at 0:00");

    // 3. Pause shortly after play() cancels pending zero-start recovery.
    player.stop();
    player.clearQueue();
    player.enqueue(artB);
    player.play();
    QEventLoop waitShort;
    QTimer::singleShot(25, &waitShort, &QEventLoop::quit);
    waitShort.exec();
    player.pause();
    QEventLoop waitAfterPause;
    QTimer::singleShot(400, &waitAfterPause, &QEventLoop::quit);
    waitAfterPause.exec();
    ok &= check(!player.playing() && player.paused(),
                "Pause shortly after play() did not cancel zero-start recovery");

    // 4. Natural EndOfMedia on short artA advances into artB without manual seek.
    player.stop();
    player.clearQueue();
    player.setTransitionMode(0);
    player.enqueueMany({artA, artB});
    player.play();
    ok &= check(waitFor([&] { return player.index() == 1 && player.position() > 200; }, 4500),
                "Natural advance onto MP3 with embedded artwork stalled at 0:00");

    // 5. Manual Crossfade (2), Manual Fade (1), and Auto Crossfade (2) complete well before 3500ms fallback.
    player.stop();
    player.clearQueue();
    player.enqueueMany({artA, artB, artC});
    player.setTransitionDuration(600);
    player.setTransitionMode(2);
    player.play();
    ok &= check(waitFor([&] { return player.position() > 200; }, 2500),
                "Manual crossfade setup failed");
    QElapsedTimer clock;
    clock.start();
    player.next();
    ok &= check(player.transitioning(), "Manual crossfade did not start");
    ok &= check(waitFor([&] { return player.index() == 1 && player.position() > 200; }, 2000)
                && clock.elapsed() < 2000,
                "Manual crossfade into MP3+artwork timed out or stalled");

    player.setTransitionMode(1);
    clock.restart();
    player.next();
    ok &= check(player.transitioning(), "Manual fade did not start");
    ok &= check(waitFor([&] { return player.index() == 2 && player.position() > 200; }, 2000)
                && clock.elapsed() < 2000,
                "Manual fade into MP3+artwork timed out or stalled");

    player.stop();
    player.clearQueue();
    player.setTransitionDuration(500);
    player.setTransitionMode(2);
    player.enqueueMany({artA, artB});
    player.play();
    ok &= check(waitFor([&] { return player.transitioning(); }, 2500),
                "Automatic crossfade did not start on MP3+artwork pair");
    ok &= check(waitFor([&] { return player.index() == 1 && player.position() > 200; }, 2500),
                "Automatic crossfade into MP3+artwork stalled");
    return ok;
}

static qint64 residentKiB()
{
#ifdef Q_OS_LINUX
    QFile status("/proc/self/status");
    if (status.open(QIODevice::ReadOnly)) {
        for (const auto &line : status.readAll().split('\n'))
            if (line.startsWith("VmRSS:")) return line.simplified().split(' ').value(1).toLongLong();
    }
#endif
    return -1;
}

bool details(const QTemporaryDir &data, const QUrl &a, const QUrl &b)
{
    Player player;
    QFile lyrics(data.filePath("restored.lrc"));
    if (!lyrics.open(QIODevice::WriteOnly) || lyrics.write("[00:00]Opening") != 14) return false;
    lyrics.close();
    if (player.detailUsage().reads || player.detailUsage().leases) return false;
    const auto baseline=residentKiB();
    qint64 peak=baseline, halfway=baseline;
    int deliveries = 0;
    QVariantMap payload;
    QObject::connect(&player, &Player::trackMetadataReady, [&](QUrl, QVariantMap value) {
        ++deliveries;
        payload = value;
    });
    player.requestTrackMetadata(a);
    player.requestTrackMetadata(b);
    player.requestTrackMetadata(a);
    bool ok = check(waitFor([&] { return deliveries > 0; }) && deliveries == 1
                    && payload.value("lyrics").toString() == "[00:00]Opening",
                    "Details did not deliver only the latest lyrics");
    const auto live=player.detailUsage();
    if (live.leases!=1 || live.lyricBytes!=28 || !live.fieldBytes || live.jobs ||
        !player.retainDetails(a) || player.retainDetails(b) || player.detailUsage().leases!=2) return false;
    player.releaseDetails(a);
    if (player.detailUsage().leases!=1 || !player.detailsActive()) return false;
    auto lines = payload.value("timedLyrics").toList();
    ok &= check(lines.size() == 1 && lines.first().toMap().value("text") == "Opening",
                "Missing synchronized lyric at zero");
    if (!lyrics.open(QIODevice::WriteOnly)) return false;
    lyrics.write("[offset:+25]\n[00:00.5][00:00.92]Echo\n[00:00.750]Middle");
    lyrics.close();
    QFile companion(data.filePath("restored.wav.younglion.json"));
    if (!companion.open(QIODevice::WriteOnly)) return false;
    companion.write(R"({"version":1,"disc":2,"origin":"AI export","generation":"Public mix","custom":{"Style":"Folk"},"prompt":"private"})");
    companion.close();
    player.requestTrackMetadata(a);
    if (!waitFor([&] { return deliveries == 2; })) return false;
    lines = payload.value("timedLyrics").toList();
    ok &= check(lines.size() == 3 && lines[0].toMap().value("ms") == 525 &&
                lines[1].toMap().value("ms") == 775 && lines[2].toMap().value("ms") == 945,
                "Multiple LRC cues or offset lost");
    ok &= check(payload.value("disc") == 2 && payload.value("origin") == "AI export" &&
                payload.value("generation") == "Public mix" && !payload.contains("prompt") &&
                payload.value("custom").toMap().value("Style") == "Folk", "Unexpected companion fields");
    if (!lyrics.open(QIODevice::WriteOnly)) return false;
    lyrics.write("[00:70]invalid");
    lyrics.close();
    if (!companion.remove()) return false;
    player.requestTrackMetadata(a);
    if (!waitFor([&] { return deliveries == 3; })) return false;
    ok &= check(payload.value("timedLyrics").toList().isEmpty() && !payload.contains("generation"),
                "Invalid lyric timing or removed companion survived");
    player.requestTrackMetadata(b);
    player.closeTrackDetails();
    waitFor([] { return false; }, 100);
    ok &= check(deliveries == 3 && !player.detailsActive(), "Closed details received a late response");
    QElapsedTimer clock;
    clock.start();
    for (int i = 0; i < 100; ++i) {
        player.playAt(i % 2);
        const int before = deliveries;
        player.requestTrackMetadata(i % 2 ? b : a);
        if (!waitFor([&] { return deliveries > before; })) return false;
        ok &= check(payload.value("lyrics").toString().isEmpty() == bool(i % 2),
                    "Lyrics crossed entry boundaries");
        payload.clear();
        player.closeTrackDetails();
        const auto usage=player.detailUsage();
        ok &= check(!player.detailsActive() && !usage.leases && !usage.fieldBytes &&
                    !usage.lyricBytes && !usage.jobs && !usage.imageBytes, "Details retained after close");
        const auto rss=residentKiB();
        peak=qMax(peak,rss);
        if (i==49) halfway=rss;
    }
    const auto totals=player.detailUsage();
    if (totals.reads<103 || totals.releases<103) return false;
    qInfo() << "RSS KiB baseline/middle/end/peak" << baseline << halfway << residentKiB() << peak
            << "rich reads/releases/stale" << totals.reads << totals.releases << totals.stale;
    qInfo() << "100 switches and detail cycles, ms" << clock.elapsed();
    player.stop();
    return ok;
}

bool playbackSpeed(const QTemporaryDir &data)
{
    const auto track = QUrl::fromLocalFile(data.filePath("speed.wav"));
    if (!writeWave(track.toLocalFile(), 12)) return false;
    {
        // The decoder analysis buffers are large relative to the Windows test stack.
        const auto session = std::make_unique<Player>();
        auto &player = *session;
        player.clearQueue();
        player.enqueueMany({track, track, track});
        player.setVisualizationActive(true);
        const auto speed = [&] { return player.property("playbackRate").toDouble(); };
        const auto setSpeed = [&](double value) { return player.setProperty("preferredPlaybackRate", value); };
        if (!check(speed() == 1 && setSpeed(0.5) && speed() == 0.5, "Missing normal default or half speed")) return false;
        player.play();
        const auto generation = player.entryGeneration();
        const auto measure = [&](double expected) {
            if (!waitFor([&] { return player.playing() && player.position() > 0 && player.scopeRms() > 0; })) return false;
            // Allow in-flight buffers to drain on an in-place speed change.
            const auto initial = player.position();
            if (!waitFor([&] { return player.position() >= initial + 300; })) return false;
            const auto start = player.position();
            QElapsedTimer elapsed;
            elapsed.start();
            waitFor([&] { return elapsed.elapsed() >= 1200; });
            const auto delta = player.position() - start;
            const double actual = double(delta) / elapsed.elapsed();
            qInfo() << "Expected and measured speed" << expected << actual << "media ms" << delta;
            return speed() == expected && std::abs(actual - expected) < 0.32;
        };
        if (!check(measure(0.5) && setSpeed(2) && measure(2) && player.entryGeneration() == generation,
                   "Speed change did not advance the same recording at the requested rate")) return false;
        for (double invalid : {0., 0.25, 2.5, std::numeric_limits<double>::quiet_NaN()}) {
            setSpeed(invalid);
            if (!check(speed() == 2, "Invalid speed accepted")) return false;
        }

        player.setTransitionMode(2);
        player.setTransitionDuration(1000);
        player.next();
        if (!check(player.transitioning() && waitFor([&] { return player.index() == 1 && !player.transitioning(); })
                   && measure(2), "Incoming deck did not retain double speed")) return false;
        player.seek(9000);
        if (!check(waitFor([&] { return player.transitioning(); }) && player.position() < 10800,
                   "Automatic fade did not account for double speed")) return false;
        if (!check(waitFor([&] { return player.index() == 2 && !player.transitioning(); }) &&
                   speed() == 2 && player.position() > 1200, "Automatic handoff lost rate or fade window")) return false;

        player.pause();
        setSpeed(1.25);
        if (!check(player.paused() && !player.playRequested() && speed() == 1.25,
                   "Changing speed resumed paused audio")) return false;
        player.stop();
    }
    return QProcess::execute(QCoreApplication::applicationFilePath(),
        {"--reopen-speed", QCoreApplication::applicationName(), data.path()}) == 0;
}

// Qt's FFmpeg backend issues multiple byte-range requests for a single WAV open.
// Keep truncating every range until the host actually enters backoff.
bool streamRecovery(const QUrl &tone)
{
    QFile file(tone.toLocalFile());
    QTcpServer server;
    if (!file.open(QIODevice::ReadOnly) || !server.listen(QHostAddress::LocalHost)) return false;
    QByteArray wav = file.readAll().left(44);
    QDataStream samples(&wav, QIODevice::ReadWrite);
    samples.setByteOrder(QDataStream::LittleEndian);
    constexpr int bytes = 16000 * 2 * 12;
    samples.device()->seek(4);
    samples << quint32(36 + bytes);
    samples.device()->seek(40);
    samples << quint32(bytes);
    // The louder second section must actually reach the decoder after recovery.
    for (int i = 0; i < bytes / 2; ++i)
        samples << qint16((i < 16000 * 5 ? 6000 : 12000) * std::sin(i * 0.17));

    QElapsedTimer clock;
    clock.start();
    QList<qint64> failures;
    int status = 200;
    bool truncated = true;
    QList<QTcpSocket *> responses;
    int probes = 0;
    bool holdProbe = false;
    QObject::connect(&server, &QTcpServer::newConnection, &server, [&] {
        auto *socket = server.nextPendingConnection();
        QObject::connect(socket, &QTcpSocket::readyRead, socket, [&, socket] {
            if (!socket->peek(8192).contains("\r\n\r\n")) return;
            const auto request = socket->readAll().toLower();
            const bool head = request.startsWith("head ");
            if (head) {
                ++probes;
                if (holdProbe) return;
            }
            if (status != 200) {
                if (!head) failures.append(clock.elapsed());
                socket->write("HTTP/1.1 " + QByteArray::number(status) +
                              " Failure\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
            } else {
                const auto offset = request.contains("range: bytes=")
                    ? request.mid(request.indexOf("range: bytes=") + 13).split('-').first().toInt() : 0;
                socket->write("HTTP/1.1 206 Partial Content\r\nContent-Type: audio/wav\r\n"
                              "Accept-Ranges: bytes\r\nContent-Range: bytes " + QByteArray::number(offset)
                              + "-" + QByteArray::number(wav.size() - 1) + "/" + QByteArray::number(wav.size())
                              + "\r\nContent-Length: " + QByteArray::number(wav.size() - offset)
                              + "\r\nConnection: close\r\n\r\n");
                if (!head) {
                    socket->write(wav.left(truncated ? 160044 : wav.size()).mid(offset));
                    // Wait for audible data to progress. Qt 6.8.3 reports a short
                    // response during read-ahead, before the buffer drains.
                    if (truncated) {
                        responses.append(socket);
                        return;
                    }
                }
            }
            socket->disconnectFromHost();
        });
    });

    Player player;
    player.clearQueue();
    player.requireAudioFocus();
    player.setVisualizationActive(true);
    const QUrl url(QString("http://127.0.0.1:%1/tone.wav").arg(server.serverPort()));
    player.enqueueMany({tone, url, url, tone});
    player.playAt(2);
    const auto entry = player.entryId();
    const auto generation = player.entryGeneration();
    const auto focus = player.focusRequest();
    player.resolveAudioFocus(focus, true);
    const auto pending = [&] { return player.playRequested() && player.error().contains("1/2"); };
    if (!check(waitFor([&] { return player.position() > 4200 && player.scopeRms() > 0; }, 7500),
               "Truncated stream did not play real PCM")) return false;
    for (auto *socket : responses)
        socket->disconnectFromHost();
    if (!check(waitFor(pending, 7000) && player.entryId() == entry && player.buffering() && !player.seekable(),
               "Premature EOF did not enter backoff on the same entry")) return false;
    truncated = false;
    player.seekEntry(generation, 0);
    player.play();
    player.playAt(2);
    if (!check(player.entryGeneration() == generation && waitFor([&] {
        return player.entryGeneration() == generation + 1 && player.position() > 5500 &&
               player.playing() && player.scopeRms() > 0.20;
    }, 3500) && player.focusRequest() == focus && player.entryId() == entry && player.error().isEmpty(),
               "Retry lost seekable offset, PCM, focus or occurrence")) return false;
    qInfo() << "Resumed position ms and PCM RMS" << player.position() << player.scopeRms();
    player.setTransitionMode(2);
    bool blended = false;
    QObject observer;
    QObject::connect(&player, &Player::transitionSettingsChanged, &observer, [&] {
        if (player.transitioning()) blended = true;
    });
    player.seek(player.duration() - 500);
    if (!check(waitFor([&] { return player.index() == 3 && player.position() > 0; }) && !blended,
               "Stream EOF did not advance directly")) return false;
    player.previous();
    if (!check(waitFor([&] { return player.index() == 2 && player.position() > 100 && player.playing(); }) &&
               !blended && player.entryId() == entry, "Manual return to stream did not switch directly")) return false;
    // Leave the stream before changing server behavior. The retry cases
    // start with a fresh load from another entry, not a buffered replay.
    player.next();
    if (!check(waitFor([&] { return player.index() == 3 && player.position() > 0; }) && !blended,
               "Manual skip from stream did not switch directly")) return false;
    player.setTransitionMode(0);

    const auto start = [&] {
        player.stop();
        player.playAt(2);
        player.resolveAudioFocus(player.focusRequest(), true);
    };
    status = 503;
    probes = 0;
    start();
    if (!check(waitFor([&] { return player.playbackFailed(); }, 6500) &&
               failures.size() == 3 && failures[1] - failures[0] >= 990 &&
               failures[2] - failures[1] >= 1990 && probes == 2 && player.entryId() == entry,
               "Retry budget or exponential delays incorrect")) return false;
    qInfo() << "503 request times ms" << failures;
    for (int code : {401, 403, 404}) {
        status = code;
        failures.clear();
        start();
        if (!check(waitFor([&] { return player.playbackFailed(); }) && failures.size() == 1 &&
                   !player.error().isEmpty(), "Permanent HTTP error retried")) return false;
    }

    status = 503;
    for (int action = 0; action < 4; ++action) {
        failures.clear();
        start();
        if (!check(waitFor(pending), "Explicit Play did not restore retry budget")) return false;
        if (action == 0) player.stop();
        if (action == 1) player.pause();
        if (action == 2) player.interruptAudioFocus(player.focusRequest());
        if (action == 3) player.playAt(3); // last row cannot advance back to the stream
        if (!check(!waitFor([&] { return failures.size() > 1; }, 1250) && player.error().isEmpty(),
                   "Cancelled retry reopened stream or retained status")) return false;
    }
    failures.clear();
    probes = 0;
    holdProbe = true;
    start();
    if (!check(waitFor([&] { return probes == 1; }), "Expected a status check")) return false;
    player.stop();
    return check(!waitFor([&] { return failures.size() > 1 || player.playRequested() ||
                                      player.playbackFailed() || !player.error().isEmpty(); }, 3750),
                 "Late HTTP status check overrode Stop");
}

// Hold a real decoder request open without delivering any audio. An unrelated
// Play command must not buy another 15 seconds for the same stalled entry.
bool playbackDeadline(const QUrl &tone)
{
    QFile file(tone.toLocalFile());
    QTcpServer server;
    if (!file.open(QIODevice::ReadOnly) || !server.listen(QHostAddress::LocalHost)) return false;
    const auto wav = file.readAll();
    const QByteArray response = "HTTP/1.1 200 OK\r\nContent-Type: audio/wav\r\nContent-Length: "
                                + QByteArray::number(wav.size()) + "\r\nConnection: close\r\n\r\n" + wav;
    const auto nextRequest = [&]() -> QTcpSocket * {
        if (!waitFor([&] { return server.hasPendingConnections(); })) return nullptr;
        auto *socket = server.nextPendingConnection();
        return waitFor([&] { return socket->bytesAvailable() > 0; }) ? socket : nullptr;
    };
    const QUrl url(QString("http://127.0.0.1:%1/stall.wav").arg(server.serverPort()));
    Player player;
    auto *timer = player.findChild<QTimer *>("playbackWatchdog");
    player.requireAudioFocus();
    player.clearQueue();
    player.enqueueMany({tone, url, url});
    player.playAt(2);
    const auto entry = player.entryId();
    const auto request = player.focusRequest();
    if (!check(timer && !timer->isActive() && request, "Deadline started before focus")) return false;
    QElapsedTimer elapsed;
    elapsed.start();
    player.resolveAudioFocus(request, true);
    if (!check(timer->isActive() && timer->interval() == 15000, "Missing 15-second deadline")) return false;
    auto *first = nextRequest();
    if (!check(first, "Decoder never requested audio")) return false;
    if (!check(player.property("playbackState").toString() == "Loading" &&
               player.property("effectiveSource").toUrl() == url && !player.seekable(),
               "Loading state or effective stream source missing")) return false;
    // Keep the HTTP transport alive past FFmpeg's network read timeout,
    // without completing the headers or delivering any PCM.
    int sent = 0;
    QTimer drip;
    QObject::connect(&drip, &QTimer::timeout, first, [&] {
        if (first->isOpen() && sent < 32 && first->write(response.constData() + sent, 1) == 1) ++sent;
    });
    drip.start(1000);
    if (!waitFor([&] { return elapsed.elapsed() >= 3000; })) return false;
    const auto original = timer->id();
    player.play();
    const bool unchanged = timer->id() == original;
    const auto remaining = timer->remainingTime();
    const bool expired = waitFor([&] { return !player.playRequested(); }, 17000);
    const auto deadline = elapsed.elapsed();
    qInfo() << "Play repeated at 3s, remaining ms" << remaining << "expired at ms" << deadline;
    bool ok = check(unchanged && expired && deadline >= 15000 && deadline < 17500 && !timer->isActive() &&
                    !player.playing() && player.playbackFailed() && !player.error().isEmpty() &&
                    !player.focusRequest() && player.entryId() == entry && player.index() == 2 &&
                    player.source() == url && player.queueSize() == 3, "Repeated Play postponed or lost the timeout");

    drip.stop();
    first->write(response.mid(sent));
    first->disconnectFromHost();
    ok &= check(waitFor([&] { return player.duration() > 0; }) &&
                !waitFor([&] { return player.playing() || player.position() > 0; }, 500) &&
                player.playbackFailed() && !player.playRequested(), "Late audio restarted a timed-out entry");
    player.play();
    const auto retry = player.focusRequest();
    ok &= check(retry && retry != request && !timer->isActive(), "Retry did not wait for fresh focus");
    ok &= check(player.property("playbackState").toString() == "Loading" && !player.playbackFailed(),
                "Pending focus on retry still reported failure");
    player.resolveAudioFocus(retry, true);
    auto *second = nextRequest();
    if (!check(second, "Retry did not reopen the source")) return false;
    const auto armed = timer->id();
    second->write(response);
    second->disconnectFromHost();
    ok &= check(waitFor([&] { return player.playing() && player.position() > 0; }) &&
                timer->isActive() && timer->id() != armed && player.entryId() == entry &&
                player.index() == 2 && player.error().isEmpty(), "Retry lost occurrence or did not refresh on progress");
    const auto previous = timer->id();
    bool mixedSources = false;
    const auto watch = QObject::connect(&player, &Player::stateChanged, [&] {
        if (player.source() == tone && player.effectiveSource() == url) mixedSources = true;
    });
    player.playAt(0);
    QObject::disconnect(watch);
    ok &= check(!mixedSources && player.effectiveSource() == tone,
                "New selection published the previous decoder source");
    ok &= check(timer->isActive() && timer->id() != previous && player.source() == tone,
                "A new source inherited the old deadline");
    player.stop();
    ok &= check(!timer->isActive(), "Stop left deadline armed");

    // LoadingMedia can hide a queued Play even when playing() is false.
    for (const bool interrupt : {false, true}) {
        player.playAt(2);
        const auto focus = player.focusRequest();
        player.resolveAudioFocus(focus, true);
        auto *pending = nextRequest();
        if (!check(pending && timer->isActive(), "Expected another loading request")) return false;
        if (interrupt) player.interruptAudioFocus(focus);
        else player.pause();
        pending->write(response);
        pending->disconnectFromHost();
        ok &= check(waitFor([&] { return player.duration() > 0; }) &&
                    !waitFor([&] { return player.playing() || player.position() > 0; }, 300) &&
                    !timer->isActive() && player.entryId() == entry &&
                    (interrupt ? player.interrupted() : player.paused()),
                    "Cancelled load played or kept its deadline");
        player.stop();
        player.playAt(0);
        player.stop();
    }
    return ok;
}

bool queueFailures(const QTemporaryDir &data, const QUrl &tone)
{
    const auto missing = QUrl::fromLocalFile(data.filePath("missing.wav"));
    const auto corrupt = QUrl::fromLocalFile(data.filePath("corrupt.wav"));
    QFile bad(corrupt.toLocalFile());
    if (!bad.open(QIODevice::WriteOnly) || bad.write("not audio") != 9) return false;
    bad.close();

    Player player;
    player.clearQueue();
    auto *model = player.queueModel();
    const auto marked = [&](int row) {
        return model->index(row, 0).data(TrackListModel::TrackDataRole).toMap()
            .value("playbackFailed").toBool();
    };
    const auto stoppedAt = [&](int row) {
        if (!waitFor([&] { return player.playbackFailed() && player.index() == row; })) return false;
        const int generation = player.entryGeneration();
        return !player.error().isEmpty() && !waitFor([&] {
            return player.playRequested() || player.playing() || player.index() != row ||
                   player.entryGeneration() != generation;
        }, 300);
    };

    player.enqueueMany({tone, corrupt, tone});
    player.setRepeat(1);
    player.play();
    if (!check(stoppedAt(1), "Automatic advance did not stop at the corrupt entry")) return false;
    bool ok = check(marked(1) && !marked(0) && !marked(2), "Corrupt entry not marked separately");
    player.next();
    ok &= check(player.index() == 2 && !player.playRequested() && marked(1),
                "Next after failure resumed automatically or lost the marker");
    player.play();
    ok &= check(waitFor([&] { return player.position() > 0; }) && marked(1),
                "Playing another row cleared the failure");
    player.stop();
    player.clearQueue();
    player.enqueueMany({missing, missing, corrupt});
    if (!player.savePlaylist("Repair")) return false;
    player.setRepeat(2);
    player.playAt(1);
    if (!check(stoppedAt(1), "Repeat One or all-invalid queue did not terminate")) return false;
    const auto failedId = player.entryId();
    ok &= check(marked(1) && !marked(0) && !marked(2), "Failure leaked across duplicate URLs");
    const int before = player.entryGeneration();
    player.playAt(1);
    ok &= check(stoppedAt(1) && player.entryGeneration() == before + 1 && marked(1),
                "Explicit retry did not reopen exactly once and remain marked");
    player.move(1, 0);
    ok &= check(player.entryId() == failedId && marked(0) && !marked(1),
                "Moving identical URLs detached the failure from its occurrence");
    if (!QFile::copy(tone.toLocalFile(), missing.toLocalFile())) return false;
    bool notified = false;
    QObject observer;
    QObject::connect(model, &QAbstractItemModel::dataChanged, &observer,
                     [&](const QModelIndex &start, const QModelIndex &end, const QList<int> &roles) {
        if (start.row() == 0 && end.row() == 0 && roles.contains(TrackListModel::TrackDataRole)
            && !marked(0)) notified = true;
    });
    player.playAt(0);
    ok &= check(waitFor([&] { return player.position() > 0; }) && player.error().isEmpty() &&
                notified && !marked(0) && player.entryId() == failedId && player.queueSize() == 3,
                "Repaired occurrence did not recover in place");
    player.stop();
    player.playAt(2);
    if (!check(stoppedAt(2) && marked(2), "Manual corrupt selection was not retained")) return false;
    player.remove(2);
    player.enqueue(corrupt);
    ok &= check(!marked(2) && player.playlistTracks("Repair").size() == 3 &&
                bad.open(QIODevice::ReadOnly) && bad.readAll() == "not audio",
                "Removal retained failure state or mutated the saved playlist or file");
    return ok;
}

bool transport(const QTemporaryDir &data, const QUrl &tone)
{
    QSettings settings;
    settings.setValue("position", 420);
    settings.sync();
    Player player;
    bool ok = check(waitFor([&] { return player.position() == 420; }) && !player.playing(),
                    "Restored offset lost while loading");
    const auto state = [&] { return player.property("playbackState").toString(); };
    ok &= check(state() == "Stopped" && player.property("effectiveSource").toUrl() == tone &&
                player.seekable(), "Restored state, source or seekability missing");
    QStringList states;
    const auto observer = QObject::connect(&player, &Player::stateChanged, [&] {
        if (states.isEmpty() || states.last() != state()) states.append(state());
    });
    auto db = QSqlDatabase::database("music-library");
    const QUrl media("content://media/external/audio/media/87");
    const QUrl document("content://documents/song%3A87");
    const QUrl unrelated("content://documents/other%3A87");
    QSqlQuery alias(db);
    ok &= check(alias.exec("INSERT INTO library_aliases(uri, identity) VALUES "
                           "('content://media/external/audio/media/87','87'),"
                           "('content://documents/song%3A87','87'),"
                           "('content://documents/other%3A87','88')") &&
                younglion::alternateSource(db, media, {media}) == document &&
                younglion::alternateSource(db, document, {document}) == media &&
                younglion::alternateSource(db, media, {media, document}).isEmpty() &&
                younglion::alternateSource(db, unrelated, {unrelated}).isEmpty(),
                "Missing, looping or unrelated Android provider fallback");
    player.play();
    ok &= check(waitFor([&] { return player.position() > 500; }), "No playback progress");
    ok &= check(states.contains("Buffering") && states.last() == "Playing",
                "Missing buffering or playing state notification");
    player.pause();
    ok &= check(state() == "Paused" && states.last() == "Paused", "Pause state missing");
    const auto position = player.position();
    player.play();
    ok &= check(waitFor([&] { return player.position() > position; }), "Resume stalled");
    player.stop();

    player.play();
    auto *watchdog = player.findChild<QTimer *>("playbackWatchdog");
    if (!watchdog || !watchdog->isActive()) return check(false, "Playback stall detection not armed");
    // Deliver the timer event deterministically, without waiting for a device stall.
    QMetaObject::invokeMethod(watchdog, "timeout");
    ok &= check(!player.playRequested() && !player.playing() && !player.error().isEmpty()
                && player.source() == tone, "Timeout lost the entry or kept playing");
    player.play();
    ok &= check(waitFor([&] { return player.position() > 0; }) && player.error().isEmpty(),
                "Explicit recovery after timeout failed");
    player.pause();
    ok &= check(!watchdog->isActive(), "Watchdog retained during pause");
    QMetaObject::invokeMethod(watchdog, "timeout");
    ok &= check(player.paused() && player.error().isEmpty(), "Stale timeout changed paused intent");
    player.stop();

    const auto missing = QUrl::fromLocalFile(data.filePath("retry.wav"));
    player.clearQueue();
    player.enqueue(missing);
    player.play();
    ok &= check(waitFor([&] { return !player.error().isEmpty(); }), "Missing source did not fail");
    ok &= check(state() == "Failed" && player.property("effectiveSource").toUrl() == missing,
                "Decoder error lost failed state or source");
    if (!QFile::copy(tone.toLocalFile(), missing.toLocalFile())) return false;
    player.play();
    ok &= check(waitFor([&] { return player.position() > 0; }) && player.error().isEmpty()
                && player.index() == 0 && player.queueSize() == 1, "Explicit retry failed");
    ok &= check(waitFor([&] { return !player.playRequested(); }) &&
                state() == "Ended" && states.last() == "Ended",
                "Natural end did not notify the terminal state");
    player.stop();
    ok &= check(state() == "Stopped" && states.last() == "Stopped", "Stop retained ended state");
    qInfo() << "Observed transport states" << states;
    QObject::disconnect(observer);

    player.clearQueue();
    player.enqueueMany({tone, tone, tone});
    player.play();
    ok &= check(waitFor([&] { return player.position() > 0; }), "Cold start stalled");
    player.pause();
    const int drag = player.entryGeneration();
    player.next();
    player.seekEntry(drag, 800);
    ok &= check(player.position() < 100, "Stale seek reached duplicate entry");
    ok &= check(state() == "Paused", "Stale seek changed paused state");
    player.seekEntry(player.entryGeneration(), 400);
    ok &= check(player.position() == 400, "Current entry rejected seek");
    ok &= check(player.index() == 1 && !player.playing(), "Next resumed a paused queue");
    player.previous();
    ok &= check(player.index() == 0 && !player.playing(), "Previous resumed a paused queue");
    player.play();
    ok &= check(waitFor([&] { return player.index() == 1 && player.playing(); }),
                "Automatic advance failed");
    player.setTransitionMode(1);
    player.setTransitionDuration(800);
    player.previous();
    player.next();
    ok &= check(waitFor([&] { return !player.transitioning(); }) && player.index() == 1,
                "Rapid reverse skip committed the wrong entry");
    player.stop();
    player.setTransitionMode(0);
    player.clearQueue();
    player.enqueue(tone);
    player.setRepeat(1);
    player.play();
    ok &= check(waitFor([&] { return player.position() >= 300; }), "Repeat fixture stalled");
    player.next();
    ok &= check(player.position() < 200 && player.playing(), "Single-item wrap did not restart");
    const int wrap = player.entryGeneration();
    ok &= check(waitFor([&] { return player.entryGeneration() != wrap; })
                && player.index() == 0 && player.playRequested(), "Repeat All did not wrap at end");
    player.enqueue(tone);
    player.setRepeat(2);
    const int repeat = player.entryGeneration();
    ok &= check(waitFor([&] { return player.entryGeneration() != repeat; })
                && player.index() == 0 && player.playRequested(), "Repeat One advanced at end");
    player.next();
    ok &= check(player.index() == 1 && !player.canGoNext(), "Repeat One blocked manual Next");
    player.stop();
    player.setRepeat(0);
    player.setTransitionDuration(500);
    for (int mode : {0, 1, 2, 3}) {
        player.clearQueue();
        player.setTransitionMode(mode);
        const auto absent = QUrl::fromLocalFile(data.filePath("absent.wav"));
        player.enqueueMany({tone, absent});
        qint64 last = 0;
        const auto watch = QObject::connect(&player, &Player::positionChanged, [&] {
            if (player.index() == 0) last = qMax(last, player.position());
        });
        player.play();
        ok &= check(waitFor([&] { return !player.error().isEmpty(); }) && last >= 900
                    && player.index() == 1, "Failed preload truncated the outgoing track");
        QObject::disconnect(watch);
        player.stop();
    }
    // Sequential fade splits its duration between the two decks. The first
    // half must finish at the outgoing end, not half a window before it.
    player.clearQueue();
    player.setTransitionMode(1);
    player.enqueueMany({tone, tone});
    qint64 outgoing = 0;
    const auto fadeWatch = QObject::connect(&player, &Player::positionChanged, [&] {
        if (player.index() == 0) outgoing = qMax(outgoing, player.position());
    });
    player.play();
    ok &= check(waitFor([&] { return player.index() == 1; }) && outgoing >= 900,
                "Sequential fade discarded the outgoing tail");
    QObject::disconnect(fadeWatch);
    player.stop();
    player.clearQueue();
    player.setTransitionMode(2);
    player.enqueue(tone);
    player.play();
    ok &= check(waitFor([&] { return player.position() >= 550; }), "Late append setup failed");
    player.enqueue(tone);
    ok &= check(waitFor([&] { return player.transitioning(); }, 350), "Late append missed blend");
    ok &= check(waitFor([&] { return player.index() == 1; }), "Late append failed to advance");
    const auto outputs = player.findChildren<QAudioOutput *>(QString(), Qt::FindDirectChildrenOnly);
    player.setTransitionMode(0);
    ok &= check(outputs.size() == 2 && outputs[0]->volume() < player.volume() * 0.5
                && outputs[1]->volume() < player.volume() * 0.5,
                "Cancelling overlap boosted the incoming deck immediately");
    ok &= check(waitFor([&] { return !player.playing(); }) && player.index() == 1,
                "Queue end restarted playback");
    player.previous();
    ok &= check(player.index() == 0 && !player.playing(), "Terminal Previous restarted playback");
    player.setTransitionMode(1);
    player.play();
    ok &= check(waitFor([&] { return player.position() > 0; }), "Manual fade setup failed");
    player.next();
    player.stop();
    ok &= check(!player.transitioning() && player.index() == 0 && !player.playing(),
                "Stop committed a speculative entry");
    player.enqueue(QUrl::fromLocalFile(data.filePath("unavailable.wav")));
    player.play();
    ok &= check(waitFor([&] { return player.position() > 0; }), "Fallback setup failed");
    player.next();
    player.next();
    ok &= check(waitFor([&] { return !player.error().isEmpty(); }), "Missing manual target did not fail");
    settings.sync();
    ok &= check(player.index() == 2 && settings.value("index").toInt() == 2,
                "Fallback selection not persisted");
    player.stop();
    ok &= check(state() == "Stopped", "Stop retained failed state");
    player.clearQueue();
    player.setTransitionMode(0);
    player.enqueueMany({tone, tone});
    player.requireAudioFocus();
    player.play();
    const auto cancelled = player.focusRequest();
    ok &= check(cancelled && !player.playing(), "Playback started before focus");
    player.stop();
    player.resolveAudioFocus(cancelled, true);
    ok &= check(!player.playing() && !player.focusRequest(), "Stopped request started late");
    player.play();
    const auto denied = player.focusRequest();
    player.resolveAudioFocus(denied, false);
    ok &= check(!player.playing() && !player.error().isEmpty(), "Focus denial not reported");
    player.play();
    const auto granted = player.focusRequest();
    player.resolveAudioFocus(denied, true);
    ok &= check(!player.playing() && granted != denied, "Stale focus grant accepted");
    ok &= check(state() == "Loading", "Stale focus changed pending state");
    player.resolveAudioFocus(granted, true);
    ok &= check(waitFor([&] { return player.position() > 0; }), "Focus grant did not start playback");
    player.interruptAudioFocus(granted);
    ok &= check(state() == "Paused", "Interrupted playback reported active state");
    ok &= check(!player.playing() && player.focusRequest() == granted && player.playRequested(),
                "Transient focus loss discarded pending intent or kept playing");
    player.resolveAudioFocus(granted, true);
    ok &= check(waitFor([&] { return player.playing(); }), "Transient gain did not recover");
    player.next();
    ok &= check(player.focusRequest() == granted && player.index() == 1, "Lost focus on skip");
    player.resolveAudioFocus(granted, false);
    player.previous();
    ok &= check(!player.playing() && !player.focusRequest(), "Focus loss resumed on skip");
    player.play();
    const auto transient = player.focusRequest();
    player.resolveAudioFocus(transient, true);
    player.interruptAudioFocus(transient);
    player.pause();
    player.resolveAudioFocus(transient, true);
    ok &= check(!player.playRequested() && !player.playing(), "Late gain undid explicit pause");
    return ok;
}
}

static bool watchedLibrary(const QTemporaryDir &data)
{
    Player player;
    const auto root = data.filePath("watch");
    const auto sub = root + "/album";
    if (!QDir().mkpath(sub) || !writeWave(sub + "/first.wav")) return false;
    int imports = 0;
    QObject::connect(&player, &Player::libraryScanFinished, [&imports](bool ok) {
        if (ok) ++imports;
    });
    if (!QMetaObject::invokeMethod(&player, "watchFolder", Q_ARG(QUrl, QUrl::fromLocalFile(root))))
        return false;
    if (!waitFor([&] { return imports == 1 && player.libraryCount() == 1; })) return false;
    for (int i = 0; i < 10; ++i)
        if (!writeWave(sub + QString("/track-%1.wav").arg(i))) return false;
    if (!waitFor([&] { return player.libraryCount() == 11; })) return false;
    if (!QFile::remove(sub + "/first.wav")) return false;
    if (!waitFor([&] { return player.libraryCount() == 10; })) return false;
    if (!QMetaObject::invokeMethod(&player, "watchFolder", Q_ARG(QUrl, QUrl()))) return false;
    if (!writeWave(sub + "/ignored.wav")) return false;
    waitFor([] { return false; }, 750);
    return check(imports == 3 && player.libraryCount() == 10 && player.queueSize() == 2,
                 "Watcher failed to coalesce, stop, or isolate the queue");
}

static bool folderLinkPlaylists(const QTemporaryDir &data)
{
    Player player;
    const auto emptyDir = data.filePath("empty-live");
    const auto linkedDir = data.filePath("linked-live");
    const auto linkedSub = linkedDir + "/sub";
    const auto flatDir = data.filePath("flat-live");
    const auto flatSub = flatDir + "/sub";
    const auto snapDir = data.filePath("snapshot");
    if (!QDir().mkpath(emptyDir) || !QDir().mkpath(linkedSub) || !QDir().mkpath(flatSub) || !QDir().mkpath(snapDir))
        return false;
    if (!writeWave(linkedDir + "/one.wav") || !writeWave(flatDir + "/a.wav") || !writeWave(snapDir + "/s1.wav"))
        return false;

    bool ok = true;
    // Snapshot rejects empty folders; live link accepts an empty folder.
    ok &= check(player.createFolderPlaylist("Empty snap", QUrl::fromLocalFile(emptyDir), true, false).isEmpty(),
                "Snapshot folder playlist unexpectedly allowed empty folder");
    ok &= check(player.createFolderPlaylist("Empty live", QUrl::fromLocalFile(emptyDir), true, true) == "Empty live",
                "Live folder playlist rejected empty folder");
    ok &= check(player.isFolderLinkedPlaylist("Empty live"),
                "Empty live playlist not marked folder-linked");
    ok &= check(player.playlistLinkedFolder("Empty live") == QFileInfo(emptyDir).canonicalFilePath(),
                "Empty live linked folder path mismatch");
    if (!writeWave(emptyDir + "/arrived.wav")) return false;
    ok &= check(waitFor([&] { return player.playlistTracks("Empty live").size() == 1; }, 4000),
                "New file in initially empty live folder was not added");

    // Snapshot ignores later additions.
    ok &= check(player.createFolderPlaylist("Snap", QUrl::fromLocalFile(snapDir), true, false) == "Snap",
                "Snapshot folder playlist creation failed");
    ok &= check(!player.isFolderLinkedPlaylist("Snap"), "Snapshot playlist marked folder-linked");
    if (!writeWave(snapDir + "/s2.wav")) return false;
    waitFor([] { return false; }, 750);
    ok &= check(player.playlistTracks("Snap").size() == 1, "Snapshot playlist reacted to new file");

    // Recursive live link detects root and new subdirectory files, keeps queue synced.
    ok &= check(player.createFolderPlaylist("Live Rec", QUrl::fromLocalFile(linkedDir), true, true) == "Live Rec",
                "Recursive live folder playlist creation failed");
    ok &= check(player.loadPlaylist("Live Rec", false) && player.queueSize() == 1 && player.index() == 0,
                "Loading live folder playlist failed");
    const auto activeUrl = player.source();
    if (!writeWave(linkedDir + "/two.wav")) return false;
    ok &= check(waitFor([&] {
        return player.playlistTracks("Live Rec").size() == 2 && player.queueSize() == 2;
    }, 4000), "New root file did not update live playlist and linked queue group");
    ok &= check(player.source() == activeUrl && player.index() == 0,
                "Auto-adding file disturbed active queue selection");

    const auto newSub = linkedDir + "/fresh";
    if (!QDir().mkpath(newSub) || !writeWave(newSub + "/three.wav")) return false;
    ok &= check(waitFor([&] {
        return player.playlistTracks("Live Rec").size() == 3 && player.queueSize() == 3;
    }, 4000), "New file inside newly created subdirectory was not added");

    // Manual removal from the playlist must NOT be re-added when another file arrives.
    ok &= check(player.removePlaylistTrack("Live Rec", 0) && player.playlistTracks("Live Rec").size() == 2,
                "Manual removal from live folder playlist failed");
    if (!writeWave(linkedDir + "/four.wav")) return false;
    ok &= check(waitFor([&] { return player.playlistTracks("Live Rec").size() == 3; }, 4000),
                "New file after manual removal was not added");
    bool removedStillAbsent = true;
    const auto oneUrl = QUrl::fromLocalFile(QFileInfo(linkedDir + "/one.wav").canonicalFilePath());
    for (const auto &row : player.playlistTracks("Live Rec"))
        if (row.toMap().value("url").toUrl() == oneUrl) removedStillAbsent = false;
    ok &= check(removedStillAbsent, "Manually removed track was re-added by folder sync");

    // Non-recursive live link ignores subdirectory files.
    ok &= check(player.createFolderPlaylist("Live Flat", QUrl::fromLocalFile(flatDir), false, true) == "Live Flat",
                "Non-recursive live folder playlist creation failed");
    if (!writeWave(flatSub + "/nested.wav")) return false;
    waitFor([] { return false; }, 750);
    ok &= check(player.playlistTracks("Live Flat").size() == 1,
                "Non-recursive live folder playlist included nested file");
    if (!writeWave(flatDir + "/b.wav")) return false;
    ok &= check(waitFor([&] { return player.playlistTracks("Live Flat").size() == 2; }, 4000),
                "Non-recursive live folder playlist missed top-level file");

    // Rename preserves link; unlink retains tracks and stops watching.
    ok &= check(player.renamePlaylist("Live Flat", "Flat Renamed") && player.isFolderLinkedPlaylist("Flat Renamed"),
                "Rename lost folder link");
    ok &= check(player.unlinkFolderPlaylist("Flat Renamed") && !player.isFolderLinkedPlaylist("Flat Renamed"),
                "Unlink folder failed");
    if (!writeWave(flatDir + "/c.wav")) return false;
    waitFor([] { return false; }, 750);
    ok &= check(player.playlistTracks("Flat Renamed").size() == 2,
                "Unlinked playlist continued watching folder");

    // Delete removes linked playlist cleanly without deleting audio files.
    ok &= check(player.removePlaylist("Empty live") && QFileInfo::exists(emptyDir + "/arrived.wav"),
                "Deleting linked playlist failed or deleted source audio");

    // Verify cold restart detects a file added while the app is closed.
    player.save();
    const int reopen = QProcess::execute(QCoreApplication::applicationFilePath(),
        {"--reopen-folder-link", QCoreApplication::applicationName(), data.path(), "Live Rec", "4", linkedDir + "/five.wav"});
    ok &= check(reopen == 0, "Cold restart did not detect file added to linked folder");
    return ok;
}

static bool lockedTransport(const QUrl &later)
{
    Player player;
    if (!waitFor([&] { return player.duration() > 0; })) return false;
    auto db = QSqlDatabase::addDatabase("QSQLITE", "test-writer");
    db.setDatabaseName(QSqlDatabase::database("music-library").databaseName());
    if (!db.open()) return false;
    QSqlQuery writer(db);
    if (!writer.exec("BEGIN IMMEDIATE")) return false;
    QElapsedTimer elapsed;
    elapsed.start();
    player.play();
    player.pause();
    player.next();
    player.play();
    const auto time = elapsed.elapsed();
    if (!writer.exec("ROLLBACK")) return false;
    qInfo() << "Transport under SQLite lock, ms" << time;
    bool ok = check(time < 500 && player.index() == 1, "SQLite writer blocked transport");
    ok &= check(waitFor([&] { return player.trackMetadata(later).value("duration").toLongLong() > 0; }),
                "Latest metadata absent after writer released lock");
    player.stop();
    return ok;
}

static bool navigation(const QTemporaryDir &data)
{
    const auto tone = QUrl::fromLocalFile(data.filePath("navigation.wav"));
    if (!writeWave(tone.toLocalFile(), 2)) return false;
    const auto session = std::make_unique<Player>();
    auto &player = *session;
    player.setVisualizationActive(true);
    const auto progressing = [&] {
        return player.playing() && player.position() > 100 && player.scopeRms() > 0;
    };
    player.setTransitionMode(1);
    player.setTransitionDuration(1000);
    player.setRepeat(1);
    player.enqueueMany({tone, tone});
    player.playAt(1);
    const auto last = player.entryId();
    const int generation = player.entryGeneration();
    if (!check(waitFor([&] { return player.transitioning() && progressing(); }),
               "Repeat All did not prepare a wrap")) return false;
    player.enqueue(tone);
    if (!check(waitFor([&] { return player.entryId() != last && progressing(); }) &&
               player.index() == 2 && player.entryGeneration() == generation + 1,
               "Sequential repeat skipped the newly appended occurrence")) return false;

    // An explicit wrap remains the user's choice even when a new row arrives.
    player.next();
    if (!check(player.transitioning(), "No pending manual wrap")) return false;
    player.enqueue(tone);
    if (!check(waitFor([&] { return player.index() == 0 && progressing(); }),
               "Append redirected an explicit Next")) return false;
    player.stop();
    bool ok = true;
    for (bool shuffled : {false, true}) {
        player.clearQueue();
        player.setShuffle(shuffled);
        player.setRepeat(0);
        player.enqueueMany({tone, tone});
        const auto first = player.entryId();
        player.playAt(1);
        if (!check(waitFor(progressing), "Previous setup did not advance")) return false;
        const auto second = player.entryId();
        const int drag = player.entryGeneration();
        player.previous();
        if (!check(player.transitioning() && player.canGoNext(), "No pending Previous to reverse")) return false;
        player.next();
        ok &= check(!player.transitioning() && player.entryId() == second &&
                    player.entryGeneration() == drag && player.position() > 0,
                    "Reversing Previous changed the outgoing entry");
        player.previous();
        ok &= check(!player.canGoPrevious(), "Advertised Previous beyond the first pending turn");
        player.previous();
        ok &= check(player.transitioning(), "Repeated Previous cancelled the pending return");
        if (!player.transitioning()) continue;
        if (!check(waitFor([&] { return player.entryId() == first && progressing(); }),
                   "Repeated Previous missed the first entry")) return false;
        player.pause();
        player.seekEntry(drag, 1800);
        ok &= check(player.entryGeneration() == drag + 1 && player.position() < 1500 &&
                    player.paused(), "Stale seek crossed a duplicate handoff");
        player.next();
        ok &= check(player.entryId() == second && player.paused(), "Paused Next lost the return visit");
    }
    player.stop();
    player.clearQueue();
    player.setShuffle(false);
    player.setTransitionMode(0);
    const auto longer = QUrl::fromLocalFile(data.filePath("boundary.wav"));
    if (!writeWave(longer.toLocalFile(), 4)) return false;
    for (int repeat : {0, 1, 2}) {
        player.setRepeat(repeat);
        player.next();
        player.previous();
        player.seek(100);
        ok &= check(!player.canGoNext() && !player.canGoPrevious() && player.index() == -1 &&
                    !player.playRequested(), "Empty queue accepted navigation");
        player.enqueue(longer);
        if (!waitFor([&] { return player.seekable(); })) return false;
        player.seek(500);
        const int before = player.entryGeneration();
        ok &= check(player.canGoNext() == (repeat == 1), "Unexpected single-item Next capability");
        player.next();
        ok &= check(player.position() == (repeat == 1 ? 0 : 500) &&
                    player.entryGeneration() == before + (repeat == 1) && !player.playRequested(),
                    "Single-item Next disagreed with its capability");
        player.clearQueue();
    }

    player.enqueueMany({longer, longer});
    player.playAt(1);
    if (!waitFor(progressing)) return false;
    player.pause();
    for (int ms : {2999, 3000, 3001}) {
        if (!player.index()) player.next();
        player.seek(ms);
        if (!check(player.position() == ms, "Boundary seek missed requested position")) return false;
        player.previous();
        ok &= check(player.index() == (ms > 3000 ? 1 : 0) && player.position() == 0 &&
                    player.paused() && !player.playing(), "Previous broke the three-second boundary");
    }
    player.setRepeat(0);
    player.play();
    if (!check(waitFor([&] { return player.playbackState() == Player::PlaybackState::Ended; }, 7000),
               "Long duplicate did not reach natural end")) return false;
    player.previous();
    ok &= check(player.index() == 0 && !player.playRequested() && !player.playing(),
                "Previous restarted a long terminal track");
    return ok;
}

static bool emptyCheckpoint()
{
    QSettings settings;
    return settings.value("queue").toStringList().isEmpty() &&
           settings.value("queueGroups").toList().isEmpty() &&
           settings.value("index", 0).toInt() == -1 &&
           settings.value("position", -1).toLongLong() == 0;
}

static bool queueClear(const QTemporaryDir &data)
{
    // A filtered restore can leave a saved queue behind an empty view.
    QSettings settings;
    settings.setValue("queue", QStringList{"https://"});
    settings.setValue("queueGroups", QVariantList{QVariantMap{{"count", 1}, {"playlist", "Old"}}});
    settings.setValue("index", 0);
    settings.setValue("position", 850);
    settings.sync();
    // Keep analysis buffers off the Windows test stack, including in the restart branch.
    const auto session = std::make_unique<Player>();
    auto &player = *session;
    if (!check(player.queueSize() == 0, "Unsupported entry unexpectedly restored")) return false;
    int changes = 0;
    QObject observer;
    QObject::connect(&player, &Player::queueChanged, &observer, [&] { ++changes; });
    player.clearQueue();
    bool ok = check(emptyCheckpoint() && !changes, "Filtered queue survived an explicit clear");

    const auto tone = QUrl::fromLocalFile(data.filePath("clear.wav"));
    if (!writeWave(tone.toLocalFile(), 2) || !player.addLibraryTracks({tone}) ||
        !player.createPlaylist("Saved") || !player.addToPlaylist("Saved", {tone, tone}) ||
        !player.appendPlaylist("Saved") || !player.createPlaylist("Empty") ||
        !player.appendPlaylist("Empty")) return false;
    player.requireAudioFocus();
    player.play();
    const auto request = player.focusRequest();
    if (!check(request && !player.playing(), "Expected a pending focus request")) return false;
    changes = 0;
    player.clearQueue();
    player.clearQueue();
    player.resolveAudioFocus(request, true);
    if (!check(changes == 1 && emptyCheckpoint() && player.queueGroups().isEmpty() &&
               player.queueModel()->rowCount() == 0 && !player.focusRequest() &&
               !player.playing() && !player.playRequested(), "Clear retained pending playback")) return false;
    if (!player.addToPlaylist("Empty", {tone}) || player.queueSize()) return false;
    if (!check(player.libraryCount() == 1 && player.playlistTracks("Saved").size() == 2 &&
               QFileInfo::exists(tone.toLocalFile()), "Clear modified the collection")) return false;
    if (QProcess::execute(QCoreApplication::applicationFilePath(),
                          {"--reopen-cleared", QCoreApplication::applicationName(), data.path()}) != 0)
        return false;

    // An old media control may arrive after the last queue notification.
    player.pause();
    player.enqueue(tone);
    ok &= check(player.playbackState() == Player::PlaybackState::Stopped,
                "Late Pause leaked into a fresh queue");

    player.setVisualizationActive(true);
    player.setVolume(0.375);
    player.setShuffle(true);
    player.setRepeat(1);
    player.setTransitionDuration(800);
    const auto idle = [&] {
        return !player.playRequested() && !player.focusRequest() && !player.playing() &&
               !player.transitioning() && player.playbackState() == Player::PlaybackState::Stopped &&
               player.queueSize() == 0 && player.queueGroups().isEmpty() && player.index() == -1 &&
               !player.entryId() && player.source().isEmpty() && player.effectiveSource().isEmpty() &&
               !player.canGoNext() && !player.canGoPrevious() && !player.position() && !player.duration() &&
               player.scopeRms() == 0;
    };
    for (bool automatic : {false, true}) {
        if (automatic) player.enqueue(tone);
        player.enqueue(tone);
        player.setTransitionMode(automatic ? 2 : 1);
        player.play();
        const auto focus = player.focusRequest();
        player.resolveAudioFocus(focus, true);
        if (!check(waitFor([&] { return player.position() > 100 && player.scopeRms() > 0; }),
                   "Playback after clear did not advance")) return false;
        if (automatic) {
            if (!check(waitFor([&] { return player.transitioning() && player.index() == 1; }),
                       "No automatic overlap to clear")) return false;
        } else {
            player.next();
            if (!check(player.transitioning() && player.index() == 0, "No manual fade to clear")) return false;
        }
        const int generation = player.entryGeneration();
        qInfo() << "Clearing transition, automatic" << automatic << "entry" << player.entryId()
                << "generation" << generation << "position" << player.position();
        player.clearQueue();
        player.resolveAudioFocus(focus, true);
        player.seekEntry(generation, 1000);
        player.next();
        player.play();
        if (!check(emptyCheckpoint() && !waitFor([&] { return !idle(); }, 1000),
                   "Cleared transition retained or revived playback")) return false;
    }
    player.enqueue(tone);
    player.play();
    player.resolveAudioFocus(player.focusRequest(), true);
    if (!check(waitFor([&] { return player.position() > 100 && player.scopeRms() > 0; }),
               "Playback did not recover after clearing the overlap")) return false;
    player.pause();
    player.clearQueue();
    ok &= check(idle() && emptyCheckpoint() && player.shuffle() && player.repeat() == 1 &&
                player.volume() == 0.375 && player.transitionMode() == 2 &&
                player.playlistTracks("Saved").size() == 2 && player.libraryCount() == 1,
                "Paused clear changed settings or collection");
    return ok;
}

// Hold the first disk write while the owner processes another burst. The
// custom backend also detects serialization on the application thread.
static bool slowCheckpoint(const QTemporaryDir &data)
{
    static QSemaphore started, resume;
    static std::atomic_int writes = 0, rows = 0;
    static std::atomic_bool blocked = false;
    const auto format = QSettings::registerFormat("checkpoint",
        [](QIODevice &device, QSettings::SettingsMap &values) {
            QDataStream in(&device);
            in >> values;
            return in.status() == QDataStream::Ok;
        },
        [](QIODevice &device, const QSettings::SettingsMap &values) {
            const int count = int(values.value("queue").toStringList().size());
            if (count >= 12000) {
                if (QThread::currentThread() == qApp->thread()) blocked = true;
                if (writes++ == 0) {
                    started.release();
                    if (!resume.tryAcquire(1, 5000)) blocked = true;
                }
                rows = count;
            }
            QDataStream out(&device);
            out << values;
            return out.status() == QDataStream::Ok;
        });
    QSettings::setDefaultFormat(format);
    QSettings::setPath(format, QSettings::UserScope, data.path());
    const auto tone = QUrl::fromLocalFile(data.filePath("slow.wav"));
    if (!writeWave(tone.toLocalFile())) return false;
    const auto session = std::make_unique<Player>();
    auto &player = *session;
    // A slow library scan must not starve the checkpoint at shutdown.
    static QSemaphore scan;
    auto *pool = QThreadPool::globalInstance();
    const int limit = pool->maxThreadCount();
    pool->setMaxThreadCount(1);
    pool->start([] { scan.tryAcquire(1, 8000); });
    player.enqueueMany(QVariantList(12000, tone));
    const bool writing = waitFor([] { return started.tryAcquire(); });
    scan.release();
    pool->setMaxThreadCount(limit);
    if (!writing) {
        resume.release();
        return check(false, "Unrelated pool job starved queue persistence");
    }
    for (int i = 0; i < 8; ++i) player.enqueue(tone);
    resume.release();
    if (!check(waitFor([] { return rows == 12008; }) && writes == 2 && !blocked,
               "Slow save stalled the UI or failed to coalesce edits")) return false;
    player.clearQueue();
    return check(emptyCheckpoint() && writes == 2, "Older write overtook clear");
}

// Use QSettings' real atomic file replacement. Terminate the writer after a
// partial device write, before it returns to QSettings to commit the file.
static bool crashCheckpoint(const QTemporaryDir &data, const QStringList &args)
{
    static bool interrupt = false;
    const auto format = QSettings::registerFormat("recovery",
        [](QIODevice &device, QSettings::SettingsMap &values) {
            QDataStream in(&device);
            in >> values;
            return in.status() == QDataStream::Ok;
        },
        [](QIODevice &device, const QSettings::SettingsMap &values) {
            if (interrupt) {
                if (device.write("partial", 7) == 7) std::_Exit(23);
                return false;
            }
            QDataStream out(&device);
            out << values;
            return out.status() == QDataStream::Ok;
        });
    const QString phase = args.value(2);
    const auto root = phase.isEmpty() ? data.path() : args.at(4);
    if (!phase.isEmpty()) QCoreApplication::setApplicationName(args.at(3));
    QSettings::setDefaultFormat(format);
    QSettings::setPath(format, QSettings::UserScope, root);
    const auto tone = QUrl::fromLocalFile(QDir(root).filePath("committed.wav"));
    if (phase.isEmpty()) {
        if (!writeWave(tone.toLocalFile(), 4)) return false;
        for (const auto &step : {QString("write"), QString("interrupt"), QString("read")}) {
            const int result = QProcess::execute(QCoreApplication::applicationFilePath(),
                {"--crash-checkpoint", step, QCoreApplication::applicationName(), root});
            if (!check(result == (step == "interrupt" ? 23 : 0), "Unexpected checkpoint child exit"))
                return false;
        }
        return true;
    }
    const auto player = std::make_unique<Player>();
    if (phase == "write") {
        player->enqueueMany({tone, tone});
        player->next();
        if (!waitFor([&] { return player->seekable(); })) return false;
        player->seek(1200);
        player->save();
        QSettings settings;
        settings.sync();
        return settings.status() == QSettings::NoError;
    }
    if (phase == "interrupt") {
        interrupt = true;
        player->clearQueue();
        return false;
    }
    return check(player->queueSize() == 2 && player->source() == tone && player->index() == 1 &&
                 waitFor([&] { return player->position() == 1200; }) &&
                 !player->playRequested() && !player->playing(), "Interrupted save lost committed state");
}

static bool deckReuse(const QTemporaryDir &data, int mode)
{
    const auto tone = QUrl::fromLocalFile(data.filePath("reuse.wav"));
    if (!writeWave(tone.toLocalFile(), 6)) return false;
    const auto session = std::make_unique<Player>();
    auto &player = *session;
    player.setTransitionDuration(600);
    player.setTransitionMode(mode);
    player.setAutoTransitions(false);
    enum Command { NoneIssued, Pause, Resume, Stop, Seek, Stay, Select, Move, Remove, Clear };
    bool ok = true;
    for (Command command : {NoneIssued, Pause, Resume, Stop, Seek, Stay, Select, Move, Remove, Clear}) {
        player.clearQueue();
        player.enqueueMany({tone, tone, tone, tone});
        player.next();
        player.next();
        const auto target = player.entryId();
        player.playAt(0);
        if (!waitFor([&] { return player.seekable() && player.position() > 100; })) return false;
        const auto first = player.entryId();
        const auto generation = player.entryGeneration();
        player.next();
        if (!check(player.transitioning() && player.index() == 0, "First skip was not pending")) return false;
        bool retired = false;
        QObject observer;
        QObject::connect(&player, &Player::transitionSettingsChanged, &observer, [&] {
            if (retired || player.transitioning()) return;
            retired = true;
            switch (command) {
            case NoneIssued: break;
            case Pause: player.pause(); break;
            case Stop: player.stop(); break;
            case Seek: player.seekEntry(generation, 1500); break;
            case Resume: player.pause(); player.play(); break;
            case Stay: player.playAt(0); break;
            case Select: player.playAt(3); break;
            case Move: player.move(2, 1); break;
            case Remove: player.remove(2); break;
            case Clear: player.clearQueue(); break;
            }
        });
        // Both requests run before the event loop can deliver incoming PCM.
        player.next();
        if (!check(retired, "Second skip did not retire the first preparation")) return false;
        if (command == NoneIssued || command == Move || command == Select) {
            const int row = command == Move ? 1 : command == Select ? 3 : 2;
            ok &= check(waitFor([&] { return !player.transitioning() && player.position() > 100; }) &&
                        player.playRequested() && player.playing() && player.index() == row &&
                        (player.entryId() == target) == (command != Select) &&
                        player.entryGeneration() == generation + 1, "Replacement selected the wrong occurrence");
        } else {
            const bool active = command == Resume || command == Seek || command == Stay || command == Remove;
            const auto offset = player.position();
            ok &= check(!waitFor([&] {
                return player.transitioning() || player.playRequested() != active || player.playing() != active;
            }, 700), "Superseded skip started another deck");
            ok &= check(command == Clear ? player.queueSize() == 0 && !player.entryId()
                : player.entryId() == first && player.entryGeneration() == generation &&
                  player.paused() == (command == Pause) &&
                  (active ? player.position() > offset : player.position() == offset) &&
                  (command != Seek || player.position() > 1500), "Lost command during deck reuse");
        }
        qInfo() << "reuse" << mode << int(command) << player.index() << player.entryId()
                << generation << player.entryGeneration() << player.position() << player.playbackState();
    }
    return ok;
}

static bool overlapEnd(const QTemporaryDir &data, int mode)
{
    const auto longTrack = QUrl::fromLocalFile(data.filePath("long.wav"));
    const auto shortTrack = QUrl::fromLocalFile(data.filePath("short.wav"));
    if (!writeWave(longTrack.toLocalFile(), 6) || !writeWave(shortTrack.toLocalFile(), 1.6)) return false;
    const auto session = std::make_unique<Player>();
    auto &player = *session;
    player.setTransitionDuration(3600);
    player.setAutoTransitions(false);
    enum Command { Natural, Next, Select, Pause, Replay, Resume, Seek };
    bool ok = true;
    player.setTransitionMode(mode);
    for (auto command : {Natural, Next, Select, Pause, Replay, Resume, Seek}) {
        player.clearQueue();
        player.setPreferredPlaybackRate(0.5);
        player.enqueueMany({longTrack, shortTrack, longTrack, longTrack});
        player.play();
        if (!waitFor([&] { return player.seekable() && player.position() > 100; })) return false;
        const auto generation = player.entryGeneration();
        const auto first = player.entryId();
        player.next();
        if (!check(waitFor([&] { return player.index() == 1 && player.transitioning(); }),
                   "Missing overlap with short track")) return false;
        const auto incoming = player.entryId();
        bool retired = false;
        quint64 chosen = 0;
        QObject observer;
        QObject::connect(&player, &Player::transitionSettingsChanged, &observer, [&] {
            if (retired || player.transitioning()) return;
            retired = true;
            qInfo() << "retired" << mode << int(command) << player.index() << player.position()
                    << player.duration() << player.playing();
            ok &= check(player.entryId() == incoming && player.entryGeneration() == generation + 1 &&
                        !player.playing() && player.position() == player.duration(), "Expected early natural end");
            if (command == Next) player.next();
            if (command == Select) player.playAt(0);
            if (command == Pause) player.pause();
            if (command == Replay) player.playAt(player.index());
            if (command == Seek) player.seekEntry(generation + 1, 400);
            if (command == Resume) {
                player.pause();
                player.play();
            }
            chosen = player.entryId();
        });
        // Speed up the short track so its natural end retires the transition.
        player.setPreferredPlaybackRate(2);
        if (!check(waitFor([&] { return retired; }), "Overlap never retired")) return false;
        if (command == Pause) {
            ok &= check(!waitFor([&] { return player.playRequested() || player.playing(); }, 300)
                        && player.paused() && player.entryId() == incoming &&
                        player.entryGeneration() == generation + 1, "End ignored Pause");
        } else if (command == Replay || command == Resume || command == Seek) {
            const auto start = command == Seek ? 400 : 0;
            ok &= check(waitFor([&] { return player.playing() && player.position() > start + 100; }) &&
                        player.playRequested() && player.entryId() == incoming &&
                        player.entryGeneration() == generation + 1 && !player.transitioning() &&
                        player.position() < player.duration(), "End overrode replay of the incoming entry");
        } else {
            ok &= check(waitFor([&] { return player.playing() && player.position() > 100; }) &&
                        player.index() == (command == Select ? 0 : 2) &&
                        player.entryGeneration() == generation + 2 && !player.transitioning() &&
                        (command == Natural || player.entryId() == chosen) &&
                        (command == Select ? player.entryId() == first : player.entryId() != first),
                        "End overrode navigation or advanced twice");
        }
        qInfo() << "result" << player.index() << chosen << player.entryId() << generation
                << player.entryGeneration() << player.position() << player.playbackState();
    }
    return ok;
}

static bool handoffCommands(const QTemporaryDir &data)
{
    const auto first = QUrl::fromLocalFile(data.filePath("first.wav"));
    const auto missing = QUrl::fromLocalFile(data.filePath("missing.wav"));
    const auto last = QUrl::fromLocalFile(data.filePath("last.wav"));
    if (!writeWave(first.toLocalFile(), 5) || !writeWave(last.toLocalFile(), 4)) return false;
    const auto session = std::make_unique<Player>();
    auto &player = *session;
    player.setTransitionDuration(800);
    enum Command { Pause, Stop, Select, Clear, Seek, ReselectNext, ReselectDirect, Move, MoveLate, Remove };
    bool ok = true;
    for (int mode : {1, 2, 3}) {
        player.setTransitionMode(mode);
        for (auto command : {Pause, Stop, Select, Clear, Seek, ReselectNext, ReselectDirect,
                             Move, MoveLate, Remove}) {
            player.clearQueue();
            player.setAutoTransitions(false);
            quint64 target = 0;
            if (command == ReselectDirect) player.enqueueMany({first, last, missing});
            else if (command == Move || command == MoveLate || command == Remove) {
                player.enqueueMany({first, missing, last, missing});
                player.next();
                target = player.entryId();
            } else player.enqueueMany({first, missing, last});
            if (target) player.playAt(0);
            else player.play();
            if (!waitFor([&] { return player.seekable() && player.position() > 100; })) return false;
            const auto id = player.entryId();
            const auto generation = player.entryGeneration();
            qint64 reselectedAt = -1;
            bool pending = false, issued = false, restarted = false;
            QObject observer;
            // A controller consumes the transition notification synchronously,
            // while the decoder's deferred error handler is still on the stack.
            const auto signal = command == Stop || command == Clear || command == ReselectDirect || command == MoveLate
                ? &Player::stateChanged : &Player::transitionSettingsChanged;
            QObject::connect(&player, signal, &observer, [&] {
                if (issued) return;
                if (player.transitioning()) pending = true;
                else if (pending) {
                    issued = true;
                    switch (command) {
                    case Pause: player.pause(); break;
                    case Stop: player.stop(); break;
                    case Select: player.playAt(2); break;
                    case Clear: player.clearQueue(); break;
                    case Seek: player.seekEntry(generation, 1500); break;
                    case Move:
                    case MoveLate: player.move(1, 3); break;
                    case Remove: player.remove(1); break;
                    case ReselectNext:
                    case ReselectDirect:
                        reselectedAt = player.position();
                        qInfo() << "Reselect" << id << "at" << reselectedAt;
                        player.playAt(player.index());
                        break;
                    }
                }
            });
            QObject::connect(&player, &Player::stateChanged, &observer, [&] {
                if (issued && (command == Pause || command == Stop || command == Clear) &&
                    (player.playRequested() || player.playing()))
                    restarted = true;
            });
            if (command == MoveLate) {
                player.seekEntry(generation, 4300);
                player.setAutoTransitions(true);
            }
            if (command == ReselectDirect) player.playAt(2);
            else player.next();
            if (!check(waitFor([&] { return issued; }), "Missing deferred handoff failure")) return false;
            if (command == Select) {
                ok &= check(waitFor([&] {
                    return player.playbackFailed() || (!player.transitioning() && player.position() > 100);
                }) && player.playing() && player.source() == last && player.index() == 2 &&
                       player.entryGeneration() == generation + 1 && player.error().isEmpty(),
                       "Deferred failure replaced the newer selection");
            } else if (command == Move || command == MoveLate) {
                ok &= check(waitFor([&] { return player.playbackFailed() || player.entryId() != target; }, 1000) &&
                           player.playbackFailed() && player.entryId() == target && player.index() == 3 &&
                           player.entryGeneration() == generation + 1 && !player.playRequested() &&
                           !player.transitioning(), "Deferred failure lost the moved occurrence");
            } else if (command == Remove) {
                ok &= check(waitFor([&] { return player.position() > 400; }) && player.queueSize() == 3 &&
                           player.playing() && player.entryId() == id && player.entryGeneration() == generation &&
                           !player.transitioning(), "Deferred failure selected a substitute for a removed entry");
            } else if (command == ReselectNext || command == ReselectDirect) {
                ok &= check(waitFor([&] {
                    return player.entryId() != id || player.position() > reselectedAt + 300;
                }) && player.entryId() == id && player.entryGeneration() == generation &&
                       player.playRequested() && player.playing() && !player.transitioning() &&
                       player.error().isEmpty(), "Deferred failure replaced the reselected occurrence");
            } else if (command == Seek) {
                ok &= check(waitFor([&] { return player.position() > 1600; }) && player.playing() &&
                           player.entryId() == id && player.entryGeneration() == generation &&
                           !player.transitioning(), "Deferred failure discarded the outgoing seek");
            } else {
                const bool quiet = !waitFor([&] { return restarted || player.playRequested() || player.playing(); }, 300);
                ok &= check(quiet && !player.transitioning() && !player.playbackFailed() &&
                       (command == Clear ? player.queueSize() == 0 && player.index() == -1 && !player.entryId()
                                         : player.entryId() == id && player.entryGeneration() == generation &&
                                           player.paused() == (command == Pause)),
                       "Deferred failure overrode a transport command");
            }
            qInfo() << "mode" << mode << "command" << int(command) << "row" << player.index()
                    << "generation" << generation << player.entryGeneration() << player.playbackState()
                    << "position" << player.position();
        }
    }
    return ok;
}

static bool preloadFailure(const QTemporaryDir &data, const QString &ffmpeg, int mode)
{
    const auto local = [&](const char *name) { return QUrl::fromLocalFile(data.filePath(name)); };
    const auto first = local("first.mp3");
    const auto last = local("last.wav");
    const auto corrupt = local("corrupt.mp3");
    const auto video = local("video.m4a");
    if (QProcess::execute(ffmpeg, {"-loglevel", "error", "-f", "lavfi", "-i",
            "sine=frequency=440:duration=1.8", "-ar", "44100", "-ac", "2", first.toLocalFile()}) ||
        QProcess::execute(ffmpeg, {"-loglevel", "error", "-f", "lavfi", "-i",
            "color=size=32x32:duration=2", "-c:v", "mpeg4", "-f", "mp4", video.toLocalFile()}) ||
        !writeWave(last.toLocalFile(), 3)) return false;
    QFile bad(corrupt.toLocalFile());
    if (!bad.open(QIODevice::WriteOnly) || bad.write("not audio") != 9) return false;
    bad.close();
    QList<QUrl> unusable{local("missing.mp3"), corrupt};
#ifdef Q_OS_UNIX
    const auto denied = local("denied.wav");
    QFile file(denied.toLocalFile());
    if (!QFile::copy(last.toLocalFile(), file.fileName()) || !file.setPermissions({})) return false;
    if (!file.open(QIODevice::ReadOnly)) unusable.append(denied);
    else qInfo() << "Permission denial unavailable for this account";
#endif
    unusable.append(video);
    const auto session = std::make_unique<Player>();
    auto &player = *session;
    player.setTransitionMode(mode);
    player.setTransitionDuration(1000);
    player.setVolume(0.375);
    const auto outputs = player.findChildren<QAudioOutput *>();
    if (outputs.size() != 2) return false;
    for (const auto &target : unusable) {
        for (bool manual : {false, true}) {
            player.clearQueue();
            player.enqueueMany({first, target, last});
            const auto id = player.entryId();
            const auto generation = player.entryGeneration();
            qint64 tail = 0;
            int attempts = 0;
            float minimum = 0.375f;
            QObject observer;
            QObject::connect(&player, &Player::positionChanged, &observer, [&] {
                if (player.entryId() == id) tail = qMax(tail, player.position());
            });
            QObject::connect(&player, &Player::transitionSettingsChanged, &observer, [&] {
                if (player.transitioning() && player.entryId() == id) ++attempts;
            });
            player.play();
            if (!waitFor([&] { return player.seekable() && player.position() > 100; })) return false;
            auto *active = outputs[0]->volume() > 0 ? outputs[0] : outputs[1];
            QObject::connect(active, &QAudioOutput::volumeChanged, &observer, [&](float gain) {
                if (player.entryId() == id) minimum = qMin(minimum, gain);
            });
            if (manual) player.next();
            const bool failed = waitFor([&] { return player.playbackFailed() || player.index() == 2; });
            qInfo() << target.fileName() << "manual" << manual << "tail" << tail << "gain" << minimum
                    << "attempts" << attempts << "index" << player.index() << player.playbackState();
            if (!check(failed && player.playbackFailed() && player.index() == 1 && !player.playing() &&
                       !player.transitioning() && player.entryGeneration() == generation + 1 &&
                       player.queueModel()->index(1, 0).data(TrackListModel::TrackDataRole).toMap()
                           .value("playbackFailed").toBool(),
                       "Unusable entry did not stop once on its own row")) return false;
            if (!check(attempts == (mode ? 1 : 0) &&
                       (manual ? tail < 1500 : tail >= 1750 && minimum == 0.375f),
                       "Failed preload changed the outgoing tail or ignored a manual skip")) return false;
            const auto failedId = player.entryId();
            if (!check(!player.error().isEmpty() && !waitFor([&] {
                    return !player.playbackFailed() || player.entryId() != failedId ||
                           player.entryGeneration() != generation + 1 || player.playing();
                }, 200), "A late event retried or skipped the failed entry")) return false;
            if (target == video) {
                player.play();
                if (!check(waitFor([&] { return player.playbackFailed(); }) && !player.playing() &&
                           player.entryId() == failedId && player.entryGeneration() == generation + 2,
                           "Explicit retry did not reopen the video-only occurrence once")) return false;
            }
            player.next();
            if (player.index() != 2 || player.playRequested()) return false;
            player.play();
            if (!waitFor([&] { return player.playing() && player.position() > 100; })) return false;
        }
    }
    return true;
}

static bool masterMute(const QTemporaryDir &data)
{
    const auto reopen = [&](int count, double expected) {
        QSettings().sync();
        return QProcess::execute(QCoreApplication::applicationFilePath(),
            {"--reopen-muted", QCoreApplication::applicationName(), data.path(),
             QString::number(count), QString::number(expected)}) == 0;
    };
    // Older sessions stored only the effective master. Ignore unusable restore levels.
    QSettings settings;
    settings.setValue("volume", 0);
    if (!check(reopen(0, 0.7), "Legacy muted session did not use the default")) return false;
    settings.setValue("volume", 0);
    settings.setValue("playback/unmutedVolume", 2);
    if (!check(reopen(0, 0.7), "Invalid unmute level was accepted")) return false;

    const auto tone = QUrl::fromLocalFile(data.filePath("mute.wav"));
    if (!writeWave(tone.toLocalFile(), 3)) return false;
    const auto session = std::make_unique<Player>();
    auto &player = *session;
    const auto outputs = player.findChildren<QAudioOutput *>();
    if (outputs.size() != 2) return false;
    const auto toggle = [&] { return QMetaObject::invokeMethod(&player, "toggleMute"); };
    const auto silent = [&] { return !outputs[0]->volume() && !outputs[1]->volume(); };
    for (bool automatic : {false, true}) {
        player.clearQueue();
        player.setTransitionMode(automatic ? 3 : 2);
        player.setTransitionDuration(1200);
        player.setAutoTransitions(automatic);
        player.setVolume(0.375);
        player.enqueueMany({tone, tone});
        player.play();
        if (!waitFor([&] { return player.position() > 100; })) return false;
        const auto generation = player.entryGeneration();
        if (!automatic) player.next();
        if (!check(waitFor([&] {
                return player.index() == 1 && player.transitioning() &&
                       outputs[0]->volume() > 0 && outputs[1]->volume() > 0;
            }), "No audible overlap before mute")) return false;
        const auto entry = player.entryId();
        const auto start = player.position();
        if (!check(toggle() && !player.volume() && silent(), "Mute did not silence both decks")) return false;
        player.setVolume(0);
        if (!check(waitFor([&] { return !player.transitioning() || !silent(); }) &&
                   silent() && player.playing() && player.position() > start &&
                   player.entryId() == entry && player.entryGeneration() == generation + 1,
                   "Muted handoff lost progress or raised a deck")) return false;
        qInfo() << "Muted overlap" << automatic << entry << start << player.position();
        if (!check(toggle() && player.volume() == 0.375 &&
                   outputs[0]->volume() + outputs[1]->volume() == 0.375f,
                   "Unmute lost the master setting")) return false;
    }
    player.pause();
    for (int count : {2, 300}) {
        if (count > 2) player.enqueueMany(QVariantList(count - 2, tone));
        player.setVolume(0);
        const double level = count == 2 ? 0.25 : 0.625;
        player.setVolume(level);
        player.setVolume(0);
        player.setVolume(0);
        player.save();
        if (!check(reopen(count, level), "Muted restart failed")) return false;
    }
    return true;
}

static bool transitionPreferences(const QTemporaryDir &data)
{
    const auto first = QUrl::fromLocalFile(data.filePath("first.wav"));
    const auto second = QUrl::fromLocalFile(data.filePath("second.wav"));
    if (!writeWave(first.toLocalFile(), 2) || !writeWave(second.toLocalFile(), 5)) return false;
    const auto session = std::make_unique<Player>();
    auto &player = *session;
    player.setVolume(0.375);
    player.setTransitionDuration(1000);
    const auto outputs = player.findChildren<QAudioOutput *>();
    if (outputs.size() != 2) return false;
    for (bool automatic : {false, true}) {
        for (int mode : {1, 2, 3}) {
            player.clearQueue();
            player.setTransitionMode(mode);
            player.setAutoTransitions(automatic);
            player.setManualTransitions(!automatic);
            if (mode == 1) {
                QSettings().sync();
                if (QProcess::execute(QCoreApplication::applicationFilePath(),
                        {"--reopen-transitions", QCoreApplication::applicationName(), data.path(),
                         QString::number(automatic)}) != 0) return false;
            }
            player.enqueueMany({first, second});
            const auto generation = player.entryGeneration();
            player.play();
            if (!waitFor([&] { return player.seekable() && player.position() > 100; })) return false;
            auto *outgoing = outputs[0]->volume() > 0 ? outputs[0] : outputs[1];
            auto *incoming = outgoing == outputs[0] ? outputs[1] : outputs[0];
            if (!automatic) player.next();
            // Observe Fade during preparation and both overlapping modes after the deck swap.
            if (!check(waitFor([&] {
                    return player.transitioning() && player.index() == (mode == 1 ? 0 : 1);
                }), "Expected a transition before changing preferences")) return false;
            const auto entry = player.entryId();
            const auto position = player.position();
            const float a = outputs[0]->volume(), b = outputs[1]->volume();
            for (bool enabled : {true, false}) {
                if (automatic) player.setManualTransitions(enabled);
                else player.setAutoTransitions(enabled);
                if (!check(player.transitioning() && player.entryId() == entry && player.position() >= position &&
                           outputs[0]->volume() == a && outputs[1]->volume() == b &&
                           player.autoTransitions() == (automatic || enabled) &&
                           player.manualTransitions() == (!automatic || enabled),
                           "Changing the other switch interrupted playback")) return false;
            }
            if (!check(waitFor([&] {
                    return !player.transitioning() && player.source() == second && player.position() > 100;
                }) && player.playing() && player.entryGeneration() == generation + 1 &&
                       outgoing->volume() == 0 && incoming->volume() == 0.375f,
                       "Handoff lost the successor or left the outgoing deck audible")) return false;
            qInfo() << "Automatic" << automatic << "mode" << mode << "entry" << entry << "at" << position
                    << "finished on" << player.entryId() << "at" << player.position();
        }
    }
    return true;
}

static bool transitionFallback(const QTemporaryDir &data)
{
    const auto shortClip = QUrl::fromLocalFile(data.filePath("short.wav"));
    const auto track = QUrl::fromLocalFile(data.filePath("track.wav"));
    if (!writeWave(shortClip.toLocalFile(), 0.75) || !writeWave(track.toLocalFile(), 2)) return false;
    const auto session = std::make_unique<Player>();
    auto &player = *session;
    player.setTransitionMode(1);
    player.setTransitionDuration(1000);
    bool blended = false;
    QObject observer;
    QObject::connect(&player, &Player::transitionSettingsChanged, &observer, [&] {
        if (player.transitioning()) blended = true;
    });
    for (bool automatic : {false, true}) {
        player.clearQueue();
        player.enqueueMany({track, track});
        player.play();
        if (!waitFor([&] { return player.position() > 100 && player.seekable(); })) return false;
        if (!automatic) player.next();
        if (!waitFor([&] { return player.transitioning(); })) return false;
        const auto generation = player.entryGeneration();
        if (automatic) player.setAutoTransitions(false);
        else player.setManualTransitions(false);
        if (!check(!player.transitioning() && player.index() == 0 && player.playing(),
                   "Disabling the active Fade did not cancel preparation")) return false;
        blended = false;
        if (!automatic) player.next();
        if (!check(waitFor([&] { return player.index() == 1 && player.position() > 100; }) &&
                   !blended && player.entryGeneration() == generation + 1 && player.playing(),
                   "Disabled transition did not advance directly")) return false;
        player.setManualTransitions(true);
        player.setAutoTransitions(true);
    }
    player.clearQueue();
    player.enqueueMany({shortClip, track});
    blended = false;
    player.play();
    if (!check(waitFor([&] {
            return player.source() == shortClip && player.duration() == 750 && player.position() > 0;
        }), "Short recording did not play")) return false;
    return check(waitFor([&] { return player.index() == 1 && player.position() > 100; }) &&
                 player.playing() && !blended, "Sub-second recording started an automatic blend");
}

static bool transitionEdits(const QTemporaryDir &data, int mode)
{
    const auto first = QUrl::fromLocalFile(data.filePath("outgoing.wav"));
    const auto next = QUrl::fromLocalFile(data.filePath("replacement.wav"));
    const auto missing = QUrl::fromLocalFile(data.filePath("missing.wav"));
    if (!writeWave(first.toLocalFile(), 2) || !writeWave(next.toLocalFile(), 5)) return false;
    Player player;
    player.setTransitionMode(mode);
    player.setTransitionDuration(1000);
    player.setManualTransitions(false);
    player.setVolume(0.375);
    enum Edit { Append, Move, Remove, Early, Late, Duplicate, Cancel };
    for (const auto edit : {Append, Move, Remove, Early, Late, Duplicate, Cancel}) {
        if (edit == Cancel && mode != 1) continue;
        player.stop();
        player.clearQueue();
        player.enqueue(first);
        const auto id = player.entryId();
        const int generation = player.entryGeneration();
        int attempts = 0;
        QObject observer;
        QObject::connect(&player, &Player::transitionSettingsChanged, &observer, [&] {
            if (player.entryId() == id && player.transitioning()) ++attempts;
        });
        const bool replace = edit == Move || edit == Remove || edit == Duplicate;
        if (edit == Duplicate) player.enqueueMany({missing, missing, next});
        else if (replace) player.enqueueMany({missing, next});
        else if (edit == Cancel) player.enqueue(next);
        player.play();
        if (edit == Cancel) {
            if (!waitFor([&] { return player.transitioning(); })) return false;
            player.playAt(0);
            if (!check(waitFor([&] { return player.position() > 1500; }) && !player.transitioning() &&
                       player.entryId() == id && attempts == 1,
                       "Explicitly cancelled automatic fade restarted")) return false;
            continue;
        }
        if (replace) {
            if (!check(waitFor([&] {
                    return attempts && !player.transitioning() && player.position() >= 1250;
                }) && attempts == 1 && player.error().isEmpty(), "Failed preload retried or stopped playback"))
                return false;
        } else {
            const int when = edit == Early ? 100 : edit == Late ? 1780 : 1100;
            if (!waitFor([&] { return player.position() >= when; })) return false;
        }
        const auto before = player.position();
        if (edit == Duplicate) {
            // The same URL can become readable while its first occurrence
            // remains blocked. Only changing the successor should retry it.
            if (!QFile::copy(next.toLocalFile(), missing.toLocalFile())) return false;
            player.move(3, 2);
            if (!check(!player.transitioning() && attempts == 1, "Unrelated edit retried failed preload"))
                return false;
            player.move(3, 1);
        } else if (edit == Move) player.move(2, 1);
        else if (edit == Remove) player.remove(1);
        else if (edit == Early) {
            player.enqueueMany({missing, next, first});
            player.move(2, 1);
            player.remove(2);
        } else player.enqueue(next);
        if (!check(player.entryId() == id && player.entryGeneration() == generation &&
                   player.position() >= before && player.playing() && player.volume() == 0.375,
                   "Queue edit restarted the active entry")) return false;
        const bool advanced = waitFor([&] {
            return player.entryId() != id && player.position() > 100 && player.playing();
        });
        qInfo() << "mode" << mode << "edit" << int(edit) << "at" << before << "attempts" << attempts
                << "row" << player.index() << "generation" << generation << player.entryGeneration();
        const auto expected = edit == Duplicate ? missing : next;
        if (!check(advanced && player.index() == 1 && player.source() == expected &&
                   player.entryGeneration() == generation + 1 && player.error().isEmpty(),
                   "Queue edit did not advance once to the replacement")) return false;
        if (!check(attempts == (replace ? 2 : edit == Late ? 0 : 1),
                   "Wrong number of automatic preparations after edit")) return false;
    }
    return true;
}

static bool transitionRecovery(const QTemporaryDir &data)
{
    const auto tone = QUrl::fromLocalFile(data.filePath("interrupt.wav"));
    if (!writeWave(tone.toLocalFile(), 8)) return false;
    Player player;
    player.requireAudioFocus();
    player.setAutoTransitions(false);
    player.setTransitionDuration(1000);
    const auto outputs = player.findChildren<QAudioOutput *>(QString(), Qt::FindDirectChildrenOnly);
    if (outputs.size() != 2) return false;
    auto *a = outputs.at(0);
    auto *b = outputs.at(1);
    bool safe = true;
    QObject observer;
    for (auto *output : outputs) {
        QObject::connect(output, &QAudioOutput::volumeChanged, &observer, [&] {
            if (a->volume() + b->volume() > 1.00001f) safe = false;
        });
    }
    const auto overlap = [&](int mode) {
        player.stop();
        player.clearQueue();
        player.setVolume(0.7);
        player.setTransitionMode(mode);
        player.enqueueMany({tone, tone, tone});
        player.play();
        player.resolveAudioFocus(player.focusRequest(), true);
        if (!waitFor([&] { return player.seekable() && player.position() > 0; })) return false;
        if (b->volume() > a->volume()) std::swap(a, b);
        player.next();
        return waitFor([&] {
            return player.index() == 1 && player.transitioning() && player.seekable() &&
                   b->volume() > 0.01f && b->volume() < 0.25f;
        });
    };

    for (int mode : {2, 3, 1}) {
        if (!check(overlap(mode), "No incoming audio to interrupt")) return false;
        const auto entry = player.entryId();
        const auto generation = player.entryGeneration();
        const float before = b->volume();
        if (mode == 2) player.seek(1000);
        else player.setTransitionMode(0);
        if (!check(!player.transitioning() && a->volume() == 0 && b->volume() == before,
                   "Cancellation boosted the surviving deck")) return false;

        float last = before, largest = 0;
        QObject recovery;
        QObject::connect(b, &QAudioOutput::volumeChanged, &recovery, [&](float gain) {
            largest = qMax(largest, gain - last);
            last = gain;
        });
        player.setVolume(player.volume());
        qInfo() << "Mode" << mode << "before and after master replay" << before << b->volume();
        if (!check(b->volume() == before, "Master replay bypassed the recovery ramp")) return false;
        player.setVolume(0.9);
        if (!check(b->volume() == before, "Master increase skipped recovery")) return false;
        player.setVolume(0.45);
        if (!check(b->volume() <= before * 0.5f + 0.00001f, "Master reduction was delayed")) return false;
        const auto position = player.position();
        if (!check(waitFor([&] { return b->volume() == 0.45f && player.position() > position; }) &&
                   a->volume() == 0 && largest <= 0.04501f && player.volume() == 0.45 &&
                   player.entryId() == entry && player.entryGeneration() == generation,
                   "Recovery step, endpoint or identity mismatch")) return false;
        qInfo() << "Largest increase" << largest << "final" << b->volume() << player.position();
    }
    for (bool backward : {false, true}) {
        if (!check(overlap(backward ? 3 : 2), "No overlap to replace")) return false;
        const auto generation = player.entryGeneration();
        const float before = b->volume();
        if (backward) player.previous();
        else player.next();
        if (!check(b->volume() <= before + 0.00001f &&
                   waitFor([&] { return !player.transitioning() && player.position() > 0; }) &&
                   player.index() == (backward ? 0 : 2) && player.entryGeneration() == generation + 1 &&
                   a->volume() == 0.7f && b->volume() == 0 && player.playing(),
                   "Rapid navigation boosted or lost a deck")) return false;
    }
    const auto silent = [&] {
        for (auto *deck : player.findChildren<QMediaPlayer *>())
            if (deck->isPlaying()) return false;
        return !player.transitioning() && !player.playing() && player.volume() == 0.7;
    };
    if (!overlap(2)) return false;
    player.pause();
    if (!check(silent() && player.paused() && !player.focusRequest(), "Pause waited for gain recovery"))
        return false;
    if (!overlap(3)) return false;
    player.stop();
    if (!check(silent() && !player.playRequested(), "Stop waited for gain recovery")) return false;
    if (!overlap(2)) return false;
    const auto request = player.focusRequest();
    player.interruptAudioFocus(request);
    if (!check(silent() && player.focusRequest() == request && player.playRequested(),
               "Focus interruption delayed silence or lost intent")) return false;
    player.pause();
    player.resolveAudioFocus(request, true);
    if (!check(silent() && !player.playRequested(), "Late focus grant resumed playback")) return false;

    if (!overlap(3)) return false;
    player.setVolume(0.000008);
    if (!check(a->volume() > 0 && b->volume() > 0, "Quiet mix discarded a deck")) return false;
    player.setVolume(0);
    if (!check(a->volume() == 0 && b->volume() == 0, "Quiet mix did not mute")) return false;
    player.setVolume(0.7);
    player.setManualTransitions(false);
    player.setVolume(0);
    if (!check(a->volume() == 0 && b->volume() == 0 && player.playing(),
               "Mute was delayed during recovery")) return false;
    // An absolute epsilon must not terminate a quiet ramp after the first tick.
    player.setVolume(0.000008);
    if (!check(waitFor([&] { return b->volume() == 0.000008f; }, 1000) && a->volume() == 0,
               "Recovery stopped short of a quiet master setting")) return false;

    // A controller can also request a value whose tenth rounds to zero.
    player.setManualTransitions(true);
    if (!overlap(2)) return false;
    player.setTransitionMode(0);
    player.setVolume(0);
    const float smallest = std::numeric_limits<float>::denorm_min();
    player.setVolume(smallest);
    if (!check(waitFor([&] { return b->volume() == smallest; }, 1000),
               "Unrepresentable gain step left recovery running")) return false;
    return check(safe, "Intermediate volume writes exceeded headroom");
}

static bool outputRouting(const QString &root, const QString &phase)
{
    const auto tone = QUrl::fromLocalFile(QDir(root).filePath("route.wav"));
    QCoreApplication::setApplicationName("Route-" + QFileInfo(root).fileName());
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, root);
    Player player;
    const auto outputs = player.findChildren<QAudioOutput *>(QString(), Qt::FindDirectChildrenOnly);
    auto *devices = player.findChild<QMediaDevices *>();
    if (!devices || outputs.size() != 2) return false;
    const auto routed = [&](const QByteArray &id) {
        return outputs[0]->device().id() == id && outputs[1]->device().id() == id;
    };
    const auto choice = [](const QByteArray &id) {
        const auto list = QMediaDevices::audioOutputs();
        for (int i = 0; i < list.size(); ++i)
            if (list.at(i).id() == id) return i + 1;
        return -1;
    };
    const auto step = [&](const char *command) {
        qInfo() << command << player.index() << player.entryGeneration() << player.position();
        std::puts(command);
        std::fflush(stdout);
        const auto ack = QDir(root).filePath("done");
        return waitFor([&] { return QFile::exists(ack) && QFile::remove(ack); }, 8000);
    };
    int events = 0;
    QObject observer;
    QObject::connect(devices, &QMediaDevices::audioOutputsChanged, &observer, [&] { ++events; });
    bool coherent = true;
    QObject::connect(&player, &Player::outputsChanged, &observer, [&] {
        const int index = player.outputIndex();
        const auto expected = index ? QMediaDevices::audioOutputs().value(index - 1) :
                                      QMediaDevices::defaultAudioOutput();
        if (!routed(expected.id())) coherent = false;
    });
    qInfo() << phase << "initial" << player.outputIndex();
    if (phase == "stereo") {
        const auto track = [&](const QString &name) {
            return QUrl::fromLocalFile(QDir(root).filePath(name));
        };
        player.setVolume(0.375);
        player.enqueueMany({track("Primary.wav"), track("Other.wav")});
        player.play();
        const auto first = player.entryId();
        const auto generation = player.entryGeneration();
        const auto verify = [&](const QByteArray &sink, int row, int offset) {
            if (!waitFor([&] { return player.index() == row && player.playing() && player.position() > 300; },
                         8000)) return false;
            const auto id = player.entryId();
            const auto before = player.position();
            qInfo() << "Stereo entry" << id << "position" << before;
            if (!id || (row == 0 ? id != first : id == first)) return false;
            return routed(sink) && step(("stereo " + sink).constData()) &&
                   player.entryId() == id && player.entryGeneration() == generation + offset &&
                   player.playing() && player.position() > before;
        };
        if (!check(verify("Primary", 0, 0), "Initial stereo output failed")) return false;
        player.setOutputIndex(choice("Other"));
        if (!check(verify("Other", 1, 1), "Automatic stereo advance failed")) return false;
        player.setOutputIndex(0);
        player.playAt(0);
        return check(verify("Primary", 0, 2) && coherent, "Manual stereo return failed");
    }
    if (phase == "select") {
        if (!writeWave(tone.toLocalFile(), 30) || !routed("Primary") || choice("Other") < 1) return false;
        player.setVolume(0.375);
        player.enqueueMany({tone, tone});
        player.play();
        if (!waitFor([&] { return player.position() > 100; })) return false;
        const auto first = player.entryId();
        const auto generation = player.entryGeneration();
        const auto start = player.position();
        if (!step("default Other") || !check(waitFor([&] { return routed("Other"); }),
                                             "Active default change missed")) return false;
        if (!step("measure Other") || player.entryId() != first || player.entryGeneration() != generation ||
            player.outputIndex() != 0 || !events || player.volume() != 0.375 ||
            player.position() <= start || outputs[0]->volume() != 0.375f || outputs[1]->volume() != 0.f)
            return check(false, "Active route change lost progress or gain");
        player.setTransitionMode(2);
        player.setTransitionDuration(10000);
        player.next();
        if (!waitFor([&] { return player.index() == 1 && player.transitioning() && player.position() > 200; }))
            return false;
        const auto second = player.entryId();
        const auto incoming = player.entryGeneration();
        if (!step("default Primary") || !waitFor([&] { return routed("Primary"); }) ||
            !step("measure Primary") || !player.transitioning() || player.entryId() != second ||
            player.entryGeneration() != incoming || player.position() <= 200 || player.volume() != 0.375)
            return check(false, "Default change disrupted overlap");
        player.setOutputIndex(choice("Other"));
        if (!routed("Other") || !step("measure Other") || player.entryId() != second ||
            player.entryGeneration() != incoming || !player.transitioning() ||
            outputs[0]->volume() <= 0 || outputs[1]->volume() <= 0 ||
            std::abs(outputs[0]->volume() + outputs[1]->volume() - 0.375f) > 0.0001f)
            return check(false, "Explicit route change disturbed overlap gains");
        const int row = player.outputIndex();
        if (!step("reorder Other") || !waitFor([&] {
                return player.outputIndex() != row && player.outputIndex() == choice("Other");
            }) || !routed("Other") || player.entryId() != second)
            return check(false, "Output identity lost on reorder");
        qInfo() << "Pinned row" << row << "->" << player.outputIndex();
        player.pause();
        qInfo() << "Output events" << events << "coherent" << coherent;
        return check(coherent, "Observers saw an old route after selection changed");
    }
    if (phase == "restore") {
        if (!check(player.outputIndex() == choice("Other") && routed("Other") && !player.playRequested(),
                   "Explicit route not restored")) return false;
        const auto before = player.position();
        player.play();
        if (!waitFor([&] { return player.position() > before + 100; })) return false;
        const auto entry = player.entryId();
        const auto generation = player.entryGeneration();
        const auto changeDefault = [&](const char *command, const QByteArray &id) {
            const int previous = events;
            return step(command) && waitFor([&] {
                return events > previous && QMediaDevices::defaultAudioOutput().id() == id;
            });
        };
        if (!changeDefault("default Other", "Other") || !changeDefault("default Primary", "Primary") ||
            !routed("Other") || player.outputIndex() != choice("Other") || !step("measure Other"))
            return check(false, "Explicit choice did not survive default changes");
        const auto position = player.position();
        if (!step("remove Other") || !waitFor([&] { return routed("Primary") && !player.outputIndex(); }) ||
            !step("measure Primary") || player.entryId() != entry || player.entryGeneration() != generation ||
            player.position() <= position || player.volume() != 0.375 || player.outputNames().size() != 2)
            return check(false, "Selected sink removal did not fall back");
        player.pause();
        const auto paused = player.position();
        if (!step("attach Other") || !waitFor([&] { return player.outputNames().size() == 3; }) ||
            !routed("Primary") || player.outputIndex() || !player.paused() || player.position() != paused)
            return check(false, "Reconnect changed the paused session");
        return coherent && events >= 3;
    }
    if (player.outputIndex() || !routed("Primary") || player.playRequested() ||
        QSettings().contains("audio/linuxOutput")) return check(false, "Missing sink preference survived");
    if (phase == "missing") return choice("Other") < 0;
    if (phase != "fallback" || choice("Other") < 1) return false;
    player.setOutputIndex(choice("Other"));
    player.setOutputIndex(-1);
    if (!routed("Other")) return false;
    player.setOutputIndex(0);
    if (!routed("Primary") || QSettings().contains("audio/linuxOutput")) return false;
    player.setOutputIndex(choice("Other"));
    return coherent && routed("Other") && QSettings().contains("audio/linuxOutput");
}

static bool queueRecovery(const QTemporaryDir &data)
{
    const auto tone = QUrl::fromLocalFile(data.filePath("recovery.wav"));
    if (!writeWave(tone.toLocalFile(), 5)) return false;
    const auto local = tone.toString(QUrl::FullyEncoded);
    const QString plain = "https://example.invalid/radio";
    const QStringList privateUrls{"https://dummy:fixtureSecret@example.invalid/radio",
                                  "https://example.invalid/radio?key=fixtureSecret",
                                  "https://example.invalid/radio#fixtureSecret"};
    QSettings settings;
    settings.setValue("queue", QStringList{local, privateUrls[0], local, privateUrls[1], plain, privateUrls[2]});
    settings.setValue("index", 2);
    settings.setValue("position", 850);
    settings.setValue("unrelated", 17);
    settings.sync();
    const auto clean = [&] {
        settings.sync();
        const auto state = settings.value("queueCheckpoint").toMap();
        const auto rows = QJsonDocument::fromJson(state.value("rows").toByteArray()).object();
        QFile file(settings.fileName());
        return file.open(QIODevice::ReadOnly) && !file.readAll().contains("fixtureSecret") &&
               state.value("version").toInt() == 1 && settings.value("unrelated") == 17 &&
               rows.value("queue").isArray() && rows.value("queueGroups").isArray() &&
               rows.value("queue").toVariant().toStringList() == settings.value("queue").toStringList();
    };
    {
        const auto player = std::make_unique<Player>();
        qInfo() << "Migrated rows" << player->queueSize() << "index" << player->index()
                << "clean checkpoint" << clean();
        if (!check(player->queueSize() == 3 && player->index() == 1 &&
                   waitFor([&] { return player->position() == 850; }) && !player->playRequested() &&
                   clean(), "Legacy migration failed to remove private URLs or preserve selection")) return false;
        player->clearQueue();
        player->enqueueMany({tone, QUrl(privateUrls[0]), tone, QUrl(privateUrls[1]), QUrl(plain), QUrl(privateUrls[2])});
        player->move(2, 0);
        player->save();
        if (!check(player->queueSize() == 6 && player->index() == 1 && clean() &&
                   settings.value("queue").toStringList() == QStringList{local,local,plain},
                   "Checkpoint exposed a private URL or changed live entries")) return false;
        player->move(0, 2);
        player->save();
        if (!check(settings.value("queueCheckpoint").toMap().value("index").toInt() == 0,
                   "Checkpoint retained a stale selection")) return false;
    }
    // A partial older client write must not replace part of the committed state.
    settings.setValue("queue", QStringList{plain});
    settings.setValue("position", 750);
    settings.sync();
    {
        const auto player = std::make_unique<Player>();
        if (!check(player->queueSize() == 3 && player->source() == tone &&
                   !player->playRequested() && player->position() == 0, "Mixed checkpoint generations")) return false;
        player->clearQueue();
    }
    // A filtered selection must never seek the next safe occurrence.
    settings.remove("queueCheckpoint");
    settings.setValue("queue", QStringList{local, privateUrls[1], local});
    settings.setValue("index", 1);
    settings.setValue("position", 900);
    {
        const auto player = std::make_unique<Player>();
        if (!check(player->queueSize() == 2 && player->index() == 1 && clean() &&
                   waitFor([&] { return player->seekable(); }) && player->position() == 0 &&
                   settings.value("position").toLongLong() == 0, "Private offset reached another row"))
            return false;
        QVariantList large(300, tone);
        large.insert(10, QUrl(privateUrls[0]));
        player->enqueueMany(large);
        player->save();
        if (!check(player->queueSize() == 303 && clean() &&
                   settings.value("queue").toStringList().size() == 302 &&
                   settings.value("queueGroups").toList().value(0).toMap().value("count") == 302,
                   "Worker persisted private rows or stale group boundaries")) return false;
        player->clearQueue();
    }
    const auto empty = settings.value("queueCheckpoint").toMap();
    settings.setValue("queue", QStringList{local});
    for (const auto &invalid : QVariantList{empty, QByteArray("truncated"),
             QVariantMap{{"version", 1}, {"rows", QByteArray("{")}, {"position", 0}, {"index", 0}},
             QVariantMap{{"version", 1}, {"rows", empty.value("rows")}, {"position", 0}, {"index", 99}},
             QVariantMap{{"version", 42}, {"queue", QStringList{local}}}}) {
        settings.setValue("queueCheckpoint", invalid);
        settings.sync();
        const auto player = std::make_unique<Player>();
        if (!check(player->queueSize() == 0 && player->index() == -1 && !player->playRequested(),
                   "Empty or incompatible checkpoint revived stale rows")) return false;
    }
    return true;
}

static bool queuePersistence(const QTemporaryDir &data)
{
    constexpr int count = 12000;
    const auto tone = QUrl::fromLocalFile(data.filePath("active.wav"));
    if (!writeWave(tone.toLocalFile(), 15)) return false;
    QSettings settings;
    auto session = std::make_unique<Player>();
    auto &player = *session;
    player.setVisualizationActive(true);
    player.enqueue(tone);
    player.play();
    if (!waitFor([&] { return player.position() > 100 && player.scopeRms() > 0; })) return false;
    const auto entry = player.entryId();
    const auto generation = player.entryGeneration();
    const auto position = player.position();
    player.save();
    settings.sync();
    const auto path = settings.fileName();
    const auto before = QFileInfo(path).size();
    QVariantList files;
    for (int i = 0; i < count; ++i)
        files.append(QUrl::fromLocalFile(data.filePath(QString("row-%1.wav").arg(i))));
    QElapsedTimer clock;
    clock.start();
    player.enqueueMany(files);
    for (int i = 0; i < 5; ++i) player.enqueue(tone);
    const auto burst = clock.nsecsElapsed() / 1000;
    const int staged = int(settings.value("queue").toStringList().size());
    qInfo() << "Burst us" << burst << "staged rows" << staged << "live rows" << player.queueSize();
    if (!check(staged == 1 && player.queueSize() == count + 6, "Large burst serialized inline")) return false;

    qint64 last = 0, gap = 0;
    QTimer heartbeat;
    auto tick = [&] {
        const auto now = clock.elapsed();
        gap = qMax(gap, now - last);
        last = now;
    };
    QObject::connect(&heartbeat, &QTimer::timeout, &heartbeat, tick);
    heartbeat.start(5);
    if (!waitFor([&] { return QFileInfo(path).size() > before + count * 10; }, 10000))
        return check(false, "No automatic disk checkpoint");
    tick();
    heartbeat.stop();
    qInfo() << "Disk ms" << last << "max event gap ms" << gap << "bytes" << before << QFileInfo(path).size();
    if (!check(settings.value("queue").toStringList().size() == count + 6 &&
               player.entryId() == entry && player.entryGeneration() == generation &&
               waitFor([&] { return player.position() > position && player.scopeRms() > 0; }),
               "Checkpoint lost edits or interrupted playback")) return false;
    qInfo() << "Playback" << entry << generation << position << player.position() << player.scopeRms();
    player.pause();
    player.move(0, count);
    player.save();
    if (!check(settings.value("index").toInt() == count &&
               settings.value("queue").toStringList().first() == files.first().toUrl().toString(QUrl::FullyEncoded),
               "Explicit save did not flush the latest order")) return false;
    player.enqueue(tone);
    player.clearQueue();
    if (!check(emptyCheckpoint(), "Clear did not supersede pending save")) return false;

    if (!player.createPlaylist("Empty") || !player.appendPlaylist("Empty") ||
        !player.createPlaylist("Live") || !player.addToPlaylist("Live", {tone, tone}) ||
        !player.appendPlaylist("Live")) return false;
    player.enqueueMany(files);
    if (!waitFor([&] { return player.seekable(); })) return false;
    player.next();
    player.seek(750);
    player.enqueue(tone);
    session.reset();
    return check(QProcess::execute(QCoreApplication::applicationFilePath(),
                 {"--reopen-checkpoint", QCoreApplication::applicationName(), data.path()}) == 0,
                 "Shutdown did not persist latest state");
}

static bool queueBuild(const QTemporaryDir &data)
{
    const auto tone = QUrl::fromLocalFile(data.filePath("active.wav"));
    if (!writeWave(tone.toLocalFile(), 12)) return false;
    const auto session = std::make_unique<Player>();
    auto &player = *session;
    player.setVisualizationActive(true);
    player.enqueue(tone);
    QList<QUrl> files;
    for (int i = 0; i < 12000; ++i)
        files.append(QUrl::fromLocalFile(data.filePath(QString("row-%1.wav").arg(i))));
    files.insert(200, QUrl("https://"));
    files.append(tone);
    files.append(tone);
    player.play();
    if (!check(waitFor([&] { return player.position() > 100 && player.scopeRms() > 0; }),
               "No playback before queue build")) return false;
    const auto entry = player.entryId();
    const auto generation = player.entryGeneration();
    const auto position = player.position();
    const auto rss = residentKiB();
    QElapsedTimer clock;
    clock.start();
    int changes = 0;
    qint64 published = -1;
    QObject observer;
    QObject::connect(&player, &Player::queueChanged, &observer, [&] {
        ++changes;
        published = clock.elapsed();
    });
    if (!player.enqueueFiles(files)) return false;
    const auto dispatch = clock.nsecsElapsed() / 1000;
    qInfo() << "Dispatch us" << dispatch << "changes" << changes << "rows" << player.queueSize()
            << "RSS KiB" << rss << residentKiB();
    if (!check(changes == 0 && player.queueSize() == 1,
               "File selection built and published inline")) return false;
    if (!check(player.queueBuilding() && !player.enqueueFiles(files),
               "A second file job overlapped the first")) return false;
    qint64 last = 0, gap = 0;
    auto tick = [&] {
        const auto now = clock.elapsed();
        gap = qMax(gap, now - last);
        last = now;
    };
    QTimer heartbeat;
    QObject::connect(&heartbeat, &QTimer::timeout, &observer, tick);
    heartbeat.start(5);
    if (!waitFor([&] { return !player.queueBuilding(); }, 10000)) return false;
    tick();
    heartbeat.stop();
    qInfo() << "Published ms" << published << "finished ms" << last << "max event gap ms" << gap
            << "RSS KiB" << residentKiB();
    if (!check(changes == 1 && player.queueSize() == 12003 && player.queueGroupCount() == 1 &&
               player.entryId() == entry && player.entryGeneration() == generation &&
               waitFor([&] { return player.position() > position && player.scopeRms() > 0; }),
               "File batch changed playback or published partially")) return false;
    qInfo() << "Entry" << entry << "generation" << generation << "position ms" << position
            << player.position() << "RMS" << player.scopeRms();
    auto *model = player.queueModel();
    for (int i = 0; i < 12002; ++i) {
        const auto expected = files.at(i < 200 ? i : i + 1);
        if (model->data(model->index(i + 1, 0), TrackListModel::UrlRole).toUrl() != expected)
            return check(false, "Selection order or duplicate changed");
    }

    changes = 0;
    if (!player.enqueueFiles(files)) return false;
    clock.restart();
    player.pause();
    qInfo() << "Pause us" << clock.nsecsElapsed() / 1000;
    player.cancelQueueBuild();
    const auto idle = [&] { return !player.queueBuilding(); };
    if (!check(waitFor(idle) && !changes && player.paused() && !player.playing(),
               "Cancellation appended rows or undid pause")) return false;
    if (!player.enqueueFiles(files)) return false;
    player.clearQueue();
    if (!check(waitFor(idle) && changes == 1 && !player.queueSize(), "Clear revived a batch")) return false;
    if (!player.enqueueFiles(files)) return false;
    player.clearQueue();
    if (!check(waitFor(idle) && changes == 1 && !player.queueSize(), "Empty clear revived a batch")) return false;

    if (!player.createPlaylist("Saved") || !player.addToPlaylist("Saved", {tone}) ||
        !player.enqueueFiles(files) || !player.loadPlaylist("Saved", false)) return false;
    if (!check(waitFor(idle) && player.queueSize() == 1 && !player.playRequested(),
               "Replacement inherited pending files")) return false;
    const auto linked = player.entryId();
    if (!player.enqueueFiles(files)) return false;
    player.enqueue(tone);
    player.setShuffle(true);
    if (!check(waitFor(idle) && player.queueSize() == 12004 && player.entryId() == linked &&
               player.queueGroupCount() == 2 && player.canGoNext() && !player.playRequested(),
               "Rebase lost an intervening edit or shuffle state")) return false;
    player.setShuffle(false);
    player.clearQueue();
    if (!player.enqueueFiles({QUrl("https://"), QUrl()})) return false;
    if (!check(waitFor(idle) && !player.queueSize() && !player.error().isEmpty(),
               "Unsupported batch changed the queue or omitted the error")) return false;
    const auto other = QUrl::fromLocalFile(data.filePath("other.wav"));
    if (!writeWave(other.toLocalFile(), 2) || !player.addLibraryTracks({tone, other})) return false;
    player.enqueueMany({other, tone, tone});
    player.playLibraryTrack(tone);
    const auto first = player.entryId();
    if (!check(player.index() == 1, "Library lookup skipped the first duplicate")) return false;
    player.move(2, 0);
    player.playLibraryTrack(tone);
    if (!check(player.index() == 0 && player.entryId() != first, "Stale lookup after move")) return false;
    player.remove(0);
    player.playLibraryTrack(tone);
    if (!check(player.index() == 1 && player.entryId() == first, "Stale lookup after removal")) return false;
    player.clearQueue();
    player.playLibraryTrack(tone);
    if (!check(player.queueSize() == 1 && player.entryId() != first, "Stale lookup after clear")) return false;
    player.stop();
    // The worker may still be running when its owner is destroyed.
    return player.enqueueFiles(files);
}

static bool queueScale(const QTemporaryDir &data)
{
    constexpr int count = 12000;
    const auto tone = QUrl::fromLocalFile(data.filePath("scale.wav"));
    if (!writeWave(tone.toLocalFile(), 6)) return false;
    // Unlinked groups can have independent boundaries even for identical URLs.
    QStringList urls;
    QVariantList groups;
    for (int i = 0; i < count; ++i) {
        urls.append(tone.toString(QUrl::FullyEncoded));
        groups.append(QVariantMap{{"count", 1}, {"playlist", QString()}});
    }
    QSettings settings;
    settings.setValue("queue", urls);
    settings.setValue("queueGroups", groups);
    settings.setValue("index", count - 1);
    settings.sync();
    QElapsedTimer clock;
    clock.start();
    const auto session = std::make_unique<Player>();
    auto &player = *session;
    const auto startup = clock.restart();
    int editable = 0;
    for (int row = 0; row < count; ++row)
        editable += player.canRemoveQueueTrack(row);
    const auto lookup = clock.nsecsElapsed() / 1000;
    clock.restart();
    const auto snapshot = player.queueGroups();
    const auto snapshotUs = clock.nsecsElapsed() / 1000;
    qInfo() << "Groups" << count << "startup ms" << startup << "membership us" << lookup
            << "group snapshot us" << snapshotUs << "RSS KiB" << residentKiB();
    if (!check(editable == count && snapshot.size() == count && player.index() == count - 1 &&
               !player.canMoveQueueTrack(count - 2, count - 1) && !player.canRemoveQueueTrack(count),
               "Group boundaries lost on restore")) return false;
    if (!check(player.property("queueGroupCount").toInt() == count,
               "Group count requires a full plugin snapshot")) return false;
    clock.restart();
    for (int i = 0; i < 1000; ++i) {
        const int group = count - 1 - i;
        if (player.queueGroupAt(group) != snapshot.at(group).toMap()) return false;
    }
    qInfo() << "1000 deep group reads us" << clock.nsecsElapsed() / 1000;
    if (!check(player.queueGroupAt(-1).isEmpty() && player.queueGroupAt(count).isEmpty(),
               "Invalid group returned data")) return false;
    auto *model = player.queueModel();
    const auto last = model->index(count - 1, 0);
    const auto tracks = player.queue();
    if (!check(tracks.size() == count && tracks.last().toMap().value("url") == tone &&
               tracks.last().toMap().value("title") == model->data(last, TrackListModel::TitleRole) &&
               model->data(last, QueueTrackModel::GroupRole).toString().startsWith("11999|"),
               "Deep row disagreed with plugin snapshot")) return false;

    player.setVisualizationActive(true);
    player.play();
    if (!check(waitFor([&] { return player.position() > 100 && player.scopeRms() > 0; }),
               "Large queue playback failed to start")) return false;
    const auto generation = player.entryGeneration();
    const auto id = player.entryId();
    const auto position = player.position();
    clock.restart();
    player.moveQueueGroup(count - 1, 0);
    const auto moveMs = clock.elapsed();
    if (!check(waitFor([&] { return player.position() > position && player.scopeRms() > 0; }) &&
               player.index() == 0 && player.entryId() == id && player.entryGeneration() == generation,
               "Group move restarted a duplicate or lost progress")) return false;
    qInfo() << "Move ms" << moveMs << "entry" << id << "generation" << generation
            << "position ms" << position << player.position() << "RMS" << player.scopeRms();
    player.pause();
    return true;
}

static bool queueGroups(const QTemporaryDir &data)
{
    const auto a = QUrl::fromLocalFile(data.filePath("a.wav"));
    const auto b = QUrl::fromLocalFile(data.filePath("b.wav"));
    if (!writeWave(a.toLocalFile(), 5) || !writeWave(b.toLocalFile(), 2)) return false;
    Player player;
    player.clearQueue();
    player.setVisualizationActive(true);
    auto *model = player.queueModel();
    bool coherent = true;
    int changes = 0;
    QObject observer;
    const auto inspect = [&] {
        int row = 0, group = 0;
        for (const auto &value : player.queueGroups()) {
            const auto map = value.toMap();
            coherent &= player.queueGroupAt(group) == map;
            const auto key = QString::number(group++) + "|" + map.value("name").toString();
            for (int i = 0; i < map.value("count").toInt(); ++i, ++row) {
                const auto actual = model->data(model->index(row, 0), QueueTrackModel::GroupRole);
                if (coherent && actual.toString() != key)
                    qWarning() << "Group mismatch at row" << row << "expected" << key << "got" << actual;
                coherent &= actual.toString() == key;
            }
        }
        coherent &= group == player.queueGroupCount() && row == model->rowCount() && row == player.queueSize();
    };
    QObject::connect(model, &QAbstractItemModel::rowsInserted, &observer, inspect);
    QObject::connect(model, &QAbstractItemModel::rowsRemoved, &observer, inspect);
    QObject::connect(model, &QAbstractItemModel::dataChanged, &observer, inspect);
    QObject::connect(model, &QAbstractItemModel::modelReset, &observer, inspect);
    QObject::connect(&player, &Player::queueChanged, &observer, [&] { ++changes; inspect(); });

    player.enqueueMany({b, a});
    if (!player.createPlaylist("Empty") || !player.appendPlaylist("Empty") ||
        !player.createPlaylist("Live") || !player.addToPlaylist("Live", {a, b}) ||
        !player.appendPlaylist("Live") || !player.appendPlaylist("Live")) return false;
    player.playAt(1);
    if (!check(waitFor([&] { return player.position() > 150 && player.scopeRms() > 0; }),
               "Manual track never decoded")) return false;
    const auto id = player.entryId();
    const auto generation = player.entryGeneration();
    const auto retained = [&](int row) {
        return player.index() == row && player.entryId() == id && player.entryGeneration() == generation;
    };
    const auto before = player.queue();
    const auto groups = player.queueGroups();
    const auto position = player.position();
    changes = 0;
    player.moveQueueGroup(-1, 0);
    player.moveQueueGroup(0, 4);
    player.moveQueueGroup(2, 2);
    player.unlinkQueueGroup(0);
    player.unlinkQueueGroup(4);
    player.removeQueueGroup(-1);
    player.removeQueueGroup(4);
    player.move(1, 2);
    player.move(2, 3);
    player.remove(2);
    player.remove(6);
    if (!check(!changes && player.queue() == before && player.queueGroups() == groups &&
               retained(1) && player.playRequested(), "Invalid edit partially changed the queue")) return false;

    player.moveQueueGroup(2, 0);
    player.moveQueueGroup(2, 0); // Empty, Live, manual, Live.
    if (!check(retained(3) && !player.canRemoveQueueTrack(0) && player.canMoveQueueTrack(3, 2) &&
               waitFor([&] { return player.position() > position && player.scopeRms() > 0; }),
               "Group move lost playback or row permissions")) return false;
    player.pause();
    const auto offset = player.position();
    player.unlinkQueueGroup(1);
    player.unlinkQueueGroup(0);
    if (!player.addToPlaylist("Empty", {a}) || !player.addToPlaylist("Live", {b})) return false;
    if (!check(player.queueSize() == 7 && player.queueGroups().size() == 3 && retained(3) &&
               player.canMoveQueueTrack(0, 1) && !player.canMoveQueueTrack(1, 2) &&
               !player.canRemoveQueueTrack(4), "Unlink changed the wrong subscription")) return false;
    player.removeQueueGroup(0);
    player.removeQueueGroup(1);
    player.move(1, 0);
    if (!check(retained(0) && player.paused() && player.position() == offset &&
               player.playlistTracks("Live").size() == 3 && player.playlistTracks("Empty").size() == 1,
               "Queue edit changed the saved list or paused selection")) return false;
    bool nextEnabled = player.canGoNext();
    QObject::connect(&player, &Player::stateChanged, &observer, [&] { nextEnabled = player.canGoNext(); });
    player.remove(1);
    bool ok = check(coherent, "Queue model published stale groups");
    ok &= check(!nextEnabled && !player.canGoNext() && retained(0), "Next stayed enabled after tail removal");
    return ok;
}

static bool queueIdentity(const QTemporaryDir &data)
{
    const auto tone = QUrl::fromLocalFile(data.filePath("identity.wav"));
    if (!writeWave(tone.toLocalFile(), 5)) return false;
    Player player;
    player.clearQueue();
    player.setVisualizationActive(true);
    const QString name = "Duplicates";
    if (!player.createPlaylist(name) || !player.addToPlaylist(name, {tone, tone}) ||
        !player.appendPlaylist(name) || !player.appendPlaylist(name)) return false;
    QList<quint64> ids;
    for (int i = 0; i < 4; ++i) {
        player.playAt(i);
        const auto id = player.entryId();
        if (!check(id && !ids.contains(id), "Repeated group reused an occurrence")) return false;
        ids.append(id);
    }
    if (!check(waitFor([&] { return player.position() > 150 && player.scopeRms() > 0; }),
               "Active duplicate never decoded")) return false;
    const auto generation = player.entryGeneration();
    const auto position = player.position();
    const auto retained = [&](int row) {
        return player.index() == row && player.entryId() == ids[3] && player.entryGeneration() == generation;
    };

    // Both groups still contain the same URLs in the same order.
    bool ok = player.movePlaylistTrack(name, 0, 1);
    qInfo() << "identity moved" << ids << player.index() << player.entryId();
    ok &= check(retained(2), "Linked move ignored duplicate identity");
    ok &= check(player.movePlaylistTrack(name, 1, 0) && retained(3), "Reverse move lost selection");
    ok &= check(player.removePlaylistTrack(name, 0) && retained(1),
                "Removing an earlier duplicate retired the active identity");
    qInfo() << "identity after removal" << player.index() << player.entryId() << player.entryGeneration();
    if (!ok) return false;
    if (!check(player.playRequested() && waitFor([&] {
            return player.position() > position && player.scopeRms() > 0;
        }) && retained(1), "Linked edit interrupted playback")) return false;
    player.pause();
    const auto paused = player.position();
    if (!check(!player.removePlaylistTrack(name, 2) && !player.movePlaylistTrack(name, 0, 1) &&
               retained(1) && player.queueSize() == 2, "Rejected edit changed identity")) return false;
    if (!check(player.addToPlaylist(name, {tone}) && retained(2) && player.paused() &&
               player.position() == paused, "Appending duplicates changed the paused entry")) return false;
    if (!check(player.removePlaylistTrack(name, 0) && player.index() == 1 && player.paused() &&
               !ids.contains(player.entryId()) && player.entryGeneration() != generation,
               "Removal kept a deleted occurrence alive")) return false;
    player.seekEntry(generation, 2500);
    if (!check(player.position() < 100, "A stale seek reached a replacement duplicate")) return false;

    // Unlink one copy, move it across the other and edit it independently.
    const auto copy = player.entryId();
    player.unlinkQueueGroup(1);
    player.moveQueueGroup(1, 0);
    if (!check(player.entryId() == copy && player.index() == 0 && player.paused(),
               "Group move lost the unlinked copy")) return false;
    player.moveQueueGroup(0, 1);
    player.enqueue(tone);
    player.move(1, 2);
    if (!check(player.index() == 2 && player.entryId() == copy && player.paused(),
               "Manual duplicate move lost identity")) return false;
    player.setShuffle(true);
    player.removeQueueGroup(0);
    if (!check(player.index() == 1 && player.entryId() == copy && player.canGoNext(),
               "Removing another group lost a shuffle turn")) return false;
    player.next();
    const auto added = player.entryId();
    if (!check(added && added != copy && !ids.contains(added) && !player.canGoNext(),
               "Manual append reused a retired identity")) return false;
    player.previous();
    if (!check(player.entryId() == copy && player.paused(), "Shuffle forgot the surviving copy")) return false;

    if (!player.addToPlaylist(name, {tone}) || !player.loadPlaylist(name, false)) return false;
    const auto fresh = player.entryId();
    if (!check(fresh && fresh != copy && fresh != added && !ids.contains(fresh),
               "Queue replacement reused a previous ID")) return false;

    // A separate writer can replace a playlist without changing its length.
    const auto other = QUrl::fromLocalFile(data.filePath("other.wav"));
    if (!writeWave(other.toLocalFile(), 2)) return false;
    PlaylistStore writer;
    const QDir dir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    const auto label = [](const QUrl &url) { return url.fileName(); };
    if (!writer.open(dir.filePath("playlists.sqlite"), {}, label, &QUrl::isValid) ||
        !writer.store(name, {other, tone}, true, label)) return false;
    if (!player.movePlaylistTrack(name, 0, 1)) return false;
    return check(player.entryId() == fresh && player.index() == 0 && player.source() == tone,
                 "Stale edit reassigned the active identity to another URL");
}

static bool shuffleHistory(const QTemporaryDir &data)
{
    QList<quint64> ids;
    for (int i = 1; i <= 1100; ++i) ids.append(i);
    younglion::ShuffleOrder order(42);
    order.reset(ids, ids.first());
    QList<quint64> actual{ids.first()};
    while (const auto id = order.next()) {
        actual.append(id);
        order.select(ids, id, false);
    }
    if (!check(actual.size() == ids.size(), "Incomplete seeded history")) return false;
    for (int i = 1; i < 1024; ++i) {
        const auto id = order.previous();
        if (!check(id == actual.at(actual.size() - 1 - i), "Previous lost seeded history")) return false;
        order.select(ids, id, true);
    }
    if (!check(!order.previous(), "Shuffle history exceeded 1024 selections")) return false;
    for (int i = int(actual.size()) - 1023; i < actual.size(); ++i) {
        if (!check(order.next() == actual.at(i), "Next lost seeded history")) return false;
        order.select(ids, actual.at(i), false);
    }

    // Deleting the current B between visits to A must retain the forward A.
    const QList<quint64> visits{1, 2, 3};
    order.reset(visits, 1);
    order.select(visits, 2, false);
    order.select(visits, 1, false);
    order.select(visits, 3, false);
    order.select(visits, 1, true);
    order.select(visits, 2, true);
    order.reconcile(visits, {1, 3});
    if (!check(order.next() == 1, "Deleted current entry lost its forward visit")) return false;
    order.select({1, 3}, 1, false);
    if (!check(!order.previous() && order.next() == 3, "Duplicate history survived selection")) return false;

    const auto tone = QUrl::fromLocalFile(data.filePath("history.wav"));
    if (!writeWave(tone.toLocalFile(), 5)) return false;
    Player player;
    player.clearQueue();
    player.setShuffle(true);
    player.setTransitionMode(0);
    player.enqueueMany({tone, tone, tone, tone});
    const auto first = player.entryId();
    // A, B, C, B, D. Removing C must not trap the cursor on B in either direction.
    player.playAt(1);
    const auto middle = player.entryId();
    player.playAt(2);
    player.playAt(1);
    player.playAt(3);
    const auto last = player.entryId();
    player.pause();
    player.remove(2);
    player.move(0, 2);
    player.previous();
    if (!check(player.entryId() == middle, "Previous ignored the moved history")) return false;
    player.previous();
    qInfo() << "history after deletion" << first << middle << last << "selected" << player.entryId();
    if (!check(player.entryId() == first && player.paused(), "Previous stuck on repeated history")) return false;
    player.next();
    if (!check(player.entryId() == middle, "Next missed the surviving visit")) return false;
    player.next();
    if (!check(player.entryId() == last && player.paused() && !player.canGoNext(),
               "Next stuck on repeated history")) return false;

    player.setVisualizationActive(true);
    player.setTransitionMode(1);
    player.setTransitionDuration(800);
    player.play();
    const auto progressing = [&] {
        return player.playing() && player.position() > 100 && player.scopeRms() > 0;
    };
    if (!check(waitFor(progressing), "History fixture never decoded")) return false;
    const auto generation = player.entryGeneration();
    player.previous();
    if (!check(player.transitioning(), "Previous did not prepare a handoff")) return false;
    const bool reversible = player.canGoNext();
    player.next();
    if (!check(reversible && !player.transitioning() && player.entryId() == last &&
               player.entryGeneration() == generation && !player.canGoNext(),
               "Next failed to reverse pending Previous at shuffle exhaustion")) return false;
    player.setTransitionMode(0);
    if (!check(waitFor([&] { return player.position() > 3100; }, 6000), "Clock stalled")) return false;
    qInfo() << "history before restart" << last << player.position();
    player.previous();
    if (!check(waitFor([&] { return progressing() && player.position() < 1500; }) &&
               player.entryId() == last && player.entryGeneration() == generation,
               "Late Previous consumed history instead of restarting")) return false;
    player.previous();
    if (!check(player.entryId() == middle && waitFor(progressing),
               "Early Previous missed the previous visit")) return false;
    player.next();
    if (!check(player.entryId() == last && waitFor(progressing), "Forward playback stalled")) return false;
    if (!check(waitFor([&] { return player.playbackState() == Player::PlaybackState::Ended; }, 7500),
               "Final history entry failed to end")) return false;
    player.previous();
    return check(player.entryId() == middle && !player.playRequested() && !player.playing(),
                 "Previous at natural completion failed to return silently");
}

static bool shuffleQueue(const QTemporaryDir &data, const QUrl &tone)
{
    Player player;
    player.clearQueue();
    player.enqueueMany({tone, tone, tone, tone});
    player.setShuffle(true);
    player.setRepeat(0);
    bool ok = true;
    const QList<quint64> ids{11, 12, 13, 14};
    for (unsigned seed = 0; seed < 64; ++seed) {
        younglion::ShuffleOrder bag(seed);
        bag.reset(ids, 11);
        quint64 active = 11;
        for (int cycle = 0; cycle < 4; ++cycle) {
            QSet<quint64> seen;
            if (!cycle) seen.insert(11);
            while (seen.size() < ids.size()) {
                auto id = bag.next();
                if (!id) id = bag.wrap(ids, active);
                if (!ids.contains(id) || seen.contains(id)) return false;
                active = id;
                seen.insert(id);
                bag.select(ids, id, false);
            }
            ok &= check(!bag.next(), "Seeded bag did not exhaust");
        }

        bag.reset(ids, 11);
        const auto preview = bag.next();
        const auto removed = bag.next(preview);
        if (!check(preview && removed && preview != removed && bag.next() == preview,
                   "Speculative selection consumed a turn")) return false;
        bag.select(ids, preview, false);
        auto edited = ids;
        edited.removeOne(removed);
        edited.move(0, 2);
        edited.insert(1, 15);
        bag.reconcile(ids, edited);
        QSet<quint64> expected(edited.cbegin(), edited.cend());
        expected.remove(11);
        expected.remove(preview);
        while (const auto id = bag.next()) {
            if (!check(expected.remove(id), "Reconciliation duplicated or revived a turn")) return false;
            bag.select(edited, id, false);
        }
        if (!check(expected.isEmpty(), "Reconciliation skipped a turn")) return false;
        const auto wrap = bag.wrap(edited, bag.current());
        if (!check(wrap != bag.current() && wrap == bag.wrap(edited, bag.current()) && !bag.next(),
                   "Repeat preview consumed or changed the next cycle")) return false;
    }
    QList<int> order{0};
    for (int i = 1; i < 4; ++i) {
        player.next();
        ok &= check(!order.contains(player.index()), "Shuffle repeated an occurrence before exhaustion");
        order.append(player.index());
    }
    ok &= check(!player.canGoNext(), "Repeat off did not exhaust shuffle");
    player.next();
    ok &= check(player.index() == order.last(), "Shuffle wrapped with Repeat off");
    player.previous();
    ok &= check(player.index() == order[2], "Previous ignored shuffle history");
    player.next();
    ok &= check(player.index() == order.last(), "Next ignored forward history");
    player.enqueue(tone);
    player.next();
    ok &= check(player.index() == 4 && !player.canGoNext(), "Append lost or reset the shuffle cycle");
    player.move(4, 0);
    player.previous();
    ok &= check(player.index() == order.last() + 1, "Move changed the identity of a shuffle entry");
    player.remove(0);
    ok &= check(!player.canGoNext(), "Deleted forward entry survived in shuffle");
    player.setRepeat(1);
    const int before = player.index();
    player.next();
    ok &= check(player.index() != before && !player.playing(), "Shuffle wrap restarted the same entry or resumed playback");
    // The same URL occupies every row. Move the first visited occurrence
    // next to the active one, leaving the only unvisited entry at row zero.
    const auto recording = QUrl::fromLocalFile(data.filePath("shuffle.wav"));
    if (!writeWave(recording.toLocalFile(), 2)) return false;
    player.setRepeat(0);
    player.setVisualizationActive(true);
    const auto progressing = [&] {
        return player.playing() && player.position() > 100 && player.scopeRms() > 0;
    };
    for (bool linked : {false, true}) {
        player.clearQueue();
        player.enqueueMany({recording, recording});
        const auto visited = player.entryId();
        if (linked) {
            if (!player.createPlaylist("Shuffle") || !player.addToPlaylist("Shuffle", {recording}) ||
                !player.appendPlaylist("Shuffle")) return false;
        } else {
            player.enqueue(recording);
        }
        player.playAt(2);
        if (!check(waitFor(progressing), "Active duplicate never decoded")) return false;
        const auto removed = player.entryId();
        player.move(0, 1);
        if (linked) {
            player.pause();
            player.removeQueueGroup(1);
        } else {
            player.remove(2);
        }
        qInfo() << "Group removal" << linked << "visited, removed, selected"
                << visited << removed << player.entryId() << "row" << player.index();
        ok &= check(player.index() == 0 && player.entryId() != visited && player.entryId() != removed &&
                    !player.canGoNext(), "Removal replayed a visited neighbor instead of the remaining occurrence");
        if (linked) {
            ok &= check(player.paused() && !player.playRequested() && !player.playing() &&
                        player.playlistTracks("Shuffle").size() == 1, "Group removal changed pause or playlist");
        } else {
            ok &= check(waitFor(progressing), "Shuffle replacement lost decoder progress");
            player.remove(player.index());
            ok &= check(!player.playRequested() && !player.playing() && !player.canGoNext() &&
                        player.entryId() == visited, "Removing the final turn restarted an exhausted cycle");
        }
    }
    // Exhaust the cycle, then append while Repeat All is preparing a
    // previously visited entry. The new occurrence still owns this turn.
    player.clearQueue();
    player.enqueueMany({recording, recording});
    player.setRepeat(1);
    player.setTransitionMode(1);
    player.setTransitionDuration(1000);
    player.playAt(1);
    const auto outgoing = player.entryId();
    if (!check(waitFor([&] { return player.transitioning(); }), "No repeat preload")) return false;
    player.enqueue(recording);
    if (!check(waitFor([&] { return player.entryId() != outgoing && progressing(); }) &&
               player.index() == 2, "Repeat preload bypassed a newly appended occurrence")) return false;
    player.setTransitionMode(0);
    player.setRepeat(0);
    if (!check(waitFor([&] { return player.playbackState() == Player::PlaybackState::Ended; }) &&
               player.index() == 2 && !player.canGoNext(), "Shuffle did not stop at natural exhaustion")) return false;

    player.setShuffle(false);
    player.setShuffle(true);
    const auto active = player.entryId();
    const auto generation = player.entryGeneration();
    player.setRepeat(2);
    player.play();
    if (!check(waitFor([&] { return player.entryGeneration() > generation && progressing(); }) &&
               player.entryId() == active, "Repeat One consumed a new shuffle turn")) return false;
    player.pause();
    player.next();
    const auto second = player.entryId();
    player.next();
    ok &= check(player.paused() && active != second && player.entryId() != active &&
                player.entryId() != second && !player.canGoNext(), "Toggle or manual Next lost a shuffle turn");
    player.setRepeat(1);
    player.remove(player.index());
    const auto wrapped = player.entryId();
    player.setRepeat(0);
    ok &= check(wrapped == active && player.canGoNext() && player.paused(),
                "Removing the last turn failed to begin a fresh cycle");
    player.next();
    ok &= check(player.entryId() == second && !player.canGoNext(), "Repeat cycle lost its final survivor");
    return ok;
}

static int measureLibrary(const QTemporaryDir &data, int count)
{
    if (count < 1 || count > 50000) return 1;
    const auto folder = data.filePath("music");
    if (!QDir().mkpath(folder)) return 1;
    for (int i = 0; i < count; ++i) {
        QFile file(folder + QString("/track-%1.mp3").arg(i));
        if (!file.open(QIODevice::WriteOnly)) return 1;
    }
    qputenv("YOUNGLION_RESONANCE_HISTORY", data.filePath("absent.json").toUtf8());
    QElapsedTimer clock;
    clock.start();
    Player player;
    qInfo() << "tracks" << count << "Player startup ms" << clock.restart();
    for (int pass = 0; pass < 2; ++pass) {
        QEventLoop loop;
        QTimer heartbeat;
        heartbeat.setTimerType(Qt::PreciseTimer);
        qint64 last = 0, gap = 0;
        auto sample = [&] {
            const auto now = clock.elapsed();
            gap = qMax(gap, now - last);
            last = now;
        };
        QObject::connect(&heartbeat, &QTimer::timeout, &loop, sample);
        bool success = false;
        QObject::connect(&player, &Player::libraryScanFinished, &loop, [&](bool ok) {
            success = ok;
            loop.quit();
        });
        clock.restart();
        heartbeat.start(10);
        player.scanFolder(QUrl::fromLocalFile(folder));
        QTimer::singleShot(180000, &loop, &QEventLoop::quit);
        if (player.libraryBusy()) loop.exec();
        sample();
        qInfo() << "scan" << pass << "elapsed ms" << last << "max event gap ms" << gap;
        const auto usage=player.detailUsage();
        if (usage.reads || usage.leases || usage.fieldBytes || usage.jobs) return 1;
        if (!success || player.libraryCount() != count || player.libraryModel()->rowCount() != count)
            return 1;
    }
    return QProcess::execute(QCoreApplication::applicationFilePath(),
        {"--reopen-library",QCoreApplication::applicationName(),QString::number(count)});
}

int main(int argc, char **argv)
{
    QTemporaryDir data;
    if (!data.isValid())
        return 1;
    qputenv("XDG_CONFIG_HOME", data.filePath("config").toUtf8());
    qputenv("XDG_DATA_HOME", data.filePath("data").toUtf8());
    QGuiApplication app(argc, argv);
    app.setOrganizationName("YoungLionTest");
    // Qt test mode ignores XDG_DATA_HOME. Each invocation needs its own SQLite files.
    app.setApplicationName("MusicPlayerQueueTest-" + QFileInfo(data.path()).fileName());
    QStandardPaths::setTestModeEnabled(true);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, data.path());

    if (app.arguments().value(1) == "--deck-reuse")
        return deckReuse(data, app.arguments().value(2).toInt()) ? 0 : 1;
    if (app.arguments().value(1) == "--overlap-end")
        return overlapEnd(data, app.arguments().value(2).toInt()) ? 0 : 1;
    if (app.arguments().value(1) == "--handoff-commands") return handoffCommands(data) ? 0 : 1;
    if (app.arguments().value(1) == "--preload-failure")
        return preloadFailure(data, app.arguments().at(2), app.arguments().at(3).toInt()) ? 0 : 1;
    if (app.arguments().value(1) == "--master-mute") return masterMute(data) ? 0 : 1;
    if (app.arguments().value(1) == "--reopen-muted") {
        app.setApplicationName(app.arguments().at(2));
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, app.arguments().at(3));
        const int count = app.arguments().at(4).toInt();
        const auto player = std::make_unique<Player>();
        const auto outputs = player->findChildren<QAudioOutput *>();
        if (player->queueSize() != count || player->volume() != 0 || outputs.size() != 2 ||
            outputs[0]->volume() || outputs[1]->volume() || player->playRequested()) return 1;
        if (!QMetaObject::invokeMethod(player.get(), "toggleMute")) return 1;
        qInfo() << "Reopened muted" << count << "restored" << player->volume();
        return !player->playing() && !player->playRequested() &&
               player->volume() == app.arguments().at(5).toDouble() ? 0 : 1;
    }
    if (app.arguments().value(1) == "--reopen-transitions") {
        app.setApplicationName(app.arguments().at(2));
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, app.arguments().at(3));
        const bool automatic = app.arguments().at(4).toInt();
        // A stack fixture here reserves the analysis buffers for every test in main.
        const auto player = std::make_unique<Player>();
        return check(player->transitionMode() == 1 && player->transitionDuration() == 1000 &&
                     player->autoTransitions() == automatic && player->manualTransitions() != automatic &&
                     !player->playRequested(), "Restart changed independent preferences") ? 0 : 1;
    }
    if (app.arguments().value(1) == "--transition-fallback")
        return transitionFallback(data) ? 0 : 1;
    if (app.arguments().value(1) == "--transition-preferences")
        return transitionPreferences(data) ? 0 : 1;
    if (app.arguments().value(1) == "--transition-edits")
        return transitionEdits(data, app.arguments().value(2).toInt()) ? 0 : 1;
    if (app.arguments().value(1) == "--transition-recovery") return transitionRecovery(data) ? 0 : 1;
    if (app.arguments().value(1) == "--output-routing")
        return outputRouting(app.arguments().value(2), app.arguments().value(3)) ? 0 : 1;
    if (app.arguments().value(1) == "--navigation") return navigation(data) ? 0 : 1;
    if (app.arguments().value(1) == "--slow-checkpoint") return slowCheckpoint(data) ? 0 : 1;
    if (app.arguments().value(1) == "--crash-checkpoint") return crashCheckpoint(data, app.arguments()) ? 0 : 1;
    if (app.arguments().value(1) == "--queue-recovery") return queueRecovery(data) ? 0 : 1;
    if (app.arguments().value(1) == "--queue-persistence") return queuePersistence(data) ? 0 : 1;
    if (app.arguments().value(1) == "--reopen-checkpoint") {
        app.setApplicationName(app.arguments().at(2));
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, app.arguments().at(3));
        const auto player = std::make_unique<Player>();
        return check(player->queueSize() == 12003 && player->index() == 1 &&
                     player->queueGroupCount() == 3 && player->queueGroupAt(0).value("playlist") == "Empty" &&
                     player->queueGroupAt(1).value("playlist") == "Live" &&
                     player->queueGroupAt(2).value("count").toInt() == 12001 &&
                     !player->playRequested() && !player->playing() &&
                     waitFor([&] { return player->position() == 750; }) && !player->playing(),
                     "Restored wrong selection, offset, groups or intent") ? 0 : 1;
    }
    if (app.arguments().value(1) == "--queue-build") return queueBuild(data) ? 0 : 1;
    if (app.arguments().value(1) == "--queue-scale") return queueScale(data) ? 0 : 1;
    if (app.arguments().value(1) == "--queue-clear") return queueClear(data) ? 0 : 1;
    if (app.arguments().value(1) == "--reopen-cleared") {
        app.setApplicationName(app.arguments().at(2));
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, app.arguments().at(3));
        if (!check(emptyCheckpoint(), "Clear was not flushed to disk")) return 1;
        const auto player = std::make_unique<Player>();
        return check(player->index() == -1 && player->queueSize() == 0 && player->queueGroups().isEmpty() &&
                     player->libraryCount() == 1 && player->playlistTracks("Saved").size() == 2 &&
                     player->playlistTracks("Empty").size() == 1 && !player->playRequested(),
                     "Restart resurrected the queue or lost saved tracks") ? 0 : 1;
    }
    if (app.arguments().value(1) == "--restore-case")
        return restoreCase(data, app.arguments().value(2)) ? 0 : 1;
    if (app.arguments().value(1) == "--cold-restart") {
        const auto path = app.arguments().at(3);
        app.setApplicationName("MusicPlayerSessionTest-" + QFileInfo(path).dir().dirName());
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QFileInfo(path).absolutePath());
        return session(app.arguments().at(2), path) ? 0 : 1;
    }

    if (app.arguments().value(1) == "--mp3-timeline")
        return mp3Timeline(data, QUrl::fromLocalFile(app.arguments().value(2)),
                           app.arguments().value(3).toLongLong(), app.arguments().value(4)) ? 0 : 1;

    if (app.arguments().value(1) == "--mp3-artwork")
        return mp3ArtworkRecovery(data, app.arguments().value(2)) ? 0 : 1;

    if (app.arguments().value(1) == "--decode-local")
        return decodeLocal(QUrl::fromLocalFile(app.arguments().value(2)),
                           app.arguments().contains("--malformed")) ? 0 : 1;

    if (app.arguments().value(1) == "--reopen-speed") {
        app.setApplicationName(app.arguments().at(2));
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, app.arguments().at(3));
        const auto restored = std::make_unique<Player>();
        return check(restored->preferredPlaybackRate() == 1.25 && restored->playbackRate() == 1.25 &&
                     !restored->playRequested(), "Speed preference did not survive restart") ? 0 : 1;
    }
    if (app.arguments().value(1) == "--reopen-folder-link") {
        app.setApplicationName(app.arguments().at(2));
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, app.arguments().at(3));
        const QString name = app.arguments().at(4);
        const int expected = app.arguments().at(5).toInt();
        const QString arriving = app.arguments().value(6);
        if (!arriving.isEmpty() && !writeWave(arriving)) return 1;
        Player player;
        return check(waitFor([&] {
            return player.isFolderLinkedPlaylist(name) && player.playlistTracks(name).size() == expected;
        }, 4000), "Cold restart did not sync linked folder playlist") ? 0 : 1;
    }
    if (app.arguments().value(1)=="--reopen-library") {
        app.setApplicationName(app.arguments().at(2));
        const int count=app.arguments().at(3).toInt();
        QElapsedTimer timer;
        timer.start();
        Player player;
        auto *model=player.libraryModel();
        if (count<1 || player.libraryCount()!=count || model->rowCount()!=count) return 1;
        const auto launch=timer.elapsed();
        for (int row : {0,count/2,count-1})
            if (!model->data(model->index(row,0),TrackListModel::UrlRole).toUrl().isValid()) return 2;
        QCoreApplication::processEvents();
        const auto usage=player.detailUsage();
        qInfo() << "Reopened tracks" << count << "startup ms" << launch << "with pages ms"
                << timer.elapsed() << "rich reads" << usage.reads << "RSS KiB" << residentKiB();
        return usage.reads || usage.leases || usage.jobs || usage.imageBytes || usage.fieldBytes ? 3 : 0;
    }
    if (app.arguments().value(1) == "--measure-library")
        return measureLibrary(data, app.arguments().value(2).toInt());

    // A stored entry may become unsupported across versions. Its removal
    // must not shift the selection to the next valid entry.
    const auto restored = QUrl::fromLocalFile(data.filePath("restored.wav"));
    const auto later = QUrl::fromLocalFile(data.filePath("later.wav"));
    if (!writeWave(restored.toLocalFile()) || !writeWave(later.toLocalFile())) return 1;
    {
        QSettings settings;
        settings.setValue("queue", QStringList{"https://", restored.toString(QUrl::FullyEncoded),
                                               later.toString(QUrl::FullyEncoded)});
        settings.setValue("index", 1);
        settings.setValue("position", 0);
        settings.setValue("playlists", QVariantMap{{"Legacy migration", QStringList{restored.toString(QUrl::FullyEncoded), restored.toString(QUrl::FullyEncoded), "https://"}}, {"Legacy empty", QStringList{}}});
        settings.sync();
    }
    const auto studioHistory = data.filePath("studio/history.json");
    qputenv("YOUNGLION_RESONANCE_HISTORY", studioHistory.toUtf8());
    if (app.arguments().value(1) == "--tagged") return taggedDetails(data, app.arguments().value(2)) ? 0 : 1;
    if (app.arguments().contains("--details")) return details(data, restored, later) ? 0 : 1;
    if (app.arguments().contains("--watch")) return watchedLibrary(data) ? 0 : 1;
    if (app.arguments().contains("--folder-link")) return folderLinkPlaylists(data) ? 0 : 1;
    if (app.arguments().contains("--locked")) return lockedTransport(later) ? 0 : 1;
    if (app.arguments().contains("--queue-groups")) return queueGroups(data) ? 0 : 1;
    if (app.arguments().contains("--queue-identity")) return queueIdentity(data) ? 0 : 1;
    if (app.arguments().contains("--shuffle-history")) return shuffleHistory(data) ? 0 : 1;
    if (app.arguments().contains("--shuffle")) return shuffleQueue(data, restored) ? 0 : 1;
    if (app.arguments().contains("--stream-recovery")) return streamRecovery(restored) ? 0 : 1;
    if (app.arguments().contains("--speed")) return playbackSpeed(data) ? 0 : 1;
    if (app.arguments().contains("--deadline")) return playbackDeadline(restored) ? 0 : 1;
    if (app.arguments().contains("--queue-failures")) return queueFailures(data, restored) ? 0 : 1;
    if (app.arguments().contains("--transport")) return transport(data, restored) ? 0 : 1;
    Player player;
    bool ok = check(player.queueSize() == 2 && player.index() == 0 && player.source() == restored,
                    "Filtering saved URLs shifted the restored selection");
    // Both media decks must use the default route. Simulate an output-change
    // notification after assigning an alternate device when hardware permits.
    const auto outputs = player.findChildren<QAudioOutput *>(QString(), Qt::FindDirectChildrenOnly);
    auto *devices = player.findChild<QMediaDevices *>(QString(), Qt::FindDirectChildrenOnly);
    ok &= check(outputs.size() == 2 && devices, "Audio routing does not monitor both playback decks");
    const auto defaultDevice = QMediaDevices::defaultAudioOutput();
    ok &= check(player.property("outputNames").toStringList().size() == QMediaDevices::audioOutputs().size() + 1,
                "Missing system or explicit audio outputs");
    if (outputs.size() == 2 && devices && !defaultDevice.isNull()) {
        const auto currentSource = player.source();
        const auto currentIndex = player.index();
        const auto currentQueue = player.queue();
        const auto volume = player.volume();
        const auto firstVolume = outputs.at(0)->volume();
        const auto secondVolume = outputs.at(1)->volume();
        for (auto *output : outputs)
            ok &= check(output->device().id() == defaultDevice.id(), "Initial audio output is not the system default");
        for (const auto &candidate : QMediaDevices::audioOutputs()) {
            if (candidate.id() == defaultDevice.id()) continue;
            const int choice = int(QMediaDevices::audioOutputs().indexOf(candidate)) + 1;
            ok &= check(player.setProperty("outputIndex", choice), "Cannot select an explicit audio output");
            QMetaObject::invokeMethod(devices, "audioOutputsChanged", Qt::DirectConnection);
            player.setProperty("outputIndex", -1);
            for (auto *output : outputs)
                ok &= check(output->device().id() == candidate.id(), "Explicit route lost on device event");
            qInfo() << "Verified alternate route on two decks" << choice;
            player.setProperty("outputIndex", 0);
            for (auto *output : outputs) output->setDevice(candidate);
            break;
        }
        ok &= check(QMetaObject::invokeMethod(devices, "audioOutputsChanged", Qt::DirectConnection),
                    "Unable to deliver system audio output notification");
        for (auto *output : outputs)
            ok &= check(output->device().id() == defaultDevice.id(), "Audio output event did not restore the default route");
        ok &= check(player.source() == currentSource && player.index() == currentIndex &&
                    player.queue() == currentQueue && player.volume() == volume &&
                    outputs.at(0)->volume() == firstVolume && outputs.at(1)->volume() == secondVolume,
                    "Audio routing changed playback state or volume");
    }
    ok &= check(player.playlists().contains("Legacy empty") && player.playlistTracks("Legacy migration").size() == 2, "Legacy playlist migration lost entries or duplicates");
    player.remove(1);
    player.remove(0);
    ok &= check(player.queueSize() == 0 && player.index() == -1, "Initial queue is not empty");
    player.enqueue(QUrl("https://", QUrl::StrictMode));
    ok &= check(player.queueSize() == 0 && !player.error().isEmpty(), "Hostless URL accepted");
    player.enqueue(QUrl("https://example.org/%zz", QUrl::StrictMode));
    ok &= check(player.queueSize() == 0, "Malformed URL accepted");
    player.enqueueStream("file:///tmp/example.wav");
    ok &= check(player.queueSize() == 0 && !player.error().isEmpty(), "Local URL accepted in stream input");
    player.enqueueStream("ftp://example.org/audio");
    ok &= check(player.queueSize() == 0, "Unsupported stream scheme accepted");

    // Local files avoid external network requests during the test.
    const auto first = QUrl::fromLocalFile(data.filePath("first.wav"));
    const auto second = QUrl::fromLocalFile(data.filePath("second.wav"));
    if (!writeWave(first.toLocalFile()) || !writeWave(second.toLocalFile())) return 1;
    player.enqueue(first);
    ok &= check(player.queueSize() == 1 && player.index() == 0, "First item was not selected");
    player.enqueueStream("not-a-stream");
    ok &= check(!player.error().isEmpty(), "Invalid input did not report an error");
    player.enqueue(second);
    ok &= check(player.queueSize() == 2 && player.error().isEmpty(), "Successful enqueue did not clear input error");
    player.move(0, 1);
    ok &= check(player.index() == 1 && player.source() == first, "Reordering changed current track");
    player.remove(0);
    ok &= check(player.index() == 0 && player.source() == first, "Removing previous entry changed current track");
    player.remove(0);
    ok &= check(player.queueSize() == 0 && player.index() == -1 && player.source().isEmpty(), "Removing final entry did not reset selection");
    // Folder playlists preserve deterministic order, include uppercase extensions,
    // and do not modify the active queue until explicitly loaded.
    QDir().mkpath(data.filePath("music/sub"));
    const auto songA = data.filePath("music/A.WAV");
    const auto songB = data.filePath("music/sub/B.wav");
    if (!writeWave(songA) || !writeWave(songB)) return 1;
    {
        QFile file(data.filePath("music/ignore.txt"));
        if (!file.open(QIODevice::WriteOnly)) return 1;
    }
    const QUrl folder = QUrl::fromLocalFile(data.filePath("music"));
    ok &= check(player.createFolderPlaylist("", folder, true) == "music", "Folder playlist default name failed");
    const auto folderItems = player.playlistTracks("music");
    ok &= check(folderItems.size() == 2 && folderItems.value(0).toMap().value("url").toUrl() == QUrl::fromLocalFile(QFileInfo(songA).canonicalFilePath())
        && folderItems.value(1).toMap().value("url").toUrl() == QUrl::fromLocalFile(QFileInfo(songB).canonicalFilePath()), "Folder playlist ordering or filtering failed");
    ok &= check(player.queueSize() == 0, "Folder creation modified active queue");
    ok &= check(player.createFolderPlaylist("top only", folder, false) == "top only"
        && player.playlistTracks("top only").size() == 1, "Nonrecursive folder scan failed");
    ok &= check(player.createFolderPlaylist("music", folder, false).isEmpty()
        && player.playlistTracks("music").size() == 2, "Duplicate name overwrote saved playlist");
    ok &= check(!player.renamePlaylist("music", "top only"), "Rename replaced an existing playlist");
    ok &= check(player.renamePlaylist("music", "Album"), "Rename failed");
    ok &= check(player.loadPlaylist("Album", false) && player.queueSize() == 2 && player.index() == 0
        && !player.playing(), "Load playlist failed");
    ok &= check(player.appendPlaylist("top only") && player.queueSize() == 3, "Append playlist failed");
    ok &= check(player.updatePlaylist("Album") && player.playlistTracks("Album").size() == 3 &&
                player.queueSize() == 4 && player.queueGroups().size() == 2, "Update playlist did not synchronize its linked group");

    QEventLoop waitForScan;
    QString asyncName;
    const auto connection = QObject::connect(&player, &Player::folderPlaylistCreated, &waitForScan,
        [&](const QString &name) {
            asyncName = name;
            waitForScan.quit();
        });
    player.createFolderPlaylistAsync("Background folder", folder, true);
    ok &= check(player.playlistBusy(), "Background scan did not publish busy state");
    QTimer::singleShot(5000, &waitForScan, &QEventLoop::quit);
    waitForScan.exec();
    QObject::disconnect(connection);
    ok &= check(!player.playlistBusy() && asyncName == "Background folder"
        && player.playlistTracks(asyncName) == folderItems, "Background folder scan failed");

    QEventLoop waitForLibrary;
    bool libraryScanSucceeded = false;
    const auto libraryConnection = QObject::connect(&player, &Player::libraryScanFinished, &waitForLibrary,
        [&](bool success) {
            libraryScanSucceeded = success;
            waitForLibrary.quit();
        });
    player.scanFolder(folder);
    ok &= check(player.libraryBusy(), "Library scan did not publish busy state");
    QTimer::singleShot(5000, &waitForLibrary, &QEventLoop::quit);
    waitForLibrary.exec();
    QObject::disconnect(libraryConnection);
    // The Qt test-mode data path may contain tracks from a previous local
    // run. Check the two unique fixture paths, not the total row count.
    bool foundA = false, foundB = false;
    for (const auto &entry : player.library()) {
        const auto url = entry.toMap().value("url").toUrl();
        foundA |= url == QUrl::fromLocalFile(QFileInfo(songA).canonicalFilePath());
        foundB |= url == QUrl::fromLocalFile(QFileInfo(songB).canonicalFilePath());
    }
    ok &= check(libraryScanSucceeded && !player.libraryBusy() && foundA && foundB,
        "Asynchronous library scan failed");
    // Import relative paths, UTF-8, duplicate entries, and remote streams.
    QFile m3u(data.filePath("sample.m3u8"));
    if (!m3u.open(QIODevice::WriteOnly))
        return 1;
    m3u.write("\xef\xbb\xbf#EXTM3U\r\n#EXTINF:-1,First\r\nmusic/A.WAV\r\nmusic/sub/B.wav\n"
              "https://example.org/live.mp3\nmusic/A.WAV\nftp://example.org/unsupported\n");
    m3u.close();
    ok &= check(player.importPlaylist("", QUrl::fromLocalFile(m3u.fileName())) == "sample", "M3U8 import failed");
    const auto imported = player.playlistTracks("sample");
    ok &= check(imported.size() == 4 && imported.value(0).toMap().value("url").toUrl() == QUrl::fromLocalFile(QFileInfo(songA).canonicalFilePath())
        && imported.value(2).toMap().value("url").toUrl() == QUrl("https://example.org/live.mp3")
        && imported.value(3).toMap().value("url").toUrl() == QUrl::fromLocalFile(QFileInfo(songA).canonicalFilePath()), "Imported playlist entries differ");
    const QUrl exported = QUrl::fromLocalFile(data.filePath("exported.m3u8"));
    ok &= check(player.exportPlaylist("sample", exported), "M3U8 export failed");
    ok &= check(player.importPlaylist("roundtrip", exported) == "roundtrip"
        && player.playlistTracks("roundtrip") == imported, "Playlist roundtrip changed track order or URLs");

    QFile pls(data.filePath("sample.pls"));
    if (!pls.open(QIODevice::WriteOnly))
        return 1;
    pls.write("[playlist]\nFile2=music/sub/B.wav\nFile1=music/A.WAV\nNumberOfEntries=2\nVersion=2\n");
    pls.close();
    ok &= check(player.importPlaylist("PLS", QUrl::fromLocalFile(pls.fileName())) == "PLS"
        && player.playlistTracks("PLS") == folderItems, "PLS entry numbering was not preserved");
    QFile hls(data.filePath("stream.m3u8"));
    if (!hls.open(QIODevice::WriteOnly))
        return 1;
    hls.write("#EXTM3U\n#EXT-X-TARGETDURATION:6\nsegment.ts\n");
    hls.close();
    ok &= check(player.importPlaylist("HLS", QUrl::fromLocalFile(hls.fileName())).isEmpty(),
        "HLS manifest was treated as a playlist");
    ok &= check(player.removePlaylist("top only") && !player.playlists().contains("top only")
        && QFile::exists(songA), "Playlist deletion removed a source file or failed");
    // Edit a saved playlist without replacing or modifying the active queue.
    const auto queueBefore = player.queue();
    int playlistNotifications = 0;
    QObject::connect(&player, &Player::playlistsChanged, &app, [&] { ++playlistNotifications; });
    ok &= check(player.createPlaylist("Independent"), "Empty playlist creation failed");
    ok &= check(player.playlists().contains("Independent") && player.playlistTracks("Independent").isEmpty(),
        "Empty saved playlist is not discoverable");
    ok &= check(player.addToPlaylist("Independent", {QUrl::fromLocalFile(QFileInfo(songA).canonicalFilePath()),
        QUrl::fromLocalFile(QFileInfo(songB).canonicalFilePath())}), "Adding tracks directly to playlist failed");
    ok &= check(player.movePlaylistTrack("Independent", 1, 0)
        && player.playlistTracks("Independent").value(0).toMap().value("url").toUrl()
            == QUrl::fromLocalFile(QFileInfo(songB).canonicalFilePath()), "Saved track reordering failed");
    ok &= check(player.removePlaylistTrack("Independent", 1)
        && player.playlistTracks("Independent").size() == 1, "Saved track removal failed");
    ok &= check(player.queue() == queueBefore, "Editing a playlist changed the active queue");
    bool visible = false;
    for (const auto &entry : player.playlistSummaries()) {
        const auto item = entry.toMap();
        if (item.value("name") == "Independent" && item.value("count").toInt() == 1)
            visible = true;
    }
    ok &= check(visible && playlistNotifications == 4, "Playlist model did not publish edits");
    ok &= check(player.removePlaylistTrack("Independent", 0)
        && player.playlists().contains("Independent") && player.playlistTracks("Independent").isEmpty(),
        "Removing the last track deleted the saved playlist");
    QSettings persisted;
    const auto saved = persisted.value("playlists").toMap();
    ok &= check(saved.contains("Legacy migration") && player.playlistTracks("sample").size() == 4,
        "Legacy backup or SQLite playlist content lost");
    {
        PlaylistStore reopened;
        const auto path = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath("playlists.sqlite");
        ok &= check(reopened.open(path, saved, [](const QUrl &url){return url.fileName();}, [](const QUrl &){return true;}) &&
            reopened.rows("Legacy migration").size() == 2 && reopened.rows("sample").size() == 4,
            "SQLite restart or migration idempotency failed");
    }

    player.setTransitionMode(3);
    player.setTransitionDuration(25000);
    player.setAutoTransitions(false);
    player.setManualTransitions(false);
    player.setVolume(0.65);
    persisted.sync();
    ok &= check(player.transitionMode()==3 && player.transitionDuration()==12000
        && !player.autoTransitions() && !player.manualTransitions() && !player.transitioning()
        && persisted.value("transition/mode").toInt()==3
        && persisted.value("transition/duration").toInt()==12000
        && !persisted.value("transition/automatic").toBool()
        && !persisted.value("transition/manual").toBool(),
        "Transition settings were not bounded or persisted");
    player.setTransitionMode(-10);
    player.setTransitionDuration(0);
    ok &= check(player.transitionMode()==0 && player.transitionDuration()==500
        && std::abs(player.volume()-0.65)<0.001, "Transition settings changed master volume");
    // Real large-folder enumeration, background SQLite transaction and
    // repeat-scan deduplication. These files need not contain decodable audio.
    const auto largeFolder = data.filePath("large-library");
    if (!QDir().mkpath(largeFolder))
        return 1;
    constexpr int largeCount = 5000;
    QVariantList largeSelection;
    largeSelection.reserve(largeCount);
    for (int i = 0; i < largeCount; ++i) {
        const auto path = QDir(largeFolder).filePath(QString("track-%1.mp3").arg(i, 5, 10, QLatin1Char('0')));
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly))
            return 1;
        file.close();
        largeSelection.append(QUrl::fromLocalFile(path));
    }
    auto scanLarge = [&] {
        QEventLoop loop;
        bool succeeded = false;
        const auto connection = QObject::connect(&player, &Player::libraryScanFinished, &loop, [&](bool success) {
            succeeded = success;
            loop.quit();
        });
        player.scanFolder(QUrl::fromLocalFile(largeFolder));
        QTimer::singleShot(45000, &loop, &QEventLoop::quit);
        if (player.libraryBusy())
            loop.exec();
        QObject::disconnect(connection);
        return succeeded && !player.libraryBusy();
    };
    QElapsedTimer scanClock;
    scanClock.start();
    ok &= check(scanLarge(), "5000-track background library scan failed");
    qInfo() << "Import" << largeCount << "empty fixtures, ms" << scanClock.elapsed();
    const auto librarySize = player.library().size();
    ok &= check(librarySize >= largeCount, "Large library dropped tracks");
    // A no-op upsert still runs BEFORE INSERT triggers and takes a write lock.
    QSqlQuery guard(QSqlDatabase::database("music-library"));
    ok &= check(guard.exec("CREATE TRIGGER reject_reimport BEFORE INSERT ON tracks "
                           "BEGIN SELECT RAISE(ABORT,'unchanged file reimported'); END"),
                "Cannot install rescan guard");
    ok &= check(scanLarge() && player.library().size() == librarySize, "Repeated scan rewrote unchanged tracks");
    ok &= check(guard.exec("DROP TRIGGER reject_reimport"), "Cannot drop rescan guard");
    QFile changed(largeSelection.last().toUrl().toLocalFile());
    if (!changed.open(QIODevice::Append) || changed.write("updated") != 7) return 1;
    changed.close();
    ok &= check(scanLarge() && guard.exec("SELECT count(*) FROM library_fingerprints WHERE size=7")
                && guard.next() && guard.value(0).toInt() >= 1, "Changed file fingerprint was not updated");
    guard.finish();
    // A source scan removes only missing tracks which it owns.
    const auto removedPath = largeSelection.first().toUrl().toLocalFile();
    {
        const auto url = QUrl::fromLocalFile(removedPath);
        QMediaMetaData tags;
        tags.insert(QMediaMetaData::Title, QStringLiteral("Test title"));
        tags.insert(QMediaMetaData::AlbumTitle, QStringLiteral("Test album"));
        const auto path = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath("library.sqlite");
        const auto connection = QStringLiteral("metadata-regression");
        {
            auto db = QSqlDatabase::addDatabase("QSQLITE",connection);
            db.setDatabaseName(path);
            ok &= check(db.open() && younglion::storeMetadata(db,url,tags,1234) &&
                        younglion::cachedMetadata(db,url).value("title").toString() == "Test title",
                        "Metadata persistence failed");
            const QUrl providerUrl("content://media/external/audio/media/987654");
            QSqlQuery provider(db);
            provider.prepare("INSERT INTO track_metadata(url,size,modified,title,artist,album,duration) VALUES(?,?,?,?,?,?,?)");
            provider.addBindValue(providerUrl.toString(QUrl::FullyEncoded));
            provider.addBindValue(12345);
            provider.addBindValue(67890);
            provider.addBindValue("Indexed title");
            provider.addBindValue("Indexed artist");
            provider.addBindValue("Indexed album");
            provider.addBindValue(5000);
            ok &= check(provider.exec(), "Could not seed MediaStore metadata");
            provider.finish();
            const QMediaMetaData partial;
            ok &= check(younglion::storeMetadata(db,providerUrl,partial,5000) &&
                younglion::cachedMetadata(db,providerUrl).value("title").toString() == "Indexed title" &&
                younglion::cachedMetadata(db,providerUrl).value("artist").toString() == "Indexed artist",
                "Partial playback tags erased provider metadata");
            provider.prepare("SELECT size,modified FROM track_metadata WHERE url=?");
            provider.addBindValue(providerUrl.toString(QUrl::FullyEncoded));
            ok &= check(provider.exec() && provider.next() && provider.value(0).toInt()==12345 &&
                provider.value(1).toInt()==67890, "Playback tags erased provider fingerprint");
            provider.finish();
            const auto oldArtwork = younglion::ArtworkCache::path(url);
            { QFile changed(removedPath); if (!changed.open(QIODevice::Append)) return 1; changed.write("new"); }
            ok &= check(younglion::cachedMetadata(db,url).isEmpty() &&
                        younglion::ArtworkCache::path(url) != oldArtwork,
                        "File modification did not invalidate metadata or artwork key");
        }
        QSqlDatabase::removeDatabase(connection);
        QImage cover(1024,768,QImage::Format_RGB32);
        cover.fill(Qt::red);
        const auto coverUrl = younglion::ArtworkCache::store(younglion::ArtworkCache::path(url),cover);
        const QImage cached(coverUrl.toLocalFile());
        ok &= check(!cached.isNull() && cached.width() <= younglion::ArtworkCache::maxEdge &&
                    cached.height() <= younglion::ArtworkCache::maxEdge && younglion::ArtworkCache::lookup(url) == coverUrl,
                    "Artwork scaling or lookup failed");
        QFile::remove(coverUrl.toLocalFile());
    }
    ok &= check(QFile::remove(removedPath) && scanLarge() && player.libraryCount() == librarySize-1,
                "Incremental scan failed to remove missing source member");
    { QFile restored(removedPath); if (!restored.open(QIODevice::WriteOnly)) return 1; restored.write("changed"); }
    ok &= check(scanLarge() && player.libraryCount() == librarySize,
                "Incremental scan failed to restore changed track");
    const auto cancelFolder = data.filePath("cancel-library");
    if (!QDir().mkpath(cancelFolder)) return 1;
    for (int i=0; i<1000; ++i) {
        QFile file(QDir(cancelFolder).filePath(QString("cancel-%1.mp3").arg(i)));
        if (!file.open(QIODevice::WriteOnly)) return 1;
    }
    QEventLoop cancelLoop;
    bool cancelled = false;
    const auto cancelConnection = QObject::connect(&player, &Player::libraryScanFinished, &cancelLoop, [&](bool success) { cancelled = !success; cancelLoop.quit(); });
    player.scanFolder(QUrl::fromLocalFile(cancelFolder));
    player.cancelLibraryImport();
    QTimer::singleShot(45000, &cancelLoop, &QEventLoop::quit);
    if (player.libraryBusy()) cancelLoop.exec();
    QObject::disconnect(cancelConnection);
    ok &= check(cancelled && !player.libraryBusy() && player.library().size() == librarySize, "Cancelled scan changed the library");

    int bulkNotifications = 0;
    const auto bulkConnection = QObject::connect(&player, &Player::queueChanged, &player, [&] { ++bulkNotifications; });
    const auto oldQueueSize = player.queueSize();
    player.enqueueMany(largeSelection);
    player.enqueueMany(largeSelection);
    QObject::disconnect(bulkConnection);
    ok &= check(player.queueSize() == oldQueueSize + 2 * largeCount && bulkNotifications == 2,
                "Bulk enqueue dropped entries or emitted a per-track notification");
    ok &= check(player.savePlaylist("Large playlist") &&
                player.playlistTracks("Large playlist").size() == player.queueSize(),
                "10000-track playlist did not preserve all entries");
    player.selectPlaylistModel("Large playlist");
    ok &= check(player.selectedPlaylistModel()->rowCount() == player.queueSize() &&
                player.queueModel()->rowCount() == player.queueSize(), "Large item model count differs from storage");
    auto *paged = player.selectedPlaylistModel();
    const auto last = paged->index(paged->rowCount()-1,0);
    ok &= check(paged->data(last, TrackListModel::UrlRole).toUrl() ==
                largeSelection.last().toUrl(), "Random access to last lazy playlist page failed");
    int labelReads = 0;
    QueueTrackModel queueModel;
    queueModel.setLabel([&](const QUrl &url) { ++labelReads; return url.fileName(); });
    QList<QUrl> urls;
    urls.reserve(largeSelection.size());
    for (const auto &item : largeSelection) urls.append(item.toUrl());
    queueModel.setUrls(urls);
    ok &= check(labelReads == 0 && queueModel.rowCount() == largeCount,
                "Queue model eagerly formatted titles");
    queueModel.data(queueModel.index(largeCount-1,0), TrackListModel::TitleRole);
    ok &= check(labelReads == 1, "Queue delegate did not lazily format title");
    int pageReads = 0;
    PagedTrackModel lazy;
    lazy.setSource(100000, [&](int first, int limit) {
        ++pageReads;
        QVariantList rows;
        for (int i=first; i<qMin(first+limit,100000); ++i)
            rows.append(QVariantMap{{"title",QString::number(i)}});
        return rows;
    });
    ok &= check(pageReads == 0 && lazy.rowCount() == 100000, "Lazy model eagerly loaded all rows");
    ok &= check(lazy.data(lazy.index(99999,0),TrackListModel::TitleRole).toString()=="99999" &&
                lazy.data(lazy.index(99998,0),TrackListModel::TitleRole).toString()=="99998" &&
                pageReads==1, "Page cache or random access failed");
    ok &= check(player.libraryCount() == librarySize &&
                player.libraryModel()->data(player.libraryModel()->index(librarySize-1,0), TrackListModel::UrlRole).toUrl().isValid(),
                "Lazy library model count or final page failed");
    const auto taggedUrl = largeSelection.last().toUrl();
    QMediaMetaData summary;
    summary.insert(QMediaMetaData::ContributingArtist, QStringList{"Artist 50%"});
    summary.insert(QMediaMetaData::AlbumTitle, "Record_2");
    ok &= check(younglion::storeMetadata(QSqlDatabase::database("music-library"), taggedUrl, summary, 800),
                "Cannot seed library browse fixture");
    for (int field : {1, 2}) {
        player.setProperty("libraryField", field);
        player.setLibraryFilter(field == 1 ? "artist 50%" : "record_");
        auto *model = player.libraryModel();
        ok &= check(model->rowCount() == 1 &&
                    model->data(model->index(0,0), TrackListModel::UrlRole).toUrl() == taggedUrl &&
                    model->data(model->index(0,0), TrackListModel::TitleRole).toString().contains(
                        field == 1 ? "Artist 50%" : "Record_2"), "Cached artist/album browse lost track identity");
    }
    player.setProperty("libraryField", 0);
    // Test the fallback regardless of the SQLite build's optional FTS module.
    ok &= check(younglion::librarySearchWhere("abc", false).contains("instr") &&
                younglion::librarySearchWhere("ab", true).contains("instr"), "Search fallback failed");
    player.setLibraryFilter(QStringLiteral("track-%"));
    ok &= check(player.libraryModel()->rowCount() == 0, "Wildcard was not treated literally");
    player.setLibraryFilter(QStringLiteral("track-\""));
    ok &= check(player.libraryModel()->rowCount() == 0, "Quoted search syntax was not escaped");
    player.setLibraryFilter("TRACK-04999");
    ok &= check(player.libraryModel()->rowCount() == 1, "C++ library filtering failed");
    player.setLibraryFilter("");
    ok &= check(player.libraryModel()->rowCount() == librarySize, "Clearing model filter lost rows");
    player.save();
    persisted.sync();
    ok &= check(persisted.value("queue").toStringList().size() == player.queueSize(),
                "Large queue checkpoint lost entries");
    int clearNotifications = 0;
    QObject::connect(&player, &Player::queueChanged, &player, [&] { ++clearNotifications; });
    player.clearQueue();
    player.clearQueue();
    persisted.sync();
    ok &= check(player.queueSize() == 0 && player.queueModel()->rowCount() == 0 &&
                player.index() == -1 && player.source().isEmpty() && !player.playing() &&
                !player.transitioning() && clearNotifications == 1 &&
                persisted.value("queue").toStringList().isEmpty() &&
                player.playlists().contains("Large playlist"), "Clear queue failed or affected saved playlists");
    auto waitFor = [&](auto condition) {
        QElapsedTimer elapsed;
        elapsed.start();
        while (!condition() && elapsed.elapsed() < 15000) {
            QCoreApplication::processEvents();
            QThread::msleep(10);
        }
        const bool satisfied = condition();
        if (!satisfied)
            std::fprintf(stderr, "Studio wait timed out: %s (library busy=%d)\n",
                         qPrintable(player.resonanceStatus()), int(player.libraryBusy()));
        return satisfied;
    };
    ok &= check(publicationRetry(data), "Atomic publication must stop after the first successful commit");
    QDir().mkpath(QFileInfo(studioHistory).absolutePath());
    const auto studioSong = data.filePath("studio/generated.wav");
    const auto studioSecond = data.filePath("studio/second.wav");
    if (!writeWave(studioSong) || !writeWave(studioSecond)) return 1;
    auto publish = [&](const QJsonArray &records) {
        const auto bytes = QJsonDocument(records).toJson();
        // Windows may transiently deny replacement while a reader has the
        // previous snapshot open. Retry only the atomic publication.
        QString error;
        const bool published = ::waitFor([&] {
            QSaveFile file(studioHistory);
            if (file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit())
                return true;
            error = file.errorString();
            return false;
        }, 1500);
        if (!published)
            std::fprintf(stderr, "Cannot publish Studio fixture: %s\n", qPrintable(error));
        return published;
    };
    const QJsonObject one{{"title","Studio title"},{"path",studioSong},
                          {"project",QJsonObject{{"prompt","private draft"}}}};
    const QJsonObject two{{"title","Second generated song"},{"path",studioSecond}};
    const auto studioUrl = QUrl::fromLocalFile(QFileInfo(studioSong).canonicalFilePath());
    const auto secondUrl = QUrl::fromLocalFile(QFileInfo(studioSecond).canonicalFilePath());
    const auto beforeStudio = player.libraryCount();
    const QJsonObject unfinished{{"path",later.toLocalFile()},{"status","pending"}};
    player.enqueueMany({restored, restored, later});
    ok &= check(player.savePlaylist("Studio control"), "Could not save control playlist");
    const auto snapshot = player.queue();
    const auto savedControl = player.playlistTracks("Studio control");
    ok &= check(publish(QJsonArray{one}) && waitFor([&] {
        return !player.libraryBusy() && player.trackMetadata(studioUrl).value("title").toString() == "Studio title";
    }), "First Studio history was not discovered");
    const auto published = player.trackMetadata(studioUrl);
    ok &= check(published.value("origin").toString() == "YoungLion Resonance Studio" &&
                !QJsonDocument::fromVariant(published).toJson().contains("private draft") &&
                !player.trackMetadata(later).contains("origin"), "Incorrect Studio provenance or private snapshot leakage");
    ok &= check(publish(QJsonArray{two,unfinished,one,one}) && waitFor([&] {
        return !player.libraryBusy() && player.trackMetadata(secondUrl).value("title").toString() == "Second generated song";
    }), "Atomic Studio history replacement was not detected");
    const auto smart = player.resonancePlaylistName();
    player.selectPlaylistModel(smart);
    ok &= check(player.playlists().contains(smart) && !player.editablePlaylists().contains(smart) &&
                player.selectedPlaylistCount() == 2 && player.playlistTracks(smart).value(0).toMap().value("url").toUrl() == secondUrl,
                "Resonance smart playlist did not follow manifest order");
    ok &= check(!player.removePlaylist(smart) && !player.addToPlaylist(smart, {studioUrl}) &&
                !player.renamePlaylist(smart, "Other"), "Automatic playlist accepted a manual edit");
    ok &= check(player.libraryCount() == beforeStudio + 2 && player.queue() == snapshot && player.index() == 0,
                "Studio import duplicated tracks or modified queue");
    QFile manifestCheck(studioHistory);
    ok &= check(manifestCheck.open(QIODevice::ReadOnly) && manifestCheck.readAll() ==
                QJsonDocument(QJsonArray{two,unfinished,one,one}).toJson(), "Studio history was modified");
    manifestCheck.close();
    ok &= check(player.playlistTracks("Studio control") == savedControl,
                "Studio import modified saved playlist");
    // A completed publication may precede the atomic move into a separate output folder.
    const auto output = data.filePath("generated-output");
    if (!QDir().mkpath(output)) return 1;
    const auto delayed = output + "/late.wav";
    const QJsonObject late{{"path",delayed},{"status","completed"},{"title","Delayed title"}};
    ok &= check(publish(QJsonArray{late,one,two}) && waitFor([&] {
        return !player.libraryBusy() && player.playlistTracks(smart).value(0).toMap().value("url").toUrl() == studioUrl;
    }), "Completed history was not processed before output appeared");
    if (!writeWave(delayed)) return 1;
    ok &= check(::waitFor([&] {
        return !player.libraryBusy() && player.playlistTracks(smart).size() == 3;
    }), "Studio output appeared without a history edit but was not discovered");
    if (!QFile::remove(delayed)) return 1;
    ok &= check(::waitFor([&] {
        return !player.libraryBusy() && player.playlistTracks(smart).size() == 2;
    }) && player.queue() == snapshot && player.playlistTracks("Studio control") == savedControl,
                "Disappearing output changed the ordinary queue or playlist");
    if (!publish(QJsonArray{two,unfinished,one,one})) return 1;
    ok &= check(waitFor([&] {
        return !player.libraryBusy() && player.playlistTracks(smart).value(0).toMap().value("url").toUrl() == secondUrl;
    }), "Studio order did not recover");
    player.clearQueue();
    player.playLibraryTrack(studioUrl);
    ok &= check(player.queueSize() == 1 && player.index() == 0 &&
                player.source() == studioUrl, "Playing a library track repopulated a cleared queue");
    player.playLibraryTrack(secondUrl);
    ok &= check(player.queueSize() == 2 && player.index() == 1 &&
                player.source() == secondUrl, "Playing another library track replaced the explicit queue");
    player.clearQueue();
    player.playLibraryTrack(secondUrl);
    ok &= check(player.queueSize() == 1 && player.index() == 0 &&
                player.source() == secondUrl, "Clear and replay restored old entries");
    player.clearQueue();
    ok &= check(player.addLibraryTracks({studioUrl}) &&
                player.trackMetadata(studioUrl).value("title").toString() == "Studio title",
                "Manual import overwrote Studio title");
    const auto customHistory = data.filePath("custom/history.json");
    QDir().mkpath(QFileInfo(customHistory).absolutePath());
    const auto thirdPath = data.filePath("custom/third.wav");
    if (!writeWave(thirdPath)) return 1;
    const auto thirdUrl = QUrl::fromLocalFile(QFileInfo(thirdPath).canonicalFilePath());
    {
        QSaveFile manifest(customHistory);
        const auto bytes = QJsonDocument(QJsonArray{QJsonObject{{"title","Custom location"},
            {"path",thirdUrl.toString(QUrl::FullyEncoded)}}}).toJson();
        if (!manifest.open(QIODevice::WriteOnly) || manifest.write(bytes) != bytes.size() || !manifest.commit()) return 1;
    }
    player.setResonanceHistory(QUrl::fromLocalFile(customHistory));
    ok &= check(waitFor([&] { return !player.libraryBusy() &&
            player.trackMetadata(thirdUrl).value("title").toString() == "Custom location"; }),
            "Custom Studio history path or file URL was not imported");
    ok &= check(persisted.value("resonance/history").toString() == customHistory ||
            (persisted.sync(), persisted.value("resonance/history").toString() == customHistory),
            "Custom Studio history path was not persisted");
    player.setResonanceHistory(QUrl());
    ok &= check(waitFor([&] { return !player.libraryBusy() &&
            player.playlistTracks(smart).size() == 2; }), "Reset to automatic Studio discovery failed");
    player.clearQueue();
    ok &= check(player.createPlaylist("Live test") && player.addToPlaylist("Live test",{studioUrl,secondUrl}) &&
                player.appendPlaylist("Live test") && player.appendPlaylist(smart), "Unable to link multiple playlists");
    player.enqueue(thirdUrl);
    const int studioGroupSize = player.playlistTracks(smart).size();
    ok &= check(player.queueSize() == studioGroupSize + 3 && player.queueGroups().size() == 3 &&
                player.index() == 0 && player.source() == studioUrl, "Queue grouping failed");
    ok &= check(player.movePlaylistTrack("Live test",0,1) && player.index() == 1 &&
                player.source() == studioUrl && player.queueSize() == studioGroupSize + 3,
                "Reordering a live playlist interrupted or lost the current track");
    ok &= check(player.addToPlaylist("Live test",{thirdUrl}) && player.queueSize() == studioGroupSize + 4,
                "Linked playlist insertion did not update queue");
    ok &= check(player.renamePlaylist("Live test","Renamed live") &&
                player.queueGroups().value(0).toMap().value("playlist").toString() == "Renamed live",
                "Rename lost the live queue link");
    ok &= check(player.removePlaylistTrack("Renamed live",0) && player.queueSize() == studioGroupSize + 3 &&
                player.source() == studioUrl && player.index() == 0, "Linked playlist removal lost current track");
    const auto currentBeforeStudio = player.source();
    ok &= check(publish(QJsonArray{one,two,QJsonObject{{"title","Third"},{"path",thirdPath}}}) &&
                waitFor([&] { return !player.libraryBusy() && player.playlistTracks(smart).size() == 3 &&
                    player.queueGroups().value(1).toMap().value("count").toInt() == 3; }) &&
                player.source() == currentBeforeStudio, "Studio event did not update its live queue group");
    player.moveQueueGroup(0,2);
    ok &= check(player.queueGroups().last().toMap().value("playlist").toString() == "Renamed live" &&
                player.source() == currentBeforeStudio && player.index() == 4,
                "Moving a group changed the active track");
    player.save();
    persisted.sync();
    const auto savedGroups = persisted.value("queueGroups").toList();
    ok &= check(savedGroups.size() == 3 &&
                savedGroups.last().toMap().value("playlist").toString() == "Renamed live",
                "Queue group links were not persisted");
    player.removeQueueGroup(0);
    ok &= check(player.queueGroups().size() == 2 && player.queueSize() == 3 &&
                player.source() == currentBeforeStudio, "Removing a queue group modified unrelated groups");
    player.unlinkQueueGroup(1);
    ok &= check(!player.queueGroups().last().toMap().value("linked").toBool() &&
                player.addToPlaylist("Renamed live",{studioUrl}) && player.queueSize() == 3,
                "Unlinked group continued receiving playlist changes");
    player.clearQueue();
    ok &= check(player.appendPlaylist("Independent") && player.queueSize() == 0 && player.queueGroups().size() == 1 &&
                player.addToPlaylist("Independent",{studioUrl}) && player.queueSize() == 1,
                "An empty linked playlist did not receive new tracks");
    player.clearQueue();
    ok &= check(player.addToPlaylist("Independent",{secondUrl}) && player.queueSize() == 0 &&
                player.queueGroups().isEmpty(), "Cleared group was resurrected by a playlist edit");
    std::fprintf(stderr, "PlayerQueueTest: %s\n", ok ? "passed" : "failed");
    return ok ? 0 : 1;
}
