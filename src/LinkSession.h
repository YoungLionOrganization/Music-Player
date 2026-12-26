#pragma once
#include "LinkIdentity.h"
#include "LocalLinkFrame.h"
#include <QTcpServer>
#include <QSslSocket>
#include <QTimer>
#include <QElapsedTimer>

namespace younglion::link {
class LinkSession : public QTcpServer {
    Q_OBJECT
public:
    explicit LinkSession(Identity &identity);
    bool listen(const QHostAddress &local, quint16 port, bool pairing);
    quint16 port() const { return serverPort(); }
    void dial(const QHostAddress &local, const QHostAddress &remote, quint16 port, bool pairing);
    void confirm();
    void stop();
    bool send(QJsonObject packet);
    bool chunk(const QByteArray &data);
    QString peer() const { return remoteId; }
    QString peerPin() const { return remotePin; }
    bool authorized() const { return ready && self.trusted(remoteId, remotePin); }
    bool supports(const QString &capability) const { return capabilities.contains(capability); }
    static bool onLink(const QHostAddress &local, const QHostAddress &other);
signals:
    void compare(const QString &fingerprints);
    void connected();
    void disconnected();
    void failure(const QString &reason);
    void control(const QJsonObject &packet);
    void binary(const QByteArray &bytes);
private:
    void incomingConnection(qintptr descriptor) override;
    void setup(QSslSocket *socket, bool client);
    void receive();
    void process(const QJsonObject &packet);
    void acceptPeer();
    void fail(const QString &reason);
    void drop();
    bool writeControl(QJsonObject packet);
    Identity &self;
    QSslSocket *channel = nullptr;
    QHostAddress localAddress;
    QTimer deadline;
    QElapsedTimer lastAttempt;
    FrameReader reader;
    QString remoteId, remotePin;
    QStringList capabilities;
    int received = 0, sent = 0;
    bool enrollment = false, approved = false, accepted = false, ready = false;
};
}
