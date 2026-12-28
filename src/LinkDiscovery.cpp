#include "LinkDiscovery.h"
#include <QCoreApplication>
#include <QNetworkDatagram>
#include <QUuid>
#include <QtEndian>

namespace younglion::link {
namespace {
const QByteArray service("_yl-local-link._tcp.local");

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

Discovery::Discovery()
{
    ticker.setInterval(1000);
    QObject::connect(&socket,&QUdpSocket::readyRead,&ticker,[this]{ read(); });
    QObject::connect(&ticker,&QTimer::timeout,&socket,[this]{ expire(); });
}

bool Discovery::start(const QHostAddress &address,const QString &label,quint16 port,bool visible,bool discover)
{
    stop();
    if (!visible && !discover) return true;
    for (const auto &interface : QNetworkInterface::allInterfaces())
            for (const auto &entry : interface.addressEntries())
                if (entry.ip()==address) network=interface;
    if (!network.isValid() || !network.flags().testFlag(QNetworkInterface::CanMulticast) ||
        (network.type()!=QNetworkInterface::Ethernet && network.type()!=QNetworkInterface::Wifi)) return false;
    const bool v4=address.protocol()==QAbstractSocket::IPv4Protocol;
    group = QHostAddress(v4 ? "224.0.0.251" : "ff02::fb");
    if (!v4) group.setScopeId(network.name());
#ifdef Q_OS_ANDROID
    if (network.type()==QNetworkInterface::Wifi) {
        const auto context=QNativeInterface::QAndroidApplication::context();
        multicastLock=QJniObject::callStaticObjectMethod("xyz/younglion/musicplayer/LinkMulticast",
            "acquire","(Landroid/content/Context;)Landroid/net/wifi/WifiManager$MulticastLock;",
            context.object<jobject>());
        if (!multicastLock.isValid()) return false;
    }
#endif
    if (!socket.bind(v4 ? QHostAddress::AnyIPv4 : QHostAddress::AnyIPv6,5353,
                     QUdpSocket::ShareAddress|QUdpSocket::ReuseAddressHint) ||
        !socket.joinMulticastGroup(group,network)) { stop(); return false; }
    socket.setMulticastInterface(network);
    socket.setSocketOption(QAbstractSocket::MulticastTtlOption,255);
    local=address;
    name=label;
    number=port;
    publish=visible;
    scan=discover;
    retries=0;
    instance=QUuid::createUuid().toByteArray(QUuid::Id128);
    elapsed.start();
    ticker.start();
    if (scan) dispatch(question());
    if (publish) advertise(90);
    return true;
}

void Discovery::dispatch(const QByteArray &packet)
{
    QNetworkDatagram datagram(packet,group,5353);
    datagram.setInterfaceIndex(network.index());
    datagram.setSender(local);
    socket.writeDatagram(datagram);
}

void Discovery::advertise(quint32 ttl)
{
    dispatch(announcement(instance,name,local,number,ttl));
    lastReply.start();
}

void Discovery::closeSocket()
{
    socket.close();
#ifdef Q_OS_ANDROID
    if (multicastLock.isValid()) {
        multicastLock.callMethod<void>("release","()V");
        multicastLock=QJniObject();
    }
#endif
}

void Discovery::stop()
{
    if (publish && socket.isOpen()) advertise(0);
    scan=publish=false;
    ticker.stop();
    closeSocket();
    network={};
    records.clear();
    if (changed) changed({});
}

void Discovery::read()
{
    for (int i=0;i<32 && socket.hasPendingDatagrams();++i) {
        auto dg=socket.receiveDatagram(1401);
        if (dg.interfaceIndex()!=uint(network.index()) || dg.senderPort()!=5353 ||
            dg.senderAddress()==local || dg.data().size()>1400) continue;
        bool onLink=false;
        for (const auto &entry : network.addressEntries())
            if (entry.ip()==local && entry.prefixLength()>0 &&
                dg.senderAddress().isInSubnet(local,entry.prefixLength())) onLink=true;
        if (!onLink) continue;
        if (publish && lastReply.elapsed()>=1000 && asks(dg.data())) advertise(90);
        if (!scan) continue;
        auto info=parse(dg.data(),dg.senderAddress());
        if (info.isEmpty()) continue;
        const auto key=info.value("address").toString() + ":" + info.value("port").toString();
        if (!records.contains(key) && records.size()>=32) continue;
        info["until"]=elapsed.elapsed()+info.value("ttl").toInt()*1000;
        records.insert(key,info);
    }
    if (socket.hasPendingDatagrams()) QTimer::singleShot(20,&ticker,[this]{read();});
}

void Discovery::expire()
{
    const auto now=elapsed.elapsed();
    if (scan && now>=10000) scan=false;
    // A peer may still be suppressing replies after its initial announcement.
    if (scan && retries<2 && now >= (retries==0 ? 1000 : 3000)) {
        ++retries;
        dispatch(question());
    }
    if (publish && lastReply.elapsed()>45000) advertise(90);
    QVariantList visible;
    for (auto it=records.begin();it!=records.end();) {
        if (it.value().value("until").toLongLong()<=now) it=records.erase(it);
        else { visible.append(it.value()); ++it; }
    }
    if (changed) changed(visible);
    if (!publish && !scan && socket.isOpen()) closeSocket();
    if (!publish && !scan && records.isEmpty()) ticker.stop();
}
}
