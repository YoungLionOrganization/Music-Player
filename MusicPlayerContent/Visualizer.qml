import QtQuick
import MusicPlayer

Canvas {
    id: canvas
    required property var player
    property bool bars: true
    property real waveformGain: 1
    property double lastScopeUpdate: 0
    property bool scopeDirty: false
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
        lastScopeUpdate = 0
        scopeDirty = false
        updatePlot()
    }
    onWidthChanged: updatePlot()
    onHeightChanged: updatePlot()
    onPlotActiveChanged: {
        waveformGain = 1
        lastScopeUpdate = 0
        scopeDirty = false
        updatePlot()
    }

    Connections {
        target: canvas.player
        enabled: canvas.plotActive
        function onAudioChanged() {
            if (canvas.bars) {
                canvas.updatePlot()
            } else if (!canvas.player.scopeFrame.trace?.length) {
                canvas.waveformGain = 1
                canvas.lastScopeUpdate = 0
                canvas.scopeDirty = false
                canvas.updatePlot()
            } else {
                canvas.scopeDirty = true
            }
        }
    }

    // Coalesce fast audio-buffer notifications into at most one scope paint
    // per interval. Idle, minimized and paused views need no repeating timer.
    Timer {
        interval: Constants.reduceMotion ? 50 : 33
        repeat: false
        running: canvas.plotActive && !canvas.bars && canvas.scopeDirty
        onTriggered: {
            canvas.scopeDirty = false
            canvas.followWaveformLevel(canvas.player.scopeFrame)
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

    function followWaveformLevel(frame) {
        const peak = Number(frame.peak || 0)
        const rms = Number(frame.rms || 0)
        if (peak < 0.003 || rms < 0.001) {
            waveformGain = 1
            lastScopeUpdate = 0
            return
        }
        const now = Date.now()
        const dt = lastScopeUpdate > 0
                 ? Math.max(0.01, Math.min(0.12, (now - lastScopeUpdate) / 1000)) : 0.033
        lastScopeUpdate = now
        // Quiet passages may grow slowly, but a new transient must fit
        // immediately. This is display gain only, not audio normalization.
        const desired = Math.max(1, Math.min(3.5, 0.82 / peak, 0.36 / rms))
        const tau = desired < waveformGain ? 0.045 : 0.55
        waveformGain += (desired - waveformGain) * (1 - Math.exp(-dt / tau))
        waveformGain = Math.min(waveformGain, Math.max(1, 0.90 / peak))
    }

    function waveformHeight(sample) {
        const value = Math.max(-1, Math.min(1, Number(sample) || 0))
        return Math.max(-1, Math.min(1, value * waveformGain))
    }

    function scopeGradient(ctx, left, width, alpha) {
        const gradient = ctx.createLinearGradient(left, 0, left + width, 0)
        gradient.addColorStop(0, Constants.withAlpha(Constants.spectrumBase, alpha))
        gradient.addColorStop(0.55, Constants.withAlpha(Constants.spectrumMiddle, alpha))
        gradient.addColorStop(1, Constants.withAlpha(Constants.spectrumTip, alpha))
        return gradient
    }

    function drawScopeGrid(ctx, left, top, width, height) {
        const center = top + height / 2
        ctx.lineWidth = 1
        ctx.strokeStyle = Constants.withAlpha(Constants.borderStrong, 0.18)
        ctx.beginPath()
        for (let i = 0; i <= 8; ++i) {
            const x = left + width * i / 8
            ctx.moveTo(x, top)
            ctx.lineTo(x, top + height)
        }
        for (let i = 0; i <= 4; ++i) {
            if (i === 2)
                continue
            const y = top + height * i / 4
            ctx.moveTo(left, y)
            ctx.lineTo(left + width, y)
        }
        ctx.stroke()
        ctx.strokeStyle = Constants.withAlpha(Constants.spectrumMiddle, 0.33)
        ctx.beginPath()
        ctx.moveTo(left, center)
        ctx.lineTo(left + width, center)
        ctx.stroke()
    }

    function drawWaveform(ctx, frame, left, top, plotWidth, plotHeight) {
        const showReadout = plotWidth >= 280 && plotHeight >= 110
        const graphTop = top + (showReadout ? 20 : 0)
        const graphHeight = Math.max(1, plotHeight - (showReadout ? 36 : 0))
        const center = graphTop + graphHeight / 2
        const amplitude = graphHeight * 0.46
        drawScopeGrid(ctx, left, graphTop, plotWidth, graphHeight)

        const trace = frame.trace || []
        const lower = frame.minimum || []
        const upper = frame.maximum || []
        const count = Math.min(trace.length, lower.length, upper.length)
        if (count < 2)
            return
        const step = plotWidth / (count - 1)
        const xAt = i => left + i * step
        const yAt = sample => center - waveformHeight(sample) * amplitude

        // The outer envelope includes actual minimum/maximum PCM samples
        // in each time bucket, so a narrow transient is never averaged away.
        ctx.beginPath()
        ctx.moveTo(xAt(0), yAt(upper[0]))
        for (let i = 1; i < count; ++i)
            ctx.lineTo(xAt(i), yAt(upper[i]))
        for (let i = count - 1; i >= 0; --i)
            ctx.lineTo(xAt(i), yAt(lower[i]))
        ctx.closePath()
        ctx.fillStyle = scopeGradient(ctx, left, plotWidth, 0.24)
        ctx.fill()

        // A single batched min/max path makes narrow peaks visible even
        // when a pixel covers multiple PCM samples.
        ctx.beginPath()
        for (let i = 0; i < count; ++i) {
            ctx.moveTo(xAt(i), yAt(lower[i]))
            ctx.lineTo(xAt(i), yAt(upper[i]))
        }
        ctx.lineWidth = Math.max(1, Math.min(2, step))
        ctx.strokeStyle = scopeGradient(ctx, left, plotWidth, 0.52)
        ctx.stroke()

        // Linear interpolation between actual bucket means avoids creating
        // fictitious peaks or overshoot with decorative spline curves.
        ctx.beginPath()
        ctx.moveTo(left, yAt(trace[0]))
        for (let i = 1; i < count; ++i)
            ctx.lineTo(xAt(i), yAt(trace[i]))
        ctx.lineJoin = "round"
        ctx.lineCap = "round"
        if (!Constants.reduceMotion) {
            ctx.lineWidth = 5
            ctx.strokeStyle = scopeGradient(ctx, left, plotWidth, 0.12)
            ctx.stroke()
        }
        ctx.lineWidth = 1.8
        ctx.strokeStyle = scopeGradient(ctx, left, plotWidth, 1)
        ctx.stroke()

        if (showReadout) {
            ctx.font = "11px sans-serif"
            ctx.textBaseline = "middle"
            ctx.fillStyle = Constants.textSecondary
            ctx.textAlign = "left"
            ctx.fillText(qsTr("LIVE WAVEFORM"), left, top + 7)
            ctx.textAlign = "right"
            ctx.fillText(Number(frame.milliseconds).toFixed(1) + " ms  •  "
                         + qsTr("Gain") + " ×" + waveformGain.toFixed(1), left + plotWidth, top + 7)
            ctx.textAlign = "left"
            const db = value => value > 0.00001 ? (20 * Math.log10(value)).toFixed(1) + " dBFS" : "−∞ dBFS"
            ctx.fillText(qsTr("Peak") + " " + db(Number(frame.peak))
                         + "   " + qsTr("RMS") + " " + db(Number(frame.rms)), left, top + plotHeight - 6)
            ctx.textAlign = "right"
            if (plotWidth > 440)
                ctx.fillText(frame.triggered ? qsTr("Triggered") : qsTr("Free running"), left + plotWidth, top + plotHeight - 6)
        }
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
            drawWaveform(ctx, player.scopeFrame, horizontalInset, verticalInset, plotWidth, plotHeight)
    }
}
