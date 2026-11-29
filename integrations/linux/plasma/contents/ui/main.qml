import QtQuick
import QtQuick.Layouts
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.plasmoid
import org.kde.plasma.private.mpris as Mpris

PlasmoidItem {
    id: root
    readonly property var session: mpris.playerForLauncherUrl("applications:xyz.younglion.musicplayer.desktop", 0)
    preferredRepresentation: fullRepresentation

    Mpris.Mpris2Model {
        id: mpris
    }

    fullRepresentation: RowLayout {
        Layout.minimumWidth: controls.implicitWidth
        Layout.minimumHeight: controls.implicitHeight

        PlasmaComponents.Label {
            text: root.session ? (root.session.track || qsTr("YoungLion")) : qsTr("YoungLion is closed")
            elide: Text.ElideRight
            Layout.fillWidth: true
        }

        RowLayout {
            id: controls
            PlasmaComponents.ToolButton {
                icon.name: "media-skip-backward"
                Accessible.name: qsTr("Previous")
                enabled: !!root.session && root.session.canGoPrevious
                onClicked: root.session.Previous()
            }
            PlasmaComponents.ToolButton {
                readonly property bool playing: !!root.session && root.session.playbackStatus === Mpris.PlaybackStatus.Playing
                icon.name: playing ? "media-playback-pause" : "media-playback-start"
                Accessible.name: playing ? qsTr("Pause") : qsTr("Play")
                enabled: !!root.session && (root.session.canPlay || root.session.canPause)
                onClicked: root.session.PlayPause()
            }
            PlasmaComponents.ToolButton {
                icon.name: "media-skip-forward"
                Accessible.name: qsTr("Next")
                enabled: !!root.session && root.session.canGoNext
                onClicked: root.session.Next()
            }
        }
    }
}
