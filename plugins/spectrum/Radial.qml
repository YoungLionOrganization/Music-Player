import QtQuick
import MusicPlayer

Canvas {
    id: canvas
    required property var player
    property var displayed: Array(32).fill(0)
    property var targets: Array(32).fill(0)
    property bool moving: false
    property double lastTick: 0
    readonly property bool plotActive: visible && Window.window !== null && Window.window.visible
        && Window.window.visibility !== Window.Minimized
        && Qt.application.state !== Qt.ApplicationSuspended && Qt.application.state !== Qt.ApplicationHidden
    Timer {
        id: gapHold
        interval: Constants.visualHoldMs
        onTriggered: canvas.collect(true)
    }
    function collect(force) {
        if (!plotActive) return
        const bands = player.playing ? player.spectrum : []
        if (!bands.length && !force && Constants.smoothVisuals) {
            if (!gapHold.running) gapHold.start()
            return
        }
        gapHold.stop()
        targets = Array.from({length: 32}, (_, i) => Math.sqrt(Math.max(0, Math.min(1, Number(bands[i]) || 0))))
        moving = true
        if (!Constants.smoothVisuals) advance()
    }
    function advance() {
        const now = Date.now()
        const dt = lastTick ? Math.max(0.008, Math.min(0.10, (now - lastTick) / 1000)) : 0.016
        lastTick = now
        displayed = displayed.map((level, i) => Constants.visualStep(level, targets[i], dt))
        moving = displayed.some((level, i) => level !== targets[i])
        requestPaint()
    }
    Timer {
        interval: Constants.visualFrameInterval
        repeat: true
        running: canvas.plotActive && canvas.moving
        onRunningChanged: if (!running) canvas.lastTick = 0
        onTriggered: canvas.advance()
    }

    Connections {
        target: canvas.player
        enabled: canvas.plotActive
        function onAudioChanged() { canvas.collect() }
        function onStateChanged() { canvas.collect() }
    }
    Connections {
        target: Constants
        function onSmoothVisualsChanged() { canvas.collect(!Constants.smoothVisuals) }
        function onPaletteRevisionChanged() { if (canvas.visible) canvas.requestPaint() }
    }
    onPlotActiveChanged: { gapHold.stop(); if (plotActive) { collect(); requestPaint() } }
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()

    onPaint: {
        const ctx = getContext("2d")
        const radius = Math.min(width, height) * 0.22
        const samples = displayed
        ctx.reset()
        ctx.clearRect(0, 0, width, height)
        ctx.translate(width / 2, height / 2)
        ctx.lineWidth = 3
        for (let i = 0; i < 32; ++i) {
            const angle = i * Math.PI / 16
            const amplitude = samples[i] || 0
            const end = radius * (1.1 + amplitude)
            ctx.strokeStyle = Constants.visualizerGradient(amplitude)
            ctx.beginPath()
            ctx.moveTo(Math.cos(angle) * radius, Math.sin(angle) * radius)
            ctx.lineTo(Math.cos(angle) * end, Math.sin(angle) * end)
            ctx.stroke()
        }
    }
}
