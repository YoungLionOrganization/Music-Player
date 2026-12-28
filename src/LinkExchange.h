#pragma once
#include "LinkSession.h"
#include "LinkMedia.h"
#include <QJsonArray>
#include <QTemporaryDir>
#include <QSqlDatabase>

namespace younglion::link {
// Construct and use exclusively on the Local Link worker thread.
class LinkExchange : public QObject {
    Q_OBJECT
public:
    LinkExchange(LinkSession &socket, const QString &directory);
    ~LinkExchange() override;
    bool open();
    void share(const QString &name, const QVariantList &tracks, bool audio);
    bool sendCopy(const QString &collection);
    void publishStudio(const QString &name, bool audio);
    void publishPlaylist(const QString &name, bool audio);
    void refresh();
    QVariantList links() const;
    bool manage(const QString &id,const QString &action);
    bool revoke(const QString &peer);
    void offerFields(bool cover,bool lyrics,bool summary=false) { offered=int(cover)+2*int(lyrics)+4*int(summary); }
    void acceptFields(bool cover,bool lyrics,bool summary=false) { accepted=int(cover)+2*int(lyrics)+4*int(summary); }
    void approve(bool audio);
    void approveDemand() { policy=1; approve(false); }
    void cancel();
    void allowReceiving(bool allow) { receiving = allow; }
    void setBudget(qint64 bytes) { budget = qMax<qint64>(0,bytes); }
signals:
    void preview(const QVariantMap &review);
    void offer(const QJsonObject &manifest);
    void failure(const QString &message);
    void queueChanged(const QStringList &pending);
    void progress(qint64 done, qint64 total);
    void committed(const QString &name,const QString &former);
    void acknowledged();
private:
    void prepare(const QString &name, const QVariantList &tracks, bool audio,
                 const QString &collection, bool deleted = false);
    void reset();
    void receive(const QJsonObject &packet);
    void receiveBytes(const QByteArray &data);
    void next();
    void request();
    void updateQueue();
    void serve(const QJsonObject &packet);
    void publish();
    void reject(const QString &reason);
    bool store(QString &name,QString &former);
    bool reviewing = false, reconnectPublication = false;
    LinkSession &session;
    QString root, connection;
    QSqlDatabase db;
    MediaStage stage;
    std::unique_ptr<QTemporaryDir> approvedFiles;
    QJsonObject outgoing, incoming;
    QHash<QString,QString> sources, received;
    MediaId current;
    QString requested, assetType;
    int offered=0, accepted=0, assetCursor=0;
    int policy=0;
    int cursor = 0, expected = 0;
    qint64 budget = 1024LL*1024*1024, remaining = 0;
    bool receiving = false, accepting = false, download = false;
};
}
