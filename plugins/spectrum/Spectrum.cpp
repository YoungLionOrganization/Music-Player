#include "MusicPlugin.h"

class SpectrumExample final : public QObject, public MusicPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID MusicPlugin_iid)
    Q_INTERFACES(MusicPlugin)

public:
    QVariantMap contribution() const override
    {
        return {{"id", "xyz.younglion.spectrum"}, {"name", "Radial Spectrum"},
                {"kind", "visualizer"}, {"entry", QUrl("qrc:/younglion/radial/Radial.qml")}};
    }
};

#include "Spectrum.moc"
