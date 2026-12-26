#include "LinkSession.h"
#include <QCoreApplication>
#include <QProcess>
#include <QTemporaryDir>
#include <QTimer>
#include <cstdio>
using namespace younglion::link;

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir temp;
    Identity identity;
    if (!temp.isValid() || !identity.open(temp.path())) return 1;
    const bool client = argc > 1;
    QProcess other;
    LinkSession session(identity);
    QObject::connect(&session, &LinkSession::compare, &app, [&](const QString &both) {
        if (both.size() != 129) return app.exit(2);
        if (client) {
            if (!both.startsWith(identity.pin()) || !both.endsWith(app.arguments().at(2))) return app.exit(3);
        } else if (!both.endsWith(identity.pin())) return app.exit(4);
        session.confirm();
    });
    QObject::connect(&session, &LinkSession::connected, &app, [&] {
        if (!identity.trusted(session.peer(), session.peerPin())) return app.exit(5);
        if (client) session.send({{"type","notice"},{"revision","1"}});
    });
    QObject::connect(&session, &LinkSession::control, &app, [&](const QJsonObject &packet) {
        if (!client && packet.value("type") == "notice" && packet.value("revision") == "1")
            session.send({{"type","ack"}});
        else if (client && packet.value("type") == "ack") app.exit(0);
        else app.exit(6);
    });
    QObject::connect(&session, &LinkSession::failure, &app, [&](const QString &reason) {
        qWarning() << reason;
        app.exit(7);
    });
    QTimer::singleShot(12000, &app, [&] { app.exit(8); });
    if (client) {
        session.dial(QHostAddress::LocalHost, QHostAddress::LocalHost,
                     app.arguments().at(1).toUShort(), true);
    } else {
        if (!session.listen(QHostAddress::LocalHost, 0, true)) return 9;
        other.setProcessChannelMode(QProcess::ForwardedChannels);
        QObject::connect(&other, &QProcess::finished, &app, [&](int code) { app.exit(code); });
        other.start(app.applicationFilePath(), {QString::number(session.port()), identity.pin()});
    }
    return app.exec();
}
