#include <QThread>
#include <QSettings>
#include "LinkExchange.h"
#include "LinkExport.h"
#include "LinkAssets.h"
#include "TrackMetadata.h"
#include "PlaylistStore.h"
#include "LibrarySources.h"
#include <QJsonDocument>
#include <QSqlQuery>
#include <QTimer>
#include <QTemporaryFile>
#include <QUuid>

namespace younglion::link {
static QString uuid() { return QUuid::createUuid().toString(QUuid::WithoutBraces); }

static bool safeLabel(const QString &value)
{
    if (value.trimmed().isEmpty() || value.size() > 160 || value.contains("://")) return false;
    for (auto c : value)
        if (!c.isPrint() || c == '/' || c == '\\' || c == '<' || c == '>') return false;
    return true;
}

static bool run(QSqlQuery &query, const QString &statement, const QVariantList &values = {})
{
    if (!query.prepare(statement)) return false;
    for (const auto &value : values) query.addBindValue(value);
    return query.exec();
}

LinkExchange::LinkExchange(LinkSession &socket, const QString &directory)
    : session(socket), root(directory), connection(uuid()), stage(root + "/LinkMedia")
{
    connect(&session,&LinkSession::connected,this,&LinkExchange::refresh,Qt::QueuedConnection);
    connect(&session,&LinkSession::control,this,&LinkExchange::receive);
    connect(&session,&LinkSession::binary,this,&LinkExchange::receiveBytes);
    connect(&session,&LinkSession::disconnected,this,&LinkExchange::reset);
}

LinkExchange::~LinkExchange()
{
    if (db.isValid()) {
        db.close();
        db = {};
        QSqlDatabase::removeDatabase(connection);
    }
}

bool LinkExchange::open()
{
    const auto path = root + "/playlists.sqlite";
    {
        PlaylistStore playlists;
        if (!playlists.open(path, {}, {}, {})) return false;
    }
    const auto library = root + "/library.sqlite";
    const auto libraryConnection = uuid();
    bool initialized = false;
    {
        auto index = QSqlDatabase::addDatabase("QSQLITE", libraryConnection);
        index.setDatabaseName(library);
        initialized = index.open() && QSqlQuery(index).exec(
            "CREATE TABLE IF NOT EXISTS tracks(url TEXT PRIMARY KEY,title TEXT NOT NULL)") &&
            installLibrarySources(index) && younglion::installMetadata(index);
    }
    QSqlDatabase::removeDatabase(libraryConnection);
    if (!initialized) return false;
    db = QSqlDatabase::addDatabase("QSQLITE",connection);
    db.setDatabaseName(path);
    if (!db.open()) return false;
    QSqlQuery q(db);
    return q.exec("PRAGMA foreign_keys=ON") &&
        run(q,"ATTACH DATABASE ? AS music",{library}) &&
        q.exec("CREATE TABLE IF NOT EXISTS link_receipts(peer TEXT,collection TEXT,revision INTEGER,"
               "playlist INTEGER REFERENCES playlists(id) ON DELETE SET NULL,manifest BLOB,PRIMARY KEY(peer,collection))") &&
        q.exec("CREATE TABLE IF NOT EXISTS link_publish(peer TEXT,collection TEXT PRIMARY KEY,"
               "playlist INTEGER REFERENCES playlists(id) ON DELETE SET NULL,audio INTEGER,"
               "revision INTEGER DEFAULT 0,acked INTEGER DEFAULT 0,last BLOB,positions BLOB,"
               "paused INTEGER DEFAULT 0,fields INTEGER DEFAULT 0,UNIQUE(peer,playlist))") &&
        q.exec("CREATE TABLE IF NOT EXISTS link_studio(collection TEXT PRIMARY KEY REFERENCES link_publish(collection) "
               "ON DELETE CASCADE,peer TEXT UNIQUE,name TEXT NOT NULL)") &&
        q.exec("CREATE TABLE IF NOT EXISTS link_subscriptions(peer TEXT,collection TEXT,policy INTEGER,"
               "paused INTEGER DEFAULT 0,updated INTEGER,fields INTEGER DEFAULT 0,PRIMARY KEY(peer,collection))");
}

QVariantList LinkExchange::links() const
{
    QVariantList result;
    QSqlQuery q(db);
    if (!q.exec("SELECT collection,peer,paused,last,1,acked,revision,0,0,0,NULL,NULL FROM link_publish "
                "UNION ALL SELECT s.collection,s.peer,s.paused,r.manifest,0,r.revision,r.revision,"
                "s.updated,s.policy,l.track_count,l.name,l.id FROM link_subscriptions s JOIN link_receipts r USING(peer,collection) "
                "JOIN playlists l ON r.playlist=l.id "
                "WHERE s.policy>=0 "
                "UNION ALL SELECT r.collection,r.peer,0,r.manifest,0,r.revision,r.revision,0,-2,0,l.name,l.id "
                "FROM link_receipts r JOIN playlists l ON r.playlist=l.id "
                "LEFT JOIN link_subscriptions s USING(peer,collection) "
                "WHERE s.collection IS NULL AND EXISTS(SELECT 1 FROM link_summaries t "
                "WHERE t.playlist=l.id AND t.url IS NULL) LIMIT 128")) return result;
    while (q.next()) {
        const auto packet = QJsonDocument::fromJson(q.value(3).toByteArray()).object();
        const auto count = packet.value("entries").toArray().size();
        QStringList unavailable;
        if (!q.value(4).toBool() && count>q.value(9).toInt()) {
            QSqlQuery missing(db);
            if (run(missing,"SELECT title FROM link_summaries WHERE playlist=? AND url IS NULL ORDER BY rowid LIMIT 8",
                    {q.value(11)}))
                while (missing.next()) unavailable.append(missing.value(0).toString());
        }
        result.append(QVariantMap{{"missing",q.value(4).toBool()?0:count-q.value(9).toInt()},
            {"preview",unavailable.join(", ")},{"collection",q.value(0)},{"peer",q.value(1)},{"paused",q.value(2).toBool()},
            {"name",q.value(4).toBool() ? packet.value("name").toString() : q.value(10).toString()},
            {"copy",q.value(8).toInt()==-2},{"owner",q.value(4).toBool()},
            {"ack",q.value(5)},{"revision",q.value(6)},{"updated",q.value(7)},{"policy",q.value(8)},
            {"deleted",packet.value("deleted").toBool()},{"count",count}});
    }
    return result;
}

bool LinkExchange::manage(const QString &id,const QString &action)
{
    if (action=="retry") {
        if (!session.authorized() || !incoming.isEmpty() || !outgoing.isEmpty()) return false;
        QSqlQuery q(db);
        if (!run(q,"SELECT 1 FROM link_publish WHERE peer=? AND collection=? AND paused=0",
                 {session.peer(),id})) return false;
        if (q.next()) {
            q.finish();
            refresh();
            return true;
        }
        if (!receiving || !run(q,"SELECT 1 FROM link_subscriptions WHERE peer=? AND collection=? "
                                "AND policy>=0 AND paused=0",{session.peer(),id}) || !q.next()) return false;
        return session.send({{"type","reconcile"},{"collection",id}});
    }
    if (action=="download") {
        QSqlQuery q(db);
        if (!receiving || !session.authorized() || !incoming.isEmpty() || !outgoing.isEmpty() ||
            !run(q,"SELECT 1 FROM link_subscriptions WHERE peer=? AND collection=? AND policy=1 AND paused=0",
                 {session.peer(),id}) || !q.next()) return false;
        requested=id;
        return session.send({{"type","reconcile"},{"collection",id},{"download",true}});
    }
    if (action!="resume" && action!="pause" && action!="unlink") return false;
    if (incoming.value("collection")==id || outgoing.value("collection")==id) cancel();
    QSqlQuery q(db);
    const bool unlink = action=="unlink";
    const bool paused = action=="pause";
    if (!run(q,"SELECT peer FROM link_publish WHERE collection=?",{id})) return false;
    if (q.next()) {
        q.finish();
        if (unlink) {
            if (!run(q,"DELETE FROM link_publish WHERE collection=?",{id})) return false;
        } else if (!run(q,"UPDATE link_publish SET paused=? WHERE collection=?",{paused,id})) return false;
    } else {
        if (!run(q,"SELECT r.peer,r.playlist FROM link_receipts r JOIN link_subscriptions s USING(peer,collection) "
                   "WHERE r.collection=? AND s.policy>=0",{id}) || !q.next()) return false;
        const auto peer = q.value(0).toString();
        const auto playlist = q.value(1);
        if (q.next()) return false;
        q.finish();
        if (unlink) {
            if (!db.transaction()) return false;
            if (!run(q,"UPDATE link_subscriptions SET policy=-1,paused=1 WHERE collection=? AND peer=?",{id,peer}) ||
                !run(q,"DELETE FROM link_mirrors WHERE playlist=?",{playlist}) || !db.commit()) {
                db.rollback();
                return false;
            }
        } else if (!run(q,"UPDATE link_subscriptions SET paused=? WHERE collection=? AND peer=?",
                        {paused,id,peer})) return false;
        if (session.peer()==peer && !paused)
            session.send({{"type",unlink ? "unsubscribe" : "reconcile"},{"collection",id}});
    }
    if (!paused && !unlink) refresh();
    return true;
}

bool LinkExchange::revoke(const QString &peer)
{
    if (!db.transaction()) return false;
    QSqlQuery q(db);
    if (!run(q,"DELETE FROM link_publish WHERE peer=?",{peer}) ||
        !run(q,"DELETE FROM link_mirrors WHERE playlist IN (SELECT playlist FROM link_receipts WHERE peer=?)",{peer}) ||
        !run(q,"UPDATE link_subscriptions SET paused=1,policy=-1 WHERE peer=?",{peer}) ||
        !db.commit()) {
        db.rollback();
        return false;
    }
    return true;
}

void LinkExchange::reset()
{
    if (reconnectPublication && session.authorized())
        QTimer::singleShot(0,this,&LinkExchange::refresh);
    reconnectPublication=false;
    reviewing=false;
    emit queueChanged({});
    stage.close();
    outgoing = {};
    incoming = {};
    approvedFiles.reset();
    sources.clear();
    received.clear();
    requested.clear();
    policy=offered=accepted=assetCursor=0;
    assetType.clear();
    cursor = expected = 0;
    accepting = download = false;
}

void LinkExchange::cancel()
{
    if (!reviewing) session.send({{"type","deny"}});
    reset();
}

void LinkExchange::reject(const QString &message)
{
    cancel();
    emit failure(message);
}

void LinkExchange::share(const QString &name, const QVariantList &tracks, bool audio)
{
    prepare(name,tracks,audio,{});
}

void LinkExchange::publishPlaylist(const QString &name, bool audio)
{
    if (!session.authorized() || !session.supports("link-v1")) return emit failure(tr("Link unavailable"));
    QSqlQuery q(db);
    if (!run(q,"INSERT INTO link_publish(peer,collection,playlist,audio,fields) "
               "SELECT ?,?,id,?,? FROM playlists WHERE name=?",
               {session.peer(),uuid(),audio,offered,name}) || q.numRowsAffected()!=1)
        return emit failure(tr("Playlist missing or already linked"));
    refresh();
}

void LinkExchange::publishStudio(const QString &name, bool audio)
{
    if (!session.authorized() || !session.supports("link-v1") || !safeLabel(name) ||
        !db.transaction()) return emit failure(tr("Studio link unavailable"));
    const auto collection = uuid();
    QSqlQuery q(db);
    if (!run(q,"INSERT INTO link_publish(peer,collection,audio,fields) VALUES(?,?,?,?)",
             {session.peer(),collection,audio,offered}) ||
        !run(q,"INSERT INTO link_studio VALUES(?,?,?)",{collection,session.peer(),name}) ||
        !db.commit()) {
        db.rollback();
        return emit failure(tr("Studio is already linked or storage is unavailable"));
    }
    refresh();
}

void LinkExchange::refresh()
{
    if (!session.authorized() || !session.supports("link-v1") || !outgoing.isEmpty() || !incoming.isEmpty()) return;
    QSqlQuery lists(db);
    if (!run(lists,"SELECT p.collection,p.audio,l.name,p.playlist,p.last,l.track_count,s.name,p.fields "
                   "FROM link_publish p LEFT JOIN playlists l ON p.playlist=l.id "
                   "LEFT JOIN link_studio s ON s.collection=p.collection WHERE p.peer=? AND p.paused=0 ORDER BY p.acked,p.collection",{session.peer()})) return;
    while (lists.next()) {
        const auto collection = lists.value(0).toString();
        const bool studio = !lists.value(6).isNull();
        const bool deleted = !studio && lists.value(3).isNull();
        const auto name = studio ? lists.value(6).toString() : deleted ? QJsonDocument::fromJson(lists.value(4).toByteArray()).object()
            .value("name").toString() : lists.value(2).toString();
        QVariantList tracks;
        if (!deleted) {
            QSqlQuery rows(db);
            if (studio) {
                // Only the committed smart projection is public, never history or private jobs.
                if (!rows.exec("SELECT p.url,t.title FROM music.resonance_playlist p "
                               "LEFT JOIN music.tracks t ON p.url=t.url ORDER BY p.position LIMIT 257")) return;
            } else if (!run(rows,"SELECT url,title FROM playlist_tracks WHERE playlist_id=? ORDER BY position LIMIT 257",
                     {lists.value(3)})) return;
            while (rows.next()) tracks.append(QVariantMap{{"url",QUrl(rows.value(0).toString())},
                                                         {"title",rows.value(1)}});
            if (rows.lastError().isValid() || (!studio && tracks.size()!=lists.value(5).toInt())) return;
        }
        offered=lists.value(7).toInt();
        prepare(name,tracks,lists.value(1).toBool(),collection,deleted);
        if (!outgoing.isEmpty()) return;
    }
}

void LinkExchange::prepare(const QString &name,const QVariantList &tracks,bool audio,
                           const QString &collection,bool deleted)
{
    const bool linked = !collection.isEmpty();
    QJsonObject previous;
    qint64 revision = 0, ack = 0;
    QHash<QString,QStringList> old;
    QHash<QString,QJsonObject> prior;
    if (linked) {
        QSqlQuery history(db);
        if (!run(history,"SELECT revision,acked,last,positions FROM link_publish WHERE peer=? AND collection=?",
                 {session.peer(),collection}) || !history.next()) return;
        revision = history.value(0).toLongLong();
        ack = history.value(1).toLongLong();
        previous = QJsonDocument::fromJson(history.value(2).toByteArray()).object();
        const auto paths = QJsonDocument::fromJson(history.value(3).toByteArray()).array();
        const auto entries = previous.value("entries").toArray();
        if (paths.size()!=entries.size()) return;
        for (int i=0;i<paths.size();++i) {
            const auto entry=entries.at(i).toObject();
            const auto occurrence=entry.value("occurrence").toString();
            old[paths.at(i).toString()].append(occurrence);
            prior.insert(occurrence,entry);
        }
    }
    QJsonArray positions;
    if (!session.authorized() || !session.supports(linked ? "link-v1" : "copy-v1") ||
        (audio && !session.supports("audio-v1")) || !outgoing.isEmpty() || !incoming.isEmpty() ||
        (!linked && tracks.isEmpty()) || tracks.size()>256 || !safeLabel(name))
        return emit failure(tr("Cannot start transfer"));
    if (!session.supports("track-metadata-v1")) offered=0;
    if (audio || offered) {
        approvedFiles = std::make_unique<QTemporaryDir>(root + "/outgoing-XXXXXX");
        if (!approvedFiles->isValid()) return reject(tr("No private staging space"));
    }
    QJsonArray entries;
    QHash<QString,MediaId> prepared;
    qint64 total = 0, details = 0;
    for (const auto &row : tracks) {
        if (QThread::currentThread()->isInterruptionRequested()) return reset();
        const auto item = row.toMap();
        const auto url = item.value("url").toUrl();
        const auto title = item.value("title").toString();
        if (!safeLabel(title)) return reject(tr("Choose a public track title"));
        const auto key = url.toString(QUrl::FullyEncoded);
        positions.append(key);
        const auto occurrence = old[key].isEmpty() ? uuid() : old[key].takeFirst();
        QJsonObject entry{{"title",title},{"occurrence",occurrence}};
        for (const auto &type : {QStringLiteral("cover"),QStringLiteral("lyrics")}) {
            if (!(offered & grantFor(type))) continue;
            const auto data=publicAsset(url,type);
            if (data.isEmpty()) continue;
            const auto hash=digest(data);
            if (!sources.contains(hash)) {
                details+=data.size();
                if (total+details>budget) return reject(tr("Detail storage limit reached"));
                QFile file(approvedFiles->filePath(hash));
                if (!file.open(QIODevice::WriteOnly|QIODevice::NewOnly) || file.write(data)!=data.size() ||
                    !file.flush()) return reject(tr("Cannot prepare shared details"));
                sources.insert(hash,file.fileName());
            }
            entry.insert(type,QJsonObject{{"hash",hash},{"size",data.size()}});
        }
        if (offered & 4) {
            QSqlQuery fields(db);
            if (!run(fields,"SELECT title,artist,album FROM music.track_metadata WHERE url=?",{key}))
                return reject(tr("Storage unavailable"));
            if (fields.next()) {
                for (int column=0;column<3;++column) {
                    const auto text=fields.value(column).toString();
                    if (safeLabel(text)) entry.insert(column==0 ? "title" : column==1 ? "artist" : "album",text);
                }
            }
            auto previousFields=prior.value(occurrence);
            const auto oldRevision=previousFields.take("metadataRevision").toString().toLongLong();
            previousFields.remove("hash");
            previousFields.remove("size");
            entry.insert("metadataRevision",QString::number(oldRevision+int(entry!=previousFields)));
        }
        if (audio) {
            if (prepared.contains(key)) {
                const auto media = prepared.value(key);
                entry.insert("hash",media.hash);
                entry.insert("size",media.size);
                entries.append(entry);
                continue;
            }
            auto path = url.toLocalFile();
#ifdef Q_OS_ANDROID
            // Qt's content file engine uses the app's current SAF/MediaStore
            // permission. A provider URI never enters the transmitted manifest.
            QTemporaryFile staged(approvedFiles->filePath("document-XXXXXX"));
            if (url.scheme()=="content") {
                QFile document(url.toString(QUrl::FullyEncoded));
                if (!document.open(QIODevice::ReadOnly) || !staged.open())
                    return reject(tr("Document permission unavailable"));
                qint64 available = qMin<qint64>(budget,1024LL*1024*1024);
                while (true) {
                    if (QThread::currentThread()->isInterruptionRequested()) return reset();
                    const auto block = document.read(262144);
                    if (block.isEmpty()) break;
                    available -= block.size();
                    if (available < 0 || staged.write(block)!=block.size())
                        return reject(tr("Document exceeds staging limit"));
                }
                if (document.error()!=QFile::NoError || !staged.flush())
                    return reject(tr("Could not read document"));
                path = staged.fileName();
                staged.close();
            }
#endif
            auto media = describe(path);
            const auto clean = approvedFiles->filePath(uuid()+".wav");
            if (!media.valid()) {
                if (!exportWave(path,clean,budget-total-details)) return reject(tr("Cannot create a safe audio-only copy"));
                path=clean;
                media=describe(path);
                if (!media.valid()) return reject(tr("Audio export verification failed"));
            }
            prepared.insert(key,media);
            if (!sources.contains(media.hash)) {
                total += media.size;
                // Never reopen a user-selected path on a peer request. Verify the
                // private snapshot independently before publishing its digest.
                const auto snapshot = approvedFiles->filePath(media.hash);
                if (total+details > budget || !(path==clean ? QFile::rename(path,snapshot) : QFile::copy(path,snapshot))
                    || describe(snapshot).hash != media.hash)
                    return reject(tr("Audio changed or exceeds the staging limit"));
                sources.insert(media.hash,snapshot);
            } else if (path==clean) QFile::remove(clean);
            entry.insert("hash",media.hash);
            entry.insert("size",media.size);
        }
        entries.append(entry);
    }
    if (QThread::currentThread()->isInterruptionRequested()) return reset();
    outgoing = {{"type","offer"},{"collection",linked ? collection : uuid()},
                {"mode",linked ? "link" : "copy"},{"deleted",deleted},
                {"name",name},{"fields",offered},{"audio",audio},{"bytes",total},{"entries",entries}};
    if (linked) {
        if (previous!=outgoing) {
            QSqlQuery save(db);
            ++revision;
            if (!run(save,"UPDATE link_publish SET revision=?,last=?,positions=? WHERE collection=?",
                     {revision,QJsonDocument(outgoing).toJson(QJsonDocument::Compact),
                      QJsonDocument(positions).toJson(QJsonDocument::Compact),collection}))
                return reject(tr("Cannot journal playlist"));
        }
        if (ack >= revision) return reset();
    }
    outgoing.insert("revision",QString::number(linked ? revision : 1));
    if (!linked) {
        reviewing=true;
        emit preview({{"collection",outgoing.value("collection").toString()},{"name",name},
                      {"peer",session.peer()},{"count",entries.size()},{"bytes",total+details},
                      {"fields",offered},{"audio",audio}});
        return;
    }
    if (!session.send(outgoing)) reject(tr("Offer exceeds the message limit"));
}

bool LinkExchange::sendCopy(const QString &collection)
{
    if (!reviewing || !session.authorized() || outgoing.value("collection")!=collection) return false;
    reviewing=false;
    if (session.send(outgoing)) return true;
    reject(tr("Offer exceeds the message limit"));
    return false;
}

static bool validOffer(const QJsonObject &packet)
{
    const auto collection = packet.value("collection").toString();
    const auto entries = packet.value("entries").toArray();
    const bool linked = packet.value("mode")=="link";
    const auto revision = packet.value("revision").toString().toLongLong();
    if (!packet.value("entries").isArray() || revision<1 || QString::number(revision)!=packet.value("revision").toString() ||
        !packet.value("deleted").isBool() || (packet.value("deleted").toBool() && (!linked || !entries.isEmpty())))
        return false;
    if (collection.size()!=36 || QUuid(collection).isNull() || (!linked && packet.value("mode")!="copy") ||
        !safeLabel(packet.value("name").toString()) || (!linked && revision!=1) ||
        !packet.value("audio").isBool() || (!linked && entries.isEmpty()) || entries.size()>256) return false;
    QSet<QString> ids;
    QHash<QString,qint64> sizes;
    qint64 bytes = 0;
    for (const auto &value : entries) {
        const auto row = value.toObject();
        const auto id = row.value("occurrence").toString();
        if (id.size()!=36 || QUuid(id).isNull() || ids.contains(id) ||
            !safeLabel(row.value("title").toString())) return false;
        ids.insert(id);
        int extras=0;
        if (packet.value("fields").toInt() & 4) {
            const auto value=row.value("metadataRevision").toString();
            if (value.toLongLong()<=0 || value.toLongLong()>revision ||
                QString::number(value.toLongLong())!=value) return false;
            ++extras;
            for (auto field : {"artist","album"}) {
                if (!row.contains(field)) continue;
                if (!safeLabel(row.value(field).toString())) return false;
                ++extras;
            }
        }
        for (const auto &type : {QStringLiteral("cover"),QStringLiteral("lyrics")}) {
            if (!row.contains(type)) continue;
            const auto descriptor=row.value(type).toObject();
            if (!(packet.value("fields").toInt() & grantFor(type)) || descriptor.size()!=2 ||
                !validDigest(descriptor.value("hash").toString()) ||
                descriptor.value("size").toInt()<1 || descriptor.value("size").toInt()>131072) return false;
            ++extras;
        }
        if (packet.value("audio").toBool()) {
            MediaId asset{row.value("hash").toString(),row.value("size").toInteger()};
            if (!asset.valid() || sizes.value(asset.hash,asset.size) != asset.size) return false;
            if (!sizes.contains(asset.hash)) bytes += asset.size;
            sizes.insert(asset.hash,asset.size);
            if (row.size()!=4+extras) return false;
        } else if (row.size()!=2+extras) return false;
    }
    return bytes == packet.value("bytes").toInteger(-1);
}

// Do not retain declined optional text in the receipt used for retry checks.
static QJsonObject receipt(QJsonObject packet,int fields)
{
    packet.remove("id");
    if (!(fields & 4) && (packet.value("fields").toInt() & 4)) {
        QJsonArray retained;
        for (const auto &entry : packet.value("entries").toArray()) {
            auto row=entry.toObject();
            row.remove("artist");
            row.remove("album");
            retained.append(row);
        }
        packet.insert("entries",retained);
    }
    return packet;
}

void LinkExchange::receive(const QJsonObject &packet)
{
    const auto type = packet.value("type").toString();
    const auto id = packet.value("collection");
    if (type=="unsubscribe" || type=="reconcile") {
        QSqlQuery q(db);
        if (!run(q,"SELECT 1 FROM link_publish WHERE peer=? AND collection=?",
                 {session.peer(),id.toString()}) || !q.next()) return reject(tr("Unknown link"));
        q.finish();
        if (type=="unsubscribe") manage(id.toString(),"unlink");
        else {
            if (packet.value("download").toBool() &&
                !run(q,"UPDATE link_publish SET acked=0 WHERE peer=? AND collection=? AND audio=1 AND paused=0",
                     {session.peer(),id.toString()})) return reject(tr("Download unavailable"));
            refresh();
        }
        return;
    }
    if (type=="deny") { reset(); emit failure(tr("Transfer declined")); return; }
    if (type=="offer" && receiving && incoming.isEmpty() && packet.value("mode")=="link" &&
        outgoing.value("mode")=="link" && id!=outgoing.value("collection") && validOffer(packet)) {
        // Both installations can publish on the same connection. Resolve crossed
        // snapshots identically at each end. The losing snapshot stays unacked
        // in the journal and resumes only after the winning receipt is durable.
        if (outgoing.value("collection").toString()<id.toString()) return;
        reset();
        reconnectPublication=true;
    }
    if (type=="offer" && receiving && incoming.isEmpty() && outgoing.isEmpty() && validOffer(packet)) {
        QSqlQuery q(db);
        const bool linked = packet.value("mode")=="link";
        if (packet.value("fields").toInt()<0 || packet.value("fields").toInt()>7 ||
            (packet.value("fields").toInt() && !session.supports("track-metadata-v1")))
            return reject(tr("Unsupported fields"));
        if (!session.supports(linked ? "link-v1" : "copy-v1") ||
            (packet.value("audio").toBool() && !session.supports("audio-v1")))
            return reject(tr("Unsupported transfer"));
        if (!run(q,"SELECT r.revision,s.policy,s.paused,r.manifest,s.fields FROM link_receipts r "
                   "LEFT JOIN link_subscriptions s USING(peer,collection) WHERE peer=? AND collection=?",
                 {session.peer(),id.toString()})) return reject(tr("Storage unavailable"));
        if (q.next()) {
            const auto revision = packet.value("revision").toString().toLongLong();
            const auto last = q.value(0).toLongLong();
            if (linked != !q.value(1).isNull() || revision<last || q.value(2).toBool())
                return reject(tr("Inactive link or outdated revision"));
            policy = q.value(1).toInt();
            accepted = q.value(4).toInt();
            const bool once = policy==1 && requested==id.toString();
            if (revision==last) {
                auto before = QJsonDocument::fromJson(q.value(3).toByteArray()).object();
                auto retry = receipt(packet,accepted);
                before.remove("id");
                if (before!=retry) return reject(tr("Conflicting revision"));
                if (!once) {
                    session.send({{"type","ack"},{"collection",id},{"revision",packet.value("revision")}});
                    policy=0;
                    if (reconnectPublication) reset();
                    return;
                }
            }
            if (!linked) return reject(tr("Copy cannot be updated"));
            const bool autoAudio = policy==2 || once;
            q.finish();
            incoming = packet;
            return approve(autoAudio);
        }
        if (packet.value("deleted").toBool()) return reject(tr("Unknown collection"));
        if (!run(q,"SELECT collection FROM link_receipts WHERE collection=? UNION "
                   "SELECT collection FROM link_publish WHERE collection=?",{id.toString(),id.toString()}) || q.next())
            return reject(tr("Collection conflict"));
        incoming = packet;
        emit offer(packet);
    } else if (!reviewing && !outgoing.isEmpty() && id == outgoing.value("collection") && type=="get") {
        serve(packet);
    } else if (!reviewing && !outgoing.isEmpty() && id == outgoing.value("collection") && type=="ack" &&
               packet.value("revision")==outgoing.value("revision")) {
        if (outgoing.value("mode")=="link") {
            QSqlQuery q(db);
            if (!run(q,"UPDATE link_publish SET acked=revision WHERE peer=? AND collection=? AND revision=?",
                     {session.peer(),id.toString(),packet.value("revision").toString().toLongLong()}))
                return reject(tr("Acknowledgement failed"));
        }
        reset();
        emit acknowledged();
        QTimer::singleShot(0,this,&LinkExchange::refresh);
    } else if (accepting && (download || !assetType.isEmpty()) && !expected && type=="chunk" &&
               id==incoming.value("collection") && packet.value("hash")==current.hash &&
               packet.value("offset").toInteger(-1)==(assetType.isEmpty()?stage.offset():0)) {
        expected = packet.value("length").toInt();
        if (expected<=0 || expected>262144 || (assetType.isEmpty() ? expected>current.size-stage.offset() : expected!=current.size))
            reject(tr("Invalid chunk length"));
    } else reject(tr("Unauthorized transfer request"));
}

void LinkExchange::approve(bool audio)
{
    if (incoming.isEmpty() || accepting || !session.authorized()) return;
    accepted &= incoming.value("fields").toInt();
    accepting = true;
    download = audio && incoming.value("audio").toBool();
    if (policy!=1) policy=download ? 2 : 0;
    remaining = budget;
    updateQueue();
    next();
}

void LinkExchange::updateQueue()
{
    QStringList pending;
    QSet<QString> seen;
    if (download) {
        for (const auto &value : incoming.value("entries").toArray()) {
            const auto row=value.toObject();
            const auto hash=row.value("hash").toString();
            if (seen.contains(hash) || received.contains(hash)) continue;
            seen.insert(hash);
            pending.append(row.value("title").toString());
        }
    }
    emit queueChanged(pending);
}

void LinkExchange::next()
{
    const auto entries = incoming.value("entries").toArray();
    assetType.clear();
    while (accepted && assetCursor < 2*entries.size()) {
        const auto row = entries.at(assetCursor/2).toObject();
        const QString type=(assetCursor++ % 2) ? "lyrics" : "cover";
        if (!(accepted & grantFor(type)) || !row.contains(type)) continue;
        const auto descriptor=row.value(type).toObject();
        current={descriptor.value("hash").toString(),descriptor.value("size").toInteger()};
        if (!readAsset(root,current.hash,type).isEmpty()) continue;
        if (current.size>remaining) return reject(tr("Detail storage limit reached"));
        remaining-=current.size;
        assetType=type;
        return request();
    }
    while ((download || policy==1) && cursor < entries.size()) {
        const auto row = entries.at(cursor++).toObject();
        current = {row.value("hash").toString(),row.value("size").toInteger()};
        if (received.contains(current.hash)) continue;
        if (!download) {
            const auto local = root+"/LinkMedia/"+current.hash+".wav";
            if (current.valid() && describe(local).hash==current.hash) received.insert(current.hash,local);
            continue;
        }
        if (!stage.begin(current,remaining)) return reject(tr("Insufficient space or unsafe destination"));
        if (stage.offset()!=current.size) {
            remaining -= current.size;
            updateQueue();
            return request();
        }
        const auto path = stage.finish();
        if (path.isEmpty()) return reject(tr("Audio verification failed"));
        received.insert(current.hash,path);
    }
    publish();
}

void LinkExchange::request()
{
    if (!session.send({{"type","get"},{"collection",incoming.value("collection")},
                       {"hash",current.hash},{"offset",assetType.isEmpty()?stage.offset():0}}))
        reject(tr("Could not request audio"));
}

void LinkExchange::serve(const QJsonObject &packet)
{
    const auto hash = packet.value("hash").toString();
    const auto offset = packet.value("offset").toInteger(-1);
    if (!sources.contains(hash) || offset<0) return reject(tr("Media access denied"));
    QFile file(sources.value(hash));
    if (QFileInfo(file).isSymLink() || !file.open(QIODevice::ReadOnly) || !file.seek(offset))
        return reject(tr("Source unavailable"));
    const auto bytes = file.read(262144);
    if (bytes.isEmpty() || !session.send({{"type","chunk"},{"collection",outgoing.value("collection")},
        {"hash",hash},{"offset",offset},{"length",bytes.size()}}) || !session.chunk(bytes))
        return reject(tr("Sending audio failed"));
    emit progress(offset+bytes.size(),file.size());
}

void LinkExchange::receiveBytes(const QByteArray &data)
{
    if (!assetType.isEmpty()) {
        if (!accepting || !expected || data.size()!=expected ||
            !saveAsset(root,current.hash,assetType,data)) return reject(tr("Invalid shared detail"));
        expected=0;
        return next();
    }
    if (!accepting || !expected || data.size()!=expected || !stage.append(stage.offset(),data))
        return reject(tr("Unexpected or unwritable audio"));
    expected = 0;
    emit progress(stage.offset(),current.size);
    if (stage.offset()!=current.size) return request();
    const auto path = stage.finish();
    if (path.isEmpty()) return reject(tr("Audio verification failed"));
    received.insert(current.hash,path);
    updateQueue();
    next();
}

void LinkExchange::publish()
{
    if (!session.authorized()) return reset();
    auto name = incoming.value("name").toString();
    QString former;
    if (!db.transaction() || !store(name,former) || !db.commit()) {
        db.rollback();
        return reject(tr("Could not save the received playlist"));
    }
    session.send({{"type","ack"},{"collection",incoming.value("collection")},
                  {"revision",incoming.value("revision")}});
    reset();
    emit committed(name,former);
}

bool LinkExchange::store(QString &name,QString &former)
{
    QSqlQuery q(db);
    const auto origin = incoming.value("collection").toString();
    const auto peer = session.peer();
    const bool linked = incoming.value("mode")=="link";
    QVariant playlist;
    if (!run(q,"SELECT r.playlist,p.name FROM link_receipts r LEFT JOIN playlists p ON p.id=r.playlist "
               "WHERE r.peer=? AND r.collection=?",{peer,origin})) return false;
    const bool updating=q.next();
    if (updating) {
        playlist=q.value(0);
        if (playlist.isNull()) return false;
        former=q.value(1).toString();
    }
    const auto reserved=QSettings().value("resonance/playlistName","YoungLion Resonance Studio").toString();
    const auto base=name;
    for (int suffix=2;;++suffix) {
        if (!run(q,"SELECT id FROM playlists WHERE name=?",{name})) return false;
        if (name!=reserved && (!q.next() || q.value(0)==playlist)) break;
        name=base+QStringLiteral(" (%1)").arg(suffix);
    }
    if (updating) {
        if (!linked || !run(q,"UPDATE playlists SET name=? WHERE id=?",{name,playlist}) ||
            q.numRowsAffected()!=1 || !run(q,"DELETE FROM playlist_tracks WHERE playlist_id=?",{playlist}))
            return false;
    } else {
        if (!run(q,"INSERT INTO playlists(name) VALUES(?)",{name})) return false;
        playlist = q.lastInsertId();
    }
    if (linked && !run(q,"INSERT OR IGNORE INTO link_mirrors VALUES(?)",{playlist})) return false;
    if (linked && !run(q,"INSERT INTO link_subscriptions(peer,collection,policy,fields,updated) "
                         "VALUES(?,?,?,?,strftime('%s','now')) ON CONFLICT(peer,collection) DO UPDATE SET "
                         "updated=excluded.updated,paused=?",
                         {peer,origin,policy,accepted,incoming.value("deleted").toBool()})) return false;
    if (!run(q,"DELETE FROM link_assets WHERE playlist=?",{playlist}) ||
        !run(q,"DELETE FROM link_summaries WHERE playlist=?",{playlist})) return false;
    int position = 0;
    const auto entries = incoming.value("entries").toArray();
    for (const auto &value : entries) {
        const auto row = value.toObject();
        const auto path = received.value(row.value("hash").toString());
        const auto url = path.isEmpty() ? QString() : QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded);
        if (!run(q,"INSERT INTO link_summaries VALUES(?,?,?,?,?,?,?)",
                 {playlist,row.value("occurrence").toString(),url,row.value("title").toString(),
                  accepted & 4 ? row.value("artist").toString() : QString(),
                  accepted & 4 ? row.value("album").toString() : QString(),
                  row.value("metadataRevision").toString().toLongLong()})) return false;
        if ((accepted & 3) && !run(q,"INSERT INTO link_assets VALUES(?,?,?,?,?)",
            {playlist,row.value("occurrence").toString(),url,
             accepted & coverGrant ? row.value("cover").toObject().value("hash").toString() : QString(),
             accepted & lyricsGrant ? row.value("lyrics").toObject().value("hash").toString() : QString()}))
            return false;
        if (path.isEmpty()) continue;
        const auto title = row.value("title").toString();
        if (!run(q,"INSERT OR IGNORE INTO music.tracks(url,title) VALUES(?,?)",{url,title}) ||
            !run(q,"INSERT OR IGNORE INTO music.library_sources(url,source) VALUES(?,?)",
                 {url,"link:"+session.peer()+":"+origin}) ||
            !run(q,"INSERT INTO playlist_tracks VALUES(?,?,?,?)",{playlist,position++,url,title})) return false;
    }
    return run(q,"UPDATE playlists SET track_count=? WHERE id=?",{position,playlist}) &&
        run(q,"INSERT OR REPLACE INTO link_receipts VALUES(?,?,?,?,?)",{peer,origin,
            incoming.value("revision").toString().toLongLong(),playlist,
            QJsonDocument(receipt(incoming,accepted)).toJson(QJsonDocument::Compact)});
}
}
