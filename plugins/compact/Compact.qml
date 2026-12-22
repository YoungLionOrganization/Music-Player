import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import MusicPlayer

Pane {
    required property var player
    required property var plugins
    Material.theme: Constants.isDark ? Material.Dark : Material.Light
    Material.background: Constants.surface
    Material.foreground: Constants.textPrimary
    Material.accent: Constants.accent
    Material.primary: Constants.primary
    palette.button: Constants.controlSurface
    palette.buttonText: Constants.textPrimary
    palette.text: Constants.textPrimary
    palette.highlight: Constants.accent
    palette.highlightedText: Constants.textOnPrimary

    background: Rectangle { color: Constants.background }

    component CompactButton: Button {
        id: action
        Material.foreground: Constants.textPrimary
        Material.background: Constants.controlSurface
        background: Rectangle {
            implicitWidth: 70
            implicitHeight: 40
            radius: 10
            color: !action.enabled ? Constants.surfaceDisabled
                 : action.down ? Constants.surfacePressed
                 : action.hovered ? Constants.surfaceHover : Constants.controlSurface
            border.color: action.visualFocus ? Constants.focusRing : Constants.borderSubtle
            border.width: action.visualFocus ? 2 : 1
        }
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 32, 400)
        Label { text: player.title || qsTr("No track selected"); font.pixelSize: 24; Layout.fillWidth: true; elide: Text.ElideRight }
        RowLayout {
            CompactButton { text: qsTr("Previous"); enabled: player.canGoPrevious; onClicked: player.previous() }
            CompactButton { text: player.playRequested ? qsTr("Pause") : qsTr("Play"); onClicked: player.toggle() }
            CompactButton { text: qsTr("Next"); enabled: player.canGoNext; onClicked: player.next() }
        }
        CompactButton { text: qsTr("Return to YoungLion"); onClicked: plugins.shell = plugins.defaultShell }
    }
}
