#pragma once
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariantMap>
#include <QVariantList>
#include <QUrl>
#include <QUuid>
#include <functional>

// Dedicated connection: playlist edits never wait for library import transactions.
class PlaylistStore {
public:
    PlaylistStore() : connection(QStringLiteral("playlists-") + QUuid::createUuid().toString()) {}
    ~PlaylistStore() {
        if (db.isValid()) { db.close(); db = QSqlDatabase(); QSqlDatabase::removeDatabase(connection); }
    }
    PlaylistStore(const PlaylistStore &) = delete;
    PlaylistStore &operator=(const PlaylistStore &) = delete;
    using Label = std::function<QString(const QUrl &)>;
    using Valid = std::function<bool(const QUrl &)>;
    bool open(const QString &path, const QVariantMap &legacy, const Label &label, const Valid &valid) {
        db = QSqlDatabase::addDatabase("QSQLITE", connection);
        db.setDatabaseName(path);
        if (!db.open()) return false;
        QSqlQuery q(db);
        if (!q.exec("PRAGMA foreign_keys=ON") ||
            !q.exec("CREATE TABLE IF NOT EXISTS playlists(id INTEGER PRIMARY KEY, name TEXT NOT NULL UNIQUE, track_count INTEGER NOT NULL DEFAULT 0)") ||
            !q.exec("CREATE TABLE IF NOT EXISTS playlist_tracks(playlist_id INTEGER NOT NULL REFERENCES playlists(id) ON DELETE CASCADE, position INTEGER NOT NULL, url TEXT NOT NULL, title TEXT NOT NULL, PRIMARY KEY(playlist_id, position))") ||
            !q.exec("CREATE TABLE IF NOT EXISTS link_assets(playlist INTEGER REFERENCES playlists(id) ON DELETE CASCADE,"
                    "occurrence TEXT,url TEXT,cover TEXT,lyrics TEXT,PRIMARY KEY(playlist,occurrence))") ||
            !q.exec("CREATE TABLE IF NOT EXISTS link_summaries(playlist INTEGER REFERENCES playlists(id) ON DELETE CASCADE,"
                    "occurrence TEXT,url TEXT,title TEXT,artist TEXT,album TEXT,revision INTEGER,PRIMARY KEY(playlist,occurrence))") ||
            !q.exec("CREATE INDEX IF NOT EXISTS link_summary_url ON link_summaries(url)") ||
            !q.exec("CREATE INDEX IF NOT EXISTS link_assets_url ON link_assets(url)") ||
            !q.exec("CREATE TABLE IF NOT EXISTS link_mirrors(playlist INTEGER PRIMARY KEY REFERENCES playlists(id) ON DELETE CASCADE)") ||
            !q.exec("CREATE TABLE IF NOT EXISTS playlist_meta(key TEXT PRIMARY KEY)")) return false;
        if (!q.exec("SELECT key FROM playlist_meta WHERE key='qsettings-v1'")) return false;
        if (q.next()) { ready = true; return true; }
        q.finish();
        if (!db.transaction()) return false;
        for (auto i = legacy.cbegin(); i != legacy.cend(); ++i) {
            QList<QUrl> urls;
            for (const auto &raw : i.value().toStringList()) {
                QUrl url(raw);
                if (valid(url)) urls.append(url);
            }
            if (!q.prepare("INSERT INTO playlists(name) VALUES(?)")) return rollback();
            q.addBindValue(i.key());
            if (!q.exec()) return rollback();
            const auto id = q.lastInsertId().toLongLong();
            if (!appendRows(id, 0, urls, label)) return rollback();
        }
        if (!q.exec("INSERT INTO playlist_meta VALUES('qsettings-v1')")) return rollback();
        q.finish();
        if (!db.commit()) return rollback();
        ready = true;
        return true;
    }
    bool available() const { return ready; }
    QVariantList summaries() const {
        QVariantList result;
        if (!ready) return result;
        QSqlQuery q(db);
        if (q.exec("SELECT name, track_count, m.playlist IS NOT NULL FROM playlists p LEFT JOIN link_mirrors m ON m.playlist=p.id ORDER BY name COLLATE BINARY"))
            while (q.next()) result.append(QVariantMap{{"name", q.value(0)}, {"count", q.value(1)}, {"mirror",q.value(2).toBool()}});
        return result;
    }
    QStringList names(bool editableOnly=false) const {
        QStringList result;
        for (const auto &row : summaries())
            if (!editableOnly || !row.toMap().value("mirror").toBool()) result.append(row.toMap().value("name").toString());
        return result;
    }
    QVariantList rows(const QString &name) const {
        QVariantList result;
        if (!ready) return result;
        QSqlQuery q(db);
        q.prepare("SELECT t.url,t.title FROM playlist_tracks t JOIN playlists p ON p.id=t.playlist_id WHERE p.name=? ORDER BY t.position");
        q.addBindValue(name);
        if (q.exec())
            while (q.next()) result.append(QVariantMap{{"url",QUrl(q.value(0).toString())},{"title",q.value(1)}});
        return result;
    }
    int size(const QString &name) const { return qMax(0, countFor(idFor(name))); }
    QVariantList page(const QString &name, int first, int limit) const {
        QVariantList result;
        if (!ready || first < 0 || limit <= 0) return result;
        QSqlQuery q(db);
        q.prepare("SELECT t.url,t.title FROM playlist_tracks t JOIN playlists p ON p.id=t.playlist_id "
                  "WHERE p.name=? AND t.position>=? ORDER BY t.position LIMIT ?");
        q.addBindValue(name); q.addBindValue(first); q.addBindValue(limit);
        if (q.exec())
            while (q.next()) result.append(QVariantMap{{"url",QUrl(q.value(0).toString())},{"title",q.value(1)}});
        return result;
    }
    bool contains(const QString &name) const { return idFor(name) >= 0; }
    QVariantMap linkSummary(const QUrl &url) const {
        QSqlQuery q(db);
        if (!ready || url.isEmpty() ||
            !run(q,"SELECT title,artist,album,revision FROM link_summaries WHERE url=? ORDER BY rowid DESC LIMIT 1",
                 {url.toString(QUrl::FullyEncoded)}) || !q.next()) return {};
        return {{"title",q.value(0)},{"artist",q.value(1)},{"album",q.value(2)},{"revision",q.value(3)}};
    }
    QVariantMap assetReferences(const QUrl &url) const {
        QSqlQuery q(db);
        if (!ready || !run(q,"SELECT cover,lyrics FROM link_assets WHERE url=? ORDER BY rowid DESC LIMIT 1",
                            {url.toString(QUrl::FullyEncoded)}) || !q.next()) return {};
        return {{"cover",q.value(0)},{"lyrics",q.value(1)}};
    }
    bool mirror(const QString &name) const {
        if (!ready) return false;
        QSqlQuery q(db);
        return run(q,"SELECT 1 FROM link_mirrors m JOIN playlists p ON p.id=m.playlist WHERE p.name=?", {name}) && q.next();
    }
    bool store(const QString &name, const QList<QUrl> &urls, bool overwrite, const Label &label) {
        if (!ready || mirror(name) || !db.transaction()) return false;
        auto id = idFor(name);
        QSqlQuery q(db);
        if (id >= 0) {
            if (!overwrite) return rollback();
            q.prepare("DELETE FROM playlist_tracks WHERE playlist_id=?");
            q.addBindValue(id);
            if (!q.exec()) return rollback();
        } else {
            q.prepare("INSERT INTO playlists(name) VALUES(?)");
            q.addBindValue(name);
            if (!q.exec()) return rollback();
            id = q.lastInsertId().toLongLong();
        }
        if (!appendRows(id, 0, urls, label)) return rollback();
        q.finish();
        return commit();
    }
    bool append(const QString &name, const QList<QUrl> &urls, const Label &label) {
        if (!ready || mirror(name) || !db.transaction()) return false;
        const auto id = idFor(name);
        const int count = countFor(id);
        if (id < 0 || count < 0 || !appendRows(id, count, urls, label)) return rollback();
        return commit();
    }
    bool removeTrack(const QString &name, int position) {
        if (!ready || mirror(name) || !db.transaction()) return false;
        const auto id = idFor(name);
        const int count = countFor(id);
        if (position < 0 || position >= count) return rollback();
        QSqlQuery q(db);
        if (!run(q,"DELETE FROM playlist_tracks WHERE playlist_id=? AND position=?", {id,position}) ||
            !run(q,"UPDATE playlist_tracks SET position=-position-1 WHERE playlist_id=? AND position>?", {id,position}) ||
            !run(q,"UPDATE playlist_tracks SET position=-position-2 WHERE playlist_id=? AND position<0", {id}) ||
            !run(q,"UPDATE playlists SET track_count=? WHERE id=?", {count-1,id})) return rollback();
        q.finish();
        return commit();
    }
    bool moveTrack(const QString &name, int from, int to) {
        if (!ready || mirror(name) || !db.transaction()) return false;
        const auto id = idFor(name);
        const int count = countFor(id);
        if (from < 0 || to < 0 || from >= count || to >= count) return rollback();
        if (from == to) return commit();
        QSqlQuery q(db);
        // Negative positions are temporary, avoiding UNIQUE collisions in SQLite.
        if (!run(q,"UPDATE playlist_tracks SET position=-position-1 WHERE playlist_id=? AND position BETWEEN ? AND ?", {id,qMin(from,to),qMax(from,to)}) ||
            !run(q,"UPDATE playlist_tracks SET position=CASE WHEN position=? THEN ? ELSE -position-1+? END WHERE playlist_id=? AND position<0", {-from-1,to,from<to?-1:1,id})) return rollback();
        q.finish();
        return commit();
    }
    bool rename(const QString &name, const QString &target) {
        if (!ready || mirror(name)) return false;
        QSqlQuery q(db);
        return run(q,"UPDATE playlists SET name=? WHERE name=?", {target,name}) && q.numRowsAffected()==1;
    }
    bool remove(const QString &name) {
        if (!ready || mirror(name)) return false;
        QSqlQuery q(db);
        return run(q,"DELETE FROM playlists WHERE name=?", {name}) && q.numRowsAffected()==1;
    }
private:
    static bool run(QSqlQuery &q, const QString &sql, const QVariantList &values) {
        if (!q.prepare(sql)) return false;
        for (const auto &value : values) q.addBindValue(value);
        return q.exec();
    }
    qint64 idFor(const QString &name) const {
        if (!ready) return -1;
        QSqlQuery q(db);
        return run(q,"SELECT id FROM playlists WHERE name=?", {name}) && q.next() ? q.value(0).toLongLong() : -1;
    }
    int countFor(qint64 id) const {
        QSqlQuery q(db);
        return run(q,"SELECT track_count FROM playlists WHERE id=?", {id}) && q.next() ? q.value(0).toInt() : -1;
    }
    bool appendRows(qint64 id, int position, const QList<QUrl> &urls, const Label &label) {
        QSqlQuery q(db);
        if (!q.prepare("INSERT INTO playlist_tracks(playlist_id,position,url,title) VALUES(?,?,?,?)")) return false;
        for (const auto &url : urls) {
            q.bindValue(0,id); q.bindValue(1,position++);
            q.bindValue(2,url.toString(QUrl::FullyEncoded)); q.bindValue(3,label(url));
            if (!q.exec()) return false;
        }
        return run(q,"UPDATE playlists SET track_count=? WHERE id=?", {position,id});
    }
    bool rollback() { db.rollback(); return false; }
    bool commit() { if (db.commit()) return true; return rollback(); }
    QString connection;
    QSqlDatabase db;
    bool ready = false;
};
