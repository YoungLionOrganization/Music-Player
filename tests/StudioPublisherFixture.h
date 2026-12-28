#pragma once
#include "LinkExchange.h"
#include "PlaylistStore.h"
#include <QCoreApplication>
#include <QFile>
#include <QTemporaryDir>
#include <QNetworkProxy>

// Exercise the receiver against portable publisher messages without using
// LinkExchange to construct the offers. Reuse the same synthetic media to check Player copy retries.
inline int studioPublisherFixture(QCoreApplication &app,const QString &path)
{
    using namespace younglion::link;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return 1;
    const auto fixture=QJsonDocument::fromJson(file.readAll()).object();
    const bool copy=app.arguments().contains("--copy-retry");
    auto offer=fixture.value("offer").toObject();
    if (copy) {
        offer.insert("mode","copy");
        offer.insert("revision","1");
    }
    const auto entry=offer.value("entries").toArray().first().toObject();
    const auto audio=QByteArray::fromHex(fixture.value("wavHex").toString().toLatin1());
    QTemporaryDir local,remote;
    Identity player,publisher;
    if (!local.isValid() || !remote.isValid() || !player.open(local.path()) ||
        !publisher.open(remote.path()) || !player.remember(publisher.id,publisher.pin())) return 2;
    LinkSession session(player);
    LinkExchange exchange(session,local.path());
    if (!exchange.open() || !session.listen(QHostAddress::LocalHost,0,false)) return 3;
    exchange.allowReceiving(true);
    QSslSocket socket;
    socket.setProxy(QNetworkProxy::NoProxy);
    socket.setProtocol(QSsl::TlsV1_3);
    socket.setLocalCertificate(publisher.certificate);
    socket.setPrivateKey(publisher.key);
    int sent=0,acks=0,denials=0,commits=0,requests=0,approvals=0;
    auto send=[&](QJsonObject packet) {
        packet.insert("id",++sent);
        packet.insert("v",1);
        const auto data=encode(1,QJsonDocument(packet).toJson(QJsonDocument::Compact));
        if (data.isEmpty() || socket.write(data)!=data.size()) app.exit(4);
    };
    QObject::connect(&socket,&QSslSocket::sslErrors,&app,[&](const QList<QSslError> &errors) {
        if (socket.peerCertificate()!=player.certificate) return;
        for (const auto &error : errors)
            if (error.error()!=QSslError::HostNameMismatch && error.error()!=QSslError::SelfSignedCertificate) return;
        socket.ignoreSslErrors(errors);
    });
    QObject::connect(&socket,&QSslSocket::encrypted,&app,[&] {
        if (socket.peerCertificate()!=player.certificate) return app.exit(5);
        auto hello=fixture.value("hello").toObject();
        hello.insert("installation",publisher.id);
        if (copy) {
            hello.insert("role","player");
            hello.insert("caps",QJsonArray{"copy-v1","link-v1","audio-v1"});
        }
        send(hello);
    });
    QObject::connect(&exchange,&LinkExchange::offer,&app,[&](const QJsonObject &) {
        if (++approvals!=1) return app.exit(6);
        exchange.approve(true);
    });
    QObject::connect(&exchange,&LinkExchange::committed,&app,[&] { ++commits; });
    FrameReader reader;
    QObject::connect(&socket,&QSslSocket::readyRead,&app,[&] {
        const auto buffer=socket.readAll();
        QByteArrayView bytes(buffer);
        while (!bytes.empty()) {
            reader.consume(bytes);
            if (reader.failed()) return app.exit(7);
            if (!reader.ready()) return;
            const auto packet=QJsonDocument::fromJson(reader.payload()).object();
            reader=FrameReader{};
            const auto type=packet.value("type").toString();
            if (type=="hello") send(fixture.value("pair").toObject());
            else if (type=="pair") send(offer);
            else if (type=="get") {
                if (++requests!=1 || packet.value("offset").toInteger(-1)!=0 ||
                    packet.value("hash")!=entry.value("hash")) return app.exit(8);
                send({{"type","chunk"},{"collection",offer.value("collection")},
                      {"hash",entry.value("hash")},{"offset",0},{"length",audio.size()}});
                socket.write(encode(2,audio));
            } else if (type=="ack") {
                if (commits!=1 || packet.value("revision")!=offer.value("revision") || ++acks>2) return app.exit(9);
                auto retry=offer;
                if (acks==2) {
                    retry.insert("revision",copy ? "2" : "1");
                    if (copy) retry.insert("name","Owner changed this later");
                }
                send(retry);
            } else if (type=="deny" && acks==2) {
                auto invalid=offer;
                if (++denials==1) invalid.insert("name","Conflicting retry");
                else if (denials==2) {
                    invalid.insert("revision","3");
                    invalid.remove("entries");
                } else {
                    PlaylistStore store;
                    if (!store.open(local.filePath("playlists.sqlite"),{},{},{}) ||
                        store.rows("Completed exports").size()!=1 || requests!=1 || commits!=1 ||
                        store.mirror("Completed exports")==copy || store.contains("Owner changed this later") ||
                        approvals!=1 || !exchange.revoke(publisher.id) ||
                        !player.forget(publisher.id) || session.authorized()) return app.exit(10);
                    const auto url=store.rows("Completed exports").first().toMap().value("url").toUrl();
                    return app.exit(describe(url.toLocalFile()).hash==entry.value("hash").toString() ? 0 : 11);
                }
                send(invalid);
            } else return app.exit(12);
        }
    });
    QTimer::singleShot(15000,&app,[&]{app.exit(13);});
    socket.connectToHostEncrypted("127.0.0.1",session.port(),player.id);
    return app.exec();
}
