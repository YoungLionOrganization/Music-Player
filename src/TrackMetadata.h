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
    return q.exec("CREATE TABLE IF NOT EXISTS track_metadata(url TEXT PRIMARY KEY, size INTEGER NOT NULL, modified INTEGER NOT NULL, title TEXT, artist TEXT, album TEXT, duration INTEGER)") &&
        q.exec("CREATE INDEX IF NOT EXISTS metadata_artist ON track_metadata(artist COLLATE NOCASE,url)") &&
        q.exec("CREATE INDEX IF NOT EXISTS metadata_album ON track_metadata(album COLLATE NOCASE,url)");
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
              "ON CONFLICT(url) DO UPDATE SET "
              "size=CASE WHEN excluded.size<0 THEN track_metadata.size ELSE excluded.size END,"
              "modified=CASE WHEN excluded.modified<0 THEN track_metadata.modified ELSE excluded.modified END,"
              "title=CASE WHEN excluded.size<0 THEN COALESCE(NULLIF(excluded.title,''),track_metadata.title) ELSE excluded.title END,"
              "artist=CASE WHEN excluded.size<0 THEN COALESCE(NULLIF(excluded.artist,''),track_metadata.artist) ELSE excluded.artist END,"
              "album=CASE WHEN excluded.size<0 THEN COALESCE(NULLIF(excluded.album,''),track_metadata.album) ELSE excluded.album END,"
              "duration=CASE WHEN excluded.size<0 AND excluded.duration<=0 THEN track_metadata.duration ELSE excluded.duration END "
              "WHERE excluded.size>=0 AND (track_metadata.size IS NOT excluded.size OR track_metadata.modified IS NOT excluded.modified "
              "OR track_metadata.title IS NOT excluded.title OR track_metadata.artist IS NOT excluded.artist "
              "OR track_metadata.album IS NOT excluded.album OR track_metadata.duration IS NOT excluded.duration) "
              "OR excluded.size<0 AND ((COALESCE(excluded.title,'')<>'' AND track_metadata.title IS NOT excluded.title) "
              "OR (COALESCE(excluded.artist,'')<>'' AND track_metadata.artist IS NOT excluded.artist) "
              "OR (COALESCE(excluded.album,'')<>'' AND track_metadata.album IS NOT excluded.album) "
              "OR (excluded.duration>0 AND track_metadata.duration IS NOT excluded.duration))");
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
