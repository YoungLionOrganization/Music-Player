#ifdef MUSICPLAYER_LINK
#include "LinkController.h"
#include "LinkLocale.h"
#endif
#include "AppLocale.h"
#include "Player.h"
#include "Plugins.h"

#include <QGuiApplication>
#include <QIcon>
#include <QColor>
#include <cmath>
#include <QPainter>
#include <QQuickImageProvider>
#include <QQuickItem>
#include <QSvgRenderer>
#include <QEvent>
#include <QEventLoop>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QKeyEvent>
#include <QMutex>
#include <QMutexLocker>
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
// Repeater delegates are visual children, not necessarily QObject children.
QObject *findVisual(QObject *root, const QString &name)
{
    if (!root) return nullptr;
    if (root->objectName()==name) return root;
    if (auto *item=qobject_cast<QQuickItem *>(root)) {
        for (auto *child:item->childItems())
            if (auto *found=findVisual(child,name)) return found;
    }
    return root->findChild<QObject *>(name);
}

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
        const QString cacheKey = id + QLatin1Char('@') + QString::number(pixelSize.width())
            + QLatin1Char('x') + QString::number(pixelSize.height());

        QMutexLocker lock(&m_mutex);
        if (const auto it = m_cache.constFind(cacheKey); it != m_cache.constEnd())
            return it.value();
        if (!m_renderer)
            m_renderer = std::make_unique<QSvgRenderer>(QString::fromLatin1(logoResource));
        if (!m_renderer->isValid())
            return {};

        QImage image(pixelSize, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        m_renderer->render(&painter);
        const QColor tint(QStringLiteral("#") + id);
        if (tint.isValid()) {
            painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
            painter.fillRect(image.rect(), tint);
        }
        if (m_cache.size() >= 8)
            m_cache.clear();
        m_cache.insert(cacheKey, image);
        return image;
    }

private:
    QMutex m_mutex;
    std::unique_ptr<QSvgRenderer> m_renderer;
    QHash<QString, QImage> m_cache;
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

#ifdef MUSICPLAYER_SHELL_TEST
int verifyShellSession(Player &, Plugins &, QObject *, const QTemporaryDir &, const QString &);
#endif

int main(int argc, char **argv)
{
    PlayerApplication app(argc, argv);
    const bool verifyPlaylistUi = app.arguments().contains("--verify-playlist-ui");
    const bool verifyTheme = app.arguments().contains("--verify-theme");
#ifdef MUSICPLAYER_SHELL_TEST
    const bool verifyShell = app.arguments().size() == 3 && app.arguments().at(1) == "--verify-shell-session";
#else
    constexpr bool verifyShell = false;
#endif
    std::unique_ptr<QTemporaryDir> testSettings;
    if (verifyPlaylistUi || verifyTheme || verifyShell) {
        testSettings = std::make_unique<QTemporaryDir>();
        if (!testSettings->isValid())
            return 1;
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, testSettings->path());
        QStandardPaths::setTestModeEnabled(true);
    }
    app.setOrganizationName(verifyTheme ? "YoungLionThemeTest" : verifyPlaylistUi ? "YoungLionUiTest" : "YoungLion");
    app.setApplicationName(verifyShell ? "ShellTest-" + QFileInfo(testSettings->path()).fileName()
                         : verifyPlaylistUi ? "UiTest-" + QFileInfo(testSettings->path()).fileName()
                                       : QStringLiteral("YoungLion Music Player"));
    app.setApplicationVersion(QStringLiteral(MUSICPLAYER_RELEASE));
    app.setDesktopFileName("xyz.younglion.musicplayer");
#ifndef Q_OS_ANDROID
    app.setWindowIcon(QIcon(QString::fromLatin1(logoResource)));
#endif
    QQuickStyle::setStyle("Material");

    std::unique_ptr<AppLocale> appLocale;
    auto applyLocale = [&](const QString &preference) {
        if (appLocale) app.removeTranslator(appLocale.get());
        appLocale = std::make_unique<AppLocale>(preference);
        if (!appLocale->isEmpty()) app.installTranslator(appLocale.get());
    };
    applyLocale(QSettings().value("Appearance/language", QStringLiteral("system")).toString());

    Player player;
#ifdef MUSICPLAYER_LINK
    younglion::link::LinkController localLink(player);
    player.localLink = &localLink;
#endif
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
    QObject::connect(&player, &Player::languageChanged, &app, [&] {
        applyLocale(player.language());
        engine.retranslate();
        player.retranslate();
    });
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
    if (!verify && !verifyPlayback && !verifyPlaylistUi && !verifyTheme && !verifyShell && !args.contains("--safe-mode"))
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
#ifdef MUSICPLAYER_SHELL_TEST
    if (verifyShell)
        return verifyShellSession(player, plugins, engine.rootObjects().constFirst(), *testSettings, args.at(2));
#endif
    if (verifyTheme) {
        auto *window = engine.rootObjects().constFirst();
        auto *scene = window->findChild<QObject *>("visualSceneSurface");
#ifdef MUSICPLAYER_LINK
        auto *linkPanel = window->findChild<QObject *>("localLinkSettings");
        if (!linkPanel || !player.property("localLink").value<QObject *>() ||
            player.property("localLink").value<QObject *>()->property("enabled").toBool()) return 1;
#endif
        auto *theme = engine.singletonInstance<QObject *>(QStringLiteral("MusicPlayer"), QStringLiteral("Constants"));
        if (!theme || !scene)
            return 1;
        const auto color = [theme](const char *name) { return theme->property(name).value<QColor>(); };
        const auto luminance = [](const QColor &value) {
            const auto linear = [](double v) {
                return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
            };
            return 0.2126 * linear(value.redF()) + 0.7152 * linear(value.greenF()) + 0.0722 * linear(value.blueF());
        };
        const auto contrast = [&luminance](const QColor &a, const QColor &b) {
            const double x = luminance(a), y = luminance(b);
            return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
        };
        const auto apply = [theme](const QString &mode, const QString &accent) {
            theme->setProperty("themeMode", mode);
            theme->setProperty("customAccent", accent);
            QCoreApplication::processEvents();
        };
        const char *const surfaces[] = {"background", "backgroundAlt", "surface", "surfaceRaised",
            "surfaceSunken", "surfaceHover", "surfacePressed", "surfaceSelected", "controlSurface",
            "border", "borderStrong", "borderSubtle", "divider", "spectrumBase", "orbitLow"};
        bool ok = true;
        for (const auto &mode : {QStringLiteral("dark"), QStringLiteral("light")}) {
            apply(mode, QString());
            const QColor goldBackground = color("background");
            const QColor goldSpectrum = color("spectrumBase");
            const QColor goldMiddle = color("spectrumMiddle");
            const QColor goldTip = color("spectrumTip");
            for (const auto &accent : {QStringLiteral("#478BEE"), QStringLiteral("#D95784"), QStringLiteral("#13B5A6")}) {
                apply(mode, accent);
                for (const auto *name : surfaces) {
                    const auto value = color(name);
                    const bool hueMatches = accent == "#478BEE" ? value.blue() > value.red()
                        : accent == "#D95784" ? value.red() > value.green()
                        : value.green() > value.red();
                    if (!value.isValid() || !hueMatches) {
                        qCritical() << "Theme color mismatch" << mode << accent << name << value;
                        ok = false;
                    }
                }
                const QColor base = color("spectrumBase"), middle = color("spectrumMiddle"), tip = color("spectrumTip");
                if (!base.isValid() || !middle.isValid() || !tip.isValid()
                    || base == middle || middle == tip || base == tip
                    || middle == goldMiddle || tip == goldTip) {
                    qCritical() << "Visualizer gradient did not follow the theme" << mode << accent;
                    ok = false;
                }
                if (window->property("color").value<QColor>() != color("background")
                    || scene->property("color").value<QColor>() != color("surface")
                    || contrast(color("accent"), color("surface")) < 4.45
                    || contrast(color("textOnPrimary"), color("accent")) < 4.45) {
                    qCritical() << "Theme bindings or contrast failed" << mode << accent;
                    ok = false;
                }
            }
            apply(mode, QString());
            if (color("background") != goldBackground || color("spectrumBase") != goldSpectrum
                || color("spectrumMiddle") != goldMiddle || color("spectrumTip") != goldTip) {
                qCritical() << "Gold reset failed" << mode;
                ok = false;
            }
        }
        auto *shell = window->findChild<QObject *>("defaultPlayerShell");
        auto *workspace = window->findChild<QObject *>("animatedWorkspace");
        auto *browser = window->findChild<QObject *>("libraryBrowser");
        if (!shell || !workspace || !browser)
            return 1;
        window->setProperty("width", 1220);
        window->setProperty("height", 800);
        const auto settle = [](int milliseconds) {
            QEventLoop loop;
            QTimer::singleShot(milliseconds, &loop, &QEventLoop::quit);
            loop.exec();
        };
        // Offscreen Qt Quick frames are not synchronized with a fixed wall
        // clock delay. Poll the actual state with a bounded deadline.
        const auto waitUntil = [&settle](const auto &predicate, int timeout) {
            QElapsedTimer deadline;
            deadline.start();
            while (!predicate() && deadline.elapsed() < timeout)
                settle(10);
            return predicate();
        };
#ifdef MUSICPLAYER_LINK
        auto *master = window->findChild<QObject *>("localLinkSwitch");
        if (!master || master->property("text").toString() != QCoreApplication::translate("PlayerShell","Local Link")) return 1;
        for (auto language : {QLocale::Turkish, QLocale::Azerbaijani, QLocale::Russian, QLocale::German}) {
            LinkLocale catalog{QLocale(language)};
            const QString expectedLink = language == QLocale::Turkish ? QStringLiteral("Yerel Bağlantı")
                : language == QLocale::Azerbaijani ? QStringLiteral("Yerli bağlantı")
                : QStringLiteral("Local Link");
            if (catalog.translate("PlayerShell", "Local Link", nullptr, -1) != expectedLink) return 1;
            const QString expectedAdd = language == QLocale::Turkish ? QStringLiteral("Müzik ekle")
                : language == QLocale::Azerbaijani ? QStringLiteral("Musiqi əlavə et")
                : language == QLocale::Russian ? QStringLiteral("Добавить музыку")
                : QStringLiteral("Musik hinzufügen");
            if (catalog.translate("PlayerShell", "Add music", nullptr, -1) != expectedAdd) return 1;
            const QString expectedFolderLink = language == QLocale::Turkish ? QStringLiteral("Klasörle canlı bağlantılı tut")
                : language == QLocale::Azerbaijani ? QStringLiteral("Qovluqla canlı bağlantıda saxla")
                : language == QLocale::Russian ? QStringLiteral("Связать с папкой автоматически")
                : QStringLiteral("Mit Ordner verknüpft halten");
            if (catalog.translate("PlayerShell", "Keep linked with folder", nullptr, -1) != expectedFolderLink) return 1;
        }
        auto *addMusicBtn = findVisual(shell, QStringLiteral("addMusicButton"));
        auto *settingsBtn = findVisual(shell, QStringLiteral("settingsButton"));
        auto *langBox = findVisual(shell, QStringLiteral("languageSelector"));
        if (!addMusicBtn || !settingsBtn || !langBox) {
            qCritical() << "Missing localization controls" << addMusicBtn << settingsBtn << langBox;
            return 1;
        }
        struct LangCheck { const char *code; int index; const char *add; const char *settings; const char *link; };
        const LangCheck checks[] = {
            {"az", 2, "Musiqi əlavə et", "Ayarlar", "Yerli bağlantı"},
            {"tr", 3, "Müzik ekle", "Ayarlar", "Yerel Bağlantı"},
            {"ru", 4, "Добавить музыку", "Настройки", "Local Link"},
            {"de", 5, "Musik hinzufügen", "Einstellungen", "Local Link"},
            {"en", 1, "Add music", "Settings", "Local Link"},
        };
        for (const auto &c : checks) {
            player.setLanguage(QString::fromLatin1(c.code));
            QCoreApplication::processEvents();
            if (langBox->property("currentIndex").toInt() != c.index
                || addMusicBtn->property("text").toString() != QString::fromUtf8(c.add)
                || settingsBtn->property("text").toString() != QString::fromUtf8(c.settings)
                || master->property("text").toString() != QString::fromUtf8(c.link)) {
                qCritical() << "Live retranslation mismatch for" << c.code
                            << langBox->property("currentIndex").toInt()
                            << addMusicBtn->property("text").toString()
                            << settingsBtn->property("text").toString()
                            << master->property("text").toString();
                ok = false;
            }
        }
        player.setLanguage(QStringLiteral("system"));
        QCoreApplication::processEvents();
        if (langBox->property("currentIndex").toInt() != 0) {
            qCritical() << "Expected languageSelector index 0 for system, got"
                        << langBox->property("currentIndex").toInt();
            ok = false;
        }
        if (!QMetaObject::invokeMethod(linkPanel,"select",Q_ARG(QVariant,QVariant(QString())),
                                                  Q_ARG(QVariant,QVariant(QVariantList{})))) return 1;
        if (!waitUntil([&]{return linkPanel->property("visible").toBool();},1000)) return 1;
        auto *service = player.localLink;
        if (!QMetaObject::invokeMethod(master,"click") ||
            !waitUntil([&]{return service->property("enabled").toBool() &&
                !service->property("state").toMap().value("status").toString().isEmpty();},3000)) return 1;
        const auto linkState=[&] {return service->property("state").toMap();};
        auto *receiver=window->findChild<QObject *>("localLinkReceive");
        auto *budget=window->findChild<QObject *>("localLinkBudget");
        if (!receiver || !budget || linkState().value("receive").toBool() ||
            !linkState().contains("freeBytes") || !linkState().value("peer").isNull() ||
            !QMetaObject::invokeMethod(receiver,"click") ||
            !waitUntil([&]{return linkState().value("receive").toBool();},1500)) return 1;
        if (!budget->setProperty("value",64) || !QMetaObject::invokeMethod(budget,"valueModified") ||
            !waitUntil([&]{return linkState().value("limitMiB").toInt()==64;},1500)) return 1;
        if (!QMetaObject::invokeMethod(master,"click") || !linkState().isEmpty() ||
            !QMetaObject::invokeMethod(master,"click") ||
            !waitUntil([&]{return linkState().value("receive").toBool() &&
                                  linkState().value("limitMiB").toInt()==64;},3000)) return 1;
        if (!QMetaObject::invokeMethod(master,"click") || service->property("enabled").toBool()) return 1;
#endif
        shell->setProperty("settingsOpen", false);
        settle(200);
        theme->setProperty("reduceMotion", true);
        shell->setProperty("section", 2);
        settle(40);
        const double narrow = browser->property("width").toDouble();
        shell->setProperty("section", 3);
        settle(40);
        const double wide = browser->property("width").toDouble();
        if (workspace->property("sceneReveal").toDouble() > 0.001 || wide <= narrow + 100) {
            qCritical() << "Reduced motion playlist layout failed" << narrow << wide;
            ok = false;
        }
        theme->setProperty("reduceMotion", false);
        shell->setProperty("section", 2);
        settle(450);
        if (workspace->property("sceneReveal").toDouble() < 0.999
            || std::abs(browser->property("width").toDouble() - narrow) > 2) {
            qCritical() << "Workspace did not restore after leaving playlists";
            ok = false;
        }
        shell->setProperty("section", 3);
        settle(450);
        if (workspace->property("sceneReveal").toDouble() > 0.001
            || std::abs(browser->property("width").toDouble() - wide) > 2) {
            qCritical() << "Workspace did not expand after entering playlists";
            ok = false;
        }
        // Geometry is explicit: changing width, section and animation must
        // keep both panels inside the workspace without layout feedback.
        const auto checkWorkspace = [&] {
            const double w = workspace->property("width").toDouble();
            const double bx = browser->property("x").toDouble();
            const double bw = browser->property("width").toDouble();
            const double sw = scene->property("width").toDouble();
            return w > 0 && bx >= -0.5 && sw >= 0 && bw >= 0
                && sw <= bx + 0.5 && std::abs(bx+bw-w) < 1.0;
        };
        for (int width : {960, 1220, 1500}) {
            window->setProperty("width", width);
            shell->setProperty("section", 2);
            settle(360);
            ok &= checkWorkspace();
            shell->setProperty("section", 3);
            settle(360);
            ok &= checkWorkspace();
        }
        auto *confirm = window->findChild<QObject *>("playlistDeleteDialog");
        if (!confirm || !QMetaObject::invokeMethod(confirm, "open")) {
            qCritical() << "Playlist confirmation dialog unavailable";
            ok = false;
        } else {
            settle(80);
            const double height = confirm->property("implicitHeight").toDouble();
            ok &= std::isfinite(height) && height > 0;
            QMetaObject::invokeMethod(confirm, "close");
        }
        window->setProperty("width", 1220);
        shell->setProperty("section", 2);
        settle(360);
        // Verify the actual singleton's persistent motion properties and
        // the QML loader endpoints, including the instant-motion override.
        QMetaObject::invokeMethod(theme, "resetVisualMotion");
        if (!theme->property("visualSmoothing").toBool()
            || theme->property("visualAttackMs").toInt() != 65
            || theme->property("visualReleaseMs").toInt() != 280
            || theme->property("visualFadeDuration").toInt() != 320) {
            qCritical() << "Default motion settings failed";
            ok = false;
        }
        theme->setProperty("visualTransitionMs", 400);
        theme->setProperty("reduceMotion", true);
        if (theme->property("smoothVisuals").toBool() || theme->property("visualFadeDuration").toInt() != 0)
            ok = false;
        theme->setProperty("reduceMotion", false);
        theme->setProperty("visualSmoothing", false);
        if (theme->property("smoothVisuals").toBool() || theme->property("visualFadeDuration").toInt() != 0)
            ok = false;
        shell->setProperty("section", 2);
        shell->setProperty("visualizationId", "builtin:spectrum");
        player.enqueue(QUrl::fromLocalFile(testSettings->filePath("visualizer-test.wav")));
        settle(100);
        const auto layer = [shell](const QString &name) {
            return findVisual(shell,QStringLiteral("visualLayer:builtin:") + name);
        };
        auto *spectrum = layer("spectrum");
        auto *waveform = layer("waveform");
        if (!spectrum || !waveform) {
            qCritical() << "Visualizer layers missing" << spectrum << waveform;
            return 1;
        }
        if (!spectrum->property("active").toBool() || waveform->property("active").toBool())
            ok = false;
        shell->setProperty("lowPowerMode", true);
        auto *lowPowerArtwork = findVisual(shell, QStringLiteral("lowPowerArtwork"));
        if (!waitUntil([&] {
                return !spectrum->property("active").toBool() && !waveform->property("active").toBool()
                    && !player.visualizationActive() && lowPowerArtwork && lowPowerArtwork->property("visible").toBool();
            }, 1000)) {
            qCritical() << "Low-power mode did not unload visualizers or suspend analysis";
            ok = false;
        }
        shell->setProperty("lowPowerMode", false);
        if (!waitUntil([&] {
                return spectrum->property("active").toBool() && !waveform->property("active").toBool()
                    && std::abs(spectrum->property("opacity").toDouble() - 1) < 0.001;
            }, 1000)) {
            qCritical() << "Visualizer did not restore after low-power mode";
            ok = false;
        }
        // Use the longest supported transition for this overlap assertion.
        // Slower CI hosts may render the first frame well after a 100 ms
        // timer; the production/default duration has already been checked.
        theme->setProperty("visualTransitionMs", 1200);
        theme->setProperty("visualSmoothing", true);
        shell->setProperty("visualizationId", "builtin:waveform");
        if (!waitUntil([&] {
                return spectrum->property("active").toBool() && waveform->property("active").toBool()
                    && spectrum->property("opacity").toDouble() > 0.001
                    && waveform->property("opacity").toDouble() > 0.001
                    && waveform->property("opacity").toDouble() < 0.999;
            }, 1500)) {
            qCritical() << "Visualizer crossfade did not retain both layers"
                        << "spectrum" << spectrum->property("active") << spectrum->property("opacity")
                        << "waveform" << waveform->property("active") << waveform->property("opacity")
                        << "duration" << theme->property("visualFadeDuration");
            ok = false;
        }
        if (!waitUntil([&] {
                return !spectrum->property("active").toBool() && waveform->property("active").toBool()
                    && std::abs(waveform->property("opacity").toDouble() - 1) < 0.001;
            }, 2000)) {
            qCritical() << "Visualizer crossfade did not release outgoing layer";
            ok = false;
        }
        theme->setProperty("visualTransitionMs", 400);
        auto *scopeView = findVisual(shell,QStringLiteral("waveformVisualizer"));
        if (!scopeView || scopeView->property("scopeFrameInterval").toInt() != 33) {
            qCritical() << "Waveform rendering budget failed";
            ok = false;
        }
        theme->setProperty("reduceMotion", true);
        if (scopeView && scopeView->property("scopeFrameInterval").toInt() != 50)
            ok = false;
        theme->setProperty("reduceMotion", false);
        theme->setProperty("visualSmoothing", false);
        shell->setProperty("visualizationId", "builtin:nebula");
        settle(80);
        auto *sphere = findVisual(shell,QStringLiteral("nebulaSphere"));
        if (!sphere) {
            qCritical() << "Nebula Sphere failed to load";
            return 1;
        }
        bool projectionOk = false;
        if (!QMetaObject::invokeMethod(sphere, "verifyProjection", Q_RETURN_ARG(bool, projectionOk))
            || !projectionOk) {
            qCritical() << "Nebula projection or draw bucket validation failed";
            ok = false;
        }
        const int detail = sphere->property("detailLevel").toInt();
        const int faces = 20 * (1 << (2 * detail));
        if (detail < 2 || detail > 4
            || sphere->property("faceCount").toInt() != faces
            || sphere->property("vertexCount").toInt() != faces / 2 + 2
            || sphere->property("edgeCount").toInt() != faces * 3 / 2
            || sphere->property("particleCount").toInt() != (detail == 4 ? 192 : detail == 3 ? 96 : 32)
            || sphere->property("renderInterval").toInt() != 33) {
            qCritical() << "Nebula geometry or frame budget failed";
            ok = false;
        }
        theme->setProperty("reduceMotion", true);
        settle(50);
        if (sphere->property("detailLevel").toInt() != 2
            || sphere->property("vertexCount").toInt() != 162
            || sphere->property("edgeCount").toInt() != 480
            || sphere->property("faceCount").toInt() != 320
            || sphere->property("particleCount").toInt() != 32
            || sphere->property("renderInterval").toInt() != 50) {
            qCritical() << "Nebula reduced motion budget failed";
            ok = false;
        }
        theme->setProperty("reduceMotion", false);
        shell->setProperty("visualizationId", "builtin:orbit");
        settle(50);
        auto *orbit = layer("orbit");
        if (!orbit || !orbit->property("active").toBool() || waveform->property("active").toBool())
            ok = false;
        QMetaObject::invokeMethod(theme, "resetVisualMotion");
        return ok ? 0 : 1;
    }
    if (verifyPlaylistUi) {
        auto *window = engine.rootObjects().constFirst();
        auto *shell = window->findChild<QObject *>("defaultPlayerShell");
        auto *lists = window->findChild<QObject *>("savedPlaylistsList");
        auto *tracks = window->findChild<QObject *>("playlistTracksList");
        if (!shell || !lists || !tracks) {
            std::fprintf(stderr, "verifyPlaylistUi missing objects: shell=%d lists=%d tracks=%d\n", !!shell, !!lists, !!tracks);
            return 1;
        }
        const int originalCount = lists->property("count").toInt();
        const QUrl track = QUrl::fromLocalFile(testSettings->filePath("song.mp3"));
        if (!player.createPlaylist("Visible playlist") ||
            !player.addToPlaylist("Visible playlist", {track})) {
            std::fprintf(stderr, "verifyPlaylistUi setup failed: %s\n", player.error().toUtf8().constData());
            return 1;
        }
        shell->setProperty("section", 3);
        shell->setProperty("selectedPlaylist", "Visible playlist");
        QTimer::singleShot(150, &app, [&] {
            QVariant geometry;
            const bool geometryOk = QMetaObject::invokeMethod(shell, "verifyPlaylistRowGeometry", Q_RETURN_ARG(QVariant, geometry))
                && geometry.toBool();
            auto *dialog = shell->findChild<QObject *>("createPlaylistDialog");
            bool dialogOk = false;
            if (dialog && QMetaObject::invokeMethod(dialog, "begin", Q_ARG(QVariant, QVariant(QStringLiteral("folder"))))) {
                QCoreApplication::processEvents();
                auto *content = dialog->property("contentItem").value<QObject *>();
                auto *check = findVisual(content, QStringLiteral("playlistLiveLinkCheck"));
                auto *toggle = findVisual(content, QStringLiteral("playlistLiveLinkInfoToggle"));
                auto *infoBox = findVisual(content, QStringLiteral("playlistLiveLinkInfoBox"));
                if (check && toggle && infoBox
                    && !check->property("checked").toBool()
                    && !infoBox->property("visible").toBool()
                    && QMetaObject::invokeMethod(toggle, "click")) {
                    QCoreApplication::processEvents();
                    const bool expanded = infoBox->property("visible").toBool();
                    if (QMetaObject::invokeMethod(toggle, "click")) {
                        QCoreApplication::processEvents();
                        dialogOk = expanded && !infoBox->property("visible").toBool();
                    }
                }
                if (!dialogOk)
                    std::fprintf(stderr, "dialogOk=false dialog=%d content=%d check=%d toggle=%d infoBox=%d\n",
                                 !!dialog, !!content, !!check, !!toggle, !!infoBox);
                QMetaObject::invokeMethod(dialog, "close");
            } else {
                std::fprintf(stderr, "dialog missing or begin failed: dialog=%d\n", !!dialog);
            }
            auto hasRowPopup = [](QObject *list) {
                if (!list) return true;
                for (auto *child : list->findChildren<QObject *>()) {
                    if (child->inherits("QQuickMenu") || child->inherits("QQuickToolTip"))
                        return true;
                }
                return false;
            };
            auto *browserTracks = window->findChild<QObject *>("browserTracks");
            const bool leanDelegates = !hasRowPopup(tracks) && !hasRowPopup(browserTracks);
            const bool ok = lists->property("count").toInt() == originalCount + 1
                && tracks->property("count").toInt() == 1
                && tracks->property("visible").toBool()
                && player.queueSize() == 0 && geometryOk && dialogOk && leanDelegates;
            if (!ok)
                std::fprintf(stderr, "verifyPlaylistUi failed: lists=%d/%d tracks=%d visible=%d queue=%d geom=%d dialog=%d lean=%d\n",
                             lists->property("count").toInt(), originalCount + 1,
                             tracks->property("count").toInt(), tracks->property("visible").toBool(),
                             player.queueSize(), geometryOk, dialogOk, leanDelegates);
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
        auto *shell = engine.rootObjects().constFirst()->findChild<QObject *>("defaultPlayerShell");
        if (!shell)
            return 1;
        shell->setProperty("visualizationId", "builtin:spectrum");
        auto stage = std::make_shared<int>(0);
        QObject::connect(&player, &Player::audioChanged, &app, [&, shell, stage] {
            if (*stage >= 5)
                return;
            const auto bands = player.spectrum();
            if (!player.playing() || bands.size() != 32 || player.position() <= 0)
                return;
            const auto peak = std::max_element(bands.begin(), bands.end(), [](const QVariant &a, const QVariant &b) {
                return a.toDouble() < b.toDouble();
            });
            const auto band = peak - bands.begin();
            if (peak->toDouble() < 0.01 || band < 11 || band > 14)
                return;
            // The real decoded PCM must reach both the legacy plugin API
            // and the new scope, not merely pass the standalone math test.
            const auto scope = player.scopeFrame();
            const auto trace = scope.value("trace").toList();
            const auto lower = scope.value("minimum").toList();
            const auto upper = scope.value("maximum").toList();
            if (player.waveform().size() != 96 || trace.size() < 2
                || trace.size() != lower.size() || trace.size() != upper.size()
                || scope.value("peak").toDouble() <= 0.01
                || scope.value("rms").toDouble() <= 0.001)
                return;
            if (*stage == 0) {
                *stage = 1;
                QTimer::singleShot(0, &app, [shell] {
                    shell->setProperty("visualizationId", "builtin:waterfall");
                });
                return;
            }
            if (*stage == 1) {
                const auto fft = player.spectrogramFrame();
                const auto rows = fft.value("rows").toList();
                if (player.liveAnalysisMode() != 1 || rows.isEmpty()
                    || rows.constLast().toList().size() != younglion::Spectrogram::bandCount)
                    return;
                *stage = 2;
                QTimer::singleShot(0, &app, [shell] {
                    shell->setProperty("visualizationId", "builtin:vectorscope");
                });
                return;
            }
            if (*stage == 2) {
                const auto stereo = player.stereoFrame();
                if (player.liveAnalysisMode() != 2 || !stereo.value("hasSignal").toBool()
                    || stereo.value("side").toList().size() < 2
                    || !stereo.value("correlationValid").toBool()
                    || std::abs(stereo.value("correlation").toDouble() - 1) > 0.01)
                    return;
                *stage = 3;
                QTimer::singleShot(0, &app, [shell] {
                    shell->setProperty("visualizationId", "builtin:nebula");
                });
                return;
            }
            auto *nebula = findVisual(shell,QStringLiteral("nebulaSphere"));
            if (!nebula || player.liveAnalysisMode() != 0
                || !nebula->property("plotActive").toBool()
                || nebula->property("vertexCount").toInt() < 162
                || nebula->property("audioEnergy").toDouble() <= 0.01)
                return;
            if (*stage == 3) {
                *stage = 4;
                QTimer::singleShot(0, &app, [&, shell] {
                    auto *before = findVisual(shell,QStringLiteral("nebulaSphere"));
                    if (!before || before->property("audioEnergy").toDouble() <= 0.01) {
                        app.exit(1);
                        return;
                    }
                    const double energy = before->property("audioEnergy").toDouble();
                    player.setTransitionMode(2);
                    player.setTransitionDuration(800);
                    player.setAutoTransitions(false);
                    player.setManualTransitions(true);
                    const double volume=player.volume();
                    player.enqueue(QUrl::fromLocalFile(args.at(2)));
                    player.playAt(1);
                    if (!player.transitioning() || player.volume()!=volume) {
                        qCritical() << "Manual crossfade was not initiated or changed master volume";
                        app.exit(1);
                        return;
                    }
                    auto *after = findVisual(shell,QStringLiteral("nebulaSphere"));
                    if (before != after || !after || after->property("audioEnergy").toDouble() < energy * 0.8) {
                        qCritical() << "Track change abruptly reset visualizer state";
                        app.exit(1);
                    }
                });
                return;
            }
            if (player.index() != 1 || player.transitioning())
                return;
            *stage = 5;
            QTimer::singleShot(0, &app, [&, shell] {
                shell->setProperty("visualizationId", "builtin:spectrum");
                const auto entry = plugins.items().constLast().toMap().value("entry").toUrl();
                plugins.setShell(entry);
                const auto *window = engine.rootObjects().constFirst();
                const bool stillPlaying = player.playing() && player.index() == 1 && player.position() > 0;
                const bool switched = plugins.shell() == entry && window->property("shellReady").toBool();
                app.exit(stillPlaying && switched ? 0 : 1);
            });
        });
        QTimer::singleShot(0, &app, [&] {
            player.enqueue(QUrl::fromLocalFile(args.at(2)));
            player.play();
        });
        QTimer::singleShot(15000, &app, [&, stage] {
            qCritical() << "Playback verification timed out at stage" << *stage
                        << "mode" << player.liveAnalysisMode() << "index" << player.index()
                        << "position" << player.position() << "transition" << player.transitioning()
                        << "error" << player.error();
            app.exit(1);
        });
    }
    if (verify) {
        if (!engine.rootObjects().constFirst()->property("shellReady").toBool())
            return 1;
        std::puts("Plugin activation verified");
        QTimer::singleShot(150, &app, &QCoreApplication::quit);
    }
    return app.exec();
}
