import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Dialogs
import QtQuick.Layouts
import MusicPlayer

Item {
    id: shell
    required property var player
    required property var plugins
    property bool reducedMotion: false
    readonly property bool compact: width < 820
    property bool expanded: false
    property int priorVisibility: Window.Windowed
    function toggleVisualization() {
        const window = shell.Window.window
        if (!window)
            return
        if (expanded) {
            expanded = false
            window.visibility = priorVisibility
        } else {
            priorVisibility = window.visibility
            expanded = true
            window.showFullScreen()
        }
    }

    function time(milliseconds) {
        const seconds = Math.max(0, Math.floor(milliseconds / 1000))
        return Math.floor(seconds / 60) + ":" + String(seconds % 60).padStart(2, "0")
    }

    FileDialog {
        id: openTracks
        fileMode: FileDialog.OpenFiles
        onAccepted: {
            for (const file of selectedFiles)
                shell.player.enqueue(file)
        }
    }
    FolderDialog {
        id: openFolder
        onAccepted: shell.player.scanFolder(selectedFolder)
    }
    FileDialog {
        id: openManifest
        nameFilters: [qsTr("Plugin manifest (*.json)")]
        onAccepted: shell.plugins.loadManifest(selectedFile)
    }
    FileDialog {
        id: openNative
        nameFilters: [qsTr("Plugin library (*.so *.dll *.dylib)")]
        onAccepted: shell.plugins.loadNative(selectedFile)
    }
    Dialog {
        id: playlistsDialog
        anchors.centerIn: parent
        width: Math.min(parent.width - 24, 440)
        title: qsTr("Playlists")
        standardButtons: Dialog.Close
        ColumnLayout {
            anchors.fill: parent
            RowLayout {
                TextField { id: playlistName; Layout.fillWidth: true; placeholderText: qsTr("Playlist name") }
                Button {
                    text: qsTr("Save queue")
                    enabled: playlistName.text.trim().length > 0 && shell.player.queue.length > 0
                    onClicked: shell.player.savePlaylist(playlistName.text)
                }
            }
            ComboBox { id: savedPlaylist; model: shell.player.playlists; Layout.fillWidth: true }
            RowLayout {
                Button {
                    text: qsTr("Add to queue")
                    enabled: savedPlaylist.currentIndex >= 0
                    onClicked: shell.player.appendPlaylist(savedPlaylist.currentText)
                }
                Button {
                    text: qsTr("Remove")
                    enabled: savedPlaylist.currentIndex >= 0
                    onClicked: shell.player.removePlaylist(savedPlaylist.currentText)
                }
            }
        }
    }
    Dialog {
        id: streamDialog
        anchors.centerIn: parent
        width: Math.min(parent.width - 24, 440)
        title: qsTr("Add stream")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: {
            shell.player.enqueueStream(streamUrl.text)
            streamUrl.clear()
        }
        TextField { id: streamUrl; width: parent.width; placeholderText: "https://"; inputMethodHints: Qt.ImhUrlCharactersOnly }
    }
    Dialog {
        id: catalogDialog
        anchors.centerIn: parent
        width: Math.min(parent.width - 24, 560)
        height: Math.min(parent.height - 24, 610)
        title: qsTr("Plugin catalog")
        standardButtons: Dialog.Close
        readonly property var catalog: shell.plugins.catalog

        ColumnLayout {
            anchors.fill: parent
            TextField {
                id: catalogUrl
                Layout.fillWidth: true
                placeholderText: qsTr("Catalog URL")
            }
            ScrollView {
                Layout.fillWidth: true
                Layout.preferredHeight: 90
                TextArea { id: catalogKey; placeholderText: qsTr("Catalog public key (PEM)"); wrapMode: TextEdit.Wrap }
            }
            Button {
                text: qsTr("Refresh")
                enabled: !!catalogDialog.catalog && !catalogDialog.catalog.busy
                onClicked: catalogDialog.catalog.refresh(catalogUrl.text, catalogKey.text)
            }
            TextField { id: catalogSearch; Layout.fillWidth: true; placeholderText: qsTr("Find a plugin") }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: catalogDialog.catalog ? catalogDialog.catalog.status : ""
            }
            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: catalogDialog.catalog ? catalogDialog.catalog.releases : []
                delegate: ItemDelegate {
                    required property var modelData
                    required property int index
                    width: ListView.view.width
                    visible: (modelData.name + " " + modelData.description).toLowerCase().includes(catalogSearch.text.toLowerCase())
                    height: visible ? implicitHeight : 0
                    text: modelData.name + " · " + (modelData.state === "published" ? qsTr("Install") : qsTr("Withdrawn"))
                    enabled: catalogDialog.catalog && !catalogDialog.catalog.busy && modelData.state === "published"
                    onClicked: {
                        confirmInstall.releaseIndex = index
                        confirmInstall.open()
                    }
                }
            }
        }
    }

    Dialog {
        id: extensionDialog
        anchors.centerIn: parent
        width: Math.min(parent.width - 24, 720)
        height: Math.min(parent.height - 24, 580)
        standardButtons: Dialog.Close
        function showExtension(contribution) {
            title = contribution.name
            extensionView.setSource(contribution.entry, { player: shell.player, plugins: shell.plugins })
            open()
        }
        onClosed: extensionView.source = ""
        Loader { id: extensionView; anchors.fill: parent }
    }

    Dialog {
        id: confirmInstall
        property int releaseIndex: -1
        anchors.centerIn: parent
        width: Math.min(parent.width - 24, 420)
        title: qsTr("Install plugin?")
        standardButtons: Dialog.Ok | Dialog.Cancel
        Label {
            width: parent.width
            wrapMode: Text.WordWrap
            text: qsTr("This package can run code with your account's permissions. Install it if you trust the publisher.")
        }
        onAccepted: catalogDialog.catalog.install(releaseIndex)
    }

    Shortcut { sequence: "Escape"; enabled: shell.expanded; onActivated: shell.toggleVisualization() }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: shell.compact ? 12 : 28
        spacing: 12

        RowLayout {
            visible: !shell.expanded
            Layout.fillWidth: true
            Label {
                text: shell.compact ? qsTr("YoungLion") : Constants.appName
                font.pixelSize: shell.compact ? 21 : 29
                font.bold: true
                Layout.fillWidth: true
                elide: Text.ElideRight
            }
            ToolButton { text: qsTr("Add"); onClicked: addMenu.open() }
            Menu {
                id: addMenu
                MenuItem { text: qsTr("Audio files"); onTriggered: openTracks.open() }
                MenuItem { text: qsTr("Library folder"); onTriggered: openFolder.open() }
                MenuItem { text: qsTr("Playlists"); onTriggered: playlistsDialog.open() }
                MenuItem { text: qsTr("Stream URL"); onTriggered: streamDialog.open() }
            }
            ToolButton { text: qsTr("Mini"); visible: !shell.compact; onClicked: mini.show() }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16

            Rectangle {
                visible: !shell.compact || tabs.currentIndex === 0 || shell.expanded
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 110
                radius: 20
                color: Constants.surface
                border.color: Constants.border

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: shell.compact ? 14 : 22
                    spacing: 8

                    Label {
                        text: qsTr("Now playing")
                        color: Constants.accent
                        font.pixelSize: 14
                    }
                    Label {
                        text: shell.player.title || qsTr("Choose a track to play")
                        font.pixelSize: shell.compact ? 22 : 34
                        font.bold: true
                        Layout.fillWidth: true
                        elide: Text.ElideMiddle
                    }
                    Item {
                        Layout.fillHeight: true
                        Layout.fillWidth: true
                        Visualizer {
                            anchors.fill: parent
                            visible: visualMode.currentIndex < 2
                            player: shell.player
                            bars: visualMode.currentIndex === 0
                        }
                        Loader {
                            id: visualPlugin
                            anchors.fill: parent
                            Connections {
                                target: visualMode
                                function onCurrentIndexChanged() { visualPlugin.reload() }
                            }
                            function reload() {
                                if (visualMode.currentIndex < 2)
                                    source = ""
                                else
                                    setSource(visualMode.model[visualMode.currentIndex].entry, { player: shell.player })
                            }
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        ComboBox {
                            id: visualMode
                            textRole: "name"
                            model: [{ name: qsTr("Spectrum") }, { name: qsTr("Waveform") }].concat(
                                shell.plugins.items.filter(function(item) { return item.kind === "visualizer" }))
                            Layout.fillWidth: shell.compact
                        }
                        Item { Layout.fillWidth: true; visible: !shell.compact }
                        ToolButton {
                            text: shell.expanded ? qsTr("Exit full screen") : qsTr("Full screen")
                            onClicked: shell.toggleVisualization()
                        }
                    }
                }
            }

            Pane {
                id: browser
                Layout.fillHeight: true
                Layout.fillWidth: shell.compact
                Layout.preferredWidth: shell.compact ? -1 : Math.min(shell.width * 0.38, 410)
                visible: !shell.expanded && (!shell.compact || tabs.currentIndex !== 0)
                Material.background: Constants.surface
                padding: 12

                ColumnLayout {
                    anchors.fill: parent
                    TabBar {
                        id: tabs
                        Layout.fillWidth: true
                        TabButton { text: qsTr("Playing"); visible: shell.compact; width: visible ? implicitWidth : 0 }
                        TabButton { text: qsTr("Queue"); width: implicitWidth }
                        TabButton { text: qsTr("Library"); width: implicitWidth }
                        TabButton { text: qsTr("Plugins"); width: implicitWidth }
                        Component.onCompleted: currentIndex = shell.compact ? 0 : 1
                    }
                    TextField {
                        id: search
                        visible: tabs.currentIndex === 2
                        Layout.fillWidth: true
                        placeholderText: qsTr("Search library")
                    }
                    ListView {
                        id: tracks
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        visible: tabs.currentIndex !== 3
                        model: tabs.currentIndex === 2
                               ? shell.player.library.filter(function(item) { return item.title.toLowerCase().includes(search.text.toLowerCase()) })
                               : shell.player.queue
                        ScrollBar.vertical: ScrollBar {}
                        delegate: ItemDelegate {
                            id: track
                            required property var modelData
                            required property int index
                            width: ListView.view.width
                            highlighted: tabs.currentIndex !== 2 && index === shell.player.index
                            contentItem: RowLayout {
                                Label { text: track.modelData.title; Layout.fillWidth: true; elide: Text.ElideRight }
                                ToolButton {
                                    visible: tabs.currentIndex !== 2
                                    text: "↑"
                                    Accessible.name: qsTr("Move track up")
                                    enabled: track.index > 0
                                    onClicked: shell.player.move(track.index, track.index - 1)
                                }
                                ToolButton {
                                    visible: tabs.currentIndex !== 2
                                    text: "×"
                                    Accessible.name: qsTr("Remove track")
                                    onClicked: shell.player.remove(track.index)
                                }
                            }
                            onClicked: {
                                if (tabs.currentIndex === 2)
                                    shell.player.enqueue(modelData.url)
                                else
                                    shell.player.playAt(index)
                            }
                        }
                    }
                    ColumnLayout {
                        visible: tabs.currentIndex === 3
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        ComboBox {
                            id: appearances
                            Layout.fillWidth: true
                            textRole: "name"
                            model: shell.plugins.items.filter(function(item) { return item.kind === "shell" })
                            onActivated: shell.plugins.shell = model[currentIndex].entry
                        }
                        Button { text: qsTr("Load QML manifest"); onClicked: openManifest.open() }
                        Button {
                            text: qsTr("Load native plugin")
                            visible: Qt.platform.os !== "android" && Qt.platform.os !== "ios"
                            onClicked: openNative.open()
                        }
                        Button {
                            text: qsTr("Remove selected appearance")
                            visible: appearances.currentIndex >= 0 && appearances.model[appearances.currentIndex].removable === true
                            onClicked: shell.plugins.remove(appearances.model[appearances.currentIndex].id)
                        }
                        ComboBox {
                            id: extensions
                            Layout.fillWidth: true
                            textRole: "name"
                            visible: count > 0
                            model: shell.plugins.items.filter(function(item) {
                                return item.kind === "page" || item.kind === "source" || item.kind === "settings"
                            })
                            onActivated: extensionDialog.showExtension(model[currentIndex])
                        }
                        Button { text: qsTr("Browse catalog"); visible: !!shell.plugins.catalog; onClicked: catalogDialog.open() }
                        Switch { text: qsTr("Light theme"); checked: !Constants.isDark; onToggled: Constants.themeMode = checked ? "light" : "dark" }
                        Switch { text: qsTr("Reduce motion"); checked: shell.reducedMotion; onToggled: shell.reducedMotion = checked }
                        Label { Layout.fillWidth: true; wrapMode: Text.WordWrap; text: shell.plugins.error }
                        Item { Layout.fillHeight: true }
                    }
                }
            }
        }

        RowLayout {
            visible: shell.compact && !shell.expanded
            Layout.fillWidth: true
            Repeater {
                model: [qsTr("Playing"), qsTr("Queue"), qsTr("Library"), qsTr("Plugins")]
                ToolButton {
                    required property int index
                    required property string modelData
                    Layout.fillWidth: true
                    text: modelData
                    highlighted: index === tabs.currentIndex
                    onClicked: tabs.currentIndex = index
                }
            }
        }

        Label {
            Layout.fillWidth: true
            text: shell.player.error
            visible: text.length > 0
            wrapMode: Text.WordWrap
            color: Constants.accent
        }
        RowLayout {
            Layout.fillWidth: true
            Label { text: shell.time(shell.player.position) }
            Slider {
                Layout.fillWidth: true
                from: 0
                to: Math.max(1, shell.player.duration)
                enabled: shell.player.seekable
                value: shell.player.position
                Accessible.name: qsTr("Playback position")
                onMoved: shell.player.seek(value)
            }
            Label { text: shell.time(shell.player.duration) }
        }
        RowLayout {
            Layout.fillWidth: true
            ToolButton {
                text: qsTr("Shuffle")
                checkable: true
                checked: shell.player.shuffle
                onToggled: shell.player.shuffle = checked
            }
            Item { Layout.fillWidth: true }
            ToolButton { text: "⏮"; Accessible.name: qsTr("Previous"); onClicked: shell.player.previous() }
            Button {
                text: shell.player.playing ? qsTr("Pause") : qsTr("Play")
                highlighted: true
                enabled: shell.player.index >= 0
                scale: down && !shell.reducedMotion ? 0.96 : 1
                Behavior on scale { NumberAnimation { duration: 110; easing.type: Easing.OutQuad } }
                onClicked: shell.player.toggle()
            }
            ToolButton { text: "⏭"; Accessible.name: qsTr("Next"); onClicked: shell.player.next() }
            Item { Layout.fillWidth: true }
            ToolButton {
                text: [qsTr("Repeat off"), qsTr("Repeat all"), qsTr("Repeat one")][shell.player.repeat]
                onClicked: shell.player.repeat = (shell.player.repeat + 1) % 3
            }
            Slider {
                visible: !shell.compact
                Layout.preferredWidth: 110
                value: shell.player.volume
                Accessible.name: qsTr("Volume")
                onMoved: shell.player.volume = value
            }
        }
    }

    ApplicationWindow {
        id: mini
        visible: false
        width: 330
        height: 116
        title: qsTr("YoungLion mini player")
        flags: Qt.Tool
        Material.theme: Constants.isDark ? Material.Dark : Material.Light
        Material.accent: Constants.accent
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 10
            Label { text: shell.player.title || qsTr("No track selected"); Layout.fillWidth: true; elide: Text.ElideRight }
            RowLayout {
                Button { text: qsTr("Previous"); onClicked: shell.player.previous() }
                Button { text: shell.player.playing ? qsTr("Pause") : qsTr("Play"); onClicked: shell.player.toggle() }
                Button { text: qsTr("Next"); onClicked: shell.player.next() }
            }
        }
    }
}
