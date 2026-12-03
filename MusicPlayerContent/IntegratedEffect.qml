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
    readonly property var orbitColors: [Constants.orbitQuiet, Constants.orbitLow,
                                         Constants.visualizerPrimary, Constants.spectrumTip]
    property var orbitLevels: []
    readonly property int bandCount: 32
    readonly property int historyLimit: 48
    readonly property int waterfallLevels: 12
    readonly property real waterfallInset: Math.min(12, Math.min(width, height) * 0.06)
    readonly property var waterfallPalette: Array.from({ length: waterfallLevels + 1 }, (_, level) => {
        const strength = level / waterfallLevels
        return Constants.mix(Constants.surfaceSunken, Constants.accent, Math.pow(strength, 0.85))
    })
    property var history: []
    property int historyHead: 0
    property int historyCount: 0
    property bool pendingAudio: false
    readonly property bool plotActive: visible && Window.window !== null
                                       && Window.window.visible && Window.window.visibility !== Window.Minimized
                                       && Qt.application.state !== Qt.ApplicationSuspended
                                       && Qt.application.state !== Qt.ApplicationHidden

    onModeChanged: {
        orbitLevels = []
        clearHistory()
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

    Rectangle {
        visible: effect.mode === "waterfall"
        anchors.fill: parent
        anchors.margins: effect.waterfallInset
        gradient: Gradient {
            GradientStop { position: 0; color: Constants.withAlpha(Constants.surfaceSunken, 0.66) }
            GradientStop { position: 0.7; color: Constants.withAlpha(Constants.surfaceSunken, 0) }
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
                effect.clearHistory()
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
        function onPaletteRevisionChanged() { if (effect.plotActive) effect.requestPaint() }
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
                effect.recordWaterfall(bands)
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

    function clearHistory() {
        history = []
        historyHead = 0
        historyCount = 0
    }

    function recordWaterfall(bands) {
        const row = new Uint8Array(bandCount)
        for (let band = 0; band < bandCount; ++band) {
            const energy = Math.min(1, Math.max(0, bands[band] || 0))
            row[band] = Math.round(Math.log1p(18 * energy) / Math.log(19) * waterfallLevels)
        }
        history[historyHead] = row
        historyHead = (historyHead + 1) % historyLimit
        historyCount = Math.min(historyCount + 1, historyLimit)
    }

    function drawWaterfall(ctx) {
        const left = waterfallInset
        const top = waterfallInset
        const plotWidth = width - 2 * left
        const plotHeight = height - 2 * top
        const step = plotWidth / bandCount
        const rowHeight = plotHeight / historyLimit
        const oldest = (historyHead + historyLimit - historyCount) % historyLimit
        ctx.fillStyle = Constants.surfaceSunken
        ctx.fillRect(left, top, plotWidth, plotHeight)

        for (let row = 0; row < historyCount; ++row) {
            const bands = history[(oldest + row) % historyLimit]
            const y = Math.floor(top + (historyLimit - historyCount + row) * rowHeight)
            const bottom = Math.floor(top + (historyLimit - historyCount + row + 1) * rowHeight)

            let start = 0
            while (start < bandCount) {
                const level = bands[start]
                let end = start + 1
                while (end < bandCount && bands[end] === level)
                    ++end

                if (level > 0) {
                    const x = Math.round(left + start * step)
                    const right = Math.round(left + end * step)
                    ctx.fillStyle = waterfallPalette[level]
                    ctx.fillRect(x, y, right - x, bottom - y)
                }
                start = end
            }
        }
    }

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        ctx.clearRect(0, 0, width, height)
        if (width < 16 || height < 16)
            return
        if (mode === "orbit")
            drawOrbit(ctx)
        else
            drawWaterfall(ctx)
    }
}
