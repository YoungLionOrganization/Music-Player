import QtQuick
import MusicPlayer

Canvas {
    id: effect
    required property var player
    required property string mode
    property color logoColor: Constants.accent
    readonly property real orbitSize: Math.min(width, height)
    readonly property var orbitDirections: Array.from({ length: 32 }, (_, band) => {
        const angle = (band + 0.5) * Math.PI / 32
        return { x: Math.sin(angle), y: Math.cos(angle) }
    })
    readonly property var orbitColors: [Constants.borderStrong, Constants.gold600,
                                         Constants.brandPrimary, Constants.accent]
    property var orbitLevels: []
    readonly property int historyLimit: 32
    property var history: []
    property bool pendingAudio: false
    readonly property bool plotActive: visible && Window.window !== null
                                       && Window.window.visible && Window.window.visibility !== Window.Minimized
                                       && Qt.application.state !== Qt.ApplicationSuspended
                                       && Qt.application.state !== Qt.ApplicationHidden

    onModeChanged: {
        orbitLevels = []
        history = []
        pendingAudio = true
        requestPaint()
    }

    onWidthChanged: if (plotActive) requestPaint()
    onHeightChanged: if (plotActive) requestPaint()

    Rectangle {
        anchors.centerIn: parent
        visible: effect.mode === "orbit" && effect.orbitSize >= 40
        width: effect.orbitSize * 0.49
        height: width
        radius: width / 2
        color: Constants.surfaceRaised
        border.width: 1
        border.color: Constants.borderSubtle

        Image {
            objectName: "orbitLogo"
            anchors.centerIn: parent
            width: parent.width * 0.64
            height: width
            fillMode: Image.PreserveAspectFit
            source: visible ? "image://musicplayer-logo/" + effect.logoColor.toString().slice(1) : ""
        }
    }

    onPlotActiveChanged: {
        if (plotActive) {
            pendingAudio = true
            requestPaint()
        }
    }

    Connections {
        target: effect.player

        function onAudioChanged() {
            if (effect.player.spectrum.length === 0) {
                effect.history = []
                effect.orbitLevels = []
                if (effect.plotActive)
                    effect.requestPaint()
            }
            if (effect.plotActive)
                effect.pendingAudio = true
        }
    }

    Connections {
        target: Constants
        function onIsDarkChanged() { if (effect.plotActive) effect.requestPaint() }
    }

    Timer {
        interval: 50
        repeat: true
        running: effect.plotActive && effect.pendingAudio

        onTriggered: {
            effect.pendingAudio = false
            const bands = effect.player.spectrum
            if (effect.mode === "orbit") {
                effect.updateOrbit(bands)
            } else if (bands.length > 0) {
                effect.history.push(bands)
                if (effect.history.length > effect.historyLimit)
                    effect.history.shift()
            }
            effect.requestPaint()
        }
    }

    function updateOrbit(bands) {
        for (let band = 0; band < orbitDirections.length; ++band) {
            const level = Math.sqrt(Math.min(1, Math.max(0, bands[band] || 0)))
            const old = orbitLevels[band] || 0
            orbitLevels[band] = old + (level - old) * (level > old ? 0.72 : 0.34)
        }
    }

    function drawOrbit(ctx) {
        const radius = orbitSize * 0.27
        const reach = orbitSize * 0.18
        ctx.translate(width / 2, height / 2)
        ctx.lineCap = "round"
        ctx.lineWidth = Math.max(1, Math.min(4, orbitSize / 80))

        for (let group = 0; group < orbitColors.length; ++group) {
            ctx.strokeStyle = orbitColors[group]
            ctx.beginPath()
            for (let band = 0; band < orbitDirections.length; ++band) {
                const level = orbitLevels[band] || 0
                if (Math.min(3, Math.floor(level * 6)) !== group)
                    continue
                const { x, y } = orbitDirections[band]
                const end = radius + 1 + level * reach
                ctx.moveTo(x * radius, y * radius)
                ctx.lineTo(x * end, y * end)
                ctx.moveTo(-x * radius, y * radius)
                ctx.lineTo(-x * end, y * end)
            }
            ctx.stroke()
        }
    }

    function drawWaterfall(ctx) {
        const bandCount = 32
        const step = width / bandCount
        const rowHeight = height / historyLimit
        const quiet = Constants.tone(Constants.gold700, Constants.gold600)
        const strong = Constants.tone(Constants.gold900, Constants.lionGoldBright)
        const shades = []
        for (let level = 0; level <= 8; ++level)
            shades.push(Constants.mix(quiet, strong, level / 8))

        ctx.fillStyle = Constants.surfaceSunken
        ctx.fillRect(0, 0, width, height)
        ctx.strokeStyle = Constants.borderSubtle
        ctx.lineWidth = 1
        ctx.beginPath()
        for (let band = 8; band < bandCount; band += 8) {
            ctx.moveTo(band * step, 0)
            ctx.lineTo(band * step, height)
        }
        ctx.stroke()

        for (let row = 0; row < history.length; ++row) {
            const bands = history[row]
            const y = (historyLimit - history.length + row) * rowHeight
            for (let band = 0; band < bandCount; ++band) {
                const energy = Math.sqrt(bands[band] || 0)
                const level = Math.min(8, Math.round(energy * 15))
                if (level === 0)
                    continue
                ctx.globalAlpha = 0.22 + level * 0.09
                ctx.fillStyle = shades[level]
                ctx.fillRect(band * step, y, Math.max(1, step - 1), Math.max(1, rowHeight - 1))
            }
        }
        ctx.globalAlpha = 1
    }

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        ctx.clearRect(0, 0, width, height)
        if (width < 1 || height < 1)
            return
        if (mode === "orbit")
            drawOrbit(ctx)
        else
            drawWaterfall(ctx)
    }
}
