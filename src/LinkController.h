#pragma once
#include <QObject>
#include <QThread>
#include <QVariantMap>

class Player;
namespace younglion::link {
class LinkController final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
public:
    explicit LinkController(Player &player);
    ~LinkController() override;
    bool enabled() const { return active; }
    QVariantMap state() const { return view; }
    void setEnabled(bool enabled);
    Q_INVOKABLE void command(const QString &action,const QVariantMap &args);
signals:
    void changed();
    void dispatch(const QString &action,const QVariantMap &args);
private:
    void start();
    void stop();
    Player &host;
    QThread thread;
    QVariantMap view;
    quint64 generation = 0;
    bool active = false, suspended = false, stopping = false;
};
}
