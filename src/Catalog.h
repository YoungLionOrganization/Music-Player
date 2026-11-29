#pragma once

#include <QNetworkAccessManager>
#include <QUrl>
#include <QVariantList>

class Plugins;

class Catalog final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList releases READ releases NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)

public:
    explicit Catalog(Plugins *plugins, QObject *parent = nullptr);
    QVariantList releases() const { return m_releases; }
    QString status() const { return m_status; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void refresh(const QString &address, const QString &publicKey);
    Q_INVOKABLE void install(int row);

signals:
    void changed();

private:
    void finish(const QString &message);
    Plugins *m_plugins;
    QNetworkAccessManager m_network;
    QVariantList m_releases;
    QUrl m_index;
    QString m_status;
    bool m_busy = false;
};
