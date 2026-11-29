import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Pane {
    required property var player
    required property var plugins

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 32, 400)
        Label { text: player.title || qsTr("No track selected"); font.pixelSize: 24; Layout.fillWidth: true; elide: Text.ElideRight }
        RowLayout {
            Button { text: qsTr("Previous"); onClicked: player.previous() }
            Button { text: player.playing ? qsTr("Pause") : qsTr("Play"); onClicked: player.toggle() }
            Button { text: qsTr("Next"); onClicked: player.next() }
        }
        Button { text: qsTr("Return to YoungLion"); onClicked: plugins.shell = plugins.defaultShell }
    }
}
