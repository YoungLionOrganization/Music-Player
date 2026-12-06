#pragma once
#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QDateTime>
#include <QImage>
#include <QMutex>
#include <QMutexLocker>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>

namespace younglion {
class ArtworkCache {
public:
    static constexpr qint64 budget = 32 * 1024 * 1024;
    static constexpr int maxEntries = 512;
    static constexpr int maxEdge = 384;
    static QString directory() {
        return QDir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation)).filePath("album-art-v1");
    }
    static QString path(const QUrl &url) {
        QByteArray key = url.toEncoded();
        if (url.isLocalFile()) {
            const QFileInfo file(url.toLocalFile());
            key += ':' + QByteArray::number(file.size()) + ':' + QByteArray::number(file.lastModified().toMSecsSinceEpoch());
        }
        return QDir(directory()).filePath(QString::fromLatin1(QCryptographicHash::hash(key,QCryptographicHash::Sha256).toHex()) + ".jpg");
    }
    static QUrl lookup(const QUrl &url) {
        QMutexLocker lock(&mutex());
        const auto file = path(url);
        return QFileInfo(file).isFile() ? QUrl::fromLocalFile(file) : QUrl();
    }
    static QUrl store(const QString &file, QImage image) {
        if (image.isNull() || !QDir().mkpath(directory())) return {};
        if (image.width() > maxEdge || image.height() > maxEdge)
            image = image.scaled(maxEdge,maxEdge,Qt::KeepAspectRatio,Qt::SmoothTransformation);
        QMutexLocker lock(&mutex());
        QSaveFile output(file);
        if (!output.open(QIODevice::WriteOnly) || !image.save(&output,"JPEG",82) || !output.commit()) return {};
        QDir dir(directory());
        auto entries = dir.entryInfoList({"*.jpg"},QDir::Files,QDir::Time | QDir::Reversed);
        qint64 bytes = 0;
        int count = int(entries.size());
        for (const auto &entry : entries) bytes += entry.size();
        // Keep the just-written image; evict oldest writes first.
        for (const auto &entry : entries) {
            if (bytes <= budget && count <= maxEntries) break;
            if (entry.absoluteFilePath() != file && QFile::remove(entry.absoluteFilePath())) {
                bytes -= entry.size();
                --count;
            }
        }
        return QUrl::fromLocalFile(file);
    }
private:
    static QMutex &mutex() { static QMutex value; return value; }
};
}
