#include "LinkDiscovery.h"
#include "LinkTrustFixture.h"
#include "StudioPublisherFixture.h"
#include "LinkExchange.h"
#include "PlaylistStore.h"
#include <QAudioBufferOutput>
#include <QAudioBuffer>
#include <QMediaPlayer>
#include <QDataStream>
#include <cmath>
#include <QImage>
#include "LinkAssets.h"
#include <QCoreApplication>
#include <QProcess>
#include <QTemporaryDir>
#include <QTimer>
#include <cstdio>
#include <ctime>
using namespace younglion::link;

static void writeTone(QFile &file)
{
    QDataStream out(&file);
    out.setByteOrder(QDataStream::LittleEndian);
    file.write("RIFF");
    out << quint32(36 + 320000);
    file.write("WAVEfmt ");
    out << quint32(16) << quint16(1) << quint16(1) << quint32(16000)
        << quint32(32000) << quint16(2) << quint16(16);
    file.write("data");
    out << quint32(320000);
    for (int i=0;i<160000;++i) out << qint16(5000*std::sin(i*0.125));
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
#ifdef LINK_CHECK_WINDOWS_TLS
    // Qt loads libssl at runtime. Exercise the deployed backend even on runners
    // with a separate OpenSSL installation on PATH.
    qInfo() << "Checking application-local TLS libraries";
    const QDir bin(app.applicationDirPath());
    if (bin.entryList({"libssl-3*.dll"}, QDir::Files).isEmpty() ||
        bin.entryList({"libcrypto-3*.dll"}, QDir::Files).isEmpty()) {
        qCritical() << "Missing application-local OpenSSL runtime";
        return 90;
    }
    qInfo() << "Qt TLS backend" << QSslSocket::activeBackend();
    if (QSslSocket::activeBackend() != "openssl") return 91;
#endif
    if (app.arguments().value(1)=="--trust") return verifyLinkTrust(app,app.arguments().value(2));
    if (app.arguments().value(1)=="--publisher")
        return studioPublisherFixture(app,app.arguments().value(2));
    const bool quota=app.arguments().contains("--quota");
    bool retried=false;
    const bool duplex=app.arguments().contains("--duplex");
    const bool interrupt=app.arguments().contains("--interrupt");
    const bool refuse=app.arguments().contains("--refuse");
    const bool unauthorized=app.arguments().contains("--unauthorized");
    const bool tags=app.arguments().contains("--tags");
    const bool edits = app.arguments().contains("--edits");
    const bool demand = app.arguments().contains("--demand");
    const bool assets = app.arguments().contains("--assets");
    const bool metadataOnly=app.arguments().contains("--metadata");
    const bool deny = app.arguments().contains("--deny");
    const bool studio = app.arguments().contains("--studio");
    if (app.arguments().value(1) == "--offline") {
        PlaylistStore store;
        if (!store.open(app.arguments().at(2)+"/playlists.sqlite", {}, {}, {})) return 11;
        if (edits) {
            const auto original=store.rows("Offline test");
            if (original.size()!=1 || original.first().toMap().value("title")!="Personal" ||
                !store.contains("Renamed") || !store.rows("Renamed").isEmpty() ||
                !QFile::exists(app.arguments().at(2)+"/LinkMedia/"+app.arguments().at(3)+".wav")) return 42;
            return 0;
        }
        const auto rows = store.rows("Offline test");
        if (metadataOnly) {
            QSqlQuery query(QSqlDatabase::database(QSqlDatabase::connectionNames().filter("playlists-").first()));
            if (!rows.isEmpty() || !query.exec("SELECT lyrics,cover FROM link_assets") || !query.next())
                return 40;
            if (readAsset(app.arguments().at(2),query.value(0).toString(),"lyrics")!="[00:00.00]First line" ||
                readAsset(app.arguments().at(2),query.value(1).toString(),"cover").isEmpty()) return 41;
            return 0;
        }
        const bool linked = app.arguments().contains("--link");
        if (linked && (store.rename("Offline test","Changed") ||
                       store.removeTrack("Offline test",0) || store.remove("Offline test"))) return 27;
        if (rows.size()!=((demand || tags) ? 1 : studio ? 2 : linked ? 3 : 1)) return 12;
        if (linked && !studio && !demand && !tags && (rows.first().toMap().value("url")!=rows.last().toMap().value("url") ||
            rows.at(1).toMap().value("url")==rows.first().toMap().value("url"))) return 20;
        const auto url = rows.first().toMap().value("url").toUrl();
        if (tags) {
            const auto fields=store.linkSummary(url);
            if (fields.value("artist")!="İşıq" || fields.value("album")!="New album" ||
                fields.value("revision").toInt()!=2) return 54;
        }
        if (describe(url.toLocalFile()).hash != app.arguments().at(3)) return 13;
        if (assets) {
            const auto assetsForTrack = store.assetReferences(url);
            const auto lyrics=readAsset(app.arguments().at(2),assetsForTrack.value("lyrics").toString(),"lyrics");
            const auto cover=readAsset(app.arguments().at(2),assetsForTrack.value("cover").toString(),"cover");
            if (deny ? (!lyrics.isEmpty() || !cover.isEmpty()) :
                (lyrics!="[00:00.00]First line" || QImage::fromData(cover).size()!=QSize(32,24))) return 37;
        }
        QAudioBufferOutput tap;
        QMediaPlayer player;
        player.setAudioBufferOutput(&tap);
        QObject::connect(&tap,&QAudioBufferOutput::audioBufferReceived,&app,[&](const QAudioBuffer &buffer) {
            if (!buffer.isValid()) return;
            for (int i=0;i<buffer.sampleCount();++i)
                if (std::abs(buffer.format().normalizedSampleValue(buffer.constData<char>() +
                        i*buffer.format().bytesPerSample())) > 0.02f) {
                    app.exit(0);
                    return;
                }
        });
        player.setSource(url);
        player.play();
        QTimer::singleShot(5000,&app,[&]{app.exit(14);});
        return app.exec();
    }
    QTemporaryDir temp;
    Identity identity;
    if (!temp.isValid() || !identity.open(temp.path())) return 1;
    const bool linked = app.arguments().contains("--link");
    const bool client = app.arguments().value(1).toUShort() > 0;
    const bool reconnect = app.arguments().contains("--reconnect");
    int approvals = 0, acks = 0, chunks=0;
    bool interrupted=false;
    QElapsedTimer latency;
    latency.start();
    qint64 transferred = 0, detailBytes = 0;
    PlaylistStore owner;
    QProcess other;
    LinkSession session(identity);
    QObject::connect(&session, &LinkSession::compare, &app, [&](const QString &both) {
        if (both.size() != 129) return app.exit(2);
        if (client) {
            if (!both.startsWith(identity.pin()) || !both.endsWith(app.arguments().at(2))) return app.exit(3);
        } else if (!both.endsWith(identity.pin())) return app.exit(4);
        session.confirm();
    });
    LinkExchange exchange(session, temp.path());
    if (!exchange.open()) return 15;
    exchange.allowReceiving(!client || duplex);
    if (edits && !client && (!owner.open(temp.filePath("playlists.sqlite"),{},{},{}) ||
        !owner.store("Offline test",{QUrl::fromLocalFile(temp.filePath("personal.wav"))},false,
                     [](const QUrl &){return QStringLiteral("Personal");}))) return 43;
    auto complete = [&](const QString &path) {
        auto db=QSqlDatabase::database("studio-fixture",false);
        if (!db.isValid()) {
            db=QSqlDatabase::addDatabase("QSQLITE","studio-fixture");
            db.setDatabaseName(temp.filePath("library.sqlite"));
            if (!db.open()) return false;
        }
        if (!db.transaction()) return false;
        QSqlQuery q(db);
        const auto url=QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded);
        q.prepare("INSERT INTO tracks VALUES(?,?)");
        q.addBindValue(url);
        q.addBindValue("Published recording");
        if (!q.exec()) return false;
        q.prepare("INSERT INTO resonance_playlist(url) VALUES(?)");
        q.addBindValue(url);
        return q.exec() && db.commit();
    };
    const bool playback=!client && app.arguments().contains("--playback");
    std::unique_ptr<QAudioBufferOutput> tap;
    std::unique_ptr<QMediaPlayer> player;
    QElapsedTimer transfer;
    std::clock_t cpu=0;
    int buffers=0;
    qint64 previous=0, largestGap=0, transferMs=-1;
    if (playback) {
        QFile background(temp.filePath("playing.wav"));
        if (!background.open(QIODevice::WriteOnly)) return 60;
        writeTone(background);
        background.close();
        tap=std::make_unique<QAudioBufferOutput>();
        player=std::make_unique<QMediaPlayer>();
        player->setAudioBufferOutput(tap.get());
        player->setSource(QUrl::fromLocalFile(background.fileName()));
        QObject::connect(tap.get(),&QAudioBufferOutput::audioBufferReceived,&app,[&](const QAudioBuffer &buffer) {
            if (!buffer.isValid()) return;
            if (++buffers==1) {
                transfer.start();
                cpu=std::clock();
                exchange.approve(true);
            } else {
                const auto elapsed=transfer.elapsed();
                largestGap=qMax(largestGap,elapsed-previous);
                previous=elapsed;
            }
        });
    }
    QString expected;
    QObject::connect(&exchange,&LinkExchange::offer,&app,[&](const QJsonObject &manifest) {
        if (refuse) return exchange.cancel();
        if (unauthorized) {
            if (!session.send({{"type","get"},{"collection",manifest.value("collection")},
                               {"hash",QString(64,'0')},{"offset",0}})) app.exit(49);
            return;
        }
        if (++approvals != 1) return app.exit(21);
        expected = manifest.value("entries").toArray().first().toObject().value("hash").toString();
        if (tags) exchange.acceptFields(false,false,true);
        if (assets) exchange.acceptFields(!deny,!deny);
        if (playback) return player->play();
        if (demand) exchange.approveDemand();
        else exchange.approve(!metadataOnly);
    });
    int commits = 0;
    auto finishDuplex=[&] {
        if (!acks || !commits) return;
        const auto rows=owner.rows(client ? "Receiver mix" : "Sender mix");
        if (acks!=1 || commits!=1 || approvals!=1 || rows.size()!=1 || transferred!=640088 ||
            describe(rows.first().toMap().value("url").toUrl().toLocalFile()).hash!=expected)
            return app.exit(63);
        if (client) QTimer::singleShot(100,&app,[&]{app.exit(0);});
    };
    int maxQueued=0,queued=0;
    QObject::connect(&exchange,&LinkExchange::queueChanged,&app,[&](const QStringList &titles) {
        queued=int(titles.size());
        maxQueued=qMax(maxQueued,queued);
    });
    QObject::connect(&exchange,&LinkExchange::committed,&app,[&] {
        if (playback) {
            if (!transfer.isValid() || player->playbackState()!=QMediaPlayer::PlayingState) return app.exit(61);
            transferMs=transfer.elapsed();
            qInfo() << "Cumulative audio bytes" << transferred << "delivery ms" << transferMs
                    << "receiver CPU ms" << 1000.*(std::clock()-cpu)/CLOCKS_PER_SEC
                    << "decoded buffers" << buffers << "largest callback gap ms" << largestGap;
        }
        if (duplex) {
            ++commits;
            return finishDuplex();
        }
        if (quota && ++commits==1) exchange.setBudget(1);
        if (queued || (metadataOnly && maxQueued) || (!metadataOnly && !demand && !maxQueued)) return app.exit(59);
        if (metadataOnly) {
            const auto copies=exchange.links();
            if (copies.size()!=1 || !copies.first().toMap().value("copy").toBool() ||
                copies.first().toMap().value("preview")!="Generated tone") return app.exit(58);
        }
        if (edits) {
            const auto links=exchange.links();
            if (links.size()!=1) return app.exit(44);
            const auto state=links.first().toMap();
            const int revision=state.value("revision").toInt();
            const auto rows=owner.rows(revision<3 ? "Offline test (2)" : "Renamed");
            if (revision!=++commits || state.value("deleted").toBool()!=(revision==6) ||
                rows.size()!=(revision==1 ? 1 : revision<=3 ? 3 : revision==4 ? 2 : 0) ||
                (revision==3 && rows.first().toMap().value("title")!="other.wav")) return app.exit(45);
        }
        if (!demand || ++commits!=1) return;
        const auto state = exchange.links();
        if (state.isEmpty() || state.first().toMap().value("missing").toInt()!=1 || transferred)
            return app.exit(33);
        if (!exchange.manage(state.first().toMap().value("collection").toString(),"download"))
            return app.exit(34);
    });
    QObject::connect(&exchange,&LinkExchange::failure,&app,[&](const QString &error) {
        if (quota && !retried) {
            retried=true;
            if (client && error=="Transfer declined") return;
            if (!client && error=="Insufficient space or unsafe destination") {
                const auto links=exchange.links();
                if (links.size()!=1 || links.first().toMap().value("revision").toInt()!=1 ||
                    transferred!=320044) return app.exit(70);
                exchange.setBudget(1000000);
                if (!exchange.manage(links.first().toMap().value("collection").toString(),"retry"))
                    return app.exit(71);
                return;
            }
        }
        if ((refuse || unauthorized) && client && !transferred &&
            error==(refuse ? "Transfer declined" : "Media access denied")) return app.exit(0);
        if (unauthorized && !client && error=="Transfer declined") return;
        qWarning() << error;
        app.exit(16);
    });
    QObject::connect(&exchange,&LinkExchange::progress,&app,[&](qint64 offset,qint64 total) {
        if (!client && interrupt) {
            ++chunks;
            if (transferred && offset<total) {
                if (interrupted || offset!=262144) return app.exit(50);
                interrupted=true;
            }
        }
        if (offset == total) transferred += total;
    });
    QObject::connect(&session,&LinkSession::binary,&app,[&](const QByteArray &) {
        if (!client && interrupted && chunks==3) {
            const auto number=session.port();
            session.stop();
            if (!session.listen(QHostAddress::LocalHost,number,false)) app.exit(53);
        }
    });
    QObject::connect(&session,&LinkSession::disconnected,&app,[&] {
        if (client && interrupt && acks==1)
            QTimer::singleShot(1400,&app,[&] {
                session.dial(QHostAddress::LocalHost,QHostAddress::LocalHost,
                             app.arguments().at(1).toUShort(),false);
            });
    });
    auto writeTags=[&](const QString &album) {
        const auto name=QStringLiteral("summary-fixture");
        auto db=QSqlDatabase::database(name,false);
        if (!db.isValid()) {
            db=QSqlDatabase::addDatabase("QSQLITE",name);
            db.setDatabaseName(temp.filePath("library.sqlite"));
            if (!db.open()) return false;
        }
        QSqlQuery q(db);
        q.prepare("INSERT OR REPLACE INTO track_metadata(url,size,modified,title,artist,album) VALUES(?,320044,0,?,?,?)");
        q.addBindValue(QUrl::fromLocalFile(temp.filePath("tone.wav")).toString(QUrl::FullyEncoded));
        q.addBindValue("Generated tone");
        q.addBindValue("İşıq");
        q.addBindValue(album);
        return q.exec();
    };
    QObject::connect(&exchange,&LinkExchange::acknowledged,&app,[&] {
        if (demand) {
            if (++acks == 1) {
                if (transferred) app.exit(35);
                return;
            }
            return app.exit(transferred == 320044 ? 0 : 36);
        }
        if (duplex) {
            ++acks;
            return finishDuplex();
        }
        if (tags) {
            if (++acks==2) return app.exit(transferred==320044 ? 0 : 55);
            if (!writeTags("New album")) return app.exit(56);
            exchange.refresh();
            return;
        }
        if (linked && ++acks == 1) {
            const auto links = exchange.links();
            if (links.size()!=1) return app.exit(28);
            const auto key = links.first().toMap().value("collection").toString();
            if (!exchange.manage(key,"pause") || !exchange.links().first().toMap().value("paused").toBool())
                return app.exit(29);
            if (reconnect) session.stop();
            const auto a = temp.filePath("tone.wav");
            const auto b = temp.filePath("other.wav");
            if (!QFile::copy(a,b)) return app.exit(22);
            QFile changed(b);
            if (!changed.open(QIODevice::ReadWrite) || !changed.seek(128) || changed.write("x")!=1)
                return app.exit(23);
            changed.close();
            if (studio) {
                if (!complete(b)) return app.exit(31);
            } else if (!owner.append("Offline test",{QUrl::fromLocalFile(b),QUrl::fromLocalFile(a)},
                              [](const QUrl &url){return url.fileName();})) return app.exit(24);
            exchange.refresh();
            if (!exchange.manage(key,"resume")) return app.exit(30);
            if (reconnect) QTimer::singleShot(1300,&app,[&] {
                session.dial(QHostAddress::LocalHost,QHostAddress::LocalHost,
                             app.arguments().at(1).toUShort(),false);
            });
            return;
        }
        if (edits && acks<6) {
            if ((acks==2 && (!owner.rename("Offline test","Renamed") || !owner.moveTrack("Renamed",1,0))) ||
                (acks==3 && !owner.removeTrack("Renamed",2)) ||
                (acks==4 && !owner.store("Renamed",{},true,[](const QUrl &){return QString();})) ||
                (acks==5 && !owner.remove("Renamed"))) return app.exit(46);
            exchange.refresh();
            return;
        }
        app.exit(transferred == (metadataOnly ? 0 : linked ? 640088 : 320044) + detailBytes ? 0 : 25);
    });
    QObject::connect(&exchange,&LinkExchange::preview,&app,[&](const QVariantMap &review) {
        if (!client || linked || review.value("count").toInt()!=1 || review.value("bytes").toLongLong()<320044 ||
            review.value("peer")!=session.peer() || review.value("name")!="Offline test" ||
            exchange.sendCopy("stale")) return app.exit(47);
        QTimer::singleShot(0,&app,[&,review] {
            if (!exchange.sendCopy(review.value("collection").toString())) app.exit(48);
        });
    });
    QObject::connect(&session, &LinkSession::connected, &app, [&] {
        if (!identity.trusted(session.peer(), session.peerPin())) return app.exit(5);
        if ((!client && !duplex) || acks) return;
        const auto source = temp.filePath("tone.wav");
        QFile file(source);
        if (!file.open(QIODevice::WriteOnly)) return app.exit(17);
        writeTone(file);
        if (duplex && !client && (!file.seek(128) || file.write("b")!=1)) return app.exit(64);
        file.close();
        if (duplex) {
            const auto name=client ? "Sender mix" : "Receiver mix";
            if (!owner.open(temp.filePath("playlists.sqlite"),{},{},{}) ||
                !owner.store(name,{QUrl::fromLocalFile(source)},false,
                             [](const QUrl &url){return url.fileName();})) return app.exit(65);
            exchange.publishPlaylist(name,true);
            return;
        }
        if (linked) {
            if (studio) {
                if (!complete(source)) return app.exit(32);
                exchange.publishStudio("Offline test",true);
                return;
            }
            if (!owner.open(temp.filePath("playlists.sqlite"),{},{},{}) ||
                !owner.store("Offline test",{QUrl::fromLocalFile(source)},false,
                    [](const QUrl &url){return url.fileName();})) return app.exit(26);
            if (tags) {
                if (!writeTags("Old album")) return app.exit(57);
                exchange.offerFields(false,false,true);
            }
            exchange.publishPlaylist("Offline test", true);
            return;
        }
        if (assets) {
            QImage image(32,24,QImage::Format_RGB32);
            image.fill(Qt::green);
            QFile lyrics(temp.filePath("tone.lrc"));
            if (!image.save(source+".cover.jpg") || !lyrics.open(QIODevice::WriteOnly) ||
                lyrics.write("[00:00.00]First line")!=20) return app.exit(38);
            lyrics.close();
            if (!deny) {
                const auto url = QUrl::fromLocalFile(source);
                detailBytes = publicAsset(url,"lyrics").size()+publicAsset(url,"cover").size();
                if (detailBytes<=20) return app.exit(39);
            }
            exchange.offerFields(true,true);
        }
        exchange.share("Offline test", {QVariantMap{{"url",QUrl::fromLocalFile(source)},{"title","Generated tone"}}}, true);
        // Replace the source between preview and the first remote read.
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return app.exit(19);
        file.write("private replacement");
        file.close();
    });
    QObject::connect(&session, &LinkSession::failure, &app, [&](const QString &reason) {
        qWarning() << reason;
        app.exit(7);
    });
    QTimer::singleShot(12000, &app, [&] { app.exit(8); });
    const auto netns=qEnvironmentVariableIntValue("LINK_TEST_NAMESPACE");
    const bool v6=qEnvironmentVariable("LINK_TEST_PROTOCOL")=="ipv6";
    const QHostAddress listener(netns ? (v6 ? "fd00:42::1" : "192.168.42.1") : "127.0.0.1");
    Discovery discovery;
    bool found=false;
    if (client && netns) {
        const QHostAddress local(v6 ? "fd00:42::2" : "192.168.42.2");
        discovery.changed=[&,local](const QVariantList &peers) {
            if (found || peers.isEmpty()) return;
            const auto hint=peers.first().toMap();
            if (peers.size()!=1 || hint.value("name")!="Test listener" ||
                hint.value("address")!=listener.toString() ||
                hint.value("port").toUInt()!=app.arguments().at(1).toUInt()) return app.exit(67);
            found=true;
            qInfo() << "Discovered listener on isolated" << (v6 ? "IPv6" : "IPv4") << "LAN";
            session.dial(local,listener,hint.value("port").toUInt(),true);
        };
        if (!discovery.start(local,"Test publisher",0,false,true)) return 68;
    } else if (client) {
        session.dial(listener,listener,app.arguments().at(1).toUShort(),true);
    } else {
        if (!session.listen(listener,0,true)) return 9;
        if (netns && !discovery.start(listener,"Test listener",session.port(),true,false)) return 69;
        other.setProcessChannelMode(QProcess::ForwardedChannels);
        QObject::connect(&other, &QProcess::finished, &app, [&](int code) { app.exit(code); });
        QStringList options{QString::number(session.port()), identity.pin(),linked ? "--link" : "--copy", reconnect ? "--reconnect" : "--stay",studio ? "--studio" : "--player", demand ? "--demand" : "--normal",
                assets ? "--assets" : "--basic", deny ? "--deny" : "--allow", metadataOnly ? "--metadata" : "--audio", edits ? "--edits" : "--normal",
                interrupt ? "--interrupt" : "--normal", refuse ? "--refuse" : "--normal",
                unauthorized ? "--unauthorized" : "--normal",tags ? "--tags" : "--normal",duplex ? "--duplex" : "--normal",quota ? "--quota" : "--normal"};
        if (netns)
            other.start("nsenter",QStringList{"-t",QString::number(netns),"-n",app.applicationFilePath()}+options);
        else other.start(app.applicationFilePath(),options);
    }
    const int result = app.exec();
    discovery.changed={};
    discovery.stop();
    if (quota && !retried) return 72;
    if (result || client) return result;
    session.stop();
    if (duplex) return commits==1 && acks==1 ? 0 : 66;
    if (refuse || unauthorized) {
        if (!owner.open(temp.filePath("playlists.sqlite"),{},{},{}) || owner.contains("Offline test") ||
            transferred || !QDir(temp.filePath("LinkMedia")).entryList(QDir::Files).isEmpty()) return 51;
        return 0;
    }
    if (playback) {
        if (!buffers || transferMs<0 || transferred!=640088) return 62;
        player->stop();
    }
    if (interrupt && (!interrupted || chunks!=4)) return 52;
    qInfo() << "Media bytes" << transferred << "pair to sender exit ms" << latency.elapsed();
    if (expected.isEmpty()) return 18;
    return QProcess::execute(app.applicationFilePath(), {"--offline", temp.path(), expected, linked ? "--link" : "--copy",studio ? "--studio" : "--player", demand ? "--demand" : "--normal",
                assets ? "--assets" : "--basic", deny ? "--deny" : "--allow", metadataOnly ? "--metadata" : "--audio", edits ? "--edits" : "--normal",tags ? "--tags" : "--normal"});
}
