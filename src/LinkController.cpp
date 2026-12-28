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
            if (local.isNull() || LinkSession::onLink(local,local)) return;
            outbound=false;
            retry.stop();
            discovery.stop();
            session.stop();
            watch.stop();
            view.remove("visible");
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
            QSettings settings;
            settings.setValue("link/address",local.toString());
            settings.setValue("link/remote",outbound ? peer.toString() : QString());
            settings.setValue("link/port",number);
            view["links"] = exchange.links();
            view.remove("compare");
            view["peer"] = session.peer();
            view["peers"] = identity.peers();
            status(tr("Connected"));
        });
        connect(&session,&LinkSession::disconnected,this,[this] {
            clearSession();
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
            status(tr("Select a local interface"));
            QSettings settings;
            const auto saved = settings.value("link/address").toString();
            const auto remote = settings.value("link/remote").toString();
            if (!identity.peers().isEmpty() && view.value("interfaces").toStringList().contains(saved))
                perform(remote.isEmpty() ? "listen" : "connect",
                        {{"local",saved},{"peer",remote},{"port",settings.value("link/port")}});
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
            const QHostAddress selected(args.value("local").toString());
            if (selected.isNull() || selected.isLoopback() || !LinkSession::onLink(selected,selected))
                return status(tr("Choose a trusted network first"));
            if ((session.isListening() || session.authorized()) && local!=selected)
                return status(tr("Disconnect before changing interfaces"));
            if (visible && !session.isListening()) return status(tr("Start listening before advertising"));
            local = selected;
            watch.start();
            const auto label = args.value("label").toString().trimmed().left(48);
            const bool ok = discovery.start(local,label.isEmpty() ? "Music Player" : label,
                                             session.port(),visible,action=="discover");
            view["visible"] = visible && ok;
            status(ok ? tr("Discovery settings updated") : tr("Multicast unavailable. Enter the IP address instead."));
        } else if (action=="listen" || action=="connect") {
            discovery.stop();
            view.remove("visible");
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
                if (!session.listen(local,number,pairing)) return status(tr("Could not listen on this interface"));
                status(tr("Listening on %1 port %2").arg(local.toString()).arg(number));
            } else {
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
            discovery.stop();
            watch.stop();
            view.remove("visible");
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
    void addresses()
    {
        QStringList choices;
        for (const auto &address : QNetworkInterface::allAddresses())
            if (!address.isLoopback() && LinkSession::onLink(address,address)) choices.append(address.toString());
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
