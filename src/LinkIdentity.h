#pragma once
#include <QJsonObject>
#include <QSslCertificate>
#include <QSslKey>
#include <QString>

namespace younglion::link {
QString fingerprint(const QSslCertificate &certificate);
class Identity {
public:
    bool open(const QString &directory);
    QString pin() const { return fingerprint(certificate); }
    bool trusted(const QString &peer, const QString &value) const;
    bool remember(const QString &peer, const QString &value);
    bool forget(const QString &peer);
    QStringList peers() const { return pins.keys(); }

    QString id;
    QSslCertificate certificate;
    QSslKey key;
private:
    bool save(const QJsonObject &next);
    QString path;
    QJsonObject pins;
};
}
