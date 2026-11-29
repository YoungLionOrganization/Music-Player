#include "MusicPlugin.h"

class DefaultAppearance final : public QObject, public MusicPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID MusicPlugin_iid)
    Q_INTERFACES(MusicPlugin)

public:
    QVariantMap contribution() const override
    {
        return {{"id", "xyz.younglion.material"}, {"kind", "shell"},
                {"name", "YoungLion Material"}, {"entry", QUrl("qrc:/qt/qml/MusicPlayer/PlayerShell.qml")}};
    }
};

#include "DefaultAppearance.moc"
