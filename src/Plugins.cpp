#include "Plugins.h"
#include "MusicPlugin.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPluginLoader>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QSettings>
#ifdef MUSICPLAYER_CATALOG
#include "Catalog.h"
#endif

Q_IMPORT_PLUGIN(DefaultAppearance)

namespace {
bool supportedKind(const QString &kind)
{
    return kind == "shell" || kind == "visualizer" || kind == "page" || kind == "source" || kind == "settings";
}
}

Plugins::Plugins(QObject *parent) : QObject(parent)
{
    for (QObject *object : QPluginLoader::staticInstances()) {
        if (auto *plugin = qobject_cast<MusicPlugin *>(object))
            add(plugin->contribution());
    }
    m_shell = defaultShell();
#ifdef MUSICPLAYER_CATALOG
    m_catalog = new Catalog(this, this);
#endif
}

QUrl Plugins::defaultShell() const
{
    return QUrl("qrc:/qt/qml/MusicPlayer/PlayerShell.qml");
}

void Plugins::setShell(const QUrl &url)
{
    if (url == m_shell)
        return;
    for (const QVariant &value : m_items) {
        const auto item = value.toMap();
        if (item.value("kind") == "shell" && item.value("entry").toUrl() == url) {
            m_shell = url;
            emit shellChanged();
            return;
        }
    }
}

bool Plugins::reject(const QString &message)
{
    m_error = message;
    emit changed();
    return false;
}

bool Plugins::add(const QVariantMap &item)
{
    const QString id = item.value("id").toString();
    const QString kind = item.value("kind").toString();
    if (id.isEmpty() || item.value("name").toString().isEmpty()
        || !supportedKind(kind) || item.value("entry").toUrl().isEmpty())
        return reject(tr("Invalid plugin contribution."));
    for (const QVariant &existing : m_items) {
        if (existing.toMap().value("id") == id)
            return reject(tr("A plugin with this ID is already loaded."));
    }
    m_items.append(item);
    m_error.clear();
    emit changed();
    return true;
}

QVariantMap Plugins::readManifest(const QUrl &file)
{
    QFile manifest(file.toLocalFile());
    if (!file.isLocalFile() || !manifest.open(QIODevice::ReadOnly) || manifest.size() > 65536)
        return {};
    const auto document = QJsonDocument::fromJson(manifest.readAll());
    if (!document.isObject())
        return {};
    auto item = document.object().toVariantMap();
    const QDir root(QFileInfo(manifest).canonicalPath());
    const QString entry = item.value("entry").toString();
    const QFileInfo component(root.filePath(entry));
    const QString relative = root.relativeFilePath(component.canonicalFilePath());
    if (QDir::isAbsolutePath(entry) || !component.isFile() || component.suffix() != "qml"
        || QDir::isAbsolutePath(relative) || relative.startsWith("../") || relative == "..")
        return {};
    item.insert("entry", QUrl::fromLocalFile(component.canonicalFilePath()));
    return item;
}

bool Plugins::loadManifest(const QUrl &file)
{
    return installManifest(file);
}

bool Plugins::installManifest(const QUrl &file, const QString &expectedId)
{
    auto item = readManifest(file);
    const auto id = item.value("id").toString();
    const auto kind = item.value("kind").toString();
    if (id.isEmpty() || id == "xyz.younglion.material" || item.value("name").toString().isEmpty()
        || !supportedKind(kind) || (!expectedId.isEmpty() && id != expectedId))
        return reject(tr("The manifest or its local QML entry is invalid."));

    QQmlEngine engine;
    QQmlComponent component(&engine, item.value("entry").toUrl());
    if (!component.isReady())
        return reject(tr("The plugin QML could not be loaded: %1").arg(component.errorString()));

    QSettings settings;
    auto installed = settings.value("installedManifests").toMap();
    bool alreadyLoaded = false;
    for (const auto &value : m_items)
        alreadyLoaded |= value.toMap().value("id") == id;
    if (alreadyLoaded && (expectedId.isEmpty() || !installed.contains(id)))
        return reject(tr("A plugin with this ID is already loaded."));
    item.insert("removable", true);
    if (!alreadyLoaded && !add(item))
        return false;
    if (installed.contains(id) && installed.value(id).toUrl() != file) {
        auto previous = settings.value("previousManifests").toMap();
        previous.insert(id, installed.value(id));
        settings.setValue("previousManifests", previous);
    }
    installed.insert(id, file);
    settings.setValue("installedManifests", installed);
    return true;
}

void Plugins::restore()
{
    QSettings settings;
    const auto snapshot = settings.value("installedManifests").toMap();
    const auto previous = settings.value("previousManifests").toMap();
    for (auto it = snapshot.cbegin(); it != snapshot.cend(); ++it) {
        if (!installManifest(it.value().toUrl(), it.key()) && previous.contains(it.key())) {
            if (installManifest(previous.value(it.key()).toUrl(), it.key())) {
                auto fallback = settings.value("previousManifests").toMap();
                fallback.remove(it.key());
                settings.setValue("previousManifests", fallback);
            }
        }
    }
}

void Plugins::remove(const QString &id)
{
    for (qsizetype i = 0; i < m_items.size(); ++i) {
        const auto item = m_items.at(i).toMap();
        if (item.value("id") != id || !item.value("removable").toBool())
            continue;
        if (item.value("entry").toUrl() == m_shell)
            setShell(defaultShell());
        m_items.removeAt(i);
        QSettings settings;
        for (const QString &key : {QStringLiteral("installedManifests"), QStringLiteral("previousManifests")}) {
            auto entries = settings.value(key).toMap();
            entries.remove(id);
            settings.setValue(key, entries);
        }
        emit changed();
        return;
    }
}

bool Plugins::loadNative(const QUrl &file)
{
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
    Q_UNUSED(file)
    return reject(tr("This package loads bundled native plugins."));
#else
    if (!file.isLocalFile() || !QFileInfo(file.toLocalFile()).isFile())
        return reject(tr("Select a local plugin library."));
    auto *loader = new QPluginLoader(file.toLocalFile(), this);
    if (loader->metaData().value("IID").toString() != QStringLiteral(MusicPlugin_iid)) {
        delete loader;
        return reject(tr("The library does not expose the MusicPlayer plugin interface."));
    }
    auto *plugin = qobject_cast<MusicPlugin *>(loader->instance());
    if (!plugin) {
        const QString error = loader->errorString();
        delete loader;
        return reject(error);
    }
    if (add(plugin->contribution()))
        return true;
    delete loader;
    return false;
#endif
}
