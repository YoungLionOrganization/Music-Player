#include "Player.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>

namespace {
bool check(bool condition, const char *message)
{
    if (!condition)
        qCritical() << message;
    return condition;
}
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
    app.setApplicationName("MusicPlayerQueueTest");
    QStandardPaths::setTestModeEnabled(true);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, data.path());

    Player player;
    bool ok = check(player.queueSize() == 0 && player.index() == -1, "Initial queue is not empty");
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
    QFile firstFile(first.toLocalFile());
    QFile secondFile(second.toLocalFile());
    if (!firstFile.open(QIODevice::WriteOnly) || !secondFile.open(QIODevice::WriteOnly))
        return 1;
    firstFile.close();
    secondFile.close();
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
    player.save();
    return ok ? 0 : 1;
}
