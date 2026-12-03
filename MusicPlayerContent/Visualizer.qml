import QtQuick
import MusicPlayer

Canvas {
    id: canvas
    required property var player
    property bool bars: true
    property real waveformGain: 1
    readonly property bool plotActive: visible && Window.window !== null
                                       && Window.window.visible && Window.window.visibility !== Window.Minimized
                                       && Qt.application.state !== Qt.ApplicationSuspended
                                       && Qt.application.state !== Qt.ApplicationHidden

    function updatePlot() {
        if (plotActive)
            requestPaint()
    }

    onBarsChanged: {
        waveformGain = 1
        updatePlot()
    }
    onWidthChanged: updatePlot()
    onHeightChanged: updatePlot()
    onPlotActiveChanged: {
        waveformGain = 1
        updatePlot()
    }

    Connections {
        target: canvas.player
        enabled: canvas.plotActive
        function onAudioChanged() {
            if (!canvas.bars)
                canvas.followWaveformLevel(canvas.player.waveform)
            canvas.updatePlot()
        }
    }

    Connections {
        target: Constants
        function onPaletteRevisionChanged() { canvas.updatePlot() }
    }

    function drawSpectrum(ctx, samples, left, top, plotWidth, plotHeight) {
        if (!samples.length)
            return

        const bottom = top + plotHeight
        const step = plotWidth / samples.length
        const barWidth = step * 0.66
        const gradient = ctx.createLinearGradient(0, bottom, 0, top)
        gradient.addColorStop(0, Constants.spectrumBase)
        gradient.addColorStop(0.55, Constants.spectrumMiddle)
        gradient.addColorStop(1, Constants.spectrumTip)
        ctx.fillStyle = gradient

        ctx.beginPath()
        for (let i = 0; i < samples.length; ++i) {
            const level = Math.max(0, Math.min(1, samples[i]))
            const barHeight = Math.sqrt(level) * plotHeight
            if (barHeight < 1)
                continue
            const radius = Math.min(4, barWidth / 2, barHeight / 2)
            ctx.roundedRect(left + step * i + (step - barWidth) / 2, bottom - barHeight,
                            barWidth, barHeight, radius, radius)
        }
        ctx.fill()
    }

    function followWaveformLevel(samples) {
        let peak = 0
        for (let i = 0; i < samples.length; ++i)
            peak = Math.max(peak, Math.abs(samples[i]))

        // Leave near-silence at unity and reset the gain when the track changes.
        if (peak < 0.002) {
            waveformGain = 1
            return
        }

        const desiredGain = Math.max(1, Math.min(4, 0.65 / peak))
        // Back off quickly on loud passages without pumping when the music gets quieter.
        const blend = desiredGain < waveformGain ? 0.38 : 0.14
        waveformGain += (desiredGain - waveformGain) * blend
    }

    function waveformHeight(sample) {
        const level = Math.abs(sample) * waveformGain
        // Ease into the remaining headroom instead of flattening large peaks.
        const knee = 0.7
        const excess = Math.max(0, level - knee)
        const headroom = 1 - knee
        const height = Math.min(level, knee) + headroom * excess / (headroom + excess)
        return sample < 0 ? -height : height
    }

    function drawWaveform(ctx, samples, left, plotWidth, center, amplitude) {
        if (samples.length < 2)
            return

        const step = plotWidth / (samples.length - 1)
        const yFor = sample => center - waveformHeight(sample) * amplitude
        let x = left
        let y = yFor(samples[0])
        ctx.beginPath()
        ctx.moveTo(x, y)
        for (let i = 1; i < samples.length; ++i) {
            const nextX = left + i * step
            const nextY = yFor(samples[i])
            ctx.quadraticCurveTo(x, y, (x + nextX) / 2, (y + nextY) / 2)
            x = nextX
            y = nextY
        }
        ctx.lineTo(x, y)

        const lineGradient = ctx.createLinearGradient(left, 0, left + plotWidth, 0)
        lineGradient.addColorStop(0, Constants.spectrumBase)
        lineGradient.addColorStop(0.55, Constants.spectrumMiddle)
        lineGradient.addColorStop(1, Constants.spectrumTip)
        ctx.lineCap = "round"
        ctx.lineJoin = "round"
        ctx.lineWidth = 6
        ctx.strokeStyle = Constants.withAlpha(Constants.spectrumMiddle, 0.18)
        ctx.stroke()
        ctx.lineWidth = 2
        ctx.strokeStyle = lineGradient
        ctx.stroke()

        ctx.lineTo(left + plotWidth, center)
        ctx.lineTo(left, center)
        ctx.closePath()
        const areaGradient = ctx.createLinearGradient(left, 0, left + plotWidth, 0)
        areaGradient.addColorStop(0, Constants.withAlpha(Constants.spectrumBase, 0.12))
        areaGradient.addColorStop(0.55, Constants.withAlpha(Constants.spectrumMiddle, 0.16))
        areaGradient.addColorStop(1, Constants.withAlpha(Constants.spectrumTip, 0.12))
        ctx.fillStyle = areaGradient
        ctx.fill()
    }

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        ctx.clearRect(0, 0, width, height)
        if (width < 16 || height < 16)
            return

        const horizontalInset = Math.min(12, width * 0.04)
        const verticalInset = Math.min(18, height * 0.10)
        const plotWidth = width - 2 * horizontalInset
        const plotHeight = height - 2 * verticalInset
        if (bars)
            drawSpectrum(ctx, player.spectrum, horizontalInset, verticalInset, plotWidth, plotHeight)
        else
            drawWaveform(ctx, player.waveform, horizontalInset, plotWidth, height / 2, plotHeight / 2)
    }
}
