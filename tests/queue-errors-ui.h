#pragma once

#include "Player.h"
#include "wave-fixture.h"

#include <QCoreApplication>
#include <QDebug>
#include <QElapsedTimer>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QThread>

#ifdef Q_OS_WIN
#include <QDir>
#include <QProcess>
#include <QRegularExpression>
#endif

#ifndef Q_OS_ANDROID
inline bool makeUnreadableWave(const QString &path)
{
    if (!writeWave(path)) return false;
#ifdef Q_OS_WIN
    // QFile's permission bits on Windows cannot deny read access. Apply an
    // NTFS deny ACE to this fixture only, leaving metadata and deletion available.
    QProcess identity;
    identity.start("whoami.exe", {"/user", "/fo", "csv", "/nh"});
    if (!identity.waitForFinished(5000) || identity.exitStatus() != QProcess::NormalExit
        || identity.exitCode() != 0)
        return false;
    const auto sid = QRegularExpression("S-1-[0-9]+(?:-[0-9]+)+")
        .match(QString::fromLatin1(identity.readAllStandardOutput()));
    if (!sid.hasMatch() || QProcess::execute("icacls.exe",
        {QDir::toNativeSeparators(path), "/deny", "*" + sid.captured() + ":(RD)"}) != 0)
        return false;
#else
    if (!QFile::setPermissions(path, {})) return false;
#endif
    QFile fixture(path);
    return fixture.exists() && !fixture.open(QIODevice::ReadOnly);
}
#endif

template<class Condition>
bool waitForQueueUi(Condition condition)
{
    QElapsedTimer timeout;
    timeout.start();
    while (!condition() && timeout.elapsed() < 5000) {
        QCoreApplication::processEvents();
        QThread::msleep(10);
    }
    return condition();
}

inline int verifyQueueErrors(QQuickWindow &window, Player &player, const QTemporaryDir &files)
{
    auto *shell = window.findChild<QQuickItem *>("defaultPlayerShell");
    auto *tracks = window.findChild<QQuickItem *>("queueOrLibraryTrackList");
    auto *duration = window.findChild<QQuickItem *>("playbackEndLabel");
    if (!shell || !tracks || !duration || !writeWave(files.filePath("valid.wav"))) {
        qCritical() << "Queue error UI: could not prepare the shell or WAV fixture";
        return 1;
    }
    {
        QFile corrupt(files.filePath("corrupt.wav"));
        const QByteArray bytes("invalid WAV");
        if (!corrupt.open(QIODevice::WriteOnly) || corrupt.write(bytes) != bytes.size())
            return 1;
    }
    QList<QUrl> sources;
    for (const QString &name : {"valid.wav", "missing.wav", "corrupt.wav"})
        sources.append(QUrl::fromLocalFile(files.filePath(name)));
#ifdef Q_OS_ANDROID
    // An ID beyond any fixture in an isolated emulator's media database.
    sources.append(QUrl("content://media/external/audio/media/2147483647"));
    const QList<QSize> layouts{window.size()};
#else
    const auto unreadable = files.filePath("unreadable.wav");
    if (!makeUnreadableWave(unreadable)) {
        qCritical() << "Queue error UI: could not create an existing unreadable WAV fixture";
        return 1;
    }
    sources.append(QUrl::fromLocalFile(unreadable));
    const QList<QSize> layouts{{400, 720}, {1120, 720}};
#endif
    shell->setProperty("section", 1);
    const auto rowAt = [tracks](int row) {
        QQuickItem *item = nullptr;
        QMetaObject::invokeMethod(tracks, "itemAtIndex", Q_RETURN_ARG(QQuickItem *, item), Q_ARG(int, row));
        return item;
    };
    const auto activate = [&](int row) {
        return waitForQueueUi([&] { return rowAt(row) != nullptr; })
            && QMetaObject::invokeMethod(rowAt(row), "clicked");
    };
    const auto marked = [&](int row) {
        const auto *item = rowAt(row);
        const auto *label = item ? item->findChild<QQuickItem *>("queuePlaybackFailureLabel") : nullptr;
        return label && label->isVisible() && !label->property("text").toString().isEmpty()
            && !label->property("truncated").toBool();
    };
    for (const auto &size : layouts) {
#ifndef Q_OS_ANDROID
        window.resize(size);
#endif
        player.clearQueue();
        for (const auto &source : sources)
            player.enqueue(source);
        if (!waitForQueueUi([&] { return rowAt(0) && player.duration() > 0; })
            || window.width() != size.width()) {
            qCritical() << "Queue error UI: valid selection or viewport unavailable" << window.size();
            return 1;
        }
        for (int row = 1; row < sources.size(); ++row) {
            if (!activate(row) || !waitForQueueUi([&] {
                    return player.index() == row && !player.error().isEmpty() && marked(row)
                        && duration->property("text").toString().isEmpty();
                })) {
                qCritical() << "Queue error UI: failure label or time label mismatch"
                            << size << row << player.error() << duration->property("text").toString();
                return 1;
            }
            if (!activate(0) || !waitForQueueUi([&] {
                    return player.index() == 0 && player.error().isEmpty()
                        && marked(row) && !marked(0) && player.queueSize() == sources.size();
                })) {
                qCritical() << "Queue error UI: failure label was lost after switching" << size << row;
                return 1;
            }
            qInfo() << "YLQueueErrors checked" << size << (sources.at(row).isLocalFile()
                ? sources.at(row).fileName() : sources.at(row).scheme());
        }
    }
    qInfo() << "YLQueueErrors PASS";
    return 0;
}
