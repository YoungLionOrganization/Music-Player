#pragma once

#include <QtPlugin>
#include <QUrl>
#include <QVariantMap>

class MusicPlugin
{
public:
    virtual ~MusicPlugin() = default;
    virtual QVariantMap contribution() const = 0;
};

#define MusicPlugin_iid "xyz.younglion.musicplayer.MusicPlugin"
Q_DECLARE_INTERFACE(MusicPlugin, MusicPlugin_iid)
