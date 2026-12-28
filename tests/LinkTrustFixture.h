#pragma once
#include "LinkSession.h"
#include <QCoreApplication>
#include <QTemporaryDir>

// Local endpoints are intentionally identical across attempts. Only the
// installation certificate and the two independent pin stores confer trust.
inline int verifyLinkTrust(QCoreApplication &app,const QString &scenario)
{
    using namespace younglion::link;
    QTemporaryDir first,second;
    Identity a,b;
    if (!first.isValid() || !second.isValid() || !a.open(first.path()) || !b.open(second.path())) return 1;
    const bool wrong=scenario=="wrong-pin";
    const bool revoked=scenario=="revoked";
    if (wrong && !a.remember(b.id,a.pin())) return 2;
    if (revoked && (!a.remember(b.id,b.pin()) || !b.remember(a.id,a.pin()) || !a.forget(b.id))) return 3;
    LinkSession listener(a),caller(b);
    if (listener.isListening() || caller.isListening()) return 4;
    bool refused=false;
    for (auto *side : {&listener,&caller}) {
        QObject::connect(side,&LinkSession::connected,&app,[&] { app.exit(5); });
        QObject::connect(side,&LinkSession::control,&app,[&](const QJsonObject &){ app.exit(6); });
        QObject::connect(side,&LinkSession::failure,&app,[&](const QString &){
            if (wrong || revoked) app.exit(0);
            else if (!refused) app.exit(7);
        });
    }
    QObject::connect(&caller,&LinkSession::compare,&app,[&](const QString &) { caller.confirm(); });
    QObject::connect(&listener,&LinkSession::compare,&app,[&](const QString &) {
        if (wrong || revoked || listener.send({{"type","offer"}})) return app.exit(8);
        refused=true;
        listener.stop();
        QTimer::singleShot(100,&app,[&]{ app.exit(0); });
    });
    QTimer::singleShot(5000,&app,[&]{ app.exit(9); });
    if (!listener.listen(QHostAddress::LocalHost,0,!revoked)) return 10;
    caller.dial(QHostAddress::LocalHost,QHostAddress::LocalHost,listener.port(),!revoked);
    const int code=app.exec();
    if (code) return code;
    if (a.trusted(b.id,b.pin()) || listener.authorized() || caller.authorized()) return 11;
    if (!revoked && b.trusted(a.id,a.pin())) return 12;
    return 0;
}
