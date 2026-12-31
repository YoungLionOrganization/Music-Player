#pragma once
#include <QElapsedTimer>
#include <QNetworkInterface>
#include <QTimer>
#include <QUdpSocket>
#include <QVariantMap>
#include <functional>
#ifdef Q_OS_ANDROID
#include <QJniObject>
#endif

namespace younglion::link {
// Discovery records are hints for the manual endpoint selector, never trust.
class Discovery final {
public:
    Discovery();
    ~Discovery() { stop(); }
    bool start(const QHostAddress &address,const QString &label,quint16 port,bool visible,bool discover);
    void stop();
    bool active() const { return socket.state() == QAbstractSocket::BoundState || broadcastSocket.state() == QAbstractSocket::BoundState; }
    bool scanning() const { return scan; }
    std::function<void(const QVariantList &)> changed;
    static QByteArray question();
    static bool asks(const QByteArray &packet);
    static bool lanInterfaceNameAllowed(const QString &name);
    static bool lanInterface(const QNetworkInterface &nic);
    static QHostAddress normalizeSender(const QHostAddress &sender,const QHostAddress &local);
    static QByteArray announcement(const QByteArray &instance,const QString &name,
                                   const QHostAddress &address,quint16 port,quint32 ttl);
    static QVariantMap parse(const QByteArray &packet,const QHostAddress &from);
private:
    void advertise(quint32 ttl);
    void dispatch(const QByteArray &packet);
    void readFrom(QUdpSocket &udp,quint16 expectedPort,bool replyUnicast);
    void emitVisible();
    void expire();
    void closeSocket();
#ifdef Q_OS_ANDROID
    QJniObject multicastLock;
#endif
    QUdpSocket socket, broadcastSocket;
    QTimer ticker;
    QElapsedTimer elapsed, lastReply, lastBroadcastReply;
    QNetworkInterface network;
    QHostAddress local, group, broadcastAddress;
    QString name;
    QByteArray instance;
    quint16 number = 0;
    bool publish = false, scan = false;
    int retries = 0;
    QHash<QString,QVariantMap> records;
    QVariantList lastEmitted;
};
}
