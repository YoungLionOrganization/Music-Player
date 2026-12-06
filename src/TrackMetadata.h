#pragma once
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariantMap>
#include <QMediaMetaData>
#include <QUrl>
#include <QFileInfo>
#include <QDateTime>

namespace younglion {
inline bool installMetadata(QSqlDatabase &db)
{
    QSqlQuery q(db);
    return q.exec("CREATE TABLE IF NOT EXISTS track_metadata(url TEXT PRIMARY KEY, size INTEGER NOT NULL, modified INTEGER NOT NULL, title TEXT, artist TEXT, album TEXT, duration INTEGER)");
}
inline bool metadataCurrent(const QSqlDatabase &db, const QUrl &url)
{
    QSqlQuery q(db);
    q.prepare("SELECT size,modified FROM track_metadata WHERE url=?");
    q.addBindValue(url.toString(QUrl::FullyEncoded));
    if (!q.exec() || !q.next()) return false;
    if (!url.isLocalFile()) return false; // provider fingerprints are not yet available
    const QFileInfo file(url.toLocalFile());
    return file.exists() && q.value(0).toLongLong() == file.size() &&
        q.value(1).toLongLong() == file.lastModified().toMSecsSinceEpoch();
}
inline bool storeMetadata(const QSqlDatabase &db, const QUrl &url, const QMediaMetaData &metadata, qint64 duration)
{
    if (!db.isOpen() || url.isEmpty() || (metadata.isEmpty() && duration <= 0)) return false;
    const QFileInfo file(url.isLocalFile() ? url.toLocalFile() : QString());
    QSqlQuery q(db);
    q.prepare("INSERT INTO track_metadata(url,size,modified,title,artist,album,duration) VALUES(?,?,?,?,?,?,?) "
              "ON CONFLICT(url) DO UPDATE SET size=excluded.size,modified=excluded.modified,title=excluded.title,artist=excluded.artist,album=excluded.album,duration=excluded.duration");
    q.addBindValue(url.toString(QUrl::FullyEncoded));
    q.addBindValue(url.isLocalFile() ? file.size() : qint64(-1));
    q.addBindValue(url.isLocalFile() ? file.lastModified().toMSecsSinceEpoch() : qint64(-1));
    q.addBindValue(metadata.stringValue(QMediaMetaData::Title));
    q.addBindValue(metadata.stringValue(QMediaMetaData::ContributingArtist));
    q.addBindValue(metadata.stringValue(QMediaMetaData::AlbumTitle));
    q.addBindValue(duration);
    return q.exec();
}
inline QVariantMap cachedMetadata(const QSqlDatabase &db, const QUrl &url)
{
    if (!db.isOpen()) return {};
    if (url.isLocalFile() && !metadataCurrent(db,url)) return {};
    QSqlQuery q(db);
    q.prepare("SELECT title,artist,album,duration FROM track_metadata WHERE url=?");
    q.addBindValue(url.toString(QUrl::FullyEncoded));
    if (!q.exec() || !q.next()) return {};
    return {{"title",q.value(0)},{"artist",q.value(1)},{"album",q.value(2)},{"duration",q.value(3)}};
}
}
