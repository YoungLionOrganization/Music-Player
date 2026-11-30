import QtQuick
import MusicPlayer

Canvas {
    id: canvas
    required property var player
    property bool bars: true
    onBarsChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()

    Connections {
        target: canvas.player
        function onAudioChanged() {
            if (canvas.visible)
                canvas.requestPaint()
        }
    }

    Connections {
        target: Constants
        function onIsDarkChanged() { canvas.requestPaint() }
    }

    onVisibleChanged: if (visible) requestPaint()
    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        ctx.clearRect(0, 0, width, height)
        const gradient = ctx.createLinearGradient(0, height, 0, 0)
        gradient.addColorStop(0, Constants.tone(Constants.gold700, Constants.gold600))
        gradient.addColorStop(1, Constants.accent)
        ctx.fillStyle = gradient
        ctx.strokeStyle = Constants.accent
        ctx.lineWidth = 2
        const data = bars ? player.spectrum : player.waveform
        if (bars) {
            const step = width / (data.length || 32)
            for (let i = 0; i < (data.length || 32); ++i) {
                const barHeight = Math.max(2, Math.sqrt(data[i] || 0) * height)
                ctx.fillRect(i * step + 1, height - barHeight, Math.max(1, step - 3), barHeight)
            }
        } else {
            ctx.beginPath()
            ctx.moveTo(0, height / 2)
            for (let i = 0; i < data.length; ++i)
                ctx.lineTo(i * width / Math.max(1, data.length - 1), height * (0.5 - data[i] * 0.45))
            if (!data.length)
                ctx.lineTo(width, height / 2)
            ctx.stroke()
        }
    }
}
