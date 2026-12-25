#pragma once
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QFileInfo>
#include <QDateTime>
#include <QUrl>
#include <QSet>
#include <QStringList>

namespace younglion {
inline QUrl alternateSource(QSqlDatabase db, const QUrl &source, const QSet<QUrl> &tried)
{
    QSqlQuery query(db);
    query.prepare("SELECT uri FROM library_aliases WHERE identity="
                  "(SELECT identity FROM library_aliases WHERE uri=?) ORDER BY uri");
    query.addBindValue(source.toString(QUrl::FullyEncoded));
    if (query.exec()) while (query.next()) {
        const QUrl candidate(query.value(0).toString(), QUrl::StrictMode);
        if (candidate.isValid() && candidate.scheme() == "content" && !candidate.authority().isEmpty()
            && !tried.contains(candidate)) return candidate;
    }
    return {};
}

// Existing entries have unknown provenance; pin them rather than deleting
// data imported by an older release.
inline bool installLibrarySources(QSqlDatabase &db)
{
    if (!db.transaction()) return false;
    QSqlQuery q(db);
    bool ok = q.exec("CREATE TABLE IF NOT EXISTS library_sources(url TEXT NOT NULL, source TEXT NOT NULL, PRIMARY KEY(url,source))") &&
        q.exec("CREATE INDEX IF NOT EXISTS library_sources_source ON library_sources(source,url)") &&
        q.exec("CREATE TABLE IF NOT EXISTS library_fingerprints(url TEXT PRIMARY KEY, size INTEGER NOT NULL, modified INTEGER NOT NULL)") &&
        q.exec("CREATE TABLE IF NOT EXISTS library_schema(key TEXT PRIMARY KEY)") &&
        q.exec("CREATE TABLE IF NOT EXISTS library_identities(identity TEXT PRIMARY KEY, url TEXT NOT NULL)") &&
        q.exec("CREATE TABLE IF NOT EXISTS library_aliases(uri TEXT PRIMARY KEY, identity TEXT NOT NULL)") &&
        q.exec("CREATE INDEX IF NOT EXISTS aliases_by_identity ON library_aliases(identity,uri)") &&
        q.exec("INSERT OR IGNORE INTO library_aliases SELECT url,identity FROM library_identities "
               "WHERE NOT EXISTS (SELECT 1 FROM library_schema WHERE key='aliases-v1')") &&
        q.exec("INSERT OR IGNORE INTO library_schema VALUES('aliases-v1')") &&
        q.exec("SELECT key FROM library_schema WHERE key='sources-v1'");
    if (ok) {
        const bool migrated = q.next();
        q.finish();
        if (!migrated)
            ok = q.exec("INSERT OR IGNORE INTO library_sources SELECT url,'manual' FROM tracks") &&
                 q.exec("INSERT INTO library_schema VALUES('sources-v1')");
    }
    q.finish();
    // A separate ordered snapshot is necessary: ordinary library provenance
    // is intentionally additive, while the smart playlist follows Studio.
    if (ok) ok = q.exec("CREATE TABLE IF NOT EXISTS resonance_playlist(position INTEGER PRIMARY KEY, url TEXT NOT NULL UNIQUE)") &&
        q.exec("SELECT key FROM library_schema WHERE key='resonance-playlist-v1'");
    if (ok) {
        const bool migrated = q.next();
        q.finish();
        if (!migrated)
            ok = q.exec("INSERT INTO resonance_playlist(url) SELECT t.url FROM tracks t JOIN library_sources s ON s.url=t.url WHERE s.source='resonance-studio' ORDER BY t.title COLLATE NOCASE,t.url") &&
                 q.exec("INSERT INTO library_schema VALUES('resonance-playlist-v1')");
    }
    q.finish();
    if (ok && db.commit()) return true;
    db.rollback();
    return false;
}
inline bool replaceResonancePlaylist(QSqlDatabase &db, const QList<QUrl> &tracks, bool complete, bool &changed)
{
    QSqlQuery q(db);
    changed = false;
    if (complete) {
        if (!q.exec("SELECT url FROM resonance_playlist ORDER BY position")) return false;
        qsizetype index = 0;
        bool identical = true;
        while (q.next()) {
            if (index >= tracks.size() || q.value(0).toString() != tracks.at(index).toString(QUrl::FullyEncoded)) {
                identical = false;
                break;
            }
            ++index;
        }
        q.finish();
        if (identical && index == tracks.size()) return true;
        if (!q.exec("DELETE FROM resonance_playlist")) return false;
        changed = true;
    }
    if (!q.prepare("INSERT OR IGNORE INTO resonance_playlist(url) VALUES(?)")) return false;
    for (const auto &url : tracks) {
        q.bindValue(0, url.toString(QUrl::FullyEncoded));
        if (!q.exec()) return false;
        if (q.numRowsAffected() > 0) changed = true;
    }
    return true;
}
inline bool bindSource(QSqlQuery &q, const QString &url, const QString &source)
{
    q.bindValue(0,url);
    q.bindValue(1,source);
    return q.exec();
}
// Reconcile only provably missing files from a still-readable local root.
// Incomplete walks, provider failures and offline media must not erase rows.
inline bool reconcileMissingLocal(QSqlDatabase &db, const QString &source, const QSet<QString> &seen, const QString &changed = {})
{
    const QUrl rootUrl(source);
    const QFileInfo root(rootUrl.toLocalFile());
    if (!rootUrl.isLocalFile() || !root.isDir() || !root.isReadable()) return true;
    QSqlQuery read(db), remove(db);
    read.prepare("SELECT url FROM library_sources WHERE source=?");
    read.addBindValue(source);
    if (!read.exec()) return false;
    const auto prefix = changed.isEmpty() ? QString() : QUrl::fromLocalFile(changed + '/').toString(QUrl::FullyEncoded);
    QStringList missing;
    while (read.next()) {
        const auto key = read.value(0).toString();
        if (seen.contains(key) || (!prefix.isEmpty() && !key.startsWith(prefix))) continue;
        const QUrl url(key);
        if (!url.isLocalFile()) continue;
        const QFileInfo file(url.toLocalFile());
        // A missing parent can be an unmounted volume or an inaccessible
        // subtree. Only remove when the immediate parent is accessible.
        const QFileInfo parent(file.absolutePath());
        if (!file.exists() && parent.isDir() && parent.isReadable())
            missing.append(key);
    }
    read.finish();
    if (missing.isEmpty()) return true;
    if (!remove.prepare("DELETE FROM library_sources WHERE url=? AND source=?")) return false;
    for (const auto &key : missing)
        if (!bindSource(remove,key,source)) return false;
    remove.finish();
    // Restrict orphan cleanup to the exact removed memberships, not other
    // tracks which may have been imported by a previous application version.
    if (!remove.prepare("DELETE FROM tracks WHERE url=? AND NOT EXISTS(SELECT 1 FROM library_sources WHERE url=tracks.url)")) return false;
    for (const auto &key : missing) {
        remove.bindValue(0,key);
        if (!remove.exec()) return false;
    }
    remove.finish();
    return remove.exec("DELETE FROM library_fingerprints WHERE NOT EXISTS(SELECT 1 FROM tracks WHERE tracks.url=library_fingerprints.url)");
}
}
