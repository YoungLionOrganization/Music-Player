#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QString>
#include <QUrl>

class Player;

class AndroidMediaSession final : public QObject
{
public:
    explicit AndroidMediaSession(Player &player);
    ~AndroidMediaSession() override;

private:
    void publish(bool force = false);
    void schedulePublish();
    void refreshDetails();
    bool m_detailsDirty = true, m_loadingDetails = false;

    Player &m_player;
    QElapsedTimer m_lastUpdate;
    qint64 m_lastPosition = 0;
    qint64 m_lastDuration = 0;
    QTimer m_publishTimer;
    QString m_lastTitle;
    QUrl m_lastSource;
    qint64 m_lastRequest = 0;
    int m_lastGeneration = -1;
    int m_lastState = -1;
    float m_lastSpeed = 0.f;
    bool m_lastHasTrack = false;
    bool m_lastSeekable = false;
    bool m_lastPrevious = false;
    bool m_lastNext = false;
};
