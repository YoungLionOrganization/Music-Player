import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Dialogs
import QtQuick.Layouts
import MusicPlayer

Item {
    id: shell
    objectName: "defaultPlayerShell"
    required property var player
    required property var plugins
    property alias visualizationId: preferences.visualizationId
    property alias lowPowerMode: preferences.lowPowerMode

    function inspectTrack(url) {
        trackInfoLoader.active = true
        if (trackInfoLoader.item)
            trackInfoLoader.item.inspect(url)
    }
    Loader {
        id: trackInfoLoader
        active: false
        sourceComponent: Dialog {
            id: trackInfo
            title: qsTr("Track information")
            modal: true
            anchors.centerIn: Overlay.overlay
            width: Math.min(shell.width - 32, 420)
            height: Math.min(shell.height - 32, 490)
            standardButtons: Dialog.Close
            property url trackUrl
            property var metadata: ({})
            property bool loading: false
            property url artworkUrl
            readonly property string currentLyric: {
                const cues = metadata.timedLyrics
                if (!visible || !cues || !cues.length || !shell.player ||
                        String(shell.player.activeSource) !== String(trackUrl)) return ""
                const time = shell.player.position
                let lo = 0, hi = cues.length
                while (lo < hi) {
                    const mid = (lo + hi) >> 1
                    if (cues[mid].ms <= time) lo = mid + 1
                    else hi = mid
                }
                return lo ? cues[lo - 1].text : ""
            }
            function inspect(url) {
                trackUrl = url
                metadata = ({})
                artworkUrl = shell.player.trackArtwork(url)
                loading = true
                open()
                shell.player.requestTrackMetadata(url)
            }
            onAboutToHide: {
                metadata = ({})
                artworkUrl = ""
                trackUrl = ""
                loading = false
                shell.player.closeTrackDetails()
            }
            onClosed: Qt.callLater(function() { if (trackInfoLoader.item && !trackInfoLoader.item.visible) trackInfoLoader.active = false })
            Component.onDestruction: if (visible && shell.player) shell.player.closeTrackDetails()
            Connections {
                target: shell.player
                function onTrackDetailsClosed() {
                    if (trackInfo.visible && String(trackInfo.trackUrl)) trackInfo.close()
                }
                function onTrackMetadataReady(url, data) {
                    if (String(url) !== String(trackInfo.trackUrl)) return
                    trackInfo.metadata = data
                    trackInfo.loading = false
                }
                function onTrackArtworkReady(url, artwork) {
                    if (String(url) === String(trackInfo.trackUrl)) trackInfo.artworkUrl = artwork
                }
            }
            contentItem: ScrollView {
                id: detailsScroll
                contentWidth: availableWidth
                ColumnLayout {
                    width: detailsScroll.availableWidth
                    Image {
                        source: trackInfo.artworkUrl
                        visible: status === Image.Ready
                        Layout.preferredWidth: 144
                        Layout.preferredHeight: 144
                        Layout.alignment: Qt.AlignHCenter
                        asynchronous: true
                        cache: false
                        fillMode: Image.PreserveAspectFit
                    }
                    BusyIndicator { running: trackInfo.loading; visible: running; Layout.alignment: Qt.AlignHCenter }
                    component DetailText: Label {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        textFormat: Text.PlainText
                    }
                    DetailText { text: trackInfo.metadata.title || qsTr("No embedded title") }
                    DetailText { text: qsTr("Artist: %1").arg(trackInfo.metadata.artist || qsTr("Unknown")) }
                    DetailText { text: qsTr("Album: %1").arg(trackInfo.metadata.album || qsTr("Unknown")) }
                    DetailText { text: qsTr("Duration: %1 s").arg(Math.round((trackInfo.metadata.duration || 0) / 1000)) }
                    DetailText { visible: !!trackInfo.metadata.genre; text: qsTr("Genre: %1").arg(trackInfo.metadata.genre || "") }
                    DetailText { visible: !!trackInfo.metadata.composer; text: qsTr("Composer: %1").arg(trackInfo.metadata.composer || "") }
                    DetailText { visible: !!trackInfo.metadata.albumArtist; text: qsTr("Album artist: %1").arg(trackInfo.metadata.albumArtist || "") }
                    DetailText { visible: !!trackInfo.metadata.trackNumber; text: qsTr("Track: %1").arg(trackInfo.metadata.trackNumber || "") }
                    DetailText { visible: !!trackInfo.metadata.disc; text: qsTr("Disc: %1").arg(trackInfo.metadata.disc || "") }
                    DetailText { visible: !!trackInfo.metadata.copyright; text: qsTr("Copyright: %1").arg(trackInfo.metadata.copyright || "") }
                    DetailText { visible: !!trackInfo.metadata.codec; text: qsTr("Codec: %1").arg(trackInfo.metadata.codec || "") }
                    DetailText { visible: trackInfo.metadata.bitRate > 0; text: qsTr("%1 kbps").arg(Math.round((trackInfo.metadata.bitRate || 0) / 1000)) }
                    DetailText { visible: !!trackInfo.metadata.origin; text: qsTr("Origin: %1").arg(trackInfo.metadata.origin || "") }
                    DetailText { visible: !!trackInfo.metadata.generation; text: qsTr("Generation: %1").arg(trackInfo.metadata.generation || "") }
                    Repeater {
                        model: Object.keys(trackInfo.metadata.custom || {})
                        delegate: DetailText {
                            required property string modelData
                            text: qsTr("%1: %2").arg(modelData).arg((trackInfo.metadata.custom || {})[modelData] || "")
                        }
                    }
                    DetailText { visible: !!trackInfo.metadata.lyrics; text: qsTr("Lyrics"); font.bold: true }
                    DetailText {
                        visible: !!text
                        text: trackInfo.currentLyric
                        font.bold: true
                        color: Material.accent
                        Accessible.name: qsTr("Current lyric: %1").arg(text)
                    }
                    DetailText { visible: !!text; text: trackInfo.metadata.lyrics || "" }
                }
            }
        }
    }
    property int section: 0
    property int sectionBeforeQueue: 0
    property bool settingsOpen: false
    readonly property int browserSection: section === 0 ? 2 : section
    readonly property bool showingQueue: section === 1 && !settingsOpen
    readonly property bool showingPlaylists: section === 3 && !settingsOpen
    property string selectedPlaylist: ""
    readonly property bool hasEditablePlaylists: shell.player.editablePlaylists.length > 0
    readonly property bool selectedPlaylistReadOnly: shell.selectedPlaylist.length > 0 && shell.player.readOnlyPlaylist(shell.selectedPlaylist)
    readonly property bool selectedPlaylistFolderLinked: shell.selectedPlaylist.length > 0 && shell.player.isFolderLinkedPlaylist(shell.selectedPlaylist)
    readonly property color currentThemeAccent: Constants.accent
    onSelectedPlaylistChanged: player.selectPlaylistModel(selectedPlaylist)
    function verifyPlaylistRowGeometry() {
        const row = playlistTrackList.itemAtIndex(0)
        if (!row) return false
        const button = row.actionButton
        if (!button) return false
        const position = button.mapToItem(row, 0, 0)
        return button.width >= (shell.compact ? 44 : 36)
            && position.x >= 0 && position.y >= 0
            && position.x + button.width <= row.width + 0.5
            && position.y + button.height <= row.height + 0.5
    }
    function openPlaylist(name) {
        selectedPlaylist = name || ""
        switchSection(3)
    }
    function playlistResult(ok, message) {
        feedback = ok ? message : player.error
        dismissFeedback.restart()
    }
    function playlistCreated(name) {
        playlistResult(name.length > 0, qsTr("Playlist created"))
        if (name.length > 0)
            openPlaylist(name)
    }
    Connections {
        target: shell.player
        function onPlaylistsChanged() {
            if (shell.selectedPlaylist.length && !shell.player.playlists.includes(shell.selectedPlaylist))
                shell.selectedPlaylist = ""
        }
        function onFolderPlaylistCreated(name) { shell.playlistCreated(name) }
        function onLibraryScanFinished(success) { shell.playlistResult(success, qsTr("Music library updated")) }
    }
    readonly property bool compactBrowsing: compact && (section !== 0 || settingsOpen) && !expanded

    function switchSection(nextSection) {
        if (nextSection === 1 && section !== 1)
            sectionBeforeQueue = section
        section = nextSection
        settingsOpen = false
    }

    function toggleQueue() {
        switchSection(showingQueue ? sectionBeforeQueue : 1)
    }
    Timer {
        id: librarySearchDelay
        interval: 160
        onTriggered: shell.player.setLibraryFilter(search.text)
    }
    readonly property string repeatLabel: [qsTr("Repeat off"), qsTr("Repeat all"), qsTr("Repeat one")][player.repeat]
    property string feedback: ""
    readonly property color logoColor: preferences.customLogoColor || Constants.accent

    Settings {
        id: preferences
        category: "Appearance"
        property bool lightTheme: false
        property bool reduceMotion: false
        property bool lowPowerMode: false
        property string customLogoColor: ""
        property string visualizationId: "builtin:spectrum"
        onReduceMotionChanged: Constants.reduceMotion = reduceMotion
        onLightThemeChanged: Constants.themeMode = lightTheme ? "light" : "dark"
        Component.onCompleted: {
            Constants.themeMode = lightTheme ? "light" : "dark"
            Constants.reduceMotion = reduceMotion
        }
    }

    Timer {
        id: dismissFeedback
        interval: 2500
        onTriggered: shell.feedback = ""
    }

    function enqueueFromLibrary(url) {
        player.enqueue(url)
        feedback = qsTr("Added to the queue")
        dismissFeedback.restart()
    }

    readonly property bool compact: width < 820
    readonly property bool shortViewport: !compact && height < 410
    readonly property Item stageAction: player.index >= 0 ? visualMode : openAudioFiles
    readonly property Item transportAction: compactBrowsing ? compactTitle
                                           : playPause.enabled ? playPause : playbackOptions
    readonly property Item browserAction: settingsOpen ? settingsButton
                                         : desktopNav.visible ? (showingPlaylists ? playlistsTab : showingQueue ? queueTab : libraryTab)
                                         : showingPlaylists ? newPlaylistButton : search.visible ? search : compactNav.currentItem
    property bool expanded: false
    property int priorVisibility: Window.Windowed
    property bool sceneControlsAwake: true
    readonly property var sceneFocus: shell.Window.window?.activeFocusItem
    readonly property bool sceneKeyboardFocus: sceneFocus?.focusReason === Qt.TabFocusReason
                                               || sceneFocus?.focusReason === Qt.BacktabFocusReason
                                               || sceneFocus?.focusReason === Qt.ShortcutFocusReason
    readonly property bool scenePopupOpen: visualMode.popup.visible || playbackMenu.visible || volumePopup.visible
    readonly property bool showSceneControls: !expanded || sceneControlsAwake || sceneKeyboardFocus || scenePopupOpen
    readonly property var visualizations: [
        { key: "builtin:spectrum", name: qsTr("Spectrum") },
        { key: "builtin:waveform", name: qsTr("Waveform") },
        { key: "builtin:orbit", name: qsTr("Orbit"), mode: "orbit" },
        { key: "builtin:waterfall", name: qsTr("Waterfall"), mode: "waterfall" },
        { key: "builtin:vectorscope", name: qsTr("Vectorscope"), mode: "vectorscope" },
        { key: "builtin:nebula", name: qsTr("Nebula Sphere"), mode: "nebula" }
    ].concat(plugins.items.filter(item => item.kind === "visualizer").map(item => ({
        key: "plugin:" + item.id,
        name: item.name,
        entry: item.entry
    })))
    readonly property var visualEffect: visualizations.find(effect => effect.key === preferences.visualizationId)
                                       || visualizations[0]

    function restoreVisualization() {
        if (visualEffect.key !== preferences.visualizationId)
            preferences.visualizationId = "builtin:spectrum"
    }

    onVisualizationsChanged: Qt.callLater(restoreVisualization)
    Component.onCompleted: restoreVisualization()

    function revealSceneControls() {
        if (!expanded)
            return
        sceneControlsAwake = true
        sceneTimeout.restart()
    }

    Timer {
        id: sceneTimeout
        interval: 3000
        onTriggered: {
            if (!shell.scenePopupOpen && !shell.sceneKeyboardFocus)
                shell.forceActiveFocus(Qt.OtherFocusReason)
            shell.sceneControlsAwake = false
        }
    }

    onScenePopupOpenChanged: if (expanded) revealSceneControls()
    HoverHandler { onPointChanged: shell.revealSceneControls() }
    TapHandler { onPressedChanged: if (pressed) shell.revealSceneControls() }
    Keys.onPressed: event => {
        if (expanded && !showSceneControls && event.key !== Qt.Key_Escape && event.key !== Qt.Key_Back) {
            revealSceneControls()
            visualMode.forceActiveFocus(Qt.ShortcutFocusReason)
            event.accepted = true
        }
    }

    function toggleVisualization() {
        const window = shell.Window.window
        if (!window)
            return
        if (expanded) {
            expanded = false
            sceneTimeout.stop()
            window.visibility = priorVisibility
            fullScreenButton.forceActiveFocus(Qt.ShortcutFocusReason)
        } else {
            priorVisibility = window.visibility
            expanded = true
            window.showFullScreen()
            revealSceneControls()
        }
    }

    function time(milliseconds) {
        const seconds = Math.max(0, Math.floor(milliseconds / 1000))
        return Math.floor(seconds / 60) + ":" + String(seconds % 60).padStart(2, "0")
    }

    function artwork(name) {
        return Qt.resolvedUrl("images/younglion/" + name + ".png")
    }

    function accentArtwork(name) {
        return artwork(Constants.luminance(Constants.textOnPrimary) < 0.5 ? name + "-ink" : name)
    }

    component ThemeSurface: Rectangle {
        radius: 12
        color: Constants.surfaceRaised
        border.color: Constants.borderStrong
    }

    component ThemeMenuItem: MenuItem {
        id: row
        property bool selected: checked
        implicitHeight: 48
        hoverEnabled: true
        icon.width: 20
        icon.height: 20
        icon.color: enabled ? Constants.iconPrimary : Constants.iconDisabled
        Material.foreground: enabled ? Constants.textPrimary : Constants.textDisabled
        Material.accent: Constants.accent

        indicator: Label {
            x: row.mirrored ? row.width - width - row.rightPadding : row.leftPadding
            anchors.verticalCenter: parent.verticalCenter
            visible: row.checkable || row.selected
            text: row.selected ? "✓" : " "
            color: Constants.accent
            width: 18
            horizontalAlignment: Text.AlignHCenter
        }

        background: Rectangle {
            implicitWidth: 200
            radius: 7
            color: row.down ? Constants.surfacePressed
                 : row.selected ? Constants.surfaceSelected
                 : row.hovered ? Constants.surfaceHover : "transparent"
            border.width: row.highlighted || row.visualFocus ? 2 : 0
            border.color: Constants.focusRing
        }
    }

    component ThemeComboBox: ComboBox {
        id: selector
        property int minimumPopupWidth: 216
        padding: 12
        hoverEnabled: true
        implicitHeight: 48
        Material.foreground: Constants.textPrimary
        Material.accent: Constants.accent

        contentItem: Label {
            text: selector.displayText
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
            color: selector.enabled ? Constants.textPrimary : Constants.textDisabled
        }

        background: Rectangle {
            implicitWidth: 96
            radius: 8
            color: !selector.enabled ? Constants.surfaceDisabled
                 : selector.down ? Constants.surfacePressed
                 : selector.hovered ? Constants.surfaceHover : Constants.surface
            border.width: selector.visualFocus || selector.down ? 2 : 1
            border.color: selector.visualFocus || selector.down ? Constants.focusRing : Constants.borderStrong
        }

        delegate: ThemeMenuItem {
            required property int index
            width: ListView.view.width
            text: selector.textAt(index)
            checkable: true
            checked: selector.currentIndex === index
            selected: selector.currentIndex === index
            highlighted: selector.highlightedIndex === index
        }

        popup: Popup {
            y: selector.height + 4
            x: selector.mirrored ? selector.width - width : 0
            margins: 8
            padding: 5
            width: Math.min(Math.max(selector.width, selector.minimumPopupWidth), selector.Window.width - 16)
            height: Math.min(popupList.implicitHeight + topPadding + bottomPadding,
                             Math.max(58, selector.Window.height - 16))
            Material.theme: Constants.isDark ? Material.Dark : Material.Light
            Material.background: Constants.surfaceRaised
            Material.foreground: Constants.textPrimary
            Material.accent: Constants.accent
            background: ThemeSurface {}

            enter: Transition {
                NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Constants.reduceMotion ? 0 : 140 }
            }
            exit: Transition {
                NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Constants.reduceMotion ? 0 : 120 }
            }

            contentItem: ListView {
                id: popupList
                clip: true
                implicitHeight: contentHeight
                model: selector.delegateModel
                currentIndex: selector.highlightedIndex
                highlightMoveDuration: 0

                ScrollBar.vertical: ScrollBar {
                    contentItem: Rectangle {
                        implicitWidth: 4
                        implicitHeight: 24
                        radius: 2
                        color: Constants.textSecondary
                        opacity: parent.active ? 0.85 : 0
                    }
                }
            }
        }
    }

    component ThemeMenu: Menu {
        popupType: Popup.Item
        margins: 8
        horizontalPadding: 5
        verticalPadding: 5
        width: parent && parent.Window.window ? Math.min(implicitWidth, parent.Window.width - 16) : implicitWidth
        height: parent && parent.Window.window ? Math.min(implicitHeight, parent.Window.height - 16) : implicitHeight
        Material.theme: Constants.isDark ? Material.Dark : Material.Light
        Material.foreground: Constants.textPrimary
        Material.accent: Constants.accent

        background: ThemeSurface { implicitWidth: 208 }
        delegate: ThemeMenuItem {}
        enter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Constants.reduceMotion ? 0 : 140 }
        }
        exit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Constants.reduceMotion ? 0 : 120 }
        }
    }

    component ThemeDialog: Dialog {
        modal: true
        focus: true
        Material.theme: Constants.isDark ? Material.Dark : Material.Light
        Material.background: Constants.surfaceRaised
        Material.foreground: Constants.textPrimary
        Material.accent: Constants.accent
        background: ThemeSurface {}
        enter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Constants.reduceMotion ? 0 : 140 }
        }
        exit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Constants.reduceMotion ? 0 : 120 }
        }
    }

    component ThemeTextField: TextField {
        placeholderTextColor: Constants.textPlaceholder
    }

    component ThemeToolTip: ToolTip {
        delay: 600
        timeout: 4000
        padding: 8
        Material.theme: Constants.isDark ? Material.Dark : Material.Light
        Material.foreground: Constants.textInverted
        background: Rectangle {
            radius: 6
            color: Constants.surfaceInverted
            border.color: Constants.borderStrong
        }
        enter: Transition {}
        exit: Transition {}
    }

    component ArtworkButton: ToolButton {
        id: artworkButton
        implicitWidth: Math.max(48, implicitContentWidth + leftPadding + rightPadding)
        implicitHeight: Math.max(48, implicitContentHeight + topPadding + bottomPadding)
        padding: 8
        display: AbstractButton.IconOnly
        icon.width: 28
        icon.height: 28
        icon.color: enabled ? (checked ? Constants.accent : Constants.textPrimary) : Constants.textDisabled

        background: Rectangle {
            radius: 12
            color: !artworkButton.enabled ? "transparent"
                 : artworkButton.down ? Constants.surfacePressed
                 : artworkButton.checked ? Constants.surfaceSelected
                 : artworkButton.hovered ? Constants.surfaceHover : "transparent"
            border.width: artworkButton.visualFocus ? 2 : artworkButton.checked ? 1 : 0
            border.color: artworkButton.visualFocus ? Constants.focusRing : Constants.accent
        }

        ThemeToolTip {
            visible: artworkButton.hovered && artworkButton.display === AbstractButton.IconOnly
                     && artworkButton.Accessible.name.length > 0
            text: artworkButton.Accessible.name
        }
    }

    // List rows have tighter geometry than transport controls. Draw the
    // ellipsis directly without allocating a Tooltip popup or Repeater per row.
    component RowMenuButton: ToolButton {
        id: rowMenuButton
        readonly property int targetSize: shell.compact ? 44 : 36
        implicitWidth: targetSize
        implicitHeight: targetSize
        Layout.minimumWidth: targetSize
        Layout.preferredWidth: targetSize
        Layout.preferredHeight: targetSize
        Layout.alignment: Qt.AlignVCenter
        padding: 0
        topInset: 0
        bottomInset: 0
        display: AbstractButton.IconOnly

        background: Rectangle {
            radius: 12
            color: !rowMenuButton.enabled ? "transparent"
                 : rowMenuButton.down ? Constants.surfacePressed
                 : rowMenuButton.checked ? Constants.surfaceSelected
                 : rowMenuButton.hovered ? Constants.surfaceHover : "transparent"
            border.width: rowMenuButton.visualFocus ? 2 : rowMenuButton.checked ? 1 : 0
            border.color: rowMenuButton.visualFocus ? Constants.focusRing : Constants.accent
        }

        contentItem: Item {
            Row {
                anchors.centerIn: parent
                spacing: 3
                Rectangle {
                    width: 4; height: 4; radius: 2
                    color: rowMenuButton.enabled ? Constants.textSecondary : Constants.textDisabled
                }
                Rectangle {
                    width: 4; height: 4; radius: 2
                    color: rowMenuButton.enabled ? Constants.textSecondary : Constants.textDisabled
                }
                Rectangle {
                    width: 4; height: 4; radius: 2
                    color: rowMenuButton.enabled ? Constants.textSecondary : Constants.textDisabled
                }
            }
        }
    }

    component ThemeButton: Button {
        id: themedButton
        Material.foreground: enabled ? Constants.textPrimary : Constants.textDisabled
        Material.background: Constants.controlSurface
        Material.accent: Constants.accent
        topInset: 0
        bottomInset: 0
        leftPadding: 14
        rightPadding: 14
        background: Rectangle {
            implicitWidth: 64
            implicitHeight: 40
            radius: 12
            color: !themedButton.enabled ? Constants.surfaceDisabled
                 : themedButton.down ? Constants.surfacePressed
                 : themedButton.checked ? Constants.surfaceSelected
                 : themedButton.hovered ? Constants.surfaceHover : Constants.controlSurface
            border.width: themedButton.visualFocus || themedButton.checked ? 2 : 1
            border.color: themedButton.visualFocus || themedButton.checked
                          ? Constants.focusRing : Constants.borderSubtle
        }
    }

    component AccentButton: Button {
        id: action
        property real labelWidthLimit: Infinity
        readonly property bool hasArtwork: icon.source.toString() !== ""
        readonly property int artworkSize: 26
        readonly property int labelPadding: 14
        readonly property real labeledWidth: labelMetrics.advanceWidth + 2 * labelPadding
                                            + (hasArtwork ? artworkSize + spacing : 0)
        display: hasArtwork && labeledWidth > labelWidthLimit ? AbstractButton.IconOnly
                                                             : AbstractButton.TextBesideIcon
        implicitWidth: Math.max(48, implicitContentWidth + leftPadding + rightPadding)
        implicitHeight: Math.max(48, implicitContentHeight + topPadding + bottomPadding)
        topInset: 0
        bottomInset: 0
        spacing: 8
        leftPadding: display === AbstractButton.IconOnly ? 0 : labelPadding
        rightPadding: leftPadding
        verticalPadding: 6
        font.weight: Font.DemiBold

        TextMetrics {
            id: labelMetrics
            font: action.font
            text: action.text
        }

        ThemeToolTip {
            visible: action.hovered && action.display === AbstractButton.IconOnly
            text: action.text
        }

        contentItem: Item {
            implicitWidth: actionContents.implicitWidth
            implicitHeight: actionContents.implicitHeight

            RowLayout {
                id: actionContents
                anchors.centerIn: parent
                width: Math.min(implicitWidth, parent.width)
                spacing: action.spacing
                layoutDirection: action.mirrored ? Qt.RightToLeft : Qt.LeftToRight

                Image {
                    visible: action.hasArtwork
                    source: action.icon.source
                    sourceSize: Qt.size(48, 48)
                    Layout.preferredWidth: action.artworkSize
                    Layout.preferredHeight: action.artworkSize
                    fillMode: Image.PreserveAspectFit
                    opacity: action.enabled ? 1 : 0.45
                }
                Label {
                    visible: action.display !== AbstractButton.IconOnly
                    Layout.fillWidth: true
                    text: action.text
                    font: action.font
                    color: action.enabled ? Constants.textOnPrimary : Constants.textDisabled
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
            }
        }

        background: Rectangle {
            radius: 12
            color: !action.enabled ? Constants.surfaceDisabled
                 : action.down ? Constants.accentPressed
                 : action.hovered ? Constants.accentHover : Constants.accent
            border.width: action.visualFocus ? 2 : 0
            border.color: Constants.textOnPrimary
        }
    }

    function openThemeColorDialog() {
        themeColorDialogLoader.active = true
        if (themeColorDialogLoader.item) {
            themeColorDialogLoader.item.selectedColor = Constants.chosenAccent
            themeColorDialogLoader.item.open()
        }
    }
    Loader {
        id: themeColorDialogLoader
        active: false
        sourceComponent: ColorDialog {
            title: qsTr("General theme color")
            onAccepted: {
                function hex(channel) { return Math.round(channel * 255).toString(16).padStart(2, "0") }
                Constants.customAccent = "#" + hex(selectedColor.r) + hex(selectedColor.g) + hex(selectedColor.b)
            }
        }
    }
    function openLogoColorDialog() {
        logoColorDialogLoader.active = true
        if (logoColorDialogLoader.item) {
            logoColorDialogLoader.item.selectedColor = shell.logoColor
            logoColorDialogLoader.item.open()
        }
    }
    Loader {
        id: logoColorDialogLoader
        active: false
        sourceComponent: ColorDialog {
            title: qsTr("Logo color")
            onAccepted: preferences.customLogoColor = selectedColor.toString()
        }
    }

    FileDialog {
        id: openTracks
        title: qsTr("Open audio files")
        fileMode: FileDialog.OpenFiles
        // Android providers can report an audio MIME alias that differs from Qt's extension mapping.
        nameFilters: Qt.platform.os === "android" ? []
                     : [qsTr("Audio files (*.mp3 *.flac *.ogg *.opus *.wav *.m4a *.aac *.wma *.aiff *.alac)"),
                        qsTr("All files (*)")]
        onAccepted: shell.player.enqueueMany(selectedFiles)
    }
    FileDialog {
        id: addLibraryFiles
        title: qsTr("Add music to library")
        fileMode: FileDialog.OpenFiles
        nameFilters: openTracks.nameFilters
        onAccepted: {
            shell.player.addLibraryTracksAsync(selectedFiles)
            shell.switchSection(2)
        }
    }
    function openWatchedFolderDialog() {
        watchedFolderLoader.active = true
        if (watchedFolderLoader.item) watchedFolderLoader.item.open()
    }
    Loader {
        id: watchedFolderLoader
        active: false
        sourceComponent: FolderDialog {
            title: qsTr("Watch a local music folder")
            onAccepted: shell.player.watchFolder(selectedFolder)
        }
    }
    FolderDialog {
        id: openFolder
        onAccepted: shell.player.scanFolder(selectedFolder)
    }
    function openQueueGroups() {
        queueGroupsLoader.active = true
        if (queueGroupsLoader.item) queueGroupsLoader.item.open()
    }
    Loader {
        id: queueGroupsLoader
        active: false
        sourceComponent: ThemeDialog {
            anchors.centerIn: Overlay.overlay
            title: qsTr("Queue groups")
            width: Math.min(shell.width - 24, 480)
            standardButtons: Dialog.Close
            onClosed: Qt.callLater(function() { if (queueGroupsLoader.item && !queueGroupsLoader.item.visible) queueGroupsLoader.active = false })
            contentItem: ListView {
                implicitHeight: Math.min(360, Math.max(60, contentHeight))
                clip: true
                model: shell.player.queueGroups
                ScrollBar.vertical: ScrollBar {}
                delegate: ItemDelegate {
                    id: queueGroupItem
                    required property var modelData
                    required property int index
                    width: Math.max(0, ListView.view.width - 12)
                    implicitHeight: 100
                    padding: 8
                    background: Rectangle {
                        radius: 8
                        color: queueGroupItem.hovered ? Constants.surfaceHover : "transparent"
                        border.width: queueGroupItem.visualFocus ? 2 : 0
                        border.color: Constants.focusRing
                    }
                    contentItem: ColumnLayout {
                        spacing: 3
                        Label {
                            Layout.fillWidth: true
                            text: queueGroupItem.modelData.name
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            color: Constants.textSecondary
                            elide: Text.ElideRight
                            text: queueGroupItem.modelData.linked ? qsTr("Live · %1 tracks").arg(queueGroupItem.modelData.count) : qsTr("%1 tracks").arg(queueGroupItem.modelData.count)
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 3
                            Item { Layout.fillWidth: true; Layout.minimumWidth: 0 }
                            ToolButton {
                                Layout.preferredWidth: 32
                                Layout.preferredHeight: 32
                                padding: 0
                                text: "↑"
                                enabled: queueGroupItem.index > 0
                                Accessible.name: qsTr("Move queue group up")
                                onClicked: shell.player.moveQueueGroup(queueGroupItem.index, queueGroupItem.index - 1)
                            }
                            ToolButton {
                                Layout.preferredWidth: 32
                                Layout.preferredHeight: 32
                                padding: 0
                                text: "↓"
                                enabled: queueGroupItem.index + 1 < shell.player.queueGroups.length
                                Accessible.name: qsTr("Move queue group down")
                                onClicked: shell.player.moveQueueGroup(queueGroupItem.index, queueGroupItem.index + 1)
                            }
                            ToolButton {
                                visible: queueGroupItem.modelData.linked
                                Layout.preferredHeight: 32
                                text: qsTr("Unlink")
                                onClicked: shell.player.unlinkQueueGroup(queueGroupItem.index)
                            }
                            ToolButton {
                                Layout.preferredHeight: 32
                                text: qsTr("Remove")
                                onClicked: shell.player.removeQueueGroup(queueGroupItem.index)
                            }
                        }
                    }
                }
            }
        }
    }
    function openResonanceHistoryDialog() {
        openResonanceHistoryLoader.active = true
        if (openResonanceHistoryLoader.item) openResonanceHistoryLoader.item.open()
    }
    Loader {
        id: openResonanceHistoryLoader
        active: false
        sourceComponent: FileDialog {
            title: qsTr("Select Resonance Studio history.json")
            fileMode: FileDialog.OpenFile
            nameFilters: [qsTr("JSON files (*.json)"), qsTr("All files (*)")]
            onAccepted: shell.player.setResonanceHistory(selectedFile)
        }
    }
    function openManifestDialog() {
        openManifestLoader.active = true
        if (openManifestLoader.item) openManifestLoader.item.open()
    }
    Loader {
        id: openManifestLoader
        active: false
        sourceComponent: FileDialog {
            nameFilters: [qsTr("Plugin manifest (*.json)")]
            onAccepted: shell.plugins.loadManifest(selectedFile)
        }
    }
    function openNativeDialog() {
        openNativeLoader.active = true
        if (openNativeLoader.item) openNativeLoader.item.open()
    }
    Loader {
        id: openNativeLoader
        active: false
        sourceComponent: FileDialog {
            nameFilters: [qsTr("Plugin library (*.so *.dll *.dylib)")]
            onAccepted: shell.plugins.loadNative(selectedFile)
        }
    }
    ThemeDialog {
        id: createPlaylistDialog
        objectName: "createPlaylistDialog"
        property string mode: "empty"
        property bool liveLinkInfoOpen: false
        anchors.centerIn: parent
        width: Math.min(parent.width - 24, 400)
        contentWidth: Math.max(1, width - leftPadding - rightPadding)
        title: mode === "folder" ? qsTr("Playlist from folder") : mode === "import" ? qsTr("Import playlist") : qsTr("New playlist")
        standardButtons: Dialog.Ok | Dialog.Cancel
        function begin(nextMode) {
            mode = nextMode
            newPlaylistName.clear()
            playlistRecursive.checked = true
            playlistLiveLink.checked = false
            liveLinkInfoOpen = false
            open()
        }
        onOpened: newPlaylistName.forceActiveFocus()
        contentItem: ColumnLayout {
            ThemeTextField {
                id: newPlaylistName
                Layout.fillWidth: true
                placeholderText: createPlaylistDialog.mode === "folder" || createPlaylistDialog.mode === "import"
                                 ? qsTr("Name (optional)") : qsTr("Playlist name")
                Accessible.name: qsTr("Playlist name")
            }
            CheckBox {
                id: playlistRecursive
                visible: createPlaylistDialog.mode === "folder"
                text: qsTr("Include subfolders")
                checked: true
            }
            CheckBox {
                id: playlistLiveLink
                objectName: "playlistLiveLinkCheck"
                visible: createPlaylistDialog.mode === "folder"
                text: qsTr("Keep linked with folder")
                checked: false
            }
            ToolButton {
                id: liveLinkInfoToggle
                objectName: "playlistLiveLinkInfoToggle"
                visible: createPlaylistDialog.mode === "folder"
                flat: true
                Layout.alignment: Qt.AlignLeft
                icon.source: shell.artwork("info")
                icon.width: 16
                icon.height: 16
                icon.color: Constants.accent
                text: createPlaylistDialog.liveLinkInfoOpen ? qsTr("Hide details") : qsTr("What does this do?")
                onClicked: createPlaylistDialog.liveLinkInfoOpen = !createPlaylistDialog.liveLinkInfoOpen
            }
            Rectangle {
                id: liveLinkInfoBox
                objectName: "playlistLiveLinkInfoBox"
                visible: createPlaylistDialog.mode === "folder" && createPlaylistDialog.liveLinkInfoOpen
                Layout.fillWidth: true
                implicitHeight: liveLinkInfoLabel.implicitHeight + 16
                radius: 8
                color: Constants.surfaceSunken
                border.color: Constants.borderSubtle
                Label {
                    id: liveLinkInfoLabel
                    anchors.fill: parent
                    anchors.margins: 8
                    wrapMode: Text.WordWrap
                    color: Constants.textSecondary
                    font.pixelSize: 13
                    text: qsTr("New audio files added to this folder are detected automatically and added to the playlist without adding them manually. Existing tracks and files are never deleted.")
                }
            }
        }
        onAccepted: {
            const name = newPlaylistName.text.trim()
            if (mode === "folder") {
                folderPlaylistDialog.pendingName = name
                folderPlaylistDialog.recursive = playlistRecursive.checked
                folderPlaylistDialog.liveLink = playlistLiveLink.checked
                folderPlaylistDialog.open()
            } else if (mode === "import") {
                importPlaylistDialog.pendingName = name
                importPlaylistDialog.open()
            } else {
                const ok = mode === "queue" ? shell.player.savePlaylist(name) : shell.player.createPlaylist(name)
                shell.playlistCreated(ok ? name : "")
            }
        }
    }
    FolderDialog {
        id: folderPlaylistDialog
        property string pendingName
        property bool recursive: true
        property bool liveLink: false
        title: qsTr("Choose a music folder")
        onAccepted: shell.player.createFolderPlaylistAsync(pendingName, selectedFolder, recursive, liveLink)
    }
    FileDialog {
        id: importPlaylistDialog
        property string pendingName
        title: qsTr("Import playlist")
        fileMode: FileDialog.OpenFile
        nameFilters: Qt.platform.os === "android" ? [] : [qsTr("Playlists (*.m3u *.m3u8 *.pls)"), qsTr("All files (*)")]
        onAccepted: shell.playlistCreated(shell.player.importPlaylist(pendingName, selectedFile))
    }
    FileDialog {
        id: addPlaylistFiles
        property string targetName
        title: qsTr("Add tracks to playlist")
        fileMode: FileDialog.OpenFiles
        nameFilters: openTracks.nameFilters
        onAccepted: shell.playlistResult(shell.player.addToPlaylist(targetName, selectedFiles), qsTr("Tracks added"))
    }
    FileDialog {
        id: exportPlaylistDialog
        property string targetName
        title: qsTr("Export playlist")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "m3u8"
        nameFilters: [qsTr("UTF-8 playlist (*.m3u8)"), qsTr("M3U playlist (*.m3u)")]
        onAccepted: shell.playlistResult(shell.player.exportPlaylist(targetName, selectedFile), qsTr("Playlist exported"))
    }
    ThemeDialog {
        id: renamePlaylistDialog
        property string targetName
        anchors.centerIn: parent
        width: Math.min(parent.width - 24, 380)
        contentWidth: Math.max(1, width - leftPadding - rightPadding)
        title: qsTr("Rename playlist")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onOpened: { renamePlaylistField.text = targetName; renamePlaylistField.selectAll(); renamePlaylistField.forceActiveFocus() }
        contentItem: ThemeTextField {
            id: renamePlaylistField
            Accessible.name: qsTr("New playlist name")
        }
        onAccepted: {
            const name = renamePlaylistField.text.trim()
            const ok = shell.player.renamePlaylist(targetName, name)
            shell.playlistResult(ok, qsTr("Playlist renamed"))
            if (ok)
                shell.openPlaylist(name)
        }
    }
    ThemeDialog {
        id: playlistPicker
        property url trackUrl
        anchors.centerIn: parent
        width: Math.min(parent.width - 24, 380)
        contentWidth: Math.max(1, width - leftPadding - rightPadding)
        title: qsTr("Add to playlist")
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: ThemeComboBox {
            id: playlistDestination
            model: shell.player.editablePlaylists
            Accessible.name: qsTr("Choose playlist")
        }
        onAccepted: shell.playlistResult(shell.player.addToPlaylist(playlistDestination.currentText, [trackUrl]), qsTr("Track added to playlist"))
    }
    ThemeDialog {
        id: playlistConfirm
        objectName: "playlistDeleteDialog"
        anchors.centerIn: parent
        width: Math.min(parent.width - 24, 380)
        property string targetName
        title: qsTr("Delete playlist?")
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentWidth: Math.max(1, width - leftPadding - rightPadding)
        contentItem: Label {
            wrapMode: Text.WordWrap
            text: qsTr("Delete this saved playlist? Your music files will not be deleted.")
        }
        onAccepted: shell.playlistResult(shell.player.removePlaylist(targetName), qsTr("Playlist deleted"))
    }
    ThemeDialog {
        id: streamDialog
        anchors.centerIn: parent
        width: Math.min(parent.width - 24, 440)
        contentWidth: Math.max(1, width - leftPadding - rightPadding)
        title: qsTr("Add stream")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onOpened: streamUrl.forceActiveFocus()
        onClosed: streamUrl.clear()
        onAccepted: {
            shell.player.enqueueStream(streamUrl.text)
        }
        contentItem: ThemeTextField { id: streamUrl; placeholderText: "https://"; Accessible.name: qsTr("Stream URL"); inputMethodHints: Qt.ImhUrlCharactersOnly }
    }
    function openCatalogDialog() {
        catalogLoader.active = true
        if (catalogLoader.item) catalogLoader.item.open()
    }
    Loader {
        id: catalogLoader
        active: false
        sourceComponent: ThemeDialog {
            id: catalogDialog
            anchors.centerIn: Overlay.overlay
            width: Math.min(shell.width - 24, 560)
            height: Math.min(shell.height - 24, 610)
            title: qsTr("Plugin catalog")
            standardButtons: Dialog.Close
            readonly property var catalog: shell.plugins.catalog
            onClosed: Qt.callLater(function() { if (catalogLoader.item && !catalogLoader.item.visible && !confirmInstall.visible) catalogLoader.active = false })

            ColumnLayout {
                anchors.fill: parent
                ThemeTextField {
                    id: catalogUrl
                    Layout.fillWidth: true
                    placeholderText: qsTr("Catalog URL")
                }
                ScrollView {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 90
                    TextArea { id: catalogKey; placeholderText: qsTr("Catalog public key (PEM)"); placeholderTextColor: Constants.textPlaceholder; wrapMode: TextEdit.Wrap }
                }
                ThemeButton {
                    text: qsTr("Refresh")
                    enabled: !!catalogDialog.catalog && !catalogDialog.catalog.busy
                    onClicked: catalogDialog.catalog.refresh(catalogUrl.text, catalogKey.text)
                }
                ThemeTextField { id: catalogSearch; Layout.fillWidth: true; placeholderText: qsTr("Find a plugin") }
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

            ThemeDialog {
                id: confirmInstall
                property int releaseIndex: -1
                anchors.centerIn: Overlay.overlay
                width: Math.min(shell.width - 24, 420)
                title: qsTr("Install plugin?")
                implicitHeight: 214
                standardButtons: Dialog.Ok | Dialog.Cancel
                contentItem: Label {
                    verticalAlignment: Text.AlignVCenter
                    wrapMode: Text.WordWrap
                    text: qsTr("This package can run code with your account's permissions. Install it if you trust the publisher.")
                }
                onAccepted: catalogDialog.catalog.install(releaseIndex)
            }
        }
    }

    function openExtension(contribution) {
        extensionLoader.active = true
        if (extensionLoader.item) extensionLoader.item.showExtension(contribution)
    }
    Loader {
        id: extensionLoader
        active: false
        sourceComponent: ThemeDialog {
            id: extensionDialog
            anchors.centerIn: Overlay.overlay
            width: Math.min(shell.width - 24, 720)
            height: Math.min(shell.height - 24, 580)
            standardButtons: Dialog.Close
            function showExtension(contribution) {
                title = contribution.name
                extensionView.setSource(contribution.entry, { player: shell.player, plugins: shell.plugins })
                open()
            }
            onClosed: {
                extensionView.source = ""
                Qt.callLater(function() { if (extensionLoader.item && !extensionLoader.item.visible) extensionLoader.active = false })
            }
            Loader { id: extensionView; anchors.fill: parent }
        }
    }

    Shortcut {
        sequences: ["Escape", "Back"]
        enabled: shell.expanded && !shell.scenePopupOpen
        onActivated: shell.toggleVisualization()
    }
    Shortcut {
        sequences: [StandardKey.Find]
        enabled: !shell.scenePopupOpen && !shell.expanded
        onActivated: {
            shell.switchSection(2)
            search.forceActiveFocus(Qt.ShortcutFocusReason)
            search.selectAll()
        }
    }
    Shortcut { sequences: [StandardKey.Open]; onActivated: openTracks.open() }
    Shortcut {
        sequence: "Ctrl+Space"
        enabled: shell.player.index >= 0
        onActivated: shell.player.toggle()
    }

    ColumnLayout {
        id: shellLayout
        anchors.fill: parent
        anchors.margins: shell.compact ? 12 : shell.shortViewport ? 8 : 24
        spacing: shell.compact || shell.shortViewport ? 8 : 16

        RowLayout {
            id: mainHeader
            visible: !shell.expanded
            Layout.fillWidth: true
            spacing: 8

            Image {
                source: "image://musicplayer-logo/" + shell.logoColor.toString().slice(1)
                sourceSize: Qt.size(72, 72)
                Layout.preferredWidth: shell.compact ? 30 : 36
                Layout.preferredHeight: shell.compact ? 30 : 36
                fillMode: Image.PreserveAspectFit
                cache: false
            }
            Label {
                text: shell.compact ? qsTr("YoungLion") : Constants.appName
                font.pixelSize: shell.shortViewport ? 20 : shell.compact ? 23 : 28
                font.weight: Font.DemiBold
                Layout.fillWidth: true
                elide: Text.ElideRight
            }
            ArtworkButton {
                id: openMini
                display: AbstractButton.TextOnly
                KeyNavigation.right: addMusic
                text: qsTr("Mini player")
                visible: !shell.compact && !Constants.preferTouch
                onClicked: shell.openMiniPlayer()
            }
            AccentButton {
                id: addMusic
                objectName: "addMusicButton"
                focus: true
                KeyNavigation.left: openMini.visible ? openMini : null
                KeyNavigation.right: settingsButton
                KeyNavigation.down: visualScene.visible ? shell.stageAction : shell.browserAction
                text: qsTr("Add music")
                labelWidthLimit: shell.width < 360 ? 48 : 144
                Accessible.name: text
                icon.source: shell.accentArtwork("plus")
                onClicked: addMenu.open()

                ThemeMenu {
                    id: addMenu
                    y: addMusic.height
                    ThemeMenuItem { text: qsTr("Add files to queue…"); icon.source: shell.artwork("file-audio"); onTriggered: openTracks.open() }
                    ThemeMenuItem { text: qsTr("Add files to library…"); icon.source: shell.artwork("music"); onTriggered: addLibraryFiles.open() }
                    ThemeMenuItem {
                        visible: Qt.platform.os !== "android" && Qt.platform.os !== "ios"
                        enabled: !shell.player.libraryBusy
                        text: shell.player.watchRoot ? qsTr("Stop watching folder") : qsTr("Watch a folder…")
                        icon.source: shell.artwork(shell.player.watchRoot ? "eye-off" : "eye")
                        Accessible.description: shell.player.watchRoot
                        onTriggered: {
                            if (shell.player.watchRoot) shell.player.watchFolder("")
                            else shell.openWatchedFolderDialog()
                        }
                    }
                    ThemeMenuItem { text: qsTr("Scan a folder…"); enabled: !shell.player.libraryBusy; icon.source: shell.artwork("folder-open"); onTriggered: openFolder.open() }
                    ThemeMenuItem {
                        text: shell.player.metadataIndexing ? qsTr("Cancel metadata indexing") : qsTr("Index local track metadata")
                        icon.source: shell.artwork(shell.player.metadataIndexing ? "x-circle" : "tag")
                        enabled: !shell.player.libraryBusy
                        onTriggered: {
                            if (shell.player.metadataIndexing) shell.player.cancelMetadataIndex()
                            else { shell.switchSection(2); shell.player.startMetadataIndex() }
                        }
                    }
                    ThemeMenuItem {
                        text: qsTr("Find music on this device…")
                        visible: Qt.platform.os === "android"
                        enabled: visible && !shell.player.libraryBusy
                        height: visible ? implicitHeight : 0
                        icon.source: shell.artwork("search")
                        onTriggered: { shell.switchSection(2); shell.player.scanDeviceMusic() }
                    }
                    ThemeMenuItem { text: qsTr("Add a stream…"); icon.source: shell.artwork("stream"); onTriggered: streamDialog.open() }
                    MenuSeparator {}
                    ThemeMenuItem { text: qsTr("Playlists…"); icon.source: shell.artwork("playlist"); onTriggered: shell.openPlaylist("") }
                    ThemeMenuItem {
                        text: qsTr("Folder to playlist…")
                        enabled: !shell.player.playlistBusy
                        icon.source: shell.artwork("folder-add")
                        onTriggered: { shell.openPlaylist(""); createPlaylistDialog.begin("folder") }
                    }
                }
            }
            ArtworkButton {
                id: settingsButton
                objectName: "settingsButton"
                KeyNavigation.left: addMusic
                KeyNavigation.down: shell.settingsOpen ? settingsCategories.itemAt(settingsPanel.category) : shell.browserAction
                text: qsTr("Settings")
                icon.source: shell.artwork("settings")
                display: shell.compact ? AbstractButton.IconOnly : AbstractButton.TextBesideIcon
                checkable: true
                checked: shell.settingsOpen
                Accessible.name: qsTr("Settings")
                onClicked: shell.settingsOpen = checked
            }
        }

        Item {
            id: workspace
            objectName: "animatedWorkspace"
            Layout.fillWidth: true
            Layout.fillHeight: true
            readonly property bool splitWorkspace: !shell.compact && !shell.expanded
            property real sceneReveal: splitWorkspace && shell.showingPlaylists ? 0 : 1
            readonly property real normalBrowserWidth: Math.min(shell.width * 0.43, 510)
            readonly property real desktopBrowserWidth: Math.max(0, width - sceneReveal * Math.max(0, width - normalBrowserWidth))
            readonly property real panelGap: splitWorkspace ? 16 * sceneReveal : 0
            readonly property real browserWidth: !browser.visible ? 0 : splitWorkspace ? desktopBrowserWidth : width
            readonly property real sceneWidth: !visualScene.visible ? 0 : Math.max(0, width - browserWidth - (browser.visible ? panelGap : 0))
            Behavior on sceneReveal {
                enabled: workspace.splitWorkspace && !Constants.reduceMotion
                NumberAnimation { duration: 320; easing.type: Easing.InOutCubic }
            }

            Rectangle {
                id: visualScene
                objectName: "visualSceneSurface"
                visible: workspace.splitWorkspace ? workspace.sceneReveal > 0.001 : !shell.compactBrowsing
                enabled: !shell.showingPlaylists || shell.expanded
                opacity: workspace.splitWorkspace ? workspace.sceneReveal : 1
                clip: true
                x: 0
                y: 0
                width: workspace.sceneWidth
                height: workspace.height
                radius: 18
                color: Constants.surface
                border.color: Constants.borderSubtle

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: shell.shortViewport ? 10 : shell.compact ? 14 : 24
                    spacing: 8
                    // Keep the contents readable as the clipped scene contracts.
                    anchors.rightMargin: Math.min(shell.shortViewport ? 10 : shell.compact ? 14 : 24, Math.max(0, visualScene.width / 4))
                    anchors.leftMargin: anchors.rightMargin

                    RowLayout {
                        Layout.fillWidth: true
                        enabled: shell.showSceneControls
                        opacity: shell.showSceneControls ? 1 : 0
                        Behavior on opacity { NumberAnimation { duration: preferences.reduceMotion ? 0 : 150 } }

                        Label {
                            text: qsTr("Now playing")
                            font.pixelSize: 14
                            font.weight: Font.DemiBold
                            color: Constants.accent
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                        }
                        ThemeComboBox {
                            id: visualMode
                            KeyNavigation.right: fullScreenButton
                            Keys.onPressed: event => {
                                if (popup.visible)
                                    return
                                if (event.key === Qt.Key_Up && !shell.expanded) {
                                    addMusic.forceActiveFocus(Qt.TabFocusReason)
                                    event.accepted = true
                                } else if (event.key === Qt.Key_Down) {
                                    shell.transportAction.forceActiveFocus(Qt.TabFocusReason)
                                    event.accepted = true
                                }
                            }
                            objectName: "visualizationSelector"
                            visible: shell.player.index >= 0
                            Layout.minimumWidth: 106
                            Layout.preferredWidth: shell.width < 360 ? 108
                                                   : Math.min(implicitWidth, visualScene.width * 0.48)
                            Layout.preferredHeight: 48
                            textRole: "name"
                            Accessible.name: qsTr("Visualization: %1").arg(shell.visualEffect.name)
                            model: shell.visualizations
                            valueRole: "key"
                            onActivated: index => preferences.visualizationId = shell.visualizations[index].key
                            onModelChanged: syncSelection()
                            Component.onCompleted: syncSelection()

                            function syncSelection() {
                                currentIndex = indexOfValue(shell.visualEffect.key)
                            }

                            Connections {
                                target: shell
                                function onVisualEffectChanged() { visualMode.syncSelection() }
                            }
                        }
                        ArtworkButton {
                            id: fullScreenButton
                            KeyNavigation.priority: KeyNavigation.BeforeItem
                            KeyNavigation.left: visualMode
                            KeyNavigation.right: browser.visible ? shell.browserAction : null
                            KeyNavigation.down: shell.transportAction
                            KeyNavigation.up: mainHeader.visible ? addMusic : null
                            Layout.preferredWidth: 48
                            Layout.preferredHeight: 48
                            Accessible.name: shell.expanded ? qsTr("Exit full screen") : qsTr("Full screen")
                            icon.source: shell.artwork(shell.expanded ? "minimize" : "maximize")
                            visible: shell.player.index >= 0 || shell.expanded
                            onClicked: shell.toggleVisualization()
                        }
                    }

                    Label {
                        visible: shell.player.index >= 0
                        text: shell.player.title
                        opacity: shell.showSceneControls ? 1 : 0
                        Behavior on opacity { NumberAnimation { duration: preferences.reduceMotion ? 0 : 150 } }
                        font.pixelSize: shell.shortViewport ? 22 : shell.compact ? 24 : 36
                        font.weight: Font.DemiBold
                        Layout.fillWidth: true
                        elide: Text.ElideMiddle
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        ColumnLayout {
                            anchors.centerIn: parent
                            width: parent.width
                            spacing: 8
                            visible: shell.player.index < 0

                            Image {
                                source: shell.artwork(Constants.isDark ? "music" : "music-ink")
                                sourceSize: Qt.size(96, 96)
                                Layout.alignment: Qt.AlignHCenter
                                Layout.preferredWidth: 44
                                Layout.preferredHeight: 44
                                visible: !shell.compact
                                fillMode: Image.PreserveAspectFit
                            }
                            Label {
                                text: qsTr("Play something")
                                font.pixelSize: shell.compact ? 23 : 34
                                font.weight: Font.DemiBold
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                            }
                            Label {
                                text: qsTr("Open an audio file or choose a track from your library.")
                                color: Constants.textSecondary
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                            }
                            AccentButton {
                                text: qsTr("Open audio files")
                                id: openAudioFiles
                                KeyNavigation.right: browser.visible ? shell.browserAction : null
                                KeyNavigation.up: addMusic
                                KeyNavigation.down: shell.transportAction
                                Layout.alignment: Qt.AlignHCenter
                                onClicked: openTracks.open()
                            }
                        }

                        Item {
                            id: visualStack
                            objectName: "visualizerStack"
                            anchors.fill: parent
                            readonly property bool stageActive: visible && visualScene.visible && shell.player.index >= 0
                            readonly property bool analysisActive: stageActive && !preferences.lowPowerMode && Window.window !== null
                                && Window.window.visible && Window.window.visibility !== Window.Minimized
                                && (Constants.mobileVisualBudget ? Qt.application.state === Qt.ApplicationActive
                                    : Qt.application.state !== Qt.ApplicationSuspended && Qt.application.state !== Qt.ApplicationHidden)
                            Binding {
                                target: shell.player
                                property: "visualizationActive"
                                value: visualStack.analysisActive
                                restoreMode: Binding.RestoreBindingOrValue
                            }
                            // Exactly one analysis mode is allowed, including during fades.
                            Binding {
                                target: shell.player
                                property: "liveAnalysisMode"
                                value: !visualStack.analysisActive ? 0
                                    : shell.visualEffect.mode === "waterfall" ? 1
                                    : shell.visualEffect.mode === "vectorscope" ? 2 : 0
                                restoreMode: Binding.RestoreBindingOrValue
                            }
                            Component {
                                id: spectrumEffect
                                Visualizer { player: shell.player; bars: true }
                            }
                            Component {
                                id: waveformEffect
                                Visualizer { player: shell.player; bars: false }
                            }
                            Component {
                                id: orbitEffect
                                IntegratedEffect { player: shell.player; mode: "orbit"; logoColor: shell.logoColor }
                            }
                            Component {
                                id: waterfallEffect
                                AnalysisEffect { player: shell.player; mode: "waterfall" }
                            }
                            Component {
                                id: vectorscopeEffect
                                AnalysisEffect { player: shell.player; mode: "vectorscope" }
                            }
                            Component {
                                id: nebulaEffect
                                NebulaSphere { player: shell.player }
                            }
                            Image {
                                objectName: "lowPowerArtwork"
                                anchors.centerIn: parent
                                width: Math.min(parent.width, parent.height, 112)
                                height: width
                                source: shell.artwork(Constants.isDark ? "music" : "music-ink")
                                sourceSize: Qt.size(192, 192)
                                fillMode: Image.PreserveAspectFit
                                visible: visualStack.stageActive && preferences.lowPowerMode
                            }
                            Repeater {
                                // Each mode has its own instance while transitioning.
                                // Outgoing built-ins freeze their final painted frame.
                                model: shell.visualizations
                                delegate: Loader {
                                    id: visualLayer
                                    required property var modelData
                                    readonly property bool selected: visualStack.stageActive && !preferences.lowPowerMode && shell.visualEffect.key === modelData.key
                                    readonly property bool builtin: modelData.key.indexOf("builtin:") === 0
                                    objectName: "visualLayer:" + modelData.key
                                    asynchronous: Constants.mobileVisualBudget
                                    anchors.fill: parent
                                    z: selected ? 1 : 0
                                    opacity: selected ? 1 : 0
                                    Behavior on opacity {
                                        enabled: Constants.smoothVisuals && !Constants.mobileVisualBudget && visualStack.stageActive && !preferences.lowPowerMode
                                        NumberAnimation { duration: Constants.visualFadeDuration; easing.type: Easing.InOutCubic }
                                    }
                                    active: visualStack.stageActive && !preferences.lowPowerMode && (selected || opacity > 0.001)
                                    visible: active
                                    sourceComponent: !builtin ? null
                                        : modelData.key === "builtin:spectrum" ? spectrumEffect
                                        : modelData.key === "builtin:waveform" ? waveformEffect
                                        : modelData.key === "builtin:orbit" ? orbitEffect
                                        : modelData.key === "builtin:waterfall" ? waterfallEffect
                                        : modelData.key === "builtin:vectorscope" ? vectorscopeEffect : nebulaEffect
                                    onActiveChanged: if (active && !builtin && !source.toString())
                                        setSource(modelData.entry, {player: shell.player})
                                    Binding {
                                        target: visualLayer.item
                                        property: "inputActive"
                                        value: visualLayer.selected
                                        when: visualLayer.builtin && visualLayer.item !== null
                                        restoreMode: Binding.RestoreNone
                                    }
                                    onStatusChanged: {
                                        if (status === Loader.Error && selected)
                                            Qt.callLater(function() {
                                                if (visualLayer.status === Loader.Error && visualLayer.selected)
                                                    preferences.visualizationId = "builtin:spectrum"
                                            })
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Pane {
                id: browser
                objectName: "libraryBrowser"
                visible: !shell.expanded && (!shell.compact || shell.compactBrowsing)
                x: workspace.width - width
                y: 0
                width: workspace.browserWidth
                height: workspace.height
                padding: shell.shortViewport ? 8 : 12

                background: Rectangle {
                    radius: 18
                    color: Constants.surface
                    border.color: Constants.borderSubtle
                }

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    TabBar {
                        id: desktopNav
                        visible: !shell.compact && !shell.settingsOpen
                        Layout.fillWidth: true
                        currentIndex: shell.browserSection === 3 ? 1 : shell.browserSection === 1 ? 2 : 0
                        background: Item {}
                        TabButton {
                            id: libraryTab
                            KeyNavigation.left: shell.stageAction
                            KeyNavigation.right: playlistsTab
                            KeyNavigation.up: settingsButton
                            Keys.onDownPressed: {
                                if (search.visible)
                                    search.forceActiveFocus(Qt.TabFocusReason)
                                else if (tracks.count > 0)
                                    tracks.focusTrack(tracks.currentIndex)
                                else
                                    emptyBrowserAction.forceActiveFocus(Qt.TabFocusReason)
                            }
                            text: qsTr("Library")
                            onClicked: shell.switchSection(2)
                        }
                        TabButton {
                            id: playlistsTab
                            text: qsTr("Playlists (%1)").arg(shell.player.playlists.length)
                            KeyNavigation.left: libraryTab
                            KeyNavigation.right: queueTab
                            KeyNavigation.up: settingsButton
                            KeyNavigation.down: newPlaylistButton
                            onClicked: shell.switchSection(3)
                        }
                        TabButton {
                            id: queueTab
                            KeyNavigation.left: playlistsTab
                            KeyNavigation.right: null
                            KeyNavigation.up: settingsButton
                            Keys.onDownPressed: {
                                if (search.visible)
                                    search.forceActiveFocus(Qt.TabFocusReason)
                                else if (tracks.count > 0)
                                    tracks.focusTrack(tracks.currentIndex)
                                else
                                    emptyBrowserAction.forceActiveFocus(Qt.TabFocusReason)
                            }
                            text: qsTr("Queue")
                            onClicked: shell.switchSection(1)
                        }
                    }

                    RowLayout {
                        visible: !shell.settingsOpen && !shell.showingPlaylists
                        Layout.fillWidth: true
                        Label {
                            text: shell.browserSection === 1 ? qsTr("Play queue") : qsTr("Music library")
                            font.pixelSize: 18
                            font.weight: Font.DemiBold
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                        }
                        Label {
                            readonly property int trackCount: shell.browserSection === 1
                                                              ? shell.player.queueCount : shell.player.libraryCount
                            text: trackCount === 1 ? qsTr("1 track") : qsTr("%1 tracks").arg(trackCount)
                            color: Constants.textSecondary
                        }
                        ArtworkButton {
                            visible: shell.showingQueue
                            enabled: shell.player.queueGroups.length > 0
                            icon.source: shell.artwork("playlist")
                            Accessible.name: qsTr("Manage queue groups")
                            onClicked: shell.openQueueGroups()
                        }
                        Button {
                            visible: shell.showingQueue
                            enabled: shell.player.queueGroups.length > 0
                            text: qsTr("Clear queue")
                            Accessible.name: text
                            onClicked: shell.player.clearQueue()
                        }
                    }

                    TabBar {
                        visible: shell.browserSection === 2 && !shell.settingsOpen
                        Layout.fillWidth: true
                        currentIndex: shell.player.libraryField
                        TabButton { text: qsTr("Tracks"); onClicked: shell.player.libraryField = 0 }
                        TabButton { text: qsTr("Artists"); onClicked: shell.player.libraryField = 1 }
                        TabButton { text: qsTr("Albums"); onClicked: shell.player.libraryField = 2 }
                    }
                    RowLayout {
                        visible: shell.browserSection === 2 && !shell.settingsOpen
                        Layout.fillWidth: true
                        ThemeTextField {
                            id: search
                            onTextChanged: librarySearchDelay.restart()
                            Keys.onDownPressed: {
                                if (tracks.count > 0)
                                    tracks.focusTrack(tracks.currentIndex)
                                else
                                    emptyBrowserAction.forceActiveFocus(Qt.TabFocusReason)
                            }
                            KeyNavigation.up: desktopNav.visible ? libraryTab : addMusic
                            Layout.fillWidth: true
                            placeholderText: shell.player.libraryField === 1 ? qsTr("Search artists")
                                : shell.player.libraryField === 2 ? qsTr("Search albums") : qsTr("Search tracks")
                            Accessible.name: qsTr("Search library")
                        }
                        ArtworkButton {
                            icon.source: shell.artwork("plus")
                            enabled: !shell.player.libraryBusy
                            Accessible.name: qsTr("Add files to library")
                            onClicked: addLibraryFiles.open()
                        }
                        ArtworkButton {
                            display: AbstractButton.IconOnly
                            text: qsTr("Scan folder")
                            enabled: !shell.player.libraryBusy
                            icon.source: shell.artwork("folder-open")
                            Accessible.name: text
                            onClicked: openFolder.open()
                        }
                    }

                    RowLayout {
                        visible: shell.browserSection === 2 && !shell.settingsOpen &&
                                 Qt.platform.os !== "android" && Qt.platform.os !== "ios"
                        Layout.fillWidth: true
                        Label {
                            text: shell.player.resonanceStatus
                            color: Constants.textSecondary
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            ToolTip.visible: hovered
                            ToolTip.text: text
                            HoverHandler { id: resonanceHover }
                            readonly property bool hovered: resonanceHover.hovered
                        }
                        RowMenuButton {
                            id: resonanceAction
                            Accessible.name: qsTr("Resonance Studio integration")
                            onClicked: resonanceMenu.open()
                            ThemeMenu {
                                id: resonanceMenu
                                x: resonanceAction.width - width
                                y: resonanceAction.height
                                ThemeMenuItem { text: qsTr("Select Studio history…"); icon.source: shell.artwork("file-text"); onTriggered: shell.openResonanceHistoryDialog() }
                                ThemeMenuItem { text: qsTr("Refresh Studio history"); icon.source: shell.artwork("refresh"); onTriggered: shell.player.refreshResonanceHistory() }
                                ThemeMenuItem { text: qsTr("Use automatic discovery"); icon.source: shell.artwork("discover"); onTriggered: shell.player.setResonanceHistory("") }
                            }
                        }
                    }

                    RowLayout {
                        visible: shell.browserSection === 2 && !shell.settingsOpen && shell.player.metadataIndexing
                        Layout.fillWidth: true
                        Label { Layout.fillWidth: true; text: shell.player.metadataIndexStatus; elide: Text.ElideRight }
                        Button { text: qsTr("Cancel"); onClicked: shell.player.cancelMetadataIndex() }
                    }

                    ColumnLayout {
                        visible: shell.browserSection === 2 && !shell.settingsOpen && shell.player.libraryBusy
                        Layout.fillWidth: true
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: shell.player.libraryImportStatus
                                elide: Text.ElideRight
                            }
                            Button {
                                text: qsTr("Cancel")
                                enabled: shell.player.libraryImportCancelable
                                onClicked: shell.player.cancelLibraryImport()
                            }
                        }
                        ProgressBar {
                            indeterminate: true
                            Layout.fillWidth: true
                            Accessible.name: qsTr("Scanning music library")
                        }
                    }

                    Item {
                        visible: !shell.settingsOpen && !shell.showingPlaylists
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        ThemeMenu {
                            id: libraryTrackMenu
                            property url trackUrl
                            property string trackTitle: ""
                            function openFor(anchor, data) {
                                trackUrl = data.url
                                trackTitle = data.title
                                const menuWidth = Math.max(width, implicitWidth, 208)
                                popup(anchor, anchor.width - menuWidth, anchor.height)
                            }
                            ThemeMenuItem {
                                text: qsTr("Select for Local Link…")
                                icon.source: shell.artwork("link")
                                onTriggered: linkPanel.select("", (linkPanel.playlist ? [] : linkPanel.chosen).concat(
                                    [{url: libraryTrackMenu.trackUrl, title: libraryTrackMenu.trackTitle}]))
                            }
                            ThemeMenuItem { text: qsTr("Add to queue"); icon.source: shell.artwork("plus"); onTriggered: shell.enqueueFromLibrary(libraryTrackMenu.trackUrl) }
                            ThemeMenuItem { text: qsTr("Track information…"); icon.source: shell.artwork("info"); onTriggered: shell.inspectTrack(libraryTrackMenu.trackUrl) }
                            ThemeMenuItem {
                                text: qsTr("Add to playlist…")
                                icon.source: shell.artwork("playlist-add")
                                enabled: shell.hasEditablePlaylists
                                onTriggered: { playlistPicker.trackUrl = libraryTrackMenu.trackUrl; playlistPicker.open() }
                            }
                        }

                        ThemeMenu {
                            id: queueTrackMenu
                            property int trackIndex: -1
                            property url trackUrl
                            property string trackTitle: ""
                            function openFor(anchor, idx, data) {
                                trackIndex = idx
                                trackUrl = data.url
                                trackTitle = data.title
                                const menuWidth = Math.max(width, implicitWidth, 208)
                                popup(anchor, anchor.width - menuWidth, anchor.height)
                            }
                            ThemeMenuItem {
                                text: qsTr("Select for Local Link…")
                                icon.source: shell.artwork("link")
                                onTriggered: linkPanel.select("", (linkPanel.playlist ? [] : linkPanel.chosen).concat(
                                    [{url: queueTrackMenu.trackUrl, title: queueTrackMenu.trackTitle}]))
                            }
                            ThemeMenuItem {
                                text: qsTr("Move up")
                                icon.source: shell.artwork("arrow-up")
                                enabled: queueTrackMenu.visible && queueTrackMenu.trackIndex >= 0 && shell.player.canMoveQueueTrack(queueTrackMenu.trackIndex, queueTrackMenu.trackIndex - 1)
                                onTriggered: shell.player.move(queueTrackMenu.trackIndex, queueTrackMenu.trackIndex - 1)
                            }
                            ThemeMenuItem {
                                text: qsTr("Move down")
                                icon.source: shell.artwork("arrow-down")
                                enabled: queueTrackMenu.visible && queueTrackMenu.trackIndex >= 0 && shell.player.canMoveQueueTrack(queueTrackMenu.trackIndex, queueTrackMenu.trackIndex + 1)
                                onTriggered: shell.player.move(queueTrackMenu.trackIndex, queueTrackMenu.trackIndex + 1)
                            }
                            ThemeMenuItem {
                                text: qsTr("Add to playlist…")
                                icon.source: shell.artwork("playlist-add")
                                enabled: shell.hasEditablePlaylists
                                onTriggered: { playlistPicker.trackUrl = queueTrackMenu.trackUrl; playlistPicker.open() }
                            }
                            ThemeMenuItem {
                                text: qsTr("Remove from queue")
                                icon.source: shell.artwork("trash")
                                enabled: queueTrackMenu.visible && queueTrackMenu.trackIndex >= 0 && shell.player.canRemoveQueueTrack(queueTrackMenu.trackIndex)
                                onTriggered: shell.player.remove(queueTrackMenu.trackIndex)
                            }
                        }

                        ListView {
                            id: tracks
                            objectName: "browserTracks"
                            function focusTrack(index) {
                                const row = Math.max(0, Math.min(count - 1, index))
                                currentIndex = row
                                positionViewAtIndex(row, ListView.Contain)
                                Qt.callLater(function() {
                                    tracks.itemAtIndex(row)?.forceActiveFocus(Qt.TabFocusReason)
                                })
                            }

                            anchors.fill: parent
                            clip: true
                            reuseItems: true
                            cacheBuffer: shell.compact ? 160 : 320
                            model: shell.browserSection === 1 ? shell.player.queueModel : shell.player.libraryModel
                            section.property: shell.browserSection === 1 ? "queueGroup" : ""
                            section.criteria: ViewSection.FullString
                            section.delegate: Rectangle {
                                id: queueSection
                                required property string section
                                readonly property int groupIndex: Number(section.substring(0,section.indexOf("|")))
                                readonly property var groupData: shell.player.queueGroups[groupIndex]
                                width: Math.max(0, tracks.width - 12)
                                height: 44
                                radius: 8
                                color: Constants.surfaceSelected
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    Label {
                                        Layout.fillWidth: true
                                        font.weight: Font.DemiBold
                                        text: queueSection.groupData ? queueSection.groupData.name : ""
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        color: Constants.textSecondary
                                        text: queueSection.groupData ? (queueSection.groupData.linked ? qsTr("Live · %1").arg(queueSection.groupData.count) : String(queueSection.groupData.count)) : ""
                                    }
                                    ToolButton {
                                        Layout.preferredWidth: 36
                                        Layout.preferredHeight: 36
                                        padding: 0
                                        text: "×"
                                        Accessible.name: qsTr("Remove queue group")
                                        onClicked: shell.player.removeQueueGroup(queueSection.groupIndex)
                                    }
                                }
                            }
                            ScrollBar.vertical: ScrollBar {}

                            delegate: ItemDelegate {
                                id: track
                                KeyNavigation.right: trackAction
                                KeyNavigation.left: visualScene.visible ? shell.stageAction : null
                                Keys.onUpPressed: {
                                    if (index > 0)
                                        tracks.focusTrack(index - 1)
                                    else if (search.visible)
                                        search.forceActiveFocus(Qt.TabFocusReason)
                                    else
                                        (queueTab.visible ? queueTab : addMusic).forceActiveFocus(Qt.TabFocusReason)
                                }
                                Keys.onDownPressed: {
                                    if (index + 1 < tracks.count)
                                        tracks.focusTrack(index + 1)
                                    else
                                        shell.transportAction.forceActiveFocus(Qt.TabFocusReason)
                                }
                                required property var trackData
                                required property int index
                                readonly property bool inLibrary: shell.browserSection !== 1
                                readonly property bool currentTrack: !inLibrary && index === shell.player.index
                                readonly property bool retryAvailable: !inLibrary && trackData.playbackFailed === true
                                text: retryAvailable ? qsTr("Retry %1").arg(trackData.title) : trackData.title
                                width: Math.max(0, ListView.view.width - 12)
                                implicitHeight: shell.compact ? 56 : 48
                                leftPadding: 10
                                rightPadding: 6
                                topPadding: 4
                                bottomPadding: 4
                                Accessible.name: retryAvailable ? text : qsTr("Play %1").arg(trackData.title)
                                background: Rectangle {
                                    radius: 10
                                    color: track.currentTrack ? Constants.surfaceSelected
                                         : track.down || track.hovered || track.visualFocus
                                             ? Constants.surfaceHover : "transparent"
                                    border.width: track.visualFocus ? 2 : 0
                                    border.color: Constants.accent
                                }

                                contentItem: RowLayout {
                                    spacing: 8
                                    Label {
                                        visible: !track.inLibrary
                                        Layout.preferredWidth: 36
                                        elide: Text.ElideRight
                                        text: track.currentTrack ? "" : String(track.index + 1)
                                        color: Constants.textMuted
                                        Image {
                                            visible: track.currentTrack
                                            anchors.centerIn: parent
                                            width: 20
                                            height: 20
                                            sourceSize: Qt.size(48, 48)
                                            source: shell.artwork(Constants.isDark ? "music" : "music-ink")
                                            fillMode: Image.PreserveAspectFit
                                        }
                                        horizontalAlignment: Text.AlignHCenter
                                    }
                                    Label {
                                        text: track.text
                                        Layout.fillWidth: true
                                        Layout.minimumWidth: 0
                                        elide: Text.ElideRight
                                        font.weight: track.currentTrack ? Font.DemiBold : Font.Normal
                                    }
                                    RowMenuButton {
                                        id: trackAction
                                        KeyNavigation.left: track
                                        Accessible.name: qsTr("Actions for %1").arg(track.trackData.title)
                                        onClicked: track.inLibrary
                                            ? libraryTrackMenu.openFor(trackAction, track.trackData)
                                            : queueTrackMenu.openFor(trackAction, track.index, track.trackData)
                                    }
                                }
                                onClicked: inLibrary ? shell.player.playLibraryTrack(trackData.url) : shell.player.playAt(index)
                            }
                        }

                        ColumnLayout {
                            visible: tracks.count === 0
                            anchors.centerIn: parent
                            width: parent.width
                            spacing: 8
                            Label {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: shell.browserSection === 1 ? (shell.player.queueGroups.length ? qsTr("Waiting for tracks in linked playlists") : qsTr("Your queue is empty"))
                                    : shell.player.libraryBusy ? qsTr("Scanning music library…")
                                    : search.text.trim() ? qsTr("No matching tracks")
                                    : shell.player.libraryField ? qsTr("No cached tags yet. Play a track or index local metadata.")
                                    : qsTr("Your library is empty")
                                font.weight: Font.DemiBold
                                wrapMode: Text.WordWrap
                            }
                            ThemeButton {
                                id: emptyBrowserAction
                                KeyNavigation.up: search.visible ? search : (queueTab.visible ? queueTab : addMusic)
                                KeyNavigation.down: shell.transportAction
                                Layout.alignment: Qt.AlignHCenter
                                enabled: shell.browserSection === 1 || search.text.trim().length > 0 || !shell.player.libraryBusy
                                text: shell.browserSection === 1 ? qsTr("Open audio files")
                                    : search.text.trim() ? qsTr("Clear search") : qsTr("Scan a folder")
                                onClicked: {
                                    if (shell.browserSection === 1)
                                        openTracks.open()
                                    else if (search.text.trim())
                                        search.clear()
                                    else
                                        openFolder.open()
                                }
                            }
                        }
                    }

                    Item {
                        id: playlistPage
                        visible: shell.showingPlaylists
                        opacity: workspace.splitWorkspace ? 1 - workspace.sceneReveal * 0.35 : 1
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        readonly property bool split: width >= 680
                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 8
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    text: qsTr("Your playlists")
                                    font.pixelSize: 20
                                    font.weight: Font.DemiBold
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                                ThemeButton {
                                    id: newPlaylistButton
                                    text: qsTr("+ New")
                                    Accessible.name: qsTr("Create playlist")
                                    onClicked: newPlaylistMenu.open()
                                    ThemeMenu {
                                        id: newPlaylistMenu
                                        ThemeMenuItem { text: qsTr("Empty playlist"); icon.source: shell.artwork("playlist-add"); onTriggered: createPlaylistDialog.begin("empty") }
                                        ThemeMenuItem { text: qsTr("From folder…"); icon.source: shell.artwork("folder-add"); enabled: !shell.player.playlistBusy; onTriggered: createPlaylistDialog.begin("folder") }
                                        ThemeMenuItem { text: qsTr("Import playlist…"); icon.source: shell.artwork("file-import"); onTriggered: createPlaylistDialog.begin("import") }
                                        ThemeMenuItem { text: qsTr("Save current queue"); icon.source: shell.artwork("save"); enabled: shell.player.queueCount > 0; onTriggered: createPlaylistDialog.begin("queue") }
                                    }
                                }
                            }
                            ProgressBar {
                                visible: shell.player.playlistBusy
                                indeterminate: true
                                Layout.fillWidth: true
                            }
                            Label {
                                visible: shell.player.playlistBusy
                                text: qsTr("Scanning music folder…")
                                color: Constants.textSecondary
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                spacing: 12
                                ColumnLayout {
                                    visible: playlistPage.split || !shell.selectedPlaylist.length
                                    Layout.fillWidth: !playlistPage.split
                                    Layout.preferredWidth: playlistPage.split ? Math.min(playlistPage.width * 0.34, 300) : -1
                                    Layout.fillHeight: true
                                    ThemeTextField {
                                        id: playlistSearch
                                        Layout.fillWidth: true
                                        placeholderText: qsTr("Search playlists")
                                        Accessible.name: qsTr("Search playlists")
                                    }
                                    ListView {
                                        id: playlistList
                                        objectName: "savedPlaylistsList"
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true
                                        clip: true
                                        reuseItems: true
                                        cacheBuffer: shell.compact ? 160 : 320
                                        spacing: 4
                                        model: shell.player.playlistSummaries.filter(item => item.name.toLowerCase().includes(playlistSearch.text.trim().toLowerCase()))
                                        ScrollBar.vertical: ScrollBar {}
                                        delegate: ItemDelegate {
                                            id: playlistCard
                                            required property var modelData
                                            width: Math.max(0, ListView.view.width - 12)
                                            implicitHeight: 64
                                            leftPadding: 8
                                            rightPadding: 8
                                            highlighted: shell.selectedPlaylist === modelData.name
                                            Accessible.name: qsTr("%1, %2 tracks").arg(modelData.name).arg(modelData.count)
                                            background: Rectangle {
                                                radius: 10
                                                color: playlistCard.highlighted ? Constants.surfaceSelected
                                                     : playlistCard.hovered || playlistCard.visualFocus ? Constants.surfaceHover : "transparent"
                                                border.color: playlistCard.visualFocus ? Constants.focusRing : "transparent"
                                            }
                                            contentItem: RowLayout {
                                                Rectangle {
                                                    Layout.preferredWidth: 40
                                                    Layout.preferredHeight: 40
                                                    radius: 8
                                                    color: Constants.primarySoft
                                                    Image { anchors.centerIn: parent; width: 24; height: 24; sourceSize: Qt.size(48, 48); source: shell.artwork(Constants.isDark ? "playlist" : "playlist-ink") }
                                                }
                                                ColumnLayout {
                                                    Layout.fillWidth: true
                                                    spacing: 2
                                                    Label { Layout.fillWidth: true; text: playlistCard.modelData.name; font.weight: Font.DemiBold; elide: Text.ElideRight }
                                                    Label {
                                                        Layout.fillWidth: true
                                                        text: playlistCard.modelData.smart ? qsTr("Automatic · %1 tracks").arg(playlistCard.modelData.count)
                                                            : playlistCard.modelData.folderLinked ? qsTr("Linked folder · %1 tracks").arg(playlistCard.modelData.count)
                                                            : qsTr("%1 tracks").arg(playlistCard.modelData.count)
                                                        color: Constants.textSecondary
                                                        elide: Text.ElideRight
                                                    }
                                                }
                                                Label { text: "›"; color: Constants.accent; font.pixelSize: 22 }
                                            }
                                            onClicked: shell.openPlaylist(modelData.name)
                                        }
                                        Label {
                                            anchors.centerIn: parent
                                            width: parent.width
                                            horizontalAlignment: Text.AlignHCenter
                                            wrapMode: Text.WordWrap
                                            visible: playlistList.count === 0
                                            text: playlistSearch.text.length ? qsTr("No matching playlists") : qsTr("No playlists yet. Create one using + New.")
                                            color: Constants.textSecondary
                                        }
                                    }
                                }
                                ColumnLayout {
                                    visible: shell.selectedPlaylist.length > 0
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    RowLayout {
                                        Layout.fillWidth: true
                                        ThemeButton {
                                            visible: !playlistPage.split
                                            text: qsTr("Back")
                                            onClicked: shell.selectedPlaylist = ""
                                        }
                                        Label {
                                            text: shell.selectedPlaylist
                                            font.pixelSize: 22
                                            font.weight: Font.DemiBold
                                            Layout.fillWidth: true
                                            elide: Text.ElideRight
                                        }
                                        RowMenuButton {
                                            id: playlistHeaderAction
                                            Accessible.name: qsTr("Playlist actions")
                                            onClicked: playlistActions.open()
                                            ThemeMenu {
                                                id: playlistActions
                                                x: playlistHeaderAction.width - width
                                                y: playlistHeaderAction.height
                                                ThemeMenuItem {
                                                    text: qsTr("Check linked folder now")
                                                    icon.source: shell.artwork("refresh")
                                                    visible: shell.selectedPlaylistFolderLinked
                                                    height: visible ? implicitHeight : 0
                                                    onTriggered: {
                                                        shell.player.refreshFolderPlaylist(shell.selectedPlaylist)
                                                        shell.playlistResult(true, qsTr("Checking linked folder…"))
                                                    }
                                                }
                                                ThemeMenuItem {
                                                    text: qsTr("Unlink folder")
                                                    icon.source: shell.artwork("link-broken")
                                                    visible: shell.selectedPlaylistFolderLinked
                                                    height: visible ? implicitHeight : 0
                                                    onTriggered: shell.playlistResult(shell.player.unlinkFolderPlaylist(shell.selectedPlaylist), qsTr("Folder unlinked"))
                                                }
                                                ThemeMenuItem {
                                                    text: qsTr("Share via Local Link…")
                                                    icon.source: shell.artwork("link-share")
                                                    enabled: shell.player.selectedPlaylistCount <= 256
                                                    onTriggered: linkPanel.select(shell.selectedPlaylist, shell.player.playlistTracks(shell.selectedPlaylist))
                                                }
                                                ThemeMenuItem { text: qsTr("Rename…"); icon.source: shell.artwork("pen"); enabled: !shell.selectedPlaylistReadOnly; onTriggered: { renamePlaylistDialog.targetName = shell.selectedPlaylist; renamePlaylistDialog.open() } }
                                                ThemeMenuItem { text: qsTr("Append live playlist to queue"); icon.source: shell.artwork("playlist-play"); onTriggered: shell.playlistResult(shell.player.appendPlaylist(shell.selectedPlaylist), qsTr("Tracks appended")) }
                                                ThemeMenuItem { text: qsTr("Export…"); icon.source: shell.artwork("file-export"); enabled: shell.player.selectedPlaylistCount > 0; onTriggered: { exportPlaylistDialog.targetName = shell.selectedPlaylist; exportPlaylistDialog.open() } }
                                                ThemeMenuItem { text: qsTr("Delete…"); icon.source: shell.artwork("trash"); enabled: !shell.selectedPlaylistReadOnly; onTriggered: { playlistConfirm.targetName = shell.selectedPlaylist; playlistConfirm.open() } }
                                            }
                                        }
                                    }
                                    Label {
                                        text: shell.selectedPlaylistReadOnly ? qsTr("Automatically synchronized · %1 tracks").arg(shell.player.selectedPlaylistCount)
                                            : shell.selectedPlaylistFolderLinked ? qsTr("Linked to folder · %1 tracks").arg(shell.player.selectedPlaylistCount)
                                            : qsTr("%1 tracks").arg(shell.player.selectedPlaylistCount)
                                        color: Constants.textSecondary
                                    }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        AccentButton {
                                            text: qsTr("Play")
                                            Layout.fillWidth: true
                                            enabled: shell.player.selectedPlaylistCount > 0
                                            icon.source: shell.accentArtwork("play")
                                            onClicked: shell.playlistResult(shell.player.playPlaylistAt(shell.selectedPlaylist, 0), qsTr("Playing playlist"))
                                        }
                                        ThemeButton {
                                            text: qsTr("Add tracks…")
                                            visible: !shell.selectedPlaylistReadOnly
                                            Layout.fillWidth: true
                                            onClicked: { addPlaylistFiles.targetName = shell.selectedPlaylist; addPlaylistFiles.open() }
                                        }
                                    }
                                    Item {
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true

                                        ThemeMenu {
                                            id: savedTrackMenu
                                            property int trackIndex: -1
                                            property url trackUrl
                                            function openFor(anchor, idx, data) {
                                                trackIndex = idx
                                                trackUrl = data.url
                                                const menuWidth = Math.max(width, implicitWidth, 208)
                                                popup(anchor, anchor.width - menuWidth, anchor.height)
                                            }
                                            ThemeMenuItem { text: qsTr("Add to queue"); icon.source: shell.artwork("plus"); onTriggered: shell.enqueueFromLibrary(savedTrackMenu.trackUrl) }
                                            ThemeMenuItem { text: qsTr("Move up"); icon.source: shell.artwork("arrow-up"); enabled: !shell.selectedPlaylistReadOnly && savedTrackMenu.trackIndex > 0; onTriggered: shell.player.movePlaylistTrack(shell.selectedPlaylist, savedTrackMenu.trackIndex, savedTrackMenu.trackIndex - 1) }
                                            ThemeMenuItem { text: qsTr("Move down"); icon.source: shell.artwork("arrow-down"); enabled: !shell.selectedPlaylistReadOnly && savedTrackMenu.trackIndex >= 0 && savedTrackMenu.trackIndex + 1 < shell.player.selectedPlaylistCount; onTriggered: shell.player.movePlaylistTrack(shell.selectedPlaylist, savedTrackMenu.trackIndex, savedTrackMenu.trackIndex + 1) }
                                            ThemeMenuItem { text: qsTr("Remove from playlist"); icon.source: shell.artwork("trash"); enabled: !shell.selectedPlaylistReadOnly && savedTrackMenu.trackIndex >= 0; onTriggered: shell.playlistResult(shell.player.removePlaylistTrack(shell.selectedPlaylist, savedTrackMenu.trackIndex), qsTr("Track removed")) }
                                        }

                                        ListView {
                                            id: playlistTrackList
                                            objectName: "playlistTracksList"
                                            anchors.fill: parent
                                            clip: true
                                            reuseItems: true
                                            cacheBuffer: shell.compact ? 160 : 320
                                            model: shell.player.selectedPlaylistModel
                                            ScrollBar.vertical: ScrollBar {}
                                            delegate: ItemDelegate {
                                                id: savedTrack
                                                readonly property alias actionButton: savedTrackAction
                                                required property var trackData
                                                required property int index
                                                width: Math.max(0, ListView.view.width - 12)
                                                implicitHeight: shell.compact ? 56 : 48
                                                leftPadding: 10
                                                rightPadding: 6
                                                topPadding: 4
                                                bottomPadding: 4
                                                Accessible.name: qsTr("Play %1").arg(trackData.title)
                                                background: Rectangle {
                                                    radius: 10
                                                    color: savedTrack.down ? Constants.surfacePressed
                                                         : savedTrack.hovered || savedTrack.visualFocus ? Constants.surfaceHover : "transparent"
                                                    border.width: savedTrack.visualFocus ? 2 : 0
                                                    border.color: Constants.focusRing
                                                }
                                                contentItem: RowLayout {
                                                    spacing: 8
                                                    Label { text: String(savedTrack.index + 1); color: Constants.textSecondary; Layout.preferredWidth: 36; elide: Text.ElideRight }
                                                    Label { text: savedTrack.trackData.title; Layout.fillWidth: true; Layout.minimumWidth: 0; elide: Text.ElideRight }
                                                    RowMenuButton {
                                                        id: savedTrackAction
                                                        Accessible.name: qsTr("Track actions")
                                                        onClicked: savedTrackMenu.openFor(savedTrackAction, savedTrack.index, savedTrack.trackData)
                                                    }
                                                }
                                                onClicked: shell.playlistResult(shell.player.playPlaylistAt(shell.selectedPlaylist, index), qsTr("Playing playlist"))
                                            }
                                            Label {
                                                anchors.centerIn: parent
                                                width: parent.width
                                                wrapMode: Text.WordWrap
                                                horizontalAlignment: Text.AlignHCenter
                                                visible: playlistTrackList.count === 0
                                                text: qsTr("This playlist is empty. Add music to get started.")
                                                color: Constants.textSecondary
                                            }
                                        }
                                    }
                                }
                                Label {
                                    visible: playlistPage.split && !shell.selectedPlaylist.length
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    wrapMode: Text.WordWrap
                                    text: qsTr("Select a playlist to view and play its tracks.")
                                    color: Constants.textSecondary
                                }
                            }
                        }
                    }

                    ScrollView {
                        id: settingsPanel
                        visible: opacity > 0
                        enabled: shell.settingsOpen
                        opacity: shell.settingsOpen ? 1 : 0
                        Behavior on opacity {
                            enabled: !preferences.reduceMotion && shell.settingsOpen
                            NumberAnimation { duration: 150; easing.type: Easing.OutQuad }
                        }
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        contentWidth: availableWidth
                        property int category: 0
                        clip: true

                        ColumnLayout {
                            width: parent.width
                            spacing: 8

                            Label { text: qsTr("Settings"); font.pixelSize: 22; font.weight: Font.DemiBold }

                            Flow {
                                Layout.fillWidth: true
                                spacing: 6
                                Repeater {
                                    id: settingsCategories
                                    model: [qsTr("Playback"),qsTr("Appearance"),qsTr("Visualizers"),qsTr("Extensions"),qsTr("Local Link")]
                                    delegate: ThemeButton {
                                        required property string modelData
                                        required property int index
                                        text: modelData
                                        checkable: true
                                        checked: settingsPanel.category===index
                                        onClicked: {
                                            settingsPanel.category=index
                                            if (settingsPanel.contentItem && settingsPanel.contentItem.contentY!==undefined)
                                                settingsPanel.contentItem.contentY=0
                                        }
                                    }
                                }
                            }
                            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Constants.divider }

                            ColumnLayout {
                                id: linkPanel
                                objectName: "localLinkSettings"
                                visible: settingsPanel.category === 4
                                Layout.fillWidth: true
                                spacing: 10
                                readonly property var service: shell.player.localLink
                                readonly property var info: service ? service.state : ({})
                                readonly property var pending: info.offer || ({})
                                readonly property var review: info.review || ({})
                                readonly property bool isConnected: !!info.peer
                                readonly property bool isPairing: !!info.compare
                                readonly property bool isReady: linkSwitch.checked && !!(info.scanning || info.listening)
                                readonly property bool hasInterfaces: (info.interfaces || []).length > 0
                                property bool advancedOpen: false
                                property var chosen: []
                                property string playlist: ""
                                property string pendingId: pending.collection || ""
                                onPendingIdChanged: {
                                    acceptSummary.checked = false
                                    acceptCover.checked = false
                                    acceptLyrics.checked = false
                                }
                                onInfoChanged: {
                                    if (!deviceName.activeFocus && info.deviceName)
                                        deviceName.text = info.deviceName
                                    if (!linkPort.activeFocus && info.port)
                                        linkPort.text = String(info.port)
                                    if (info.local) {
                                        const idx = (info.interfaces || []).indexOf(info.local)
                                        if (idx >= 0 && localInterface.currentIndex !== idx)
                                            localInterface.currentIndex = idx
                                    }
                                }
                                function activeInterface() {
                                    if (localInterface.currentText && localInterface.currentText.length > 0)
                                        return localInterface.currentText
                                    if (info.local && info.local.length > 0)
                                        return info.local
                                    const list = info.interfaces || []
                                    return list.length > 0 ? list[0] : ""
                                }
                                function run(action, args) {
                                    if (action === "approve") {
                                        args.summary = acceptSummary.checked
                                        args.cover = acceptCover.checked
                                        args.lyrics = acceptLyrics.checked
                                    }
                                    if (action === "copy" || action === "link") {
                                        args.summary = includeSummary.checked
                                        args.cover = includeCover.checked
                                        args.lyrics = includeLyrics.checked
                                    }
                                    if (service) service.command(action, args || {})
                                }
                                function select(name, rows) {
                                    includeSummary.checked = false
                                    includeCover.checked = false
                                    includeLyrics.checked = false
                                    includeAudio.checked = false
                                    playlist = name
                                    chosen = rows
                                    shell.settingsOpen = true
                                    settingsPanel.category = 4
                                    settingsPanel.contentItem.contentY = 0
                                    linkSwitch.forceActiveFocus()
                                }
                                function network(action) {
                                    run(action, {local: activeInterface(), peer: remoteHost.text.trim(),
                                                 port: Number(linkPort.text), pair: enroll.checked})
                                }

                                // Card 1: Master switch & clear status pill
                                Rectangle {
                                    Layout.fillWidth: true
                                    radius: 12
                                    color: Constants.surfaceRaised
                                    border.color: Constants.borderSubtle
                                    implicitHeight: statusCard.implicitHeight + 24

                                    ColumnLayout {
                                        id: statusCard
                                        anchors.fill: parent
                                        anchors.margins: 12
                                        spacing: 8

                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 8
                                            Switch {
                                                id: linkSwitch
                                                objectName: "localLinkSwitch"
                                                Layout.fillWidth: true
                                                text: qsTr("Local Link")
                                                enabled: !!linkPanel.service
                                                checked: !!linkPanel.service && linkPanel.service.enabled
                                                onClicked: linkPanel.service.enabled = checked
                                            }
                                            Rectangle {
                                                radius: 10
                                                color: linkPanel.isConnected ? Constants.successSoft
                                                     : linkPanel.isPairing ? Constants.warningSoft
                                                     : linkPanel.isReady ? Constants.primarySoft
                                                     : Constants.surfaceHover
                                                implicitWidth: pillLabel.implicitWidth + 16
                                                implicitHeight: pillLabel.implicitHeight + 8
                                                Label {
                                                    id: pillLabel
                                                    anchors.centerIn: parent
                                                    font.pixelSize: 12
                                                    font.weight: Font.DemiBold
                                                    color: linkPanel.isConnected ? Constants.success
                                                         : linkPanel.isPairing ? Constants.warning
                                                         : linkPanel.isReady ? Constants.accent
                                                         : Constants.textSecondary
                                                    text: !linkSwitch.checked ? qsTr("Off")
                                                        : linkPanel.isConnected ? qsTr("Connected")
                                                        : linkPanel.isPairing ? qsTr("Pairing")
                                                        : linkPanel.isReady ? qsTr("Ready")
                                                        : qsTr("Offline")
                                                }
                                            }
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            wrapMode: Text.WordWrap
                                            textFormat: Text.PlainText
                                            color: Constants.textSecondary
                                            text: linkPanel.info.status || qsTr("Share only selected music on a trusted local network.")
                                        }
                                        Rectangle {
                                            visible: linkSwitch.checked && linkPanel.isConnected
                                            Layout.fillWidth: true
                                            radius: 10
                                            color: Constants.successSoft
                                            border.color: Constants.successBorder
                                            implicitHeight: connectedRow.implicitHeight + 16
                                            RowLayout {
                                                id: connectedRow
                                                anchors.fill: parent
                                                anchors.margins: 8
                                                spacing: 8
                                                Label {
                                                    Layout.fillWidth: true
                                                    textFormat: Text.PlainText
                                                    wrapMode: Text.WrapAnywhere
                                                    font.pixelSize: 12
                                                    text: linkPanel.info.peer || ""
                                                }
                                                ThemeButton {
                                                    text: qsTr("Disconnect")
                                                    onClicked: linkPanel.run("disconnect")
                                                }
                                            }
                                        }
                                    }
                                }

                                // Card 2: Prominent fingerprint verification when pairing
                                Rectangle {
                                    visible: linkSwitch.checked && linkPanel.isPairing
                                    Layout.fillWidth: true
                                    radius: 12
                                    color: Constants.primarySoft
                                    border.width: 2
                                    border.color: Constants.accent
                                    implicitHeight: verifyCard.implicitHeight + 24

                                    ColumnLayout {
                                        id: verifyCard
                                        anchors.fill: parent
                                        anchors.margins: 12
                                        spacing: 8

                                        Label {
                                            Layout.fillWidth: true
                                            text: qsTr("Verify device fingerprints")
                                            font.pixelSize: 16
                                            font.weight: Font.DemiBold
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            wrapMode: Text.WordWrap
                                            color: Constants.textSecondary
                                            text: qsTr("Check that both codes match on the other device before confirming.")
                                        }
                                        Rectangle {
                                            Layout.fillWidth: true
                                            radius: 8
                                            color: Constants.surface
                                            border.color: Constants.borderSubtle
                                            implicitHeight: pinText.implicitHeight + 16
                                            Label {
                                                id: pinText
                                                anchors.fill: parent
                                                anchors.margins: 8
                                                wrapMode: Text.WrapAnywhere
                                                textFormat: Text.PlainText
                                                font.family: "monospace"
                                                font.pixelSize: 12
                                                text: linkPanel.info.compare || ""
                                            }
                                        }
                                        Flow {
                                            Layout.fillWidth: true
                                            spacing: 8
                                            AccentButton {
                                                text: qsTr("Both fingerprints match")
                                                onClicked: linkPanel.run("confirm", {pins: linkPanel.info.compare})
                                            }
                                            ThemeButton {
                                                text: qsTr("Cancel")
                                                onClicked: linkPanel.run("disconnect")
                                            }
                                        }
                                    }
                                }

                                // Card 3: Nearby devices hero card
                                Rectangle {
                                    visible: linkSwitch.checked && !linkPanel.isConnected && !linkPanel.isPairing
                                    Layout.fillWidth: true
                                    radius: 12
                                    color: Constants.surfaceRaised
                                    border.color: Constants.borderSubtle
                                    implicitHeight: nearbyCard.implicitHeight + 24

                                    ColumnLayout {
                                        id: nearbyCard
                                        anchors.fill: parent
                                        anchors.margins: 12
                                        spacing: 8

                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 8
                                            Label {
                                                Layout.fillWidth: true
                                                text: qsTr("Nearby devices")
                                                font.pixelSize: 16
                                                font.weight: Font.DemiBold
                                            }
                                            ThemeButton {
                                                text: qsTr("Scan again")
                                                icon.source: shell.artwork("refresh")
                                                icon.width: 18
                                                icon.height: 18
                                                onClicked: linkPanel.run("ready", {
                                                    local: linkPanel.activeInterface(),
                                                    port: Number(linkPort.text) || 46238,
                                                    label: deviceName.text,
                                                    visible: visibleCheck.checked
                                                })
                                            }
                                        }
                                        ThemeTextField {
                                            id: deviceName
                                            Layout.fillWidth: true
                                            maximumLength: 48
                                            text: linkPanel.info.deviceName || ""
                                            placeholderText: qsTr("Public device name")
                                            Accessible.name: placeholderText
                                            onEditingFinished: linkPanel.run("setName", {label: text})
                                        }
                                        CheckBox {
                                            id: visibleCheck
                                            text: qsTr("Visible on this network")
                                            checked: !!linkPanel.info.visible
                                            onClicked: linkPanel.run("visibility", {
                                                local: linkPanel.activeInterface(),
                                                label: deviceName.text,
                                                visible: checked
                                            })
                                        }
                                        Repeater {
                                            model: linkPanel.info.nearby || []
                                            delegate: Rectangle {
                                                required property var modelData
                                                Layout.fillWidth: true
                                                radius: 10
                                                color: Constants.surface
                                                border.color: Constants.borderSubtle
                                                implicitHeight: peerRow.implicitHeight + 16
                                                RowLayout {
                                                    id: peerRow
                                                    anchors.fill: parent
                                                    anchors.margins: 8
                                                    spacing: 8
                                                    ColumnLayout {
                                                        Layout.fillWidth: true
                                                        spacing: 2
                                                        Label {
                                                            Layout.fillWidth: true
                                                            textFormat: Text.PlainText
                                                            elide: Text.ElideRight
                                                            font.weight: Font.DemiBold
                                                            text: modelData.name
                                                        }
                                                        Label {
                                                            Layout.fillWidth: true
                                                            textFormat: Text.PlainText
                                                            elide: Text.ElideRight
                                                            font.pixelSize: 12
                                                            color: Constants.textSecondary
                                                            text: modelData.address + ":" + modelData.port
                                                        }
                                                    }
                                                    AccentButton {
                                                        text: qsTr("Connect")
                                                        onClicked: {
                                                            remoteHost.text = modelData.address
                                                            linkPort.text = String(modelData.port)
                                                            linkPanel.run("connect", {
                                                                local: linkPanel.activeInterface(),
                                                                peer: modelData.address,
                                                                port: modelData.port,
                                                                pair: true
                                                            })
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                        Label {
                                            visible: (linkPanel.info.nearby || []).length === 0
                                            Layout.fillWidth: true
                                            wrapMode: Text.WordWrap
                                            color: Constants.textMuted
                                            text: !linkPanel.hasInterfaces
                                                ? qsTr("Connect both devices to the same Wi-Fi or local network, then tap Scan again.")
                                                : qsTr("Open Local Link on another device on the same Wi-Fi network. Devices appear here automatically.")
                                        }
                                    }
                                }

                                // Card 4: Receive, offers, share selection & linked playlists
                                Rectangle {
                                    visible: linkSwitch.checked
                                    Layout.fillWidth: true
                                    radius: 12
                                    color: Constants.surfaceRaised
                                    border.color: Constants.borderSubtle
                                    implicitHeight: shareCard.implicitHeight + 24

                                    ColumnLayout {
                                        id: shareCard
                                        anchors.fill: parent
                                        anchors.margins: 12
                                        spacing: 8

                                        CheckBox {
                                            objectName: "localLinkReceive"
                                            text: qsTr("Receive offers and updates")
                                            checked: !!linkPanel.info.receive
                                            onClicked: linkPanel.run("receive", {allow: checked})
                                        }
                                        Rectangle {
                                            visible: !!linkPanel.pending.collection
                                            Layout.fillWidth: true
                                            radius: 10
                                            color: Constants.surface
                                            border.color: Constants.accent
                                            implicitHeight: offerBox.implicitHeight + 16
                                            ColumnLayout {
                                                id: offerBox
                                                anchors.fill: parent
                                                anchors.margins: 8
                                                spacing: 6
                                                Label {
                                                    Layout.fillWidth: true
                                                    wrapMode: Text.WrapAnywhere
                                                    textFormat: Text.PlainText
                                                    font.weight: Font.DemiBold
                                                    text: linkPanel.pending.collection
                                                        ? qsTr("%1 · %2 tracks · %3 bytes").arg(linkPanel.pending.name)
                                                            .arg((linkPanel.pending.entries || []).length).arg(linkPanel.pending.bytes) : ""
                                                }
                                                CheckBox {
                                                    id: acceptSummary
                                                    visible: !!(linkPanel.pending.fields & 4)
                                                    text: qsTr("Save shared artist and album")
                                                }
                                                CheckBox {
                                                    id: acceptCover
                                                    visible: !!(linkPanel.pending.fields & 1)
                                                    text: qsTr("Receive cover art")
                                                }
                                                CheckBox {
                                                    id: acceptLyrics
                                                    visible: !!(linkPanel.pending.fields & 2)
                                                    text: qsTr("Receive published lyrics")
                                                }
                                                Flow {
                                                    Layout.fillWidth: true
                                                    spacing: 6
                                                    ThemeButton {
                                                        text: qsTr("Metadata only")
                                                        onClicked: linkPanel.run("approve",{peer: linkPanel.info.peer, id: linkPanel.pending.collection, audio: false})
                                                    }
                                                    ThemeButton {
                                                        visible: !!linkPanel.pending.audio && linkPanel.pending.mode === "link"
                                                        text: qsTr("Download on demand")
                                                        onClicked: linkPanel.run("approve",{peer: linkPanel.info.peer, id: linkPanel.pending.collection, demand: true})
                                                    }
                                                    ThemeButton {
                                                        visible: !!linkPanel.pending.audio
                                                        text: linkPanel.pending.mode === "link" ? qsTr("Auto-download missing audio") : qsTr("Receive audio")
                                                        onClicked: linkPanel.run("approve",{peer: linkPanel.info.peer, id: linkPanel.pending.collection, audio: true})
                                                    }
                                                    ThemeButton { text: qsTr("Reject"); onClicked: linkPanel.run("cancel") }
                                                }
                                            }
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            wrapMode: Text.WrapAnywhere
                                            textFormat: Text.PlainText
                                            visible: !!linkPanel.info.queued && linkPanel.info.queued.length > 0
                                            text: visible ? qsTr("Download queue (%1)").arg(linkPanel.info.queued.length)
                                                  + "\n" + linkPanel.info.queued.slice(0, 8).join("\n") : ""
                                        }
                                        ProgressBar {
                                            Layout.fillWidth: true
                                            visible: linkPanel.info.progress !== undefined
                                            value: linkPanel.info.progress || 0
                                            Accessible.name: qsTr("Audio transfer")
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            textFormat: Text.PlainText
                                            wrapMode: Text.WrapAnywhere
                                            color: linkPanel.chosen.length ? Constants.textPrimary : Constants.textSecondary
                                            text: linkPanel.chosen.length ? qsTr("%1 · %2 tracks").arg(linkPanel.playlist || qsTr("Selection")).arg(linkPanel.chosen.length)
                                                  : qsTr("Select tracks or a playlist from its actions menu.")
                                        }
                                        CheckBox {
                                            id: includeAudio
                                            visible: linkPanel.chosen.length > 0
                                            text: qsTr("Include audio as tag-free WAV")
                                        }
                                        CheckBox {
                                            id: includeSummary
                                            visible: linkPanel.chosen.length > 0
                                            text: qsTr("Share indexed title, artist and album")
                                        }
                                        CheckBox {
                                            id: includeCover
                                            visible: linkPanel.chosen.length > 0
                                            text: qsTr("Share cover art")
                                        }
                                        CheckBox {
                                            id: includeLyrics
                                            visible: linkPanel.chosen.length > 0
                                            text: qsTr("Share published lyrics")
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            visible: !!linkPanel.review.collection
                                            wrapMode: Text.WrapAnywhere
                                            textFormat: Text.PlainText
                                            text: visible ? qsTr("%1 · %2 tracks · %3 bytes").arg(linkPanel.review.name)
                                                .arg(linkPanel.review.count).arg(linkPanel.review.bytes) + "\n"
                                                + linkPanel.info.id + " → " + linkPanel.review.peer + "\n"
                                                + [linkPanel.review.audio ? qsTr("Include audio as tag-free WAV") : qsTr("Metadata only"),
                                                   linkPanel.review.fields & 4 ? qsTr("Share indexed title, artist and album") : "",
                                                   linkPanel.review.fields & 1 ? qsTr("Share cover art") : "",
                                                   linkPanel.review.fields & 2 ? qsTr("Share published lyrics") : ""].filter(Boolean).join(" · ") : ""
                                        }
                                        Flow {
                                            visible: linkPanel.chosen.length > 0 || !!linkPanel.review.collection || linkPanel.info.progress !== undefined
                                            Layout.fillWidth: true
                                            spacing: 6
                                            ThemeButton {
                                                visible: !!linkPanel.review.collection
                                                text: qsTr("Confirm copy")
                                                onClicked: linkPanel.run("sendCopy", {peer: linkPanel.review.peer, id: linkPanel.review.collection})
                                            }
                                            ThemeButton {
                                                visible: !linkPanel.review.collection
                                                enabled: linkPanel.isConnected && linkPanel.chosen.length > 0
                                                text: qsTr("Send a copy")
                                                onClicked: linkPanel.run("copy", {peer: linkPanel.info.peer, name: linkPanel.playlist || qsTr("Received tracks"),
                                                    tracks: linkPanel.chosen, audio: includeAudio.checked})
                                            }
                                            ThemeButton {
                                                enabled: !linkPanel.review.collection && linkPanel.isConnected && linkPanel.playlist.length > 0
                                                text: qsTr("Link updates")
                                                onClicked: linkPanel.run("link", {peer: linkPanel.info.peer, name: linkPanel.playlist, studio: linkPanel.playlist === shell.player.resonancePlaylistName, audio: includeAudio.checked})
                                            }
                                            ThemeButton { text: qsTr("Cancel transfer"); onClicked: linkPanel.run("cancel") }
                                            ThemeButton { text: qsTr("Clear selection"); onClicked: { linkPanel.chosen = []; linkPanel.playlist = "" } }
                                        }
                                        Repeater {
                                            model: linkPanel.info.links || []
                                            delegate: Rectangle {
                                                id: savedLink
                                                required property var modelData
                                                Layout.fillWidth: true
                                                radius: 10
                                                color: Constants.surface
                                                border.color: Constants.borderSubtle
                                                implicitHeight: savedLinkCol.implicitHeight + 16
                                                function manage(action) {
                                                    linkPanel.run("manage", {id: modelData.collection, operation: action})
                                                }
                                                ColumnLayout {
                                                    id: savedLinkCol
                                                    anchors.fill: parent
                                                    anchors.margins: 8
                                                    spacing: 4
                                                    Label {
                                                        Layout.fillWidth: true
                                                        textFormat: Text.PlainText
                                                        wrapMode: Text.WrapAnywhere
                                                        font.weight: Font.DemiBold
                                                        text: qsTr("%1 · %2 · revision %3").arg(savedLink.modelData.name)
                                                            .arg(savedLink.modelData.copy ? qsTr("Metadata copy")
                                                             : savedLink.modelData.deleted ? qsTr("Deleted by owner")
                                                                : savedLink.modelData.paused ? qsTr("Paused")
                                                                : savedLink.modelData.owner ? qsTr("Publishing") : qsTr("Following"))
                                                            .arg(savedLink.modelData.revision)
                                                    }
                                                    Label {
                                                        visible: savedLink.modelData.updated > 0
                                                        Layout.fillWidth: true
                                                        wrapMode: Text.WordWrap
                                                        font.pixelSize: 12
                                                        color: Constants.textSecondary
                                                        text: qsTr("Last update %1").arg(new Date(Number(savedLink.modelData.updated) * 1000).toLocaleString())
                                                    }
                                                    Label {
                                                        visible: savedLink.modelData.missing > 0
                                                        Layout.fillWidth: true
                                                        textFormat: Text.PlainText
                                                        wrapMode: Text.WrapAnywhere
                                                        font.pixelSize: 12
                                                        color: Constants.warning
                                                        text: qsTr("%1 unavailable · %2").arg(savedLink.modelData.missing).arg(savedLink.modelData.preview)
                                                    }
                                                    Flow {
                                                        visible: !savedLink.modelData.copy
                                                        Layout.fillWidth: true
                                                        spacing: 6
                                                        ThemeButton {
                                                            visible: savedLink.modelData.policy === 1 && savedLink.modelData.missing > 0
                                                            enabled: !savedLink.modelData.paused && linkPanel.info.peer === savedLink.modelData.peer
                                                            text: qsTr("Download missing")
                                                            onClicked: savedLink.manage("download")
                                                        }
                                                        ThemeButton {
                                                            visible: !savedLink.modelData.deleted && !savedLink.modelData.paused
                                                            enabled: linkPanel.info.peer === savedLink.modelData.peer
                                                                     && (savedLink.modelData.owner || !!linkPanel.info.receive)
                                                            text: qsTr("Retry")
                                                            onClicked: savedLink.manage("retry")
                                                        }
                                                        ThemeButton {
                                                            visible: !savedLink.modelData.deleted
                                                            text: savedLink.modelData.paused ? qsTr("Resume") : qsTr("Pause")
                                                            onClicked: savedLink.manage(savedLink.modelData.paused ? "resume" : "pause")
                                                        }
                                                        ThemeButton {
                                                            text: savedLink.modelData.owner ? qsTr("Stop sharing") : qsTr("Unlink and keep copy")
                                                            onClicked: savedLink.manage("unlink")
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }

                                // Card 5: Paired devices
                                Rectangle {
                                    visible: linkSwitch.checked && (linkPanel.info.peers || []).length > 0
                                    Layout.fillWidth: true
                                    radius: 12
                                    color: Constants.surfaceRaised
                                    border.color: Constants.borderSubtle
                                    implicitHeight: pairedCard.implicitHeight + 24

                                    ColumnLayout {
                                        id: pairedCard
                                        anchors.fill: parent
                                        anchors.margins: 12
                                        spacing: 6
                                        Label {
                                            Layout.fillWidth: true
                                            text: qsTr("Paired devices")
                                            font.pixelSize: 16
                                            font.weight: Font.DemiBold
                                        }
                                        Repeater {
                                            model: linkPanel.info.peers || []
                                            delegate: RowLayout {
                                                required property string modelData
                                                Layout.fillWidth: true
                                                Label { Layout.fillWidth: true; text: modelData; textFormat: Text.PlainText; wrapMode: Text.WrapAnywhere }
                                                ThemeButton {
                                                    text: qsTr("Forget")
                                                    onClicked: linkPanel.run("forget", {id: modelData})
                                                }
                                            }
                                        }
                                    }
                                }

                                // Card 6: Collapsible manual connection & advanced controls
                                Rectangle {
                                    visible: linkSwitch.checked
                                    Layout.fillWidth: true
                                    radius: 12
                                    color: Constants.surfaceRaised
                                    border.color: Constants.borderSubtle
                                    implicitHeight: advancedCard.implicitHeight + 20

                                    ColumnLayout {
                                        id: advancedCard
                                        anchors.fill: parent
                                        anchors.margins: 10
                                        spacing: 8

                                        ThemeButton {
                                            Layout.fillWidth: true
                                            text: (linkPanel.advancedOpen ? "▾ " : "▸ ") + qsTr("Manual connection & advanced")
                                            onClicked: linkPanel.advancedOpen = !linkPanel.advancedOpen
                                        }
                                        ColumnLayout {
                                            visible: linkPanel.advancedOpen
                                            Layout.fillWidth: true
                                            spacing: 8
                                            ThemeComboBox {
                                                id: localInterface
                                                Layout.fillWidth: true
                                                model: linkPanel.info.interfaces || []
                                                Accessible.name: qsTr("Local network address")
                                                onActivated: {
                                                    if (!linkPanel.isConnected) {
                                                        linkPanel.run("ready", {
                                                            local: currentText,
                                                            port: Number(linkPort.text) || 46238,
                                                            label: deviceName.text,
                                                            visible: visibleCheck.checked
                                                        })
                                                    }
                                                }
                                            }
                                            ThemeButton {
                                                text: qsTr("Refresh interfaces")
                                                onClicked: linkPanel.run("interfaces")
                                            }
                                            ThemeTextField {
                                                id: linkPort
                                                Layout.fillWidth: true
                                                text: "46238"
                                                Accessible.name: qsTr("Port")
                                                placeholderText: qsTr("Port")
                                                validator: IntValidator { bottom: 1; top: 65535 }
                                                inputMethodHints: Qt.ImhDigitsOnly
                                            }
                                            ThemeTextField {
                                                id: remoteHost
                                                Layout.fillWidth: true
                                                placeholderText: qsTr("Other device IP address")
                                                Accessible.name: placeholderText
                                            }
                                            CheckBox { id: enroll; checked: true; text: qsTr("Pair a new device") }
                                            Flow {
                                                Layout.fillWidth: true
                                                spacing: 6
                                                ThemeButton { text: qsTr("Listen here"); onClicked: linkPanel.network("listen") }
                                                ThemeButton { text: qsTr("Connect"); onClicked: linkPanel.network("connect") }
                                                ThemeButton { text: qsTr("Disconnect"); onClicked: linkPanel.run("disconnect") }
                                            }
                                            Label {
                                                Layout.fillWidth: true
                                                wrapMode: Text.WordWrap
                                                visible: linkPanel.info.freeBytes >= 0
                                                text: visible ? qsTr("%1 MiB stored · %2 MiB free")
                                                      .arg(Math.ceil(linkPanel.info.usedBytes / 1048576))
                                                      .arg(Math.floor(linkPanel.info.freeBytes / 1048576)) : ""
                                            }
                                            ThemeButton {
                                                text: qsTr("Refresh storage")
                                                onClicked: linkPanel.run("storage")
                                            }
                                            Label {
                                                Layout.fillWidth: true
                                                wrapMode: Text.WordWrap
                                                text: qsTr("Limit per transfer (MiB)")
                                            }
                                            SpinBox {
                                                objectName: "localLinkBudget"
                                                from: 1
                                                to: 1024
                                                value: linkPanel.info.limitMiB || 1024
                                                editable: true
                                                Accessible.name: qsTr("Limit per transfer (MiB)")
                                                onValueModified: linkPanel.run("limit", {mib: value})
                                            }
                                        }
                                    }
                                }
                            }

                            ColumnLayout {
                                visible: settingsPanel.category === 0
                                Layout.fillWidth: true
                                spacing: 8
                                Label {
                                    visible: outputChoice.visible
                                    text: qsTr("Audio output")
                                    font.pixelSize: 18
                                    font.weight: Font.DemiBold
                                }
                                ThemeComboBox {
                                    id: outputChoice
                                    Layout.fillWidth: true
                                    visible: Qt.platform.os !== "android" && Qt.platform.os !== "ios"
                                    Accessible.name: qsTr("Audio output")
                                    model: shell.player.outputNames
                                    currentIndex: shell.player.outputIndex
                                    onActivated: shell.player.outputIndex = currentIndex
                                }
                                Label { text: qsTr("Audio transitions"); font.pixelSize: 18; font.weight: Font.DemiBold }
                                Label {
                                    Layout.fillWidth: true
                                    wrapMode: Text.WordWrap
                                    color: Constants.textSecondary
                                    text: qsTr("Control how local songs blend into one another. Live streams and unsupported media use normal playback.")
                                }
                                ThemeComboBox {
                                    Layout.fillWidth: true
                                    Accessible.name: qsTr("Audio transition mode")
                                    model: [qsTr("Off — instant"), qsTr("Fade out / in"), qsTr("Linear crossfade"), qsTr("Equal-power mix")]
                                    currentIndex: shell.player.transitionMode
                                    onActivated: shell.player.transitionMode = currentIndex
                                }
                                Label {
                                    Layout.fillWidth: true
                                    wrapMode: Text.WordWrap
                                    color: Constants.textSecondary
                                    text: [
                                        qsTr("Switch directly to the next track."),
                                        qsTr("Fade the current song down, then fade the next one in."),
                                        qsTr("Overlap both songs with complementary linear volume curves."),
                                        qsTr("Blend both songs with equal-power volume curves. No automatic tempo or beat matching.")
                                    ][shell.player.transitionMode]
                                }
                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 112
                                    radius: 12
                                    color: Constants.surfaceSunken
                                    border.color: Constants.borderSubtle
                                    visible: shell.player.transitionMode > 0
                                    Canvas {
                                        id: transitionPreview
                                        anchors.fill: parent
                                        anchors.margins: 12
                                        readonly property bool active: shell.settingsOpen && settingsPanel.category === 0 && shell.player.transitionMode > 0
                                        onActiveChanged: if (active) requestPaint()
                                        onWidthChanged: if (active) requestPaint()
                                        onHeightChanged: if (active) requestPaint()
                                        Connections {
                                            target: shell.player
                                            function onTransitionSettingsChanged() { if (transitionPreview.active) transitionPreview.requestPaint() }
                                        }
                                        Connections {
                                            target: Constants
                                            function onPaletteRevisionChanged() { if (transitionPreview.active) transitionPreview.requestPaint() }
                                        }
                                        onPaint: {
                                            if (!active) return
                                            const ctx=getContext("2d")
                                            ctx.reset()
                                            ctx.clearRect(0,0,width,height)
                                            if (width<20 || height<20) return
                                            const h=height-18, w=width
                                            for (let channel=0;channel<2;++channel) {
                                                ctx.beginPath()
                                                for(let i=0;i<=40;++i) {
                                                    const t=i/40
                                                    let g=channel===0 ? 1-t : t
                                                    if(shell.player.transitionMode===1)
                                                        g=channel===0 ? Math.max(0,1-2*t) : Math.max(0,2*t-1)
                                                    else if(shell.player.transitionMode===3)
                                                        g=channel===0 ? Math.cos(t*Math.PI/2) : Math.sin(t*Math.PI/2)
                                                    const x=t*w,y=(1-g)*h+2
                                                    if(i===0) ctx.moveTo(x,y); else ctx.lineTo(x,y)
                                                }
                                                ctx.strokeStyle=channel===0 ? Constants.spectrumBase : Constants.spectrumTip
                                                ctx.lineWidth=2
                                                ctx.stroke()
                                            }
                                            ctx.font="11px sans-serif"
                                            ctx.fillStyle=Constants.textSecondary
                                            ctx.textAlign="left"
                                            ctx.fillText(qsTr("Outgoing"),0,height-2)
                                            ctx.textAlign="right"
                                            ctx.fillText(qsTr("Incoming"),width,height-2)
                                        }
                                    }
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    enabled: shell.player.transitionMode > 0
                                    Label { text: qsTr("Transition duration"); Layout.fillWidth: true }
                                    Label { text: (shell.player.transitionDuration/1000).toFixed(1)+" s"; color: Constants.textSecondary }
                                }
                                Slider {
                                    Layout.fillWidth: true
                                    enabled: shell.player.transitionMode > 0
                                    from: 500; to: 12000; stepSize: 500
                                    value: shell.player.transitionDuration
                                    Accessible.name: qsTr("Audio transition duration")
                                    onMoved: shell.player.transitionDuration = Math.round(value)
                                }
                                Switch {
                                    Layout.fillWidth: true
                                    text: qsTr("Automatic transitions")
                                    enabled: shell.player.transitionMode > 0
                                    checked: shell.player.autoTransitions
                                    onToggled: shell.player.autoTransitions = checked
                                }
                                Switch {
                                    Layout.fillWidth: true
                                    text: qsTr("Transitions on manual track changes")
                                    enabled: shell.player.transitionMode > 0
                                    checked: shell.player.manualTransitions
                                    onToggled: shell.player.manualTransitions = checked
                                }
                                Label {
                                    visible: shell.player.transitioning
                                    color: Constants.accent
                                    text: qsTr("Transition in progress")
                                }
                                ThemeButton {
                                    text: qsTr("Reset audio transitions")
                                    onClicked: {
                                        shell.player.transitionMode=0
                                        shell.player.transitionDuration=5000
                                        shell.player.autoTransitions=true
                                        shell.player.manualTransitions=true
                                    }
                                }
                                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Constants.divider }
                                Label { text: qsTr("Playback"); font.pixelSize: 18; font.weight: Font.DemiBold }
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label { text: qsTr("Volume"); Layout.fillWidth: true }
                                    Label { text: Math.round(shell.player.volume*100)+"%"; color: Constants.textSecondary }
                                }
                                Slider {
                                    Layout.fillWidth: true
                                    from: 0; to: 1; stepSize: 0.01
                                    value: shell.player.volume
                                    Accessible.name: qsTr("Playback volume")
                                    onMoved: shell.player.volume=value
                                }
                                Switch {
                                    text: qsTr("Shuffle")
                                    checked: shell.player.shuffle
                                    onToggled: shell.player.shuffle=checked
                                }
                                ThemeComboBox {
                                    Layout.fillWidth: true
                                    Accessible.name: qsTr("Repeat")
                                    model: [qsTr("Repeat off"), qsTr("Repeat all"), qsTr("Repeat one")]
                                    currentIndex: shell.player.repeat
                                    onActivated: shell.player.repeat=currentIndex
                                }
                            }

                            ColumnLayout {
                                visible: settingsPanel.category === 1
                                Layout.fillWidth: true
                                spacing: 8
                                Label { text: qsTr("Appearance"); font.pixelSize: 18; font.weight: Font.DemiBold }
                                ThemeComboBox {
                                    id: appearances
                                    Layout.fillWidth: true
                                    textRole: "name"
                                    Accessible.name: qsTr("Player appearance")
                                    model: shell.plugins.items.filter(function(item) { return item.kind === "shell" })
                                    onActivated: shell.plugins.shell = model[currentIndex].entry
                                }
                                ThemeButton {
                                    text: qsTr("Remove selected appearance")
                                    visible: appearances.currentIndex >= 0 && appearances.model[appearances.currentIndex]?.removable === true
                                    onClicked: shell.plugins.remove(appearances.model[appearances.currentIndex].id)
                                }
                                Switch { text: qsTr("Light theme"); checked: !Constants.isDark; onToggled: preferences.lightTheme = checked }
                                Label {
                                    text: qsTr("Language")
                                    font.weight: Font.DemiBold
                                    Layout.topMargin: 8
                                }
                                ThemeComboBox {
                                    id: languageChoice
                                    objectName: "languageSelector"
                                    Layout.fillWidth: true
                                    Accessible.name: qsTr("Language")
                                    model: shell.player.availableLanguages
                                    textRole: "label"
                                    valueRole: "code"
                                    onActivated: index => shell.player.language = model[index].code
                                    onModelChanged: syncLanguage()
                                    Component.onCompleted: syncLanguage()
                                    function syncLanguage() {
                                        currentIndex = indexOfValue(shell.player.language)
                                    }
                                    Connections {
                                        target: shell.player
                                        function onLanguageChanged() { languageChoice.syncLanguage() }
                                        function onUiRetranslated() { languageChoice.syncLanguage() }
                                    }
                                }
                                Label {
                                    text: qsTr("Theme color")
                                    font.weight: Font.DemiBold
                                    Layout.topMargin: 8
                                }
                                Label {
                                    Layout.fillWidth: true
                                    wrapMode: Text.WordWrap
                                    text: qsTr("Changes the entire palette: backgrounds, panels, buttons, selections and visualizers.")
                                    color: Constants.textSecondary
                                }
                                Flow {
                                    Layout.fillWidth: true
                                    spacing: 6
                                    Repeater {
                                        model: [
                                            {name: qsTr("Gold"), color: ""},
                                            {name: qsTr("Blue"), color: "#478BEE"},
                                            {name: qsTr("Teal"), color: "#13B5A6"},
                                            {name: qsTr("Green"), color: "#48AE68"},
                                            {name: qsTr("Violet"), color: "#986BEA"},
                                            {name: qsTr("Rose"), color: "#D95784"},
                                            {name: qsTr("Orange"), color: "#EA8A36"}
                                        ]
                                        delegate: ToolButton {
                                            id: swatch
                                            required property var modelData
                                            width: 44
                                            height: 44
                                            checkable: true
                                            checked: Constants.customAccent.toLowerCase() === modelData.color.toLowerCase()
                                            Accessible.name: modelData.name
                                            onClicked: Constants.customAccent = modelData.color
                                            background: Rectangle {
                                                radius: 22
                                                color: Constants.surfaceRaised
                                                border.width: swatch.checked || swatch.visualFocus ? 2 : 0
                                                border.color: Constants.focusRing
                                            }
                                            contentItem: Item {
                                                Rectangle {
                                                    anchors.centerIn: parent
                                                    width: 26
                                                    height: 26
                                                    radius: 13
                                                    color: swatch.modelData.color || Constants.lionGold
                                                }
                                            }
                                            ThemeToolTip { visible: swatch.hovered; text: swatch.modelData.name }
                                        }
                                    }
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    ThemeButton {
                                        Layout.fillWidth: true
                                        text: qsTr("Custom color…")
                                        onClicked: shell.openThemeColorDialog()
                                    }
                                    ThemeButton {
                                        text: qsTr("Reset")
                                        enabled: Constants.hasCustomAccent
                                        onClicked: Constants.customAccent = ""
                                    }
                                }
                                Label { text: qsTr("Logo"); font.weight: Font.DemiBold }
                                RowLayout {
                                    Layout.fillWidth: true
                                    Rectangle {
                                        Layout.preferredWidth: 20
                                        Layout.preferredHeight: 20
                                        radius: 10
                                        color: shell.logoColor
                                        border.color: Constants.borderStrong
                                    }
                                    ThemeButton {
                                        text: qsTr("Logo color…")
                                        onClicked: shell.openLogoColorDialog()
                                    }
                                    ThemeButton {
                                        text: qsTr("Use theme color")
                                        enabled: preferences.customLogoColor.length > 0
                                        onClicked: preferences.customLogoColor = ""
                                    }
                                }
    
    
                            }

                            ColumnLayout {
                                visible: settingsPanel.category === 2
                                Layout.fillWidth: true
                                spacing: 8
                                Label {
                                    text: qsTr("Visualizer motion")
                                    font.weight: Font.DemiBold
                                    Layout.topMargin: 8
                                }
                                Switch {
                                    text: qsTr("Low-power mode")
                                    checked: preferences.lowPowerMode
                                    onToggled: preferences.lowPowerMode = checked
                                }
                                Label {
                                    Layout.fillWidth: true
                                    wrapMode: Text.WordWrap
                                    color: Constants.textSecondary
                                    text: qsTr("Replace live visualizers with static artwork and suspend audio analysis. Playback quality is unchanged.")
                                }
                                Switch { text: qsTr("Reduce motion"); checked: preferences.reduceMotion; onToggled: preferences.reduceMotion = checked }
                                Switch {
                                    text: qsTr("Smooth visualizers")
                                    checked: Constants.visualSmoothing
                                    onToggled: Constants.visualSmoothing = checked
                                }
                                Label {
                                    Layout.fillWidth: true
                                    wrapMode: Text.WordWrap
                                    color: Constants.textSecondary
                                    text: Constants.reduceMotion ? qsTr("Reduce motion overrides visual smoothing.")
                                        : qsTr("Smooth audio response and crossfade visualizer changes. Does not affect sound.")
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    enabled: Constants.smoothVisuals
                                    Label { text: qsTr("Attack"); Layout.fillWidth: true }
                                    Label { text: Constants.visualAttackMs + " ms"; color: Constants.textSecondary }
                                }
                                Slider {
                                    Layout.fillWidth: true
                                    enabled: Constants.smoothVisuals
                                    from: 15; to: 300; stepSize: 5
                                    value: Constants.visualAttackMs
                                    Accessible.name: qsTr("Visualizer rise time")
                                    onMoved: Constants.visualAttackMs = Math.round(value)
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    enabled: Constants.smoothVisuals
                                    Label { text: qsTr("Release"); Layout.fillWidth: true }
                                    Label { text: Constants.visualReleaseMs + " ms"; color: Constants.textSecondary }
                                }
                                Slider {
                                    Layout.fillWidth: true
                                    enabled: Constants.smoothVisuals
                                    from: 50; to: 1200; stepSize: 10
                                    value: Constants.visualReleaseMs
                                    Accessible.name: qsTr("Visualizer fall time")
                                    onMoved: Constants.visualReleaseMs = Math.round(value)
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    enabled: Constants.smoothVisuals
                                    Label { text: qsTr("Mode crossfade"); Layout.fillWidth: true }
                                    Label { text: Constants.visualTransitionMs + " ms"; color: Constants.textSecondary }
                                }
                                Slider {
                                    Layout.fillWidth: true
                                    enabled: Constants.smoothVisuals
                                    from: 0; to: 1200; stepSize: 20
                                    value: Constants.visualTransitionMs
                                    Accessible.name: qsTr("Visualizer transition duration")
                                    onMoved: Constants.visualTransitionMs = Math.round(value)
                                }
                                ThemeButton {
                                    text: qsTr("Reset motion settings")
                                    onClicked: Constants.resetVisualMotion()
                                }
                            }

                            ColumnLayout {
                                visible: settingsPanel.category === 3
                                Layout.fillWidth: true
                                spacing: 8
                                Label { text: qsTr("Extensions"); font.pixelSize: 18; font.weight: Font.DemiBold; Layout.topMargin: 8 }
                                ThemeButton {
                                    readonly property var selectedPlugin: shell.plugins.items.find(item =>
                                        item.removable && item.kind === "visualizer"
                                        && "plugin:" + item.id === shell.visualEffect.key)
                                    text: qsTr("Remove selected visualizer")
                                    visible: !!selectedPlugin
                                    onClicked: shell.plugins.remove(selectedPlugin.id)
                                }
                                ThemeComboBox {
                                    id: extensions
                                    Layout.fillWidth: true
                                    textRole: "name"
                                    Accessible.name: qsTr("Open an extension")
                                    visible: count > 0
                                    model: shell.plugins.items.filter(function(item) {
                                        return item.kind === "page" || item.kind === "source" || item.kind === "settings"
                                    })
                                    onActivated: shell.openExtension(model[currentIndex])
                                }
                                ThemeButton { text: qsTr("Browse catalog"); visible: !!shell.plugins.catalog; onClicked: shell.openCatalogDialog() }
                                ThemeButton { text: qsTr("Load QML manifest"); onClicked: shell.openManifestDialog() }
                                ThemeButton {
                                    text: qsTr("Load native plugin")
                                    visible: Qt.platform.os !== "android" && Qt.platform.os !== "ios"
                                    onClicked: shell.openNativeDialog()
                                }
                                Label {
                                    visible: text.length > 0
                                    Layout.fillWidth: true
                                    wrapMode: Text.Wrap
                                    color: Constants.accent
                                    text: shell.plugins.error
                                }
                            }

                        }
                    }
                }
            }
        }

        Pane {
            id: transport
            Layout.fillWidth: true
            padding: shell.shortViewport ? 6 : shell.compact ? 8 : 14
            opacity: shell.showSceneControls ? 1 : 0
            enabled: shell.showSceneControls
            Behavior on opacity {
                enabled: !preferences.reduceMotion
                NumberAnimation { duration: 150; easing.type: Easing.OutQuad }
            }
            readonly property real sideWidth: playbackActions.implicitWidth
            background: Rectangle {
                radius: 16
                color: Constants.surfaceRaised
                border.color: Constants.borderSubtle
            }

            ColumnLayout {
                anchors.fill: parent
                spacing: 2

                Label {
                    Layout.fillWidth: true
                    text: shell.player.error.length ? shell.player.error : shell.feedback
                    visible: text.length > 0
                    Accessible.role: Accessible.StaticText
                    wrapMode: Text.Wrap
                    color: Constants.accent
                }

                RowLayout {
                    visible: shell.compactBrowsing
                    Layout.fillWidth: true
                    ArtworkButton {
                        id: compactTitle
                        display: AbstractButton.TextOnly
                        KeyNavigation.right: compactPlay.enabled ? compactPlay : null
                        KeyNavigation.up: shell.browserAction
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        Layout.minimumHeight: 48
                        text: shell.player.title || qsTr("No track selected")
                        Accessible.name: qsTr("Open Now Playing: %1").arg(text)
                        contentItem: Label {
                            text: compactTitle.text
                            color: Constants.textPrimary
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                            font.weight: Font.DemiBold
                        }
                        onClicked: {
                            shell.switchSection(0)
                            Qt.callLater(function() {
                                shell.stageAction.forceActiveFocus(Qt.TabFocusReason)
                            })
                        }
                    }
                    ArtworkButton {
                        id: compactPlay
                        KeyNavigation.left: compactTitle
                        icon.source: shell.artwork(shell.player.playRequested ? "pause" : "play")
                        Accessible.name: shell.player.playRequested ? qsTr("Pause") : qsTr("Play")
                        enabled: shell.player.index >= 0
                        onClicked: shell.player.toggle()
                    }
                }

                RowLayout {
                    visible: !shell.compactBrowsing
                    Layout.fillWidth: true
                    Label {
                        text: shell.time(seek.pressed ? seek.value * shell.player.duration : shell.player.position)
                        color: Constants.textSecondary
                    }
                    Slider {
                        id: seek
                        property real pendingPosition: -1
                        property int dragGeneration: -1
                        PointHandler {
                            onCanceled: seek.dragGeneration = -1
                        }
                        onEnabledChanged: if (!enabled) dragGeneration = -1
                        Layout.fillWidth: true
                        Layout.preferredHeight: 32
                        enabled: shell.player.seekable && shell.player.duration > 0
                        Accessible.name: qsTr("Playback position")
                        onPressedChanged: {
                            if (pressed) {
                                dragGeneration = shell.player.entryGeneration
                                pendingPosition = -1
                            } else if (pendingPosition >= 0) {
                                shell.player.seekEntry(dragGeneration, pendingPosition)
                                pendingPosition = -1
                            }
                        }
                        onMoved: {
                            const position = Math.round(value * shell.player.duration)
                            if (pressed)
                                pendingPosition = position
                            else
                                shell.player.seek(position)
                        }
                        Binding on value {
                            when: !seek.pressed
                            restoreMode: Binding.RestoreNone
                            value: shell.player.duration > 0 ? shell.player.position / shell.player.duration : 0
                        }
                    }
                    Label {
                        text: shell.player.index >= 0 && !shell.player.seekable && shell.player.duration === 0
                              ? qsTr("Live") : shell.time(shell.player.duration)
                        color: Constants.textSecondary
                    }
                }

                RowLayout {
                    visible: !shell.compactBrowsing
                    id: playbackRow
                    Layout.fillWidth: true
                    spacing: shell.compact ? 2 : 4

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: transport.sideWidth
                        Layout.minimumWidth: transport.sideWidth
                        Label {
                            anchors.fill: parent
                            anchors.leftMargin: 4
                            anchors.rightMargin: 8
                            verticalAlignment: Text.AlignVCenter
                            visible: !shell.compact
                            text: shell.player.title || qsTr("No track selected")
                            elide: Text.ElideMiddle
                            font.weight: Font.DemiBold
                        }
                    }
                    ArtworkButton {
                        id: previousTrack
                        icon.source: shell.artwork("skip-back")
                        Accessible.name: qsTr("Previous track")
                        enabled: shell.player.canGoPrevious
                        onClicked: shell.player.previous()
                    }
                    AccentButton {
                        id: playPause
                        KeyNavigation.up: shell.stageAction
                        labelWidthLimit: shell.width - 2 * shellLayout.anchors.margins - transport.leftPadding
                                         - transport.rightPadding - 2 * transport.sideWidth - 4 * playbackRow.spacing
                                         - previousTrack.implicitWidth - nextTrack.implicitWidth
                        Accessible.name: text
                        text: shell.player.playRequested ? qsTr("Pause") : qsTr("Play")
                        icon.source: shell.accentArtwork(shell.player.playRequested ? "pause" : "play")
                        enabled: shell.player.index >= 0
                        scale: down && !preferences.reduceMotion ? 0.96 : 1
                        Behavior on scale {
                            enabled: !preferences.reduceMotion
                            NumberAnimation { duration: 150; easing.type: Easing.OutQuad }
                        }
                        onClicked: shell.player.toggle()
                    }
                    ArtworkButton {
                        id: nextTrack
                        icon.source: shell.artwork("skip-forward")
                        Accessible.name: qsTr("Next track")
                        enabled: shell.player.canGoNext
                        onClicked: shell.player.next()
                    }
                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: transport.sideWidth
                        Layout.minimumWidth: transport.sideWidth

                        RowLayout {
                            id: playbackActions
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 4

                            ArtworkButton {
                                id: queueToggle
                                KeyNavigation.up: shell.browserAction
                                visible: !shell.compact && !shell.expanded
                                icon.source: shell.artwork("playlist")
                                checkable: true
                                checked: shell.showingQueue
                                Accessible.name: shell.showingQueue ? qsTr("Close play queue") : qsTr("Open play queue")
                                onClicked: shell.toggleQueue()
                            }
                            ArtworkButton {
                                id: playbackOptions
                                KeyNavigation.up: visualScene.visible ? shell.stageAction : shell.browserAction
                                icon.source: shell.artwork("more-horizontal")
                                Accessible.name: qsTr("Playback options")
                                onClicked: playbackMenu.open()
                                ThemeMenu {
                                    id: playbackMenu
                                    y: -height
                                    x: playbackOptions.width - width
                                    ThemeMenuItem {
                                        text: qsTr("Shuffle")
                                        icon.source: shell.artwork("shuffle")
                                        checkable: true
                                        checked: shell.player.shuffle
                                        onTriggered: shell.player.shuffle = checked
                                    }
                                    ThemeMenuItem {
                                        text: shell.repeatLabel
                                        icon.source: shell.artwork("repeat")
                                        onTriggered: shell.player.repeat = (shell.player.repeat + 1) % 3
                                    }
                                    ThemeMenuItem {
                                        visible: shell.compact
                                        height: visible ? implicitHeight : 0
                                        text: qsTr("Volume…")
                                        icon.source: shell.artwork("volume")
                                        onTriggered: volumePopup.open()
                                    }
                                }
                            }
                            Slider {
                                id: desktopVolume
                                visible: !shell.compact
                                Layout.preferredWidth: 92
                                value: shell.player.volume
                                Accessible.name: qsTr("Volume")
                                ThemeToolTip {
                                    visible: desktopVolume.hovered || desktopVolume.pressed
                                    text: qsTr("Volume %1%").arg(Math.round(desktopVolume.value * 100))
                                }
                                onMoved: shell.player.volume = value
                            }
                        }
                    }
                }
            }
        }

        TabBar {
            id: compactNav
            visible: shell.compact && !shell.expanded
            Layout.fillWidth: true
            currentIndex: shell.section
            background: Item {}
            Repeater {
                model: [qsTr("Playing"), qsTr("Queue"), qsTr("Library"), qsTr("Playlists")]
                TabButton {
                    required property int index
                    required property string modelData
                    text: modelData
                    font.pixelSize: shell.width < 380 ? 11 : 13
                    implicitHeight: 48
                    KeyNavigation.up: shell.transportAction
                    onClicked: shell.switchSection(index)
                }
            }
        }
    }

    Popup {
        id: volumePopup
        focus: true
        Material.theme: Constants.isDark ? Material.Dark : Material.Light
        Material.background: Constants.surfaceRaised
        Material.foreground: Constants.textPrimary
        Material.accent: Constants.accent
        background: ThemeSurface {}
        anchors.centerIn: Overlay.overlay
        width: Math.min(shell.width - 40, 300)
        modal: true
        onOpened: volumeSlider.forceActiveFocus(Qt.PopupFocusReason)
        contentItem: ColumnLayout {
            Label { text: qsTr("Volume"); font.weight: Font.DemiBold }
            Slider {
                id: volumeSlider
                Layout.fillWidth: true
                value: shell.player.volume
                Accessible.name: qsTr("Volume")
                onMoved: shell.player.volume = value
            }
        }
    }

    function openMiniPlayer() {
        miniLoader.active = true
        if (miniLoader.item) {
            miniLoader.item.show()
            miniLoader.item.raise()
            miniLoader.item.requestActivate()
        }
    }
    Loader {
        id: miniLoader
        active: false
        sourceComponent: ApplicationWindow {
            id: mini
            visible: false
            width: 330
            height: 116
            title: qsTr("YoungLion mini player")
            flags: Qt.Tool
            Material.theme: Constants.isDark ? Material.Dark : Material.Light
            Material.accent: Constants.accent
            Material.foreground: Constants.textPrimary
            Material.background: Constants.background
            color: Constants.background
            palette.window: Constants.background
            palette.base: Constants.surface
            palette.button: Constants.controlSurface
            palette.buttonText: Constants.textPrimary
            palette.text: Constants.textPrimary
            palette.highlight: Constants.accent
            palette.highlightedText: Constants.textOnPrimary
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 10
                Label { text: shell.player.title || qsTr("No track selected"); Layout.fillWidth: true; elide: Text.ElideRight }
                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    ArtworkButton {
                        icon.source: shell.artwork("skip-back")
                        Accessible.name: qsTr("Previous track")
                        enabled: shell.player.canGoPrevious
                        onClicked: shell.player.previous()
                    }
                    AccentButton {
                        text: shell.player.playRequested ? qsTr("Pause") : qsTr("Play")
                        icon.source: shell.accentArtwork(shell.player.playRequested ? "pause" : "play")
                        enabled: shell.player.index >= 0
                        onClicked: shell.player.toggle()
                    }
                    ArtworkButton {
                        icon.source: shell.artwork("skip-forward")
                        Accessible.name: qsTr("Next track")
                        enabled: shell.player.canGoNext
                        onClicked: shell.player.next()
                    }
                }
            }
        }
    }
}
