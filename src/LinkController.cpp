#include "LinkController.h"
#include "LinkExchange.h"
#include "LinkDiscovery.h"
#include "Player.h"
#include <QNetworkInterface>
#include <QStandardPaths>
#include <QGuiApplication>
#include <QStorageInfo>
#include <QRandomGenerator>
#include <QDirIterator>
#include <algorithm>
#ifdef Q_OS_ANDROID
#include <QJniObject>
#endif

namespace younglion::link {
class Worker final : public QObject {
    Q_OBJECT
public:
    Worker() : session(identity), exchange(session, QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
    {
        discovery.changed = [this](const QVariantList &peers) {
            if (peers==view.value("nearby").toList()) return;
            view["nearby"]=peers;
            emit updated(view);
        };
        watch.setInterval(3000);
        connect(&watch,&QTimer::timeout,this,[this] {
            if (!local.isNull() && LinkSession::onLink(local,local)) {
                const bool nowScanning = discovery.active() && discovery.scanning();
                if (view.value("scanning").toBool() != nowScanning) {
                    view["scanning"] = nowScanning;
                    emit updated(view);
                }
                return;
            }
            outbound=false;
            retry.stop();
            discovery.stop();
            session.stop();
            watch.stop();
            view.remove("visible");
            view.remove("scanning");
            view.remove("listening");
            view.remove("local");
            addresses();
            status(tr("Network changed. Select a trusted interface."));
        });
        retry.setSingleShot(true);
        connect(&retry,&QTimer::timeout,this,[this] { connectSaved(); });
        connect(&session,&LinkSession::compare,this,[this](const QString &pins) {
            view["compare"] = pins;
            status(tr("Compare both fingerprints on both devices"));
        });
        connect(&session,&LinkSession::connected,this,[this] {
            retry.stop();
            retryDelay=3000;
            discovery.stop();
            view.remove("visible");
            view.remove("scanning");
            QSettings settings;
            settings.setValue("link/address",local.toString());
            settings.setValue("link/remote",outbound ? peer.toString() : QString());
            settings.setValue("link/port",number);
            view["local"] = local.toString();
            view["port"] = number;
            view["listening"] = session.isListening();
            view["links"] = exchange.links();
            view.remove("compare");
            view["peer"] = session.peer();
            view["peers"] = identity.peers();
            status(tr("Connected"));
        });
        connect(&session,&LinkSession::disconnected,this,[this] {
            clearSession();
            view["listening"] = session.isListening();
            if (running && outbound) {
                const int jitter=QRandomGenerator::global()->bounded(retryDelay/4);
                retry.start(retryDelay-jitter);
                retryDelay=qMin(60000,retryDelay*2);
            }
            status(tr("Disconnected"));
        });
        connect(&session,&LinkSession::failure,this,&Worker::status);
        connect(&exchange,&LinkExchange::failure,this,[this](const QString &message) {
            view.remove("offer");
            view.remove("review");
            view.remove("progress");
            status(message);
        });
        connect(&exchange,&LinkExchange::preview,this,[this](const QVariantMap &review) {
            view["review"]=review;
            status(tr("Review copy"));
        });
        connect(&exchange,&LinkExchange::offer,this,[this](const QJsonObject &offer) {
            if (!receiving) { exchange.cancel(); return; }
            view["offer"] = offer.toVariantMap();
            status(tr("Incoming collection"));
        });
        connect(&exchange,&LinkExchange::queueChanged,this,[this](const QStringList &pending) {
            view["queued"]=pending;
            view.remove("progress");
            emit updated(view);
        });
        connect(&exchange,&LinkExchange::progress,this,[this](qint64 bytes,qint64 total) {
            if (bytes<total && progress.isValid() && progress.elapsed()<150) return;
            progress.start();
            view["progress"] = double(bytes)/double(total);
            status(tr("Transferring audio"));
        });
        connect(&exchange,&LinkExchange::committed,this,[this](const QString &name,const QString &former) {
            view["links"] = exchange.links();
            updateStorage();
            emit imported(name,former);
            view.remove("progress");
            status(tr("Saved locally"));
        });
        connect(&exchange,&LinkExchange::acknowledged,this,[this] {
            view.remove("progress");
            view["links"] = exchange.links();
            status(tr("Receiver confirmed"));
        });
    }

    void perform(const QString &action,const QVariantMap &args)
    {
        if (QThread::currentThread()->isInterruptionRequested()) return;
        if (action=="on") {
            if (running) return;
            const auto root = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
            QString keys = root;
#ifdef Q_OS_ANDROID
            const QJniObject context = QNativeInterface::QAndroidApplication::context();
            const auto privateFiles = context.callObjectMethod("getNoBackupFilesDir","()Ljava/io/File;");
            keys = privateFiles.callObjectMethod("getAbsolutePath","()Ljava/lang/String;").toString();
#endif
            if (!ready) ready = !keys.isEmpty() && identity.open(keys+"/LinkKeys") && exchange.open();
            if (!ready || !QSslSocket::supportsSsl()) return status(tr("Protected identity or TLS unavailable"));
            running = true;
            view["id"] = identity.id;
            updateStorage();
            setLimit(QSettings().value("link/limitMiB",1024).toInt());
            view["peers"] = identity.peers();
            addresses();
            receiving = QSettings().value("link/receive",false).toBool();
            exchange.allowReceiving(receiving);
            view["receive"] = receiving;
            view["links"] = exchange.links();
            QSettings settings;
            deviceName = normalizedDeviceName(settings.value("link/deviceName").toString());
            view["deviceName"] = deviceName;
            const auto saved = settings.value("link/address").toString();
            const auto remote = settings.value("link/remote").toString();
            const int savedPort = settings.value("link/port",46238).toInt();
            const auto interfaces = view.value("interfaces").toStringList();
            if (!identity.peers().isEmpty() && !remote.isEmpty() && interfaces.contains(saved)) {
                perform("connect", {{"local",saved},{"peer",remote},{"port",savedPort > 0 ? savedPort : 46238}});
            } else if (!interfaces.isEmpty()) {
                startReady(saved, savedPort > 0 ? savedPort : 46238, deviceName, true, true);
            } else {
                status(tr("No local Wi-Fi or Ethernet network found. Connect to Wi-Fi and refresh."));
            }
            return;
        }
        if (!running) return;
        if (action=="storage") {
            updateStorage();
            emit updated(view);
        } else if (action=="limit") {
            setLimit(args.value("mib").toInt());
            QSettings().setValue("link/limitMiB",view.value("limitMiB"));
            emit updated(view);
        } else if (action=="interfaces") {
            addresses();
            emit updated(view);
        } else if (action=="setName") {
            deviceName = normalizedDeviceName(args.value("label").toString());
            QSettings().setValue("link/deviceName",deviceName);
            view["deviceName"] = deviceName;
            if (discovery.active() && !local.isNull() && session.isListening())
                discovery.start(local,deviceName,session.port(),view.value("visible").toBool(),discovery.scanning());
            emit updated(view);
        } else if (action=="ready") {
            if (session.authorized()) return;
            retry.stop();
            outbound = false;
            const bool visible = args.contains("visible") ? args.value("visible").toBool() : true;
            startReady(args.value("local").toString(),args.value("port").toInt(),args.value("label").toString(),visible,true);
        } else if (action=="receive") {
            receiving = args.value("allow").toBool();
            exchange.allowReceiving(receiving);
            view["receive"] = receiving;
            QSettings().setValue("link/receive",receiving);
            if (!receiving) {
                exchange.cancel();
                view.remove("review");
                view.remove("offer");
            }
            emit updated(view);
        } else if (action=="discover" || action=="visibility") {
            const bool visible = action=="visibility" ? args.value("visible").toBool() : view.value("visible").toBool();
            QHostAddress selected(args.value("local").toString());
            if (selected.isNull()) {
                addresses();
                const auto interfaces = view.value("interfaces").toStringList();
                if (!interfaces.isEmpty()) selected = QHostAddress(interfaces.first());
            }
            if (selected.isNull() || selected.isLoopback() || !LinkSession::onLink(selected,selected))
                return status(tr("Choose a trusted network first"));
            if ((session.isListening() || session.authorized()) && local!=selected)
                return status(tr("Disconnect before changing interfaces"));
            if (visible && !session.isListening()) {
                const quint16 targetPort = number ? number : 46238;
                if (!session.listen(selected,targetPort,true) && !session.listen(selected,0,true))
                    return status(tr("Could not listen on this interface"));
                local = selected;
                number = session.port();
                view["local"] = local.toString();
                view["port"] = number;
                view["listening"] = true;
            }
            local = selected;
            watch.start();
            const auto supplied = args.value("label").toString().trimmed();
            if (!supplied.isEmpty()) {
                deviceName = normalizedDeviceName(supplied);
                QSettings().setValue("link/deviceName",deviceName);
                view["deviceName"] = deviceName;
            }
            const bool wantScan = action=="discover" || discovery.scanning();
            const bool ok = discovery.start(local,deviceName,session.port(),visible,wantScan);
            view["visible"] = visible && ok;
            view["scanning"] = wantScan && ok;
            status(ok ? tr("Discovery settings updated") : tr("Multicast unavailable. Enter the IP address instead."));
        } else if (action=="listen" || action=="connect") {
            discovery.stop();
            view.remove("visible");
            view.remove("scanning");
            watch.start();
            retry.stop();
            outbound = false;
            session.stop();
            local = QHostAddress(args.value("local").toString());
            peer = QHostAddress(args.value("peer").toString());
            const int requested = args.value("port").toInt();
            if (requested<1 || requested>65535 || !view.value("interfaces").toStringList().contains(local.toString()))
                return status(tr("Select an interface and a valid port"));
            number = quint16(requested);
            const bool pairing = args.value("pair").toBool();
            if (action=="listen") {
                if (!session.listen(local,number,pairing)) {
                    view["listening"] = false;
                    return status(tr("Could not listen on this interface"));
                }
                view["local"] = local.toString();
                view["port"] = number;
                view["listening"] = true;
                status(tr("Listening on %1 port %2").arg(local.toString()).arg(number));
            } else {
                view["local"] = local.toString();
                view["port"] = number;
                view["listening"] = false;
                status(tr("Connecting"));
                session.dial(local,peer,number,pairing);
                outbound = true;
            }
        } else if (action=="confirm" && view.value("compare")==args.value("pins")) {
            session.confirm();
        } else if (action=="manage") {
            if (!exchange.manage(args.value("id").toString(),args.value("operation").toString()))
                return status(tr("Could not change this link"));
            view["links"] = exchange.links();
            if (args.value("operation")=="unlink") emit imported({},{});
            status(tr("Link updated"));
        } else if (action=="disconnect") {
            QSettings().remove("link/address");
            QSettings().remove("link/remote");
            discovery.stop();
            watch.stop();
            view.remove("visible");
            view.remove("scanning");
            view.remove("listening");
            view.remove("local");
            outbound = false;
            retry.stop();
            session.stop();
        } else if (action=="forget") {
            const auto id = args.value("id").toString();
            if (session.peer()==id) {
                outbound = false;
                retry.stop();
                session.stop();
            }
            if (!exchange.revoke(id) || !identity.forget(id)) return status(tr("Could not forget peer"));
            view["peers"] = identity.peers();
            view["links"] = exchange.links();
            emit imported({},{});
            status(tr("Peer forgotten"));
        } else if (action=="refresh") {
            exchange.refresh();
        } else if (action=="cancel") {
            exchange.cancel();
            view.remove("review");
            view.remove("offer");
            view.remove("progress");
            status(tr("Cancelled"));
        } else if (session.authorized() && args.value("peer").toString()==session.peer()) {
            const auto name = args.value("name").toString();
            const bool audio = args.value("audio").toBool();
            if (action=="approve" && receiving &&
                args.value("id")==view.value("offer").toMap().value("collection")) {
                view.remove("offer");
                exchange.acceptFields(args.value("cover").toBool(),args.value("lyrics").toBool(),
                                     args.value("summary").toBool());
                status(tr("Receiving"));
                if (args.value("demand").toBool()) exchange.approveDemand();
                else exchange.approve(audio);
            } else if (action=="link") {
                exchange.offerFields(args.value("cover").toBool(),args.value("lyrics").toBool(),
                                     args.value("summary").toBool());
                status(tr("Publishing playlist"));
                if (args.value("studio").toBool()) exchange.publishStudio(name,audio);
                else exchange.publishPlaylist(name,audio);
            } else if (action=="sendCopy") {
                if (exchange.sendCopy(args.value("id").toString())) {
                    view.remove("review");
                    status(tr("Waiting for approval"));
                }
            } else if (action=="copy") {
                exchange.offerFields(args.value("cover").toBool(),args.value("lyrics").toBool(),
                                     args.value("summary").toBool());
                status(tr("Preparing copy"));
                exchange.share(name,args.value("tracks").toList(),audio);
            }
        }
    }
signals:
    void updated(const QVariantMap &state);
    void imported(const QString &name,const QString &former);
private:
    void updateStorage()
    {
        const auto root=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        qint64 used=0;
        for (auto folder : {"/LinkMedia","/LinkAssets"}) {
            QDirIterator files(root+folder,QDir::Files|QDir::NoSymLinks);
            while (files.hasNext()) {
                if (QThread::currentThread()->isInterruptionRequested()) return;
                used+=files.nextFileInfo().size();
            }
        }
        view["usedBytes"]=used;
        view["freeBytes"]=QStorageInfo(root).bytesAvailable();
    }
    void setLimit(int mib)
    {
        const int value=qBound(1,mib,1024);
        view["limitMiB"]=value;
        exchange.setBudget(qint64(value)*1024*1024);
    }
    static QString normalizedDeviceName(const QString &raw)
    {
        QString clean = raw.trimmed();
        clean.remove(QLatin1Char('<'));
        clean.remove(QLatin1Char('>'));
        clean = clean.left(48).trimmed();
        return clean.isEmpty() ? QStringLiteral("Music Player") : clean;
    }
    static int addressPriority(const QHostAddress &addr)
    {
        if (addr.protocol() == QAbstractSocket::IPv4Protocol) {
            const quint32 ip = addr.toIPv4Address();
            const bool rfc1918 = ((ip & 0xff000000u) == 0x0a000000u) ||
                                 ((ip & 0xfff00000u) == 0xac100000u) ||
                                 ((ip & 0xffff0000u) == 0xc0a80000u);
            if (rfc1918) return 0;
            return addr.isLinkLocal() ? 2 : 1;
        }
        if (addr.protocol() == QAbstractSocket::IPv6Protocol)
            return addr.isLinkLocal() ? 4 : 3;
        return 5;
    }
    void startReady(const QString &preferredInterface, int requestedPort, const QString &label, bool visible, bool scan)
    {
        addresses();
        const auto interfaces = view.value("interfaces").toStringList();
        if (interfaces.isEmpty()) {
            discovery.stop();
            session.stop();
            watch.stop();
            view.remove("visible");
            view.remove("scanning");
            view.remove("listening");
            view.remove("local");
            status(tr("No local Wi-Fi or Ethernet network found. Connect to Wi-Fi and refresh."));
            return;
        }
        const QString saved = QSettings().value("link/address").toString();
        const QString selected = interfaces.contains(preferredInterface) ? preferredInterface
                               : interfaces.contains(saved) ? saved : interfaces.first();
        const QHostAddress chosen(selected);
        const quint16 targetPort = (requestedPort >= 1 && requestedPort <= 65535) ? quint16(requestedPort) : quint16(46238);
        const bool needListen = !session.isListening() || local != chosen ||
                                (requestedPort >= 1 && requestedPort <= 65535 && number != targetPort);
        if (needListen) {
            session.stop();
            if (!session.listen(chosen, targetPort, true) && !session.listen(chosen, 0, true)) {
                view["listening"] = false;
                status(tr("Could not listen on this interface"));
                return;
            }
            local = chosen;
            number = session.port();
        }
        view["local"] = local.toString();
        view["port"] = number;
        view["listening"] = true;
        watch.start();
        if (!label.trimmed().isEmpty()) {
            deviceName = normalizedDeviceName(label);
            QSettings().setValue("link/deviceName", deviceName);
            view["deviceName"] = deviceName;
        }
        const bool ok = discovery.start(local, deviceName, number, visible, scan);
        view["visible"] = visible && ok;
        view["scanning"] = scan && ok;
        if (ok && scan)
            status(tr("Ready on %1 — searching for nearby devices").arg(local.toString()));
        else if (ok)
            status(tr("Listening on %1 port %2").arg(local.toString()).arg(number));
        else
            status(tr("Listening on %1 port %2 (enter IP manually if discovery is blocked)").arg(local.toString()).arg(number));
    }
    void addresses()
    {
        QList<QHostAddress> candidates;
        for (const auto &address : QNetworkInterface::allAddresses())
            if (!address.isLoopback() && LinkSession::onLink(address,address)) candidates.append(address);
        std::sort(candidates.begin(), candidates.end(), [](const QHostAddress &a, const QHostAddress &b) {
            const int pa = addressPriority(a), pb = addressPriority(b);
            return pa != pb ? pa < pb : a.toString() < b.toString();
        });
        QStringList choices;
        choices.reserve(candidates.size());
        for (const auto &address : std::as_const(candidates)) {
            const QString text = address.toString();
            if (!choices.contains(text)) choices.append(text);
        }
        view["interfaces"] = choices;
    }
    void clearSession()
    {
        for (auto key : {"peer","progress","compare","offer","review"}) view.remove(key);
    }
    void status(const QString &text)
    {
        view["status"] = text;
        emit updated(view);
    }
    void connectSaved()
    {
        if (!outbound || !running || session.authorized()) return;
        outbound = false;
        session.dial(local,peer,number,false);
        outbound = true;
    }
    Identity identity;
    LinkSession session;
    LinkExchange exchange;
    QTimer retry, watch;
    int retryDelay=3000;
    QElapsedTimer progress;
    QVariantMap view;
    QHostAddress local, peer;
    QString deviceName = QStringLiteral("Music Player");
    quint16 number = 0;
    bool ready = false, running = false, outbound = false, receiving = false;
    Discovery discovery;
};

LinkController::LinkController(Player &player) : host(player)
{
    auto *coalesce = new QTimer(this);
    coalesce->setSingleShot(true);
    coalesce->setInterval(350);
    connect(&host,&Player::playlistsChanged,this,[this,coalesce] {
        if (active) coalesce->start();
    });
    connect(&host,&Player::indexedSummaryChanged,this,[this,coalesce] {
        if (active) coalesce->start();
    });
    connect(&host,&Player::metadataIndexingChanged,this,[this,coalesce] {
        if (active && !host.metadataIndexing()) coalesce->start();
    });
    connect(coalesce,&QTimer::timeout,this,[this]{ command("refresh",{}); });
    connect(qGuiApp,&QGuiApplication::applicationStateChanged,this,[this](Qt::ApplicationState state) {
        if (state==Qt::ApplicationSuspended) {
            suspended=true;
            stop();
        } else if (state==Qt::ApplicationActive && suspended) {
            suspended=false;
            start();
        }
    });
    connect(&thread,&QThread::finished,this,[this] {
        stopping=false;
        if (active && !suspended) start();
    });
    if (QSettings().value("link/enabled",false).toBool()) setEnabled(true);
}

void LinkController::start()
{
    if (!active || suspended || stopping || thread.isRunning()) return;
    const auto epoch=++generation;
    auto *context = new QObject;
    context->moveToThread(&thread);
    connect(&thread,&QThread::finished,context,&QObject::deleteLater);
    connect(&thread,&QThread::started,context,[this,context,epoch] {
        auto *worker = new Worker;
        worker->setParent(context);
        connect(this,&LinkController::dispatch,worker,&Worker::perform);
        connect(worker,&Worker::updated,this,[this,epoch](const QVariantMap &state) {
            if (active && generation==epoch) { view = state; emit changed(); }
        });
        connect(worker,&Worker::imported,&host,&Player::linkImported);
        QMetaObject::invokeMethod(this,[this,epoch] { if (active && generation==epoch) emit dispatch("on",{}); });
    });
    thread.start(QThread::LowPriority);
}

void LinkController::stop()
{
    ++generation;
    view.clear();
    if (thread.isRunning()) {
        stopping=true;
        thread.requestInterruption();
        thread.quit();
    }
    emit changed();
}

LinkController::~LinkController()
{
    thread.requestInterruption();
    thread.quit();
    thread.wait();
}

void LinkController::setEnabled(bool enabled)
{
    if (active==enabled) return;
    active = enabled;
    QSettings().setValue("link/enabled",enabled);
    if (!active) return stop();
    start();
    emit changed();
}

void LinkController::command(const QString &action,const QVariantMap &args)
{
    if (active && !stopping && !suspended && action!="on" && action!="off") emit dispatch(action,args);
}
}
#include "LinkController.moc"
