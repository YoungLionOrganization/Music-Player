#ifdef _WIN32
#include <winsock2.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif
#include "LinkSession.h"
#include <QJsonArray>
#include <QNetworkInterface>
#include <QNetworkProxy>
#include <QUuid>

namespace younglion::link {
LinkSession::LinkSession(Identity &identity) : self(identity)
{
    setProxy(QNetworkProxy::NoProxy);
    deadline.setSingleShot(true);
    connect(&deadline, &QTimer::timeout, this, [this]{ fail(tr("Connection timed out")); });
}

bool LinkSession::onLink(const QHostAddress &local, const QHostAddress &other)
{
    if (local.protocol() != other.protocol() || other.isMulticast() || other.isNull()) return false;
    if (local.isLoopback()) return other == local;
    if (other.isLoopback() || (!other.isPrivateUse() && !other.isLinkLocal())) return false;
    for (const auto &nic : QNetworkInterface::allInterfaces()) {
        if (!nic.flags().testFlag(QNetworkInterface::IsRunning) ||
            (nic.type() != QNetworkInterface::Ethernet && nic.type() != QNetworkInterface::Wifi)) continue;
        for (const auto &entry : nic.addressEntries()) {
            if (entry.ip() == local && entry.prefixLength() > 0 && other != entry.broadcast() &&
                other.isInSubnet(local, entry.prefixLength()) &&
                (!other.isLinkLocal() || other.scopeId() == local.scopeId())) return true;
        }
    }
    return false;
}

bool LinkSession::listen(const QHostAddress &local, quint16 number, bool pairing)
{
    stop();
    if (!onLink(local, local) || !QSslSocket::supportsSsl() || self.key.isNull()) return false;
    localAddress = local;
    enrollment = pairing;
    return QTcpServer::listen(local, number);
}

// Qt 6.8 can consult the process proxy when QSslSocket creates its internal
// TCP socket during bind. Bind a direct TCP socket first, and give TLS its own
// descriptor for the same endpoint without changing global proxy settings.
static bool bindDirect(QSslSocket *tls,const QHostAddress &local)
{
    QTcpSocket tcp;
    tcp.setProxy(QNetworkProxy::NoProxy);
    if (!tcp.bind(local)) return false;
#ifdef Q_OS_WIN
    WSAPROTOCOL_INFOW info{};
    if (WSADuplicateSocketW(SOCKET(tcp.socketDescriptor()),GetCurrentProcessId(),&info)) return false;
    const auto fd=WSASocketW(FROM_PROTOCOL_INFO,FROM_PROTOCOL_INFO,FROM_PROTOCOL_INFO,&info,0,
                             WSA_FLAG_OVERLAPPED | WSA_FLAG_NO_HANDLE_INHERIT);
    if (fd==INVALID_SOCKET) return false;
#else
    const auto fd=fcntl(int(tcp.socketDescriptor()),F_DUPFD_CLOEXEC,0);
    if (fd<0) return false;
#endif
    if (tls->setSocketDescriptor(qintptr(fd),QAbstractSocket::BoundState)) return true;
#ifdef Q_OS_WIN
    closesocket(fd);
#else
    ::close(fd);
#endif
    return false;
}

void LinkSession::dial(const QHostAddress &local, const QHostAddress &remote, quint16 number, bool pairing)
{
    stop();
    if (!onLink(local, remote) || !QSslSocket::supportsSsl() || self.key.isNull() || !number)
        return fail(tr("Select an available local network and peer"));
    enrollment = pairing;
    localAddress = local;
    auto *socket = new QSslSocket(this);
    setup(socket, true);
    if (!bindDirect(socket,local)) return fail(tr("Network unavailable"));
    connect(socket,&QSslSocket::connected,this,[this,socket,local,remote] {
        if (socket->localAddress()!=local || socket->peerAddress()!=remote || !onLink(local,remote))
            return fail(tr("Network unavailable"));
        socket->startClientEncryption();
    });
    socket->connectToHost(remote, number);
}

void LinkSession::incomingConnection(qintptr descriptor)
{
    auto *socket = new QSslSocket(this);
    if (!socket->setSocketDescriptor(descriptor) || channel ||
        !onLink(localAddress, socket->peerAddress()) ||
        (lastAttempt.isValid() && lastAttempt.elapsed() < 1000)) {
        socket->abort();
        socket->deleteLater();
        return;
    }
    lastAttempt.start();
    setup(socket, false);
    socket->startServerEncryption();
}

void LinkSession::setup(QSslSocket *socket, bool client)
{
    channel = socket;
    socket->setProxy(QNetworkProxy::NoProxy);
    socket->setReadBufferSize(300000);
    socket->setProtocol(QSsl::TlsV1_3);
    socket->setLocalCertificate(self.certificate);
    socket->setPrivateKey(self.key);
    socket->setPeerVerifyMode(QSslSocket::VerifyPeer);
    connect(socket, &QSslSocket::sslErrors, this, [this,socket](const QList<QSslError> &errors) {
        const auto cert = socket->peerCertificate();
        const auto id = cert.subjectInfo(QSslCertificate::CommonName).value(0);
        if (cert.isNull() || id == self.id || QUuid(id).isNull() ||
            (!self.trusted(id, fingerprint(cert)) && (!enrollment || self.peers().contains(id)))) return;
        // A provisional connection may only exchange enrollment messages.
        // Verify the certificate pin again even if the system CA trusts it.
        for (const auto &e : errors)
            if ((e.error() != QSslError::SelfSignedCertificate && e.error() != QSslError::HostNameMismatch)
                || (!e.certificate().isNull() && e.certificate() != cert)) return;
        socket->ignoreSslErrors(errors);
    });
    connect(socket, &QSslSocket::encrypted, this, [this,socket,client] {
        const auto cert = socket->peerCertificate();
        remoteId = cert.subjectInfo(QSslCertificate::CommonName).value(0);
        remotePin = fingerprint(cert);
        if (socket->sessionProtocol() != QSsl::TlsV1_3 || cert.isNull() ||
            remoteId == self.id || QUuid(remoteId).isNull() ||
            (!self.trusted(remoteId, remotePin) && (!enrollment || self.peers().contains(remoteId))))
            return fail(tr("Peer identity rejected"));
        writeControl({{"type","hello"},{"installation",self.id},{"role","player"},
                      {"caps",QJsonArray{"copy-v1","audio-v1","link-v1","track-metadata-v1"}}});
        if (client && channel) receive();
    });
    connect(socket,&QSslSocket::errorOccurred,this,[this,socket](auto code) {
        if (code != QAbstractSocket::RemoteHostClosedError) fail(socket->errorString());
    });
    connect(socket,&QSslSocket::disconnected,this,&LinkSession::drop);
    connect(socket,&QSslSocket::readyRead,this,&LinkSession::receive);
    deadline.start(15000);
}

void LinkSession::receive()
{
    if (!channel || !channel->isEncrypted()) return;
    const auto block = channel->read(300000);
    QByteArrayView input(block);
    while (channel && !input.isEmpty()) {
        reader.consume(input);
        if (reader.failed()) return fail(tr("Invalid frame"));
        if (!reader.ready()) {
            if (!deadline.isActive()) deadline.start(15000);
            return;
        }
        auto message = std::move(reader);
        reader = FrameReader{};
        if (ready) deadline.stop();
        if (message.kind() == 1)
            process(QJsonDocument::fromJson(message.payload()).object());
        else if (authorized()) emit binary(message.payload());
        else return fail(tr("Unexpected data"));
    }
}

void LinkSession::process(const QJsonObject &packet)
{
    if (packet.value("v").toInt() != 1 || received >= INT_MAX-1 ||
        packet.value("id").toInt() != ++received) return fail(tr("Version or sequence error"));
    const auto type = packet.value("type").toString();
    if (received == 1) {
        const auto role = packet.value("role").toString();
        if (type != "hello" || packet.value("installation") != remoteId ||
            (role != "player" && role != "studio-publisher") ||
            !packet.value("caps").isArray() || packet.value("caps").toArray().size() > 32)
            return fail(tr("Invalid greeting"));
        for (const auto &cap : packet.value("caps").toArray()) capabilities.append(cap.toString());
        if (self.trusted(remoteId, remotePin)) return confirm();
        deadline.start(90000);
        emit compare(channel->mode() == QSslSocket::SslClientMode
            ? self.pin() + '\n' + remotePin : remotePin + '\n' + self.pin());
    } else if (!ready && type == "pair" && !accepted) {
        accepted = true;
        acceptPeer();
    } else if (authorized() && type != "hello" && type != "pair" && !type.isEmpty()) {
        emit control(packet);
    } else fail(tr("Operation denied"));
}

void LinkSession::confirm()
{
    if (!channel || approved || !received || !channel->isEncrypted()) return;
    approved = true;
    if (writeControl({{"type","pair"}})) acceptPeer();
}

void LinkSession::acceptPeer()
{
    if (!accepted || !approved || ready) return;
    if (!self.remember(remoteId, remotePin)) return fail(tr("Cannot store peer identity"));
    ready = true;
    enrollment = false;
    deadline.stop();
    emit connected();
}

bool LinkSession::writeControl(QJsonObject packet)
{
    if (!channel || !channel->isEncrypted() || sent >= INT_MAX-1) return false;
    packet.insert("v",1);
    packet.insert("id",sent+1);
    const auto bytes = encode(1,QJsonDocument(packet).toJson(QJsonDocument::Compact));
    if (bytes.isEmpty() || channel->bytesToWrite() > 524288 || channel->write(bytes) != bytes.size())
        return false;
    ++sent;
    return true;
}

bool LinkSession::send(QJsonObject packet)
{
    return authorized() && writeControl(packet);
}

bool LinkSession::chunk(const QByteArray &data)
{
    if (!authorized() || channel->bytesToWrite() > 524288) return false;
    const auto bytes = encode(2,data);
    return !bytes.isEmpty() && channel->write(bytes) == bytes.size();
}

void LinkSession::fail(const QString &reason)
{
    drop();
    emit failure(reason);
}

void LinkSession::drop()
{
    deadline.stop();
    if (channel) {
        channel->disconnect(this);
        channel->abort();
        channel->deleteLater();
        channel = nullptr;
    }
    reader = FrameReader{};
    remoteId.clear();
    remotePin.clear();
    capabilities.clear();
    ready = approved = accepted = false;
    sent = received = 0;
    emit disconnected();
}

void LinkSession::stop()
{
    close();
    drop();
    enrollment = false;
}
}
