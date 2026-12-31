#include "LinkDiscovery.h"
#include <QCoreApplication>
#include <QNetworkDatagram>
#include <QUuid>
#include <QtEndian>
#include <algorithm>
#ifdef _WIN32
#include <winsock2.h>
#else
#include <sys/socket.h>
#endif

namespace younglion::link {
namespace {
const QByteArray service("_yl-local-link._tcp.local");
constexpr quint16 discoveryBroadcastPort = 46238;

template<typename T> QByteArray bytes(T value)
{
    auto be = qToBigEndian(value);
    return QByteArray(reinterpret_cast<const char *>(&be),sizeof(T));
}
QByteArray label(const QByteArray &text)
{
    return QByteArray(1,char(text.size()))+text;
}
QByteArray dnsName(const QByteArray &value)
{
    QByteArray out;
    for (const auto &part : value.split('.')) out += label(part);
    return out + '\0';
}

struct Cursor {
    const QByteArray &packet;
    qsizetype pos = 0;
    bool ok = true;
    QByteArray take(qsizetype n) {
        if (n<0 || n>packet.size()-pos) { ok=false; return {}; }
        pos += n;
        return packet.mid(pos-n,n);
    }
    quint16 word() {
        const auto data = take(2);
        return ok ? qFromBigEndian<quint16>(data.constData()) : 0;
    }
    QByteArray name() {
        QByteArray out;
        qsizetype at = pos, end = -1;
        for (int i=0;i<32 && at<packet.size();++i) {
            const auto length = quint8(packet.at(at++));
            if (!length) { pos=end<0 ? at : end; return out.toLower(); }
            if ((length & 192)==192 && at<packet.size()) {
                const int next = ((length & 63)<<8) | quint8(packet.at(at));
                if (next<12 || next>=at-1) break;
                if (end<0) end=at+1;
                at=next;
                continue;
            }
            if (length>63 || at+length>packet.size() || out.size()+length>253) break;
            if (!out.isEmpty()) out+='.';
            const auto part = packet.mid(at,length);
            if (part.contains('.') || part.contains('\0')) break;
            out += part;
            at += length;
        }
        ok=false;
        return {};
    }
};
}

QByteArray Discovery::question()
{
    return QByteArray::fromHex("000000000001000000000000")+dnsName(service)+QByteArray::fromHex("000c0001");
}

bool Discovery::asks(const QByteArray &packet)
{
    if (packet.size()<17 || packet.size()>1400 || (quint8(packet.at(2))&128)) return false;
    Cursor c{packet,4};
    const int count = c.word();
    c.take(6);
    if (count>16) return false;
    for (int i=0;i<count && c.ok;++i) {
        const auto target = c.name();
        const auto type = c.word();
        const auto klass = c.word();
        if (c.ok && target==service && type==12 && (klass & 32767)==1) return true;
    }
    return false;
}

QByteArray Discovery::announcement(const QByteArray &instance,const QString &display,
                                  const QHostAddress &address,quint16 port,quint32 ttl)
{
    if (instance.isEmpty() || instance.size()>40 || !port) return {};
    const auto target = dnsName(instance+'.'+service);
    const auto host = dnsName(instance+".local");
    const auto rr = [ttl](const QByteArray &name,quint16 type,const QByteArray &data) {
        return name+bytes(type)+bytes(quint16(type==12 ? 1 : 0x8001))+bytes(ttl)
            +bytes(quint16(data.size()))+data;
    };
    auto v6 = address.toIPv6Address();
    const bool ipv4 = address.protocol()==QAbstractSocket::IPv4Protocol;
    const auto ip = ipv4 ? bytes(address.toIPv4Address()) :
        QByteArray(reinterpret_cast<const char *>(v6.c),16);
    return QByteArray::fromHex("000084000000000100000003")+
        rr(dnsName(service),12,target)+rr(target,33,QByteArray(4,'\0')+bytes(port)+host)+
        rr(target,16,label("v=1")+label("name="+display.left(48).toUtf8()))+
        rr(host,ipv4 ? 1 : 28,ip);
}

QVariantMap Discovery::parse(const QByteArray &packet,const QHostAddress &from)
{
    if (packet.size()<12 || packet.size()>1400 || (quint8(packet.at(2)) & 128)==0) return {};
    Cursor c{packet,4};
    if (c.word()!=0) return {};
    int count=c.word();
    count+=c.word();
    count+=c.word();
    if (count<4 || count>16) return {};
    QByteArray target, host, display;
    quint16 port=0;
    quint32 ttl=120;
    bool address=false,version=false;
    for (int i=0;i<count;++i) {
        const auto owner=c.name();
        const auto type=c.word();
        if ((c.word() & 32767)!=1) return {};
        const auto seconds = c.take(4);
        if (!c.ok) return {};
        ttl=qMin(ttl,qFromBigEndian<quint32>(seconds.constData()));
        const int length=c.word();
        const auto end=c.pos+length;
        if (!c.ok || end>packet.size()) return {};
        if (owner==service && type==12 && target.isEmpty()) {
            target=c.name();
            if (!target.endsWith('.'+service)) return {};
        } else if (!target.isEmpty() && owner==target && type==33 && !port) {
            c.take(4);
            port=c.word();
            host=c.name();
        } else if (!target.isEmpty() && owner==target && type==16) {
            while (c.pos<end && c.ok) {
                const auto txt=c.take(quint8(packet.at(c.pos++)));
                if (txt=="v=1") version=true;
                if (txt.startsWith("name=")) display=txt.mid(5);
            }
        } else if (owner==host && !host.isEmpty() && (type==1 || type==28)) {
            const auto raw=c.take(length);
            if (type==1 && length==4) address=from==QHostAddress(qFromBigEndian<quint32>(raw.constData()));
            if (type==28 && length==16)
                address=from.protocol()==QAbstractSocket::IPv6Protocol &&
                    QByteArray(reinterpret_cast<const char *>(from.toIPv6Address().c),16)==raw;
        } else c.take(length);
        if (!c.ok || c.pos!=end) return {};
    }
    if (c.pos!=packet.size() || !address || !port || !version || display.isEmpty() ||
        display.size()>192 || !display.isValidUtf8()) return {};
    const auto name=QString::fromUtf8(display);
    for (auto ch : name) if (!ch.isPrint() || ch=='<' || ch=='>') return {};
    return {{"address",from.toString()},{"name",name},{"port",port},{"ttl",ttl}};
}

bool Discovery::lanInterfaceNameAllowed(const QString &name)
{
    const QString lower = name.trimmed().toLower();
    if (lower.isEmpty()) return false;
    static constexpr const char *deniedPrefixes[] = {
        "lo", "rmnet", "ccmni", "seth_lte", "pdp", "wwan", "clat", "v4-rmnet",
        "tun", "tap", "wg", "ppp", "ipsec", "dummy", "sit", "gre",
        "docker", "br-", "virbr", "tailscale", "utun", "zt"
    };
    for (const char *prefix : deniedPrefixes)
        if (lower.startsWith(QLatin1String(prefix))) return false;
#ifdef Q_OS_ANDROID
    return true;
#else
    static constexpr const char *allowedPrefixes[] = {
        "wlan", "wl", "eth", "en", "swlan", "ap", "usb", "rndis"
    };
    for (const char *prefix : allowedPrefixes)
        if (lower.startsWith(QLatin1String(prefix))) return true;
    return false;
#endif
}

bool Discovery::lanInterface(const QNetworkInterface &nic)
{
    if (!nic.isValid()) return false;
    const auto flags = nic.flags();
    if (!flags.testFlag(QNetworkInterface::IsUp) || !flags.testFlag(QNetworkInterface::IsRunning) ||
        flags.testFlag(QNetworkInterface::IsLoopBack) || flags.testFlag(QNetworkInterface::IsPointToPoint))
        return false;
    if (nic.type() == QNetworkInterface::Ethernet || nic.type() == QNetworkInterface::Wifi)
        return true;
    // Android 10+ SELinux blocks /sys/class/net/<iface>/wireless, so Qt often reports wlan0 as Unknown.
    return nic.type() == QNetworkInterface::Unknown && lanInterfaceNameAllowed(nic.name());
}

QHostAddress Discovery::normalizeSender(const QHostAddress &sender, const QHostAddress &local)
{
    if (local.protocol() == QAbstractSocket::IPv4Protocol && sender.protocol() == QAbstractSocket::IPv6Protocol) {
        bool ok = false;
        const quint32 v4 = sender.toIPv4Address(&ok);
        if (ok) return QHostAddress(v4);
    }
    return sender;
}

Discovery::Discovery()
{
    ticker.setInterval(1000);
    QObject::connect(&socket,&QUdpSocket::readyRead,&ticker,[this]{ readFrom(socket,5353,false); });
    QObject::connect(&broadcastSocket,&QUdpSocket::readyRead,&ticker,[this]{ readFrom(broadcastSocket,discoveryBroadcastPort,true); });
    QObject::connect(&ticker,&QTimer::timeout,&socket,[this]{ expire(); });
}

bool Discovery::start(const QHostAddress &address,const QString &label,quint16 port,bool visible,bool discover)
{
    stop();
    if (!visible && !discover) return true;
    QNetworkAddressEntry matchedEntry;
    for (const auto &interface : QNetworkInterface::allInterfaces()) {
        if (!lanInterface(interface)) continue;
        for (const auto &entry : interface.addressEntries()) {
            if (entry.ip()==address) {
                network=interface;
                matchedEntry=entry;
                break;
            }
        }
        if (network.isValid()) break;
    }
    if (!network.isValid() || matchedEntry.prefixLength()<=0) return false;
    const bool v4=address.protocol()==QAbstractSocket::IPv4Protocol;
    group = QHostAddress(v4 ? "224.0.0.251" : "ff02::fb");
    if (!v4) group.setScopeId(network.name());
    if (v4) {
        broadcastAddress = matchedEntry.broadcast();
        if (broadcastAddress.isNull() && matchedEntry.prefixLength()>=8 && matchedEntry.prefixLength()<=30) {
            const quint32 mask = 0xffffffffu << (32 - matchedEntry.prefixLength());
            broadcastAddress = QHostAddress((address.toIPv4Address() & mask) | ~mask);
        }
    }
#ifdef Q_OS_ANDROID
    if (network.type()!=QNetworkInterface::Ethernet) {
        const auto context=QNativeInterface::QAndroidApplication::context();
        multicastLock=QJniObject::callStaticObjectMethod("xyz/younglion/musicplayer/LinkMulticast",
            "acquire","(Landroid/content/Context;)Landroid/net/wifi/WifiManager$MulticastLock;",
            context.object<jobject>());
        if (!multicastLock.isValid() && network.type()==QNetworkInterface::Wifi) return false;
    }
#endif
    bool mdnsReady=false;
    if (network.flags().testFlag(QNetworkInterface::CanMulticast)) {
        if (socket.bind(v4 ? QHostAddress::AnyIPv4 : QHostAddress::AnyIPv6,5353,
                        QUdpSocket::ShareAddress|QUdpSocket::ReuseAddressHint) &&
            socket.joinMulticastGroup(group,network)) {
            socket.setMulticastInterface(network);
            socket.setSocketOption(QAbstractSocket::MulticastTtlOption,255);
            mdnsReady=true;
        } else {
            socket.close();
        }
    }
    bool broadcastReady=false;
    if (v4 && !broadcastAddress.isNull()) {
        if (broadcastSocket.bind(QHostAddress::AnyIPv4,discoveryBroadcastPort,
                                 QUdpSocket::ShareAddress|QUdpSocket::ReuseAddressHint)) {
            const auto fd = broadcastSocket.socketDescriptor();
            if (fd != -1) {
#ifdef _WIN32
                BOOL on = 1;
                setsockopt(SOCKET(fd), SOL_SOCKET, SO_BROADCAST,
                           reinterpret_cast<const char *>(&on), sizeof(on));
#else
                int on = 1;
                setsockopt(int(fd), SOL_SOCKET, SO_BROADCAST, &on, sizeof(on));
#endif
            }
            broadcastReady=true;
        } else {
            broadcastSocket.close();
        }
    }
    if (!mdnsReady && !broadcastReady) {
        stop();
        return false;
    }
    local=address;
    name=label;
    number=port;
    publish=visible;
    scan=discover;
    retries=0;
    lastReply.invalidate();
    lastBroadcastReply.invalidate();
    instance=QUuid::createUuid().toByteArray(QUuid::Id128);
    elapsed.start();
    ticker.start();
    if (scan) dispatch(question());
    if (publish) advertise(90);
    return true;
}

void Discovery::dispatch(const QByteArray &packet)
{
    if (socket.state() == QAbstractSocket::BoundState) {
        QNetworkDatagram datagram(packet,group,5353);
        datagram.setInterfaceIndex(network.index());
        datagram.setSender(local);
        if (socket.writeDatagram(datagram) < 0) {
            QNetworkDatagram fallback(packet,group,5353);
            fallback.setInterfaceIndex(network.index());
            socket.writeDatagram(fallback);
        }
    }
    if (broadcastSocket.state() == QAbstractSocket::BoundState && !broadcastAddress.isNull()) {
        QNetworkDatagram bcast(packet,broadcastAddress,discoveryBroadcastPort);
        bcast.setInterfaceIndex(network.index());
        if (broadcastSocket.writeDatagram(bcast) < 0)
            broadcastSocket.writeDatagram(packet,broadcastAddress,discoveryBroadcastPort);
    }
}

void Discovery::advertise(quint32 ttl)
{
    dispatch(announcement(instance,name,local,number,ttl));
    lastReply.start();
}

void Discovery::closeSocket()
{
    socket.close();
    broadcastSocket.close();
#ifdef Q_OS_ANDROID
    if (multicastLock.isValid()) {
        multicastLock.callMethod<void>("release","()V");
        multicastLock=QJniObject();
    }
#endif
}

void Discovery::stop()
{
    if (publish && active()) advertise(0);
    scan=publish=false;
    ticker.stop();
    closeSocket();
    network={};
    broadcastAddress={};
    records.clear();
    lastEmitted.clear();
    if (changed) changed({});
}

void Discovery::readFrom(QUdpSocket &udp,quint16 expectedPort,bool replyUnicast)
{
    bool dirty=false;
    for (int i=0;i<32 && udp.hasPendingDatagrams();++i) {
        auto dg=udp.receiveDatagram(1401);
        const QHostAddress sender=normalizeSender(dg.senderAddress(),local);
        if ((dg.interfaceIndex()>0 && dg.interfaceIndex()!=uint(network.index())) ||
            dg.senderPort()!=expectedPort || sender==local || dg.data().size()>1400) continue;
        bool onLink=false;
        for (const auto &entry : network.addressEntries())
            if (entry.ip()==local && entry.prefixLength()>0 &&
                sender.isInSubnet(local,entry.prefixLength())) onLink=true;
        if (!onLink) continue;
        if (publish && asks(dg.data())) {
            if (replyUnicast && (!lastBroadcastReply.isValid() || lastBroadcastReply.elapsed()>=250)) {
                const auto reply=announcement(instance,name,local,number,90);
                if (!reply.isEmpty()) udp.writeDatagram(reply,sender,discoveryBroadcastPort);
                lastBroadcastReply.start();
            }
            if (!lastReply.isValid() || lastReply.elapsed()>=1000) advertise(90);
        }
        if (!scan && !publish) continue;
        auto info=parse(dg.data(),sender);
        if (info.isEmpty()) continue;
        const auto key=info.value("address").toString() + ":" + info.value("port").toString();
        const int ttl=info.value("ttl").toInt();
        if (ttl<=0) {
            if (records.remove(key)>0) dirty=true;
            continue;
        }
        if (!records.contains(key) && records.size()>=32) continue;
        const auto prev=records.value(key);
        if (prev.isEmpty() || prev.value("name")!=info.value("name") || prev.value("port")!=info.value("port"))
            dirty=true;
        info["until"]=elapsed.elapsed()+qBound(1,ttl,300)*1000;
        records.insert(key,info);
    }
    if (dirty) emitVisible();
    if (udp.hasPendingDatagrams()) QTimer::singleShot(20,&ticker,[this,&udp,expectedPort,replyUnicast]{
        if (udp.state() == QAbstractSocket::BoundState) readFrom(udp,expectedPort,replyUnicast);
    });
}

void Discovery::emitVisible()
{
    QVariantList visible;
    visible.reserve(records.size());
    for (auto it=records.cbegin();it!=records.cend();++it) {
        visible.append(QVariantMap{
            {"address",it.value().value("address")},
            {"name",it.value().value("name")},
            {"port",it.value().value("port")}
        });
    }
    std::sort(visible.begin(),visible.end(),[](const QVariant &a,const QVariant &b) {
        const auto am=a.toMap(), bm=b.toMap();
        const int cmp=QString::compare(am.value("name").toString(),bm.value("name").toString(),Qt::CaseInsensitive);
        return cmp!=0 ? cmp<0 : am.value("address").toString()<bm.value("address").toString();
    });
    if (visible==lastEmitted) return;
    lastEmitted=visible;
    if (changed) changed(visible);
}

void Discovery::expire()
{
    const auto now=elapsed.elapsed();
    // Bounded, rate-limited active query schedule (stops querying after 60s).
    static constexpr qint64 queryScheduleMs[] = {1000, 3000, 8000, 15000, 30000, 45000};
    if (scan && retries<int(std::size(queryScheduleMs)) && now>=queryScheduleMs[retries]) {
        ++retries;
        dispatch(question());
    }
    if (scan && now>=60000) scan=false;
    if (publish && (!lastReply.isValid() || lastReply.elapsed()>45000)) advertise(90);
    bool removed=false;
    for (auto it=records.begin();it!=records.end();) {
        if (it.value().value("until").toLongLong()<=now) {
            it=records.erase(it);
            removed=true;
        } else ++it;
    }
    if (removed) emitVisible();
    if (!publish && !scan && active()) closeSocket();
    if (!publish && !scan && records.isEmpty()) ticker.stop();
}
}
