import QtQuick
import MusicPlayer

Canvas {
    id: canvas
    required property var player

    Connections {
        target: canvas.player
        function onAudioChanged() { if (canvas.visible) canvas.requestPaint() }
    }
    Connections {
        target: Constants
        function onPaletteRevisionChanged() { if (canvas.visible) canvas.requestPaint() }
    }
    onVisibleChanged: if (visible) requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()

    onPaint: {
        const ctx = getContext("2d")
        const radius = Math.min(width, height) * 0.22
        const samples = player.spectrum
        ctx.reset()
        ctx.clearRect(0, 0, width, height)
        ctx.translate(width / 2, height / 2)
        ctx.lineWidth = 3
        for (let i = 0; i < 32; ++i) {
            const angle = i * Math.PI / 16
            const amplitude = Math.sqrt(samples[i] || 0)
            const end = radius * (1.1 + amplitude)
            ctx.strokeStyle = Constants.mix(Constants.spectrumBase, Constants.spectrumTip, Math.min(1, amplitude))
            ctx.beginPath()
            ctx.moveTo(Math.cos(angle) * radius, Math.sin(angle) * radius)
            ctx.lineTo(Math.cos(angle) * end, Math.sin(angle) * end)
            ctx.stroke()
        }
    }
}
