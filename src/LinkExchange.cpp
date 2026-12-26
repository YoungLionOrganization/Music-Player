#include "LinkExchange.h"
#include "PlaylistStore.h"
#include "LibrarySources.h"
#include <QJsonDocument>
#include <QSqlQuery>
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
            installLibrarySources(index);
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
               "playlist INTEGER,manifest BLOB,PRIMARY KEY(peer,collection))");
}

void LinkExchange::reset()
{
    stage.close();
    outgoing = {};
    incoming = {};
    approvedFiles.reset();
    sources.clear();
    received.clear();
    cursor = expected = 0;
    accepting = download = false;
}

void LinkExchange::cancel()
{
    session.send({{"type","deny"}});
    reset();
}

void LinkExchange::reject(const QString &message)
{
    cancel();
    emit failure(message);
}

void LinkExchange::share(const QString &name, const QVariantList &tracks, bool audio)
{
    if (!session.authorized() || !session.supports("copy-v1") ||
        (audio && !session.supports("audio-v1")) || !outgoing.isEmpty() || !incoming.isEmpty() ||
        tracks.isEmpty() || tracks.size()>256 || !safeLabel(name))
        return emit failure(tr("Cannot start transfer"));
    if (audio) {
        approvedFiles = std::make_unique<QTemporaryDir>(root + "/outgoing-XXXXXX");
        if (!approvedFiles->isValid()) return reject(tr("No private staging space"));
    }
    QJsonArray entries;
    qint64 total = 0;
    for (const auto &row : tracks) {
        const auto item = row.toMap();
        const auto url = item.value("url").toUrl();
        const auto title = item.value("title").toString();
        if (!safeLabel(title)) return reject(tr("Choose a public track title"));
        QJsonObject entry{{"title",title},{"occurrence",uuid()}};
        if (audio) {
            const auto path = url.toLocalFile();
            const auto media = describe(path);
            if (!media.valid()) return reject(tr("Only verified untagged PCM WAV audio can be shared"));
            if (!sources.contains(media.hash)) {
                total += media.size;
                // Never reopen a user-selected path on a peer request. Verify the
                // private snapshot independently before publishing its digest.
                const auto snapshot = approvedFiles->filePath(media.hash);
                if (total > budget || !QFile::copy(path,snapshot) || describe(snapshot).hash != media.hash)
                    return reject(tr("Audio changed or exceeds the staging limit"));
                sources.insert(media.hash,snapshot);
            }
            entry.insert("hash",media.hash);
            entry.insert("size",media.size);
        }
        entries.append(entry);
    }
    outgoing = {{"type","offer"},{"collection",uuid()},{"revision","1"},{"mode","copy"},
                {"name",name},{"audio",audio},{"bytes",total},{"entries",entries}};
    if (!session.send(outgoing)) reject(tr("Offer exceeds the message limit"));
}

static bool validOffer(const QJsonObject &packet)
{
    const auto collection = packet.value("collection").toString();
    const auto entries = packet.value("entries").toArray();
    if (collection.size()!=36 || QUuid(collection).isNull() || packet.value("mode")!="copy" ||
        !safeLabel(packet.value("name").toString()) || packet.value("revision")!="1" ||
        !packet.value("audio").isBool() || entries.isEmpty() || entries.size()>256) return false;
    QSet<QString> ids;
    QHash<QString,qint64> sizes;
    qint64 bytes = 0;
    for (const auto &value : entries) {
        const auto row = value.toObject();
        const auto id = row.value("occurrence").toString();
        if (id.size()!=36 || QUuid(id).isNull() || ids.contains(id) ||
            !safeLabel(row.value("title").toString())) return false;
        ids.insert(id);
        if (packet.value("audio").toBool()) {
            MediaId asset{row.value("hash").toString(),row.value("size").toInteger()};
            if (!asset.valid() || sizes.value(asset.hash,asset.size) != asset.size) return false;
            if (!sizes.contains(asset.hash)) bytes += asset.size;
            sizes.insert(asset.hash,asset.size);
            if (row.size()!=4) return false;
        } else if (row.size()!=2) return false;
    }
    return bytes == packet.value("bytes").toInteger(-1);
}

void LinkExchange::receive(const QJsonObject &packet)
{
    const auto type = packet.value("type").toString();
    const auto id = packet.value("collection");
    if (type=="deny") { reset(); emit failure(tr("Transfer declined")); return; }
    if (type=="offer" && incoming.isEmpty() && outgoing.isEmpty() && validOffer(packet)) {
        QSqlQuery q(db);
        if (!run(q,"SELECT revision FROM link_receipts WHERE peer=? AND collection=?",
                 {session.peer(),id.toString()})) return reject(tr("Storage unavailable"));
        if (q.next()) {
            session.send({{"type","ack"},{"collection",id},{"revision","1"}});
            return;
        }
        incoming = packet;
        emit offer(packet);
    } else if (!outgoing.isEmpty() && id == outgoing.value("collection") && type=="get") {
        serve(packet);
    } else if (!outgoing.isEmpty() && id == outgoing.value("collection") && type=="ack" &&
               packet.value("revision")==outgoing.value("revision")) {
        reset();
        emit acknowledged();
    } else if (accepting && download && !expected && type=="chunk" &&
               id==incoming.value("collection") && packet.value("hash")==current.hash &&
               packet.value("offset").toInteger(-1)==stage.offset()) {
        expected = packet.value("length").toInt();
        if (expected<=0 || expected>262144 || expected>current.size-stage.offset())
            reject(tr("Invalid chunk length"));
    } else reject(tr("Unauthorized transfer request"));
}

void LinkExchange::approve(bool audio)
{
    if (incoming.isEmpty() || accepting || !session.authorized()) return;
    accepting = true;
    download = audio && incoming.value("audio").toBool();
    remaining = budget;
    next();
}

void LinkExchange::next()
{
    const auto entries = incoming.value("entries").toArray();
    while (download && cursor < entries.size()) {
        const auto row = entries.at(cursor++).toObject();
        current = {row.value("hash").toString(),row.value("size").toInteger()};
        if (received.contains(current.hash)) continue;
        if (!stage.begin(current,remaining)) return reject(tr("Insufficient space or unsafe destination"));
        if (stage.offset()!=current.size) {
            remaining -= current.size;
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
                       {"hash",current.hash},{"offset",stage.offset()}}))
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
    if (!accepting || !expected || data.size()!=expected || !stage.append(stage.offset(),data))
        return reject(tr("Unexpected or unwritable audio"));
    expected = 0;
    emit progress(stage.offset(),current.size);
    if (stage.offset()!=current.size) return request();
    const auto path = stage.finish();
    if (path.isEmpty()) return reject(tr("Audio verification failed"));
    received.insert(current.hash,path);
    next();
}

void LinkExchange::publish()
{
    if (!session.authorized()) return reset();
    const auto name = incoming.value("name").toString();
    if (!db.transaction() || !store(name) || !db.commit()) {
        db.rollback();
        return reject(tr("Could not save the received playlist"));
    }
    session.send({{"type","ack"},{"collection",incoming.value("collection")},
                  {"revision",incoming.value("revision")}});
    reset();
    emit committed(name);
}

bool LinkExchange::store(const QString &name)
{
    QSqlQuery q(db);
    if (!run(q,"INSERT INTO playlists(name) VALUES(?)",{name})) return false;
    const auto playlist = q.lastInsertId();
    const auto origin = incoming.value("collection").toString();
    int position = 0;
    const auto entries = incoming.value("entries").toArray();
    for (const auto &value : entries) {
        const auto row = value.toObject();
        const auto path = received.value(row.value("hash").toString());
        if (path.isEmpty()) continue;
        const auto url = QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded);
        const auto title = row.value("title").toString();
        if (!run(q,"INSERT OR IGNORE INTO music.tracks(url,title) VALUES(?,?)",{url,title}) ||
            !run(q,"INSERT OR IGNORE INTO music.library_sources(url,source) VALUES(?,?)",
                 {url,"link:"+session.peer()+":"+origin}) ||
            !run(q,"INSERT INTO playlist_tracks VALUES(?,?,?,?)",{playlist,position++,url,title})) return false;
    }
    return run(q,"UPDATE playlists SET track_count=? WHERE id=?",{position,playlist}) &&
        run(q,"INSERT INTO link_receipts VALUES(?,?,?,?,?)",{session.peer(),origin,1,playlist,
            QJsonDocument(incoming).toJson(QJsonDocument::Compact)});
}
}
