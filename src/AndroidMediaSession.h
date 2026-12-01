#pragma once

#include <QElapsedTimer>
#include <QObject>

class Player;

class AndroidMediaSession final : public QObject
{
public:
    explicit AndroidMediaSession(Player &player);
    ~AndroidMediaSession() override;

private:
    void publish(bool force = false);

    Player &m_player;
    QElapsedTimer m_lastUpdate;
    qint64 m_lastPosition = 0;
    qint64 m_lastDuration = 0;
};
