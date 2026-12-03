#include "Player.h"
#include "Plugins.h"

#include <QGuiApplication>
#include <QIcon>
#include <QPainter>
#include <QQuickImageProvider>
#include <QSvgRenderer>
#include <QEvent>
#include <QFile>
#include <QKeyEvent>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQuickStyle>
#include <QTimer>
#include <QTemporaryDir>
#include <QSettings>
#include <QStandardPaths>
#include <QQmlProperty>
#include <QWindow>

#include <algorithm>
#include <memory>
#include <cstdio>

#ifdef MUSICPLAYER_CATALOG
#include "Catalog.h"
#endif

#ifdef Q_OS_ANDROID
#include "AndroidAudioOpen.h"
#include "AndroidMediaSession.h"
#endif

#ifdef MUSICPLAYER_MPRIS
#include "Mpris.h"
#include <QDBusConnection>
#endif

namespace {
constexpr auto logoResource = ":/qt/qml/MusicPlayer/images/musicplayer.svg";

class LogoImageProvider final : public QQuickImageProvider
{
public:
    LogoImageProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        const QSize naturalSize(256, 256);
        if (size)
            *size = naturalSize;
        const QSize pixelSize = requestedSize.isEmpty() ? naturalSize : requestedSize;
        QSvgRenderer renderer(QString::fromLatin1(logoResource));
        if (!renderer.isValid())
            return {};

        QImage image(pixelSize, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        renderer.render(&painter);
        const QColor tint(QStringLiteral("#") + id);
        if (tint.isValid()) {
            painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
            painter.fillRect(image.rect(), tint);
        }
        return image;
    }
};
}

class PlayerApplication final : public QGuiApplication
{
public:
    using QGuiApplication::QGuiApplication;

    bool notify(QObject *receiver, QEvent *event) override
    {
        const bool handled = QGuiApplication::notify(receiver, event);
        if (event->type() != QEvent::KeyPress || event->isAccepted() || receiver != focusWindow())
            return handled;
        const auto *key = static_cast<QKeyEvent *>(event);
        const bool backward = key->key() == Qt::Key_Up || key->key() == Qt::Key_Left;
        if (!backward && key->key() != Qt::Key_Down && key->key() != Qt::Key_Right)
            return handled;
        QKeyEvent traversal(QEvent::KeyPress, backward ? Qt::Key_Backtab : Qt::Key_Tab, Qt::NoModifier);
        QGuiApplication::notify(receiver, &traversal);
        event->setAccepted(traversal.isAccepted());
        return handled;
    }
};

int main(int argc, char **argv)
{
    PlayerApplication app(argc, argv);
    const bool verifyPlaylistUi = app.arguments().contains("--verify-playlist-ui");
    std::unique_ptr<QTemporaryDir> testSettings;
    if (verifyPlaylistUi) {
        testSettings = std::make_unique<QTemporaryDir>();
        if (!testSettings->isValid())
            return 1;
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, testSettings->path());
        QStandardPaths::setTestModeEnabled(true);
    }
    app.setOrganizationName(verifyPlaylistUi ? "YoungLionUiTest" : "YoungLion");
    app.setApplicationName("YoungLion Music Player");
    app.setApplicationVersion(QStringLiteral(MUSICPLAYER_RELEASE));
    app.setDesktopFileName("xyz.younglion.musicplayer");
    app.setWindowIcon(QIcon(QString::fromLatin1(logoResource)));
    QQuickStyle::setStyle("Material");

    Player player;
#ifdef Q_OS_ANDROID
    AndroidMediaSession mediaSession(player);
#endif
#ifdef MUSICPLAYER_MPRIS
    QObject mprisHost;
    new MprisRoot(&mprisHost);
    new MprisPlayer(&mprisHost, &player);
    auto bus = QDBusConnection::sessionBus();
    bus.registerObject("/org/mpris/MediaPlayer2", &mprisHost, QDBusConnection::ExportAdaptors);
    bus.registerService("org.mpris.MediaPlayer2.younglion");
#endif
    Plugins plugins;
    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("musicplayer-logo"), new LogoImageProvider);
    const auto args = app.arguments();
    const bool verify = args.size() == 4 && args.at(1) == "--verify-plugins";
#ifdef MUSICPLAYER_CATALOG
    if (args.size() == 4 && args.at(1) == "--verify-catalog") {
        QFile key(args.at(3));
        if (!key.open(QIODevice::ReadOnly))
            return 1;
        auto *catalog = qobject_cast<Catalog *>(plugins.catalog());
        QObject::connect(catalog, &Catalog::changed, &app, [&, catalog] {
            if (catalog->busy())
                return;
            if (catalog->releases().size() == 1 && plugins.items().size() == 2)
                app.exit(0);
            else if (catalog->releases().size() == 1 && catalog->status().contains("compatible"))
                QTimer::singleShot(0, catalog, [catalog] { catalog->install(0); });
            else
                app.exit(1);
        });
        QTimer::singleShot(0, catalog, [&, catalog] { catalog->refresh(args.at(2), QString::fromUtf8(key.readAll())); });
        QTimer::singleShot(20000, &app, [&] { app.exit(1); });
        return app.exec();
    }
#endif
    const bool verifyPlayback = args.size() == 4 && args.at(1) == "--verify-playback";
    if (!verify && !verifyPlayback && !verifyPlaylistUi && !args.contains("--safe-mode"))
        plugins.restore();
    if (args.contains("--verify-restored-plugin"))
        return plugins.items().size() == 2 ? 0 : 1;
    if (verify) {
        if (!plugins.loadManifest(QUrl::fromLocalFile(args.at(2)))
            || !plugins.loadNative(QUrl::fromLocalFile(args.at(3))) || plugins.items().size() != 3) {
            qCritical() << plugins.error();
            return 1;
        }
        QQmlComponent alternative(&engine, plugins.items().at(1).toMap().value("entry").toUrl());
        std::unique_ptr<QObject> shell(alternative.createWithInitialProperties(
            {{"player", QVariant::fromValue(&player)}, {"plugins", QVariant::fromValue(&plugins)}}));
        QQmlComponent visualizer(&engine, plugins.items().at(2).toMap().value("entry").toUrl());
        std::unique_ptr<QObject> visual(visualizer.createWithInitialProperties({{"player", QVariant::fromValue(&player)}}));
        if (!visual) {
            qCritical() << visualizer.errors();
            return 1;
        }
        if (!shell) {
            qCritical() << alternative.errors();
            return 1;
        }
    }
    engine.setInitialProperties({{"player", QVariant::fromValue(&player)},
                                 {"plugins", QVariant::fromValue(&plugins)}});
    engine.loadFromModule("MusicPlayer", "App");
    if (engine.rootObjects().isEmpty())
        return 1;
    if (verifyPlaylistUi) {
        auto *window = engine.rootObjects().constFirst();
        auto *shell = window->findChild<QObject *>("defaultPlayerShell");
        auto *lists = window->findChild<QObject *>("savedPlaylistsList");
        auto *tracks = window->findChild<QObject *>("playlistTracksList");
        if (!shell || !lists || !tracks)
            return 1;
        const int originalCount = lists->property("count").toInt();
        const QUrl track = QUrl::fromLocalFile(testSettings->filePath("song.mp3"));
        if (!player.createPlaylist("Visible playlist") ||
            !player.addToPlaylist("Visible playlist", {track}))
            return 1;
        shell->setProperty("section", 3);
        shell->setProperty("selectedPlaylist", "Visible playlist");
        QTimer::singleShot(150, &app, [&] {
            const bool ok = lists->property("count").toInt() == originalCount + 1
                && tracks->property("count").toInt() == 1
                && tracks->property("visible").toBool()
                && player.queueSize() == 0;
            if (!ok)
                qCritical() << "Saved playlist is not visible independently of the active queue";
            app.exit(ok ? 0 : 1);
        });
        QTimer::singleShot(5000, &app, [&] { app.exit(1); });
        return app.exec();
    }
#ifdef Q_OS_ANDROID
    enableAndroidAudioOpen(player);
#endif
    if (verifyPlayback) {
        if (!plugins.loadManifest(QUrl::fromLocalFile(args.at(3))))
            return 1;
        QObject::connect(&player, &Player::audioChanged, &app, [&] {
            const auto bands = player.spectrum();
            if (!player.playing() || bands.size() != 32 || player.position() <= 0)
                return;
            const auto peak = std::max_element(bands.begin(), bands.end(), [](const QVariant &a, const QVariant &b) {
                return a.toDouble() < b.toDouble();
            });
            const auto band = peak - bands.begin();
            if (peak->toDouble() < 0.01 || band < 11 || band > 14)
                return;
            QTimer::singleShot(0, &app, [&] {
                const auto entry = plugins.items().constLast().toMap().value("entry").toUrl();
                plugins.setShell(entry);
                const auto *window = engine.rootObjects().constFirst();
                const bool stillPlaying = player.playing() && player.index() == 0 && player.position() > 0;
                const bool switched = plugins.shell() == entry && window->property("shellReady").toBool();
                app.exit(stillPlaying && switched ? 0 : 1);
            });
        });
        QTimer::singleShot(0, &app, [&] {
            player.enqueue(QUrl::fromLocalFile(args.at(2)));
            player.play();
        });
        QTimer::singleShot(10000, &app, [&] { app.exit(1); });
    }
    if (verify) {
        if (!engine.rootObjects().constFirst()->property("shellReady").toBool())
            return 1;
        std::puts("Plugin activation verified");
        QTimer::singleShot(150, &app, &QCoreApplication::quit);
    }
    return app.exec();
}
