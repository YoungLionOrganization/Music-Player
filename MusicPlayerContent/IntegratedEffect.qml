import QtQuick
import MusicPlayer

Canvas {
    id: effect
    required property var player
    required property string mode
    property color logoColor: Constants.accent
    readonly property real orbitSize: Math.min(width, height)
    readonly property int orbitBarCount: 64
    readonly property var orbitDirections: Array.from({ length: orbitBarCount }, (_, band) => {
        const angle = -Math.PI / 2 + band * Math.PI * 2 / orbitBarCount
        return { x: Math.cos(angle), y: Math.sin(angle) }
    })
    property var orbitLevels: Array(orbitBarCount).fill(0)
    property var orbitPeaks: Array(orbitBarCount).fill(0)
    property var latestBands: []
    property real bassPulse: 0
    property bool orbitSettling: false
    property double lastFrame: 0
    readonly property real centerScale: Constants.reduceMotion ? 1 : 1 + bassPulse * 0.065
    function resetOrbit() {
        orbitLevels = Array(orbitBarCount).fill(0)
        orbitPeaks = Array(orbitBarCount).fill(0)
        latestBands = []
        bassPulse = 0
        orbitSettling = false
        lastFrame = 0
    }
    readonly property int bandCount: 32
    readonly property int historyLimit: 48
    readonly property int waterfallLevels: 12
    readonly property real waterfallInset: Math.min(12, Math.min(width, height) * 0.06)
    readonly property var waterfallPalette: Array.from({ length: waterfallLevels + 1 }, (_, level) => {
        const strength = level / waterfallLevels
        if (strength <= 0.25)
            return Constants.mix(Constants.surfaceSunken, Constants.spectrumBase, strength / 0.25)
        return Constants.visualizerGradient((strength - 0.25) / 0.75)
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
        resetOrbit()
        clearHistory()
        pendingAudio = true
        requestPaint()
    }

    onWidthChanged: if (plotActive) requestPaint()
    onHeightChanged: if (plotActive) requestPaint()

    Rectangle {
        anchors.centerIn: parent
        visible: effect.mode === "orbit" && effect.orbitSize >= 40
        width: effect.orbitSize * 0.38 * effect.centerScale
        height: width
        radius: width / 2
        color: Constants.surfaceRaised
        border.width: 1
        border.color: Constants.withAlpha(Constants.spectrumMiddle, 0.45 + effect.bassPulse * 0.35)
        gradient: Gradient {
            GradientStop { position: 0; color: Constants.mix(Constants.surfaceRaised, Constants.spectrumMiddle, 0.12) }
            GradientStop { position: 1; color: Constants.surfaceSunken }
        }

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
            latestBands = player.playing ? player.spectrum : []
            pendingAudio = true
            requestPaint()
        } else {
            lastFrame = 0
        }
    }

    Connections {
        target: effect.player
        function onAudioChanged() {
            const bands = effect.player.spectrum
            if (!bands.length) {
                effect.clearHistory()
                effect.resetOrbit()
            } else {
                effect.latestBands = bands
            }
            if (effect.plotActive) {
                effect.pendingAudio = true
                effect.requestPaint()
            }
        }
        function onStateChanged() {
            if (!effect.player.playing) {
                effect.latestBands = []
                effect.lastFrame = 0
                effect.orbitSettling = true
            }
        }
    }

    Connections {
        target: Constants
        function onPaletteRevisionChanged() { if (effect.plotActive) effect.requestPaint() }
        function onReduceMotionChanged() { if (effect.plotActive) effect.requestPaint() }
    }

    Timer {
        interval: Constants.reduceMotion ? 50 : 33
        repeat: true
        running: effect.plotActive && (effect.pendingAudio || (effect.mode === "orbit" && effect.orbitSettling))
        onRunningChanged: if (!running) effect.lastFrame = 0

        onTriggered: {
            effect.pendingAudio = false
            if (effect.mode === "orbit")
                effect.updateOrbit(effect.latestBands)
            else if (effect.latestBands.length > 0)
                effect.recordWaterfall(effect.latestBands)
            effect.requestPaint()
        }
    }

    function updateOrbit(bands) {
        const now = Date.now()
        const dt = lastFrame > 0 ? Math.min(0.10, Math.max(0.01, (now - lastFrame) / 1000)) : 0.033
        lastFrame = now
        const attack = 1 - Math.exp(-dt / 0.045)
        const release = 1 - Math.exp(-dt / 0.22)
        let bass = 0
        for (let i = 0; i < Math.min(5, bands.length); ++i)
            bass += Math.sqrt(Math.max(0, Math.min(1, bands[i] || 0)))
        bass /= Math.max(1, Math.min(5, bands.length))
        bassPulse += (bass - bassPulse) * (bass > bassPulse ? attack : release)
        let moving = Math.abs(bass - bassPulse) > 0.003
        for (let i = 0; i < orbitBarCount; ++i) {
            // Reflect the mono spectrum on the two halves of the circle.
            // Adjacent bars interpolate real bands rather than inventing new FFT data.
            const position = Math.min(i, orbitBarCount - i) / (orbitBarCount / 2) * 31
            const lo = Math.floor(position)
            const hi = Math.min(31, lo + 1)
            const fraction = position - lo
            const a = Math.max(0, Math.min(1, bands[lo] || 0))
            const b = Math.max(0, Math.min(1, bands[hi] || 0))
            const target = Math.sqrt(a + (b - a) * fraction)
            let level = orbitLevels[i] || 0
            level += (target - level) * (target > level ? attack : release)
            if (target === 0 && level < 0.002)
                level = 0
            orbitLevels[i] = level
            orbitPeaks[i] = Math.max(level, (orbitPeaks[i] || 0) - dt * 0.85)
            moving = moving || Math.abs(target - level) > 0.003 || orbitPeaks[i] > level + 0.003
        }
        orbitSettling = moving
    }

    function drawOrbit(ctx) {
        const size = orbitSize
        const radius = size * 0.235
        const reach = size * 0.20
        ctx.translate(width / 2, height / 2)
        ctx.lineCap = "round"

        // Subtle concentric guides and an audio-reactive halo.
        ctx.lineWidth = 1
        ctx.strokeStyle = Constants.withAlpha(Constants.spectrumMiddle, 0.16)
        for (const ring of [radius, radius + reach * 0.52, radius + reach]) {
            ctx.beginPath()
            ctx.arc(0, 0, ring, 0, Math.PI * 2)
            ctx.stroke()
        }
        const halo = ctx.createRadialGradient(0, 0, radius * 0.75, 0, 0, radius + reach)
        halo.addColorStop(0, Constants.withAlpha(Constants.spectrumBase, 0))
        halo.addColorStop(0.48, Constants.withAlpha(Constants.spectrumMiddle, 0.08 + bassPulse * 0.14))
        halo.addColorStop(1, Constants.withAlpha(Constants.spectrumTip, 0))
        ctx.fillStyle = halo
        ctx.beginPath()
        ctx.arc(0, 0, radius + reach, 0, Math.PI * 2)
        ctx.fill()

        const gradient = ctx.createRadialGradient(0, 0, radius, 0, 0, radius + reach)
        gradient.addColorStop(0, Constants.spectrumBase)
        gradient.addColorStop(0.55, Constants.spectrumMiddle)
        gradient.addColorStop(1, Constants.spectrumTip)
        ctx.strokeStyle = gradient
        ctx.lineWidth = Math.max(1.5, Math.min(7, size * 0.010))
        ctx.beginPath()
        for (let i = 0; i < orbitBarCount; ++i) {
            const d = orbitDirections[i]
            const end = radius + Math.max(1.5, reach * (orbitLevels[i] || 0))
            ctx.moveTo(d.x * radius, d.y * radius)
            ctx.lineTo(d.x * end, d.y * end)
        }
        ctx.stroke()

        // Peak caps decay separately from the bars, making transients visible.
        ctx.strokeStyle = Constants.withAlpha(Constants.spectrumTip, 0.85)
        ctx.lineWidth = Math.max(1, Math.min(3, size * 0.004))
        ctx.beginPath()
        for (let i = 0; i < orbitBarCount; ++i) {
            const peak = orbitPeaks[i] || 0
            if (peak < 0.035)
                continue
            const d = orbitDirections[i]
            const r = radius + reach * peak + 3
            const half = Math.max(1, size * 0.004)
            ctx.moveTo(d.x * r - d.y * half, d.y * r + d.x * half)
            ctx.lineTo(d.x * r + d.y * half, d.y * r - d.x * half)
        }
        ctx.stroke()

        ctx.strokeStyle = Constants.withAlpha(Constants.spectrumMiddle, 0.35 + bassPulse * 0.45)
        ctx.lineWidth = Math.max(1, size * 0.004)
        ctx.beginPath()
        ctx.arc(0, 0, radius * (0.87 + (Constants.reduceMotion ? 0 : bassPulse * 0.045)), 0, Math.PI * 2)
        ctx.stroke()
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
