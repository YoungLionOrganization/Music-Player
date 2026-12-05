#pragma once
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QString>
#include <QVariant>

// Optional trigram index accelerates literal substring searches of 3+ code
// points. The regular SQL fallback works on SQLite builds without FTS5.
namespace younglion {
inline bool installLibrarySearch(QSqlDatabase &db)
{
    QSqlQuery q(db);
    if (!db.transaction()) return false;
    const auto fail = [&] { q.finish(); db.rollback(); return false; };
    if (!q.exec("CREATE VIRTUAL TABLE IF NOT EXISTS tracks_fts USING fts5(title, content='tracks', content_rowid='rowid', tokenize='trigram')"))
        return fail();
    // Probe the module even when the table already exists on disk.
    if (!q.exec("SELECT rowid FROM tracks_fts WHERE tracks_fts MATCH '"abc"' LIMIT 1")) return fail();
    q.finish();
    if (!q.exec("SELECT COUNT(*) FROM sqlite_master WHERE type='trigger' AND name IN ('tracks_fts_insert','tracks_fts_delete','tracks_fts_update')") || !q.next())
        return fail();
    const bool rebuild = q.value(0).toInt() != 3;
    q.finish();
    if (!q.exec("CREATE TRIGGER IF NOT EXISTS tracks_fts_insert AFTER INSERT ON tracks BEGIN INSERT INTO tracks_fts(rowid,title) VALUES(new.rowid,new.title); END") ||
        !q.exec("CREATE TRIGGER IF NOT EXISTS tracks_fts_delete AFTER DELETE ON tracks BEGIN INSERT INTO tracks_fts(tracks_fts,rowid,title) VALUES('delete',old.rowid,old.title); END") ||
        !q.exec("CREATE TRIGGER IF NOT EXISTS tracks_fts_update AFTER UPDATE OF title ON tracks BEGIN INSERT INTO tracks_fts(tracks_fts,rowid,title) VALUES('delete',old.rowid,old.title); INSERT INTO tracks_fts(rowid,title) VALUES(new.rowid,new.title); END"))
        return fail();
    if (rebuild && !q.exec("INSERT INTO tracks_fts(tracks_fts) VALUES('rebuild')")) return fail();
    q.finish();
    if (!db.commit()) return fail();
    return true;
}
inline bool disableLibrarySearch(QSqlDatabase &db)
{
    QSqlQuery q(db);
    return q.exec("DROP TRIGGER IF EXISTS tracks_fts_insert") &&
           q.exec("DROP TRIGGER IF EXISTS tracks_fts_delete") &&
           q.exec("DROP TRIGGER IF EXISTS tracks_fts_update");
}
inline bool canUseTrigram(const QString &filter, bool enabled)
{
    return enabled && filter.toUcs4().size() >= 3 && !filter.contains(QChar(u'\0'));
}
inline QString librarySearchWhere(const QString &filter, bool indexed)
{
    if (filter.isEmpty()) return {};
    if (canUseTrigram(filter, indexed))
        return QStringLiteral(" WHERE rowid IN (SELECT rowid FROM tracks_fts WHERE tracks_fts MATCH ?)");
    return QStringLiteral(" WHERE instr(lower(title), lower(?)) > 0");
}
inline void bindLibrarySearch(QSqlQuery &q, const QString &filter, bool indexed)
{
    if (filter.isEmpty()) return;
    if (canUseTrigram(filter, indexed)) {
        QString escaped = filter;
        escaped.replace(u'"', QStringLiteral("\"\""));
        q.addBindValue(QStringLiteral("\"") + escaped + QStringLiteral("\""));
    } else {
        q.addBindValue(filter);
    }
}
}
