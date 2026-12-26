#include "LinkDiscovery.h"
#include <QCoreApplication>
using namespace younglion::link;

int main(int argc, char **argv)
{
    QCoreApplication app(argc,argv);
    const auto host = QHostAddress("192.168.33.13");
    const auto packet = Discovery::announcement("hello123","Phone",host,46238,90);
    const auto result = Discovery::parse(packet,host);
    if (result.value("name")!="Phone" || result.value("port").toInt()!=46238 ||
        result.value("address")!=host.toString() || result.value("ttl").toInt()!=90) return 1;
    if (packet.contains("/home/") || packet.contains("Library")) return 2;
    for (int n=0;n<packet.size();n++) if (!Discovery::parse(packet.left(n),host).isEmpty()) return 3;
    if (!Discovery::parse(packet,QHostAddress("192.168.33.12")).isEmpty()) return 4;
    auto malicious = packet;
    malicious[12] = char(192);
    malicious[13] = char(12);
    if (!Discovery::parse(malicious,host).isEmpty()) return 5;
    const auto v6 = QHostAddress("fd00::7");
    if (Discovery::parse(Discovery::announcement("abc123","Test",v6,3000,0),v6).value("port").toInt()!=3000) return 6;
    if (!Discovery::asks(Discovery::question()) || Discovery::asks(packet)) return 7;
    Discovery discovery;
    if (discovery.active()) return 8;
    return 0;
}
