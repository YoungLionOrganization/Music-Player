import QtQuick
import MusicPlayer

Canvas {
    id: canvas
    required property var player
    property bool bars: true
    property real waveformGain: 1
    property double lastScopeUpdate: 0
    property bool inputActive: true
    property var spectrumDisplay: Array(32).fill(0)
    property var spectrumTarget: Array(32).fill(0)
    property var scopeDisplay: ({})
    property var scopeTarget: ({})
    property int targetRevision: 0
    property int displayRevision: -1
    property real scopeOpacity: 0
    property real targetOpacity: 0
    property bool moving: false
    property double lastTick: 0
    readonly property bool plotActive: inputActive && visible && Window.window !== null
                                       && Window.window.visible && Window.window.visibility !== Window.Minimized
                                       && Qt.application.state !== Qt.ApplicationSuspended
                                       && Qt.application.state !== Qt.ApplicationHidden

    function updatePlot() {
        if (plotActive)
            requestPaint()
    }

    Timer {
        id: gapHold
        interval: Constants.visualHoldMs
        onTriggered: canvas.collect(true)
    }
    function collect(force) {
        if (!plotActive)
            return
        const valid = player.playing && (bars ? player.spectrum.length > 0
            : player.scopeFrame.trace && player.scopeFrame.trace.length >= 2)
        if (!valid && !force && Constants.smoothVisuals) {
            if (!gapHold.running) gapHold.start()
            return
        }
        gapHold.stop()
        if (bars) {
            const bands = player.playing ? player.spectrum : []
            spectrumTarget = Array.from({length: 32}, (_, i) =>
                Math.sqrt(Math.max(0, Math.min(1, Number(bands[i]) || 0))))
        } else {
            const frame = player.scopeFrame
            targetOpacity = valid ? 1 : 0
            if (valid) {
                scopeTarget = frame
                ++targetRevision
                followWaveformLevel(frame)
            }
        }
        moving = true
        if (!Constants.smoothVisuals)
            advance()
    }

    function advance() {
        const now = Date.now()
        const dt = lastTick ? Math.max(0.008, Math.min(0.10, (now - lastTick) / 1000)) : 0.016
        lastTick = now
        let pending = false
        if (bars) {
            const next = []
            for (let i = 0; i < 32; ++i) {
                const value = Constants.visualStep(spectrumDisplay[i], spectrumTarget[i], dt)
                next.push(value)
                pending = pending || value !== spectrumTarget[i]
            }
            spectrumDisplay = next
        } else {
            // Crossfade measured scope traces, not averaged PCM samples.
            // The old trace is retained through decoder gaps and gently fades.
            scopeOpacity = Constants.visualStep(scopeOpacity, targetOpacity, dt)
            if (scopeTarget.trace && targetRevision !== displayRevision
                    && (!Constants.smoothVisuals || scopeMix >= 1 || !scopeDisplay.trace)) {
                displayRevision = targetRevision;
                if (!Constants.smoothVisuals || !scopeDisplay.trace || scopeOpacity <= 0.001) {
                    scopeDisplay = scopeTarget
                    scopeMix = 1
                } else {
                    previousScope = scopeDisplay
                    scopeDisplay = scopeTarget
                    scopeMix = 0
                }
            }
            scopeMix = Constants.smoothVisuals ? Math.min(1, scopeMix + dt / Math.max(0.016, Constants.visualAttackMs / 1000)) : 1
            if (scopeMix === 1)
                previousScope = ({})
            pending = scopeOpacity !== targetOpacity || scopeMix !== 1 || targetRevision !== displayRevision && !!scopeTarget.trace
        }
        moving = pending
        updatePlot()
    }
    property var previousScope: ({})
    property real scopeMix: 1

    onBarsChanged: collect()
    onWidthChanged: updatePlot()
    onHeightChanged: updatePlot()
    onPlotActiveChanged: {
        lastTick = 0
        gapHold.stop()
        if (plotActive) {
            collect()
            updatePlot()
        }
    }
    Component.onCompleted: collect()
    Connections {
        target: canvas.player
        enabled: canvas.plotActive
        function onAudioChanged() { canvas.collect() }
        function onStateChanged() { canvas.collect() }
    }
    Timer {
        interval: Constants.visualFrameInterval
        repeat: true
        running: canvas.plotActive && canvas.moving
        onRunningChanged: if (!running) canvas.lastTick = 0
        onTriggered: canvas.advance()
    }
    Connections {
        target: Constants
        function onPaletteRevisionChanged() { canvas.updatePlot() }
        function onSmoothVisualsChanged() { canvas.collect(!Constants.smoothVisuals) }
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
            const barHeight = level * plotHeight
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
        waveformGain = Constants.visualStep(waveformGain, desired, dt)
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

    function drawWaveform(ctx, frame, left, top, plotWidth, plotHeight, alpha, grid, readout) {
        const showReadout = plotWidth >= 280 && plotHeight >= 110
        const graphTop = top + (showReadout ? 20 : 0)
        const graphHeight = Math.max(1, plotHeight - (showReadout ? 36 : 0))
        const center = graphTop + graphHeight / 2
        const amplitude = graphHeight * 0.46
        if (grid) drawScopeGrid(ctx, left, graphTop, plotWidth, graphHeight)
        ctx.globalAlpha = alpha

        const trace = frame.trace || []
        const lower = frame.minimum || []
        const upper = frame.maximum || []
        const count = Math.min(trace.length, lower.length, upper.length)
        if (count < 2) {
            ctx.globalAlpha = 1
            return
        }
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

        ctx.globalAlpha = 1
        if (showReadout && readout) {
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
            drawSpectrum(ctx, spectrumDisplay, horizontalInset, verticalInset, plotWidth, plotHeight)
        else {
            if (previousScope.trace && scopeMix < 1)
                drawWaveform(ctx, previousScope, horizontalInset, verticalInset, plotWidth, plotHeight,
                             scopeOpacity * (1 - scopeMix), false, false)
            drawWaveform(ctx, scopeDisplay, horizontalInset, verticalInset, plotWidth, plotHeight,
                         scopeOpacity * scopeMix, true, true)
        }
    }
}
