import QtQuick
import MusicPlayer

Canvas {
    id: effect
    required property var player
    required property string mode
    readonly property int historyLimit: 32
    property var history: []
    property bool pendingAudio: false
    readonly property bool plotActive: visible && Window.window !== null
                                       && Window.window.visible && Window.window.visibility !== Window.Minimized
                                       && Qt.application.state !== Qt.ApplicationSuspended
                                       && Qt.application.state !== Qt.ApplicationHidden

    onModeChanged: {
        history = []
        pendingAudio = true
        requestPaint()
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
            if (effect.mode === "waterfall" && bands.length > 0) {
                effect.history.push(bands)
                if (effect.history.length > effect.historyLimit)
                    effect.history.shift()
            }
            effect.requestPaint()
        }
    }

    function drawOrbit(ctx, bands) {
        const size = Math.min(width, height)
        const radius = size * 0.25
        const reach = size * 0.19
        const count = 32
        ctx.translate(width / 2, height / 2)

        const glow = ctx.createRadialGradient(0, 0, radius * 0.2, 0, 0, radius + reach)
        glow.addColorStop(0, Constants.withAlpha(Constants.accent, 0.05))
        glow.addColorStop(1, Constants.withAlpha(Constants.accent, 0))
        ctx.fillStyle = glow
        ctx.fillRect(-size / 2, -size / 2, size, size)

        ctx.strokeStyle = Constants.borderStrong
        ctx.lineWidth = 1
        for (const scale of [0.72, 1]) {
            ctx.beginPath()
            ctx.arc(0, 0, radius * scale, 0, Math.PI * 2)
            ctx.stroke()
        }

        ctx.lineCap = "round"
        ctx.lineWidth = Math.max(1, Math.min(4, size / 76))
        for (let band = 0; band < count; ++band) {
            const energy = Math.sqrt(bands[band] || 0)
            const angle = (band + 0.5) * Math.PI / count
            const end = radius + 2 + energy * reach
            const color = Constants.mix(Constants.borderStrong, Constants.accent, Math.min(1, energy * 2))
            ctx.strokeStyle = color
            const x = Math.sin(angle)
            const y = Math.cos(angle)
            ctx.beginPath()
            ctx.moveTo(x * radius, y * radius)
            ctx.lineTo(x * end, y * end)
            ctx.moveTo(-x * radius, y * radius)
            ctx.lineTo(-x * end, y * end)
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
            drawOrbit(ctx, player.spectrum)
        else
            drawWaterfall(ctx)
    }
}
