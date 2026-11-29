#pragma once

#include <QObject>
#include <QUrl>
#include <QVariantList>

class Plugins final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QObject *catalog READ catalog CONSTANT)
    Q_PROPERTY(QVariantList items READ items NOTIFY changed)
    Q_PROPERTY(QUrl shell READ shell WRITE setShell NOTIFY shellChanged)
    Q_PROPERTY(QUrl defaultShell READ defaultShell CONSTANT)
    Q_PROPERTY(QString error READ error NOTIFY changed)

public:
    explicit Plugins(QObject *parent = nullptr);
    QVariantList items() const { return m_items; }
    QUrl defaultShell() const;
    QUrl shell() const { return m_shell; }
    QString error() const { return m_error; }
    QObject *catalog() const { return m_catalog; }
    void restore();
    bool installManifest(const QUrl &file, const QString &expectedId = {});
    void setShell(const QUrl &url);
    Q_INVOKABLE bool loadManifest(const QUrl &file);
    Q_INVOKABLE void remove(const QString &id);
    Q_INVOKABLE bool loadNative(const QUrl &file);

signals:
    void changed();
    void shellChanged();

private:
    QVariantMap readManifest(const QUrl &file);
    bool add(const QVariantMap &item);
    bool reject(const QString &message);
    QVariantList m_items;
    QUrl m_shell;
    QString m_error;
    QObject *m_catalog = nullptr;
};
