import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import MusicPlayer

ApplicationWindow {
    id: window
    required property var player
    required property var plugins
    readonly property bool shellReady: shell.status === Loader.Ready && shell.item instanceof Item
    width: Math.min(1220, Screen.desktopAvailableWidth)
    height: Math.min(820, Screen.desktopAvailableHeight)
    minimumWidth: 320
    minimumHeight: 440
    visible: true
    title: Constants.appName
    color: Constants.background
    Material.theme: Constants.isDark ? Material.Dark : Material.Light
    Material.primary: Constants.primary
    Material.accent: Constants.accent
    Material.background: Constants.background
    Material.foreground: Constants.textPrimary
    palette.window: Constants.background
    palette.windowText: Constants.textPrimary
    palette.base: Constants.surface
    palette.alternateBase: Constants.surfaceAlt
    palette.button: Constants.controlSurface
    palette.buttonText: Constants.textPrimary
    palette.text: Constants.textPrimary
    palette.highlight: Constants.accent
    palette.highlightedText: Constants.textOnPrimary
    palette.placeholderText: Constants.textPlaceholder
    palette.link: Constants.textLink
    palette.mid: Constants.border
    palette.dark: Constants.surfaceSunken
    palette.light: Constants.surfaceRaised

    Loader {
        id: shell
        anchors.fill: parent
        function reload() {
            setSource(window.plugins.shell, { player: window.player, plugins: window.plugins })
        }
        Component.onCompleted: reload()
        function recover() {
            // Another selection may have loaded while the failure was queued.
            if (window.plugins.shell !== window.plugins.defaultShell
                    && (status === Loader.Error || (status === Loader.Ready && !window.shellReady)))
                window.plugins.shell = window.plugins.defaultShell
        }
        onStatusChanged: if (status === Loader.Error) Qt.callLater(recover)
        // A synchronous replacement can stay Ready throughout the switch.
        onLoaded: if (!(item instanceof Item)) Qt.callLater(recover)
    }

    Connections {
        target: window.plugins
        function onShellChanged() { shell.reload() }
    }
    Shortcut {
        sequences: [ "Back" ]
        enabled: window.plugins.shell !== window.plugins.defaultShell
        onActivated: window.plugins.shell = window.plugins.defaultShell
    }
    Shortcut {
        sequence: "Ctrl+Shift+R"
        onActivated: window.plugins.shell = window.plugins.defaultShell
    }
}
