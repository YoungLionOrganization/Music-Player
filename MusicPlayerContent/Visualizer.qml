import QtQuick
import MusicPlayer

Canvas {
    id: canvas
    objectName: bars ? "spectrumVisualizer" : "waveformVisualizer"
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
    property int previousRevision: -1
    property double lastScopeSequence: -1
    property double observedScopeSequence: -1
    property var observedScope: ({})
    property var currentCache: createScopeCache()
    property var previousCache: createScopeCache()
    readonly property int scopeFrameInterval: Constants.scopeFrameInterval
    property real scopeOpacity: 0
    property real targetOpacity: 0
    property bool moving: false
    property double lastTick: 0
    readonly property bool plotActive: inputActive && visible && Window.window !== null
                                       && Window.window.visible && Window.window.visibility !== Window.Minimized
                                       && (Constants.mobileVisualBudget ? Qt.application.state === Qt.ApplicationActive
            : Qt.application.state !== Qt.ApplicationSuspended && Qt.application.state !== Qt.ApplicationHidden)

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
        // Avoid converting a large QVariantMap for unrelated audio/state
        // notifications. Only fetch a new frame when its revision changes.
        if (!bars && player.playing) {
            const sequence = Number(player.scopeSequence)
            if (sequence !== observedScopeSequence) {
                observedScopeSequence = sequence
                observedScope = player.scopeFrame
            }
        }
        const frame = observedScope
        const valid = player.playing && (bars ? player.spectrum.length > 0
            : frame.trace && frame.trace.length >= 2)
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
            const opacity = valid ? 1 : 0
            const changed = opacity !== targetOpacity
            targetOpacity = opacity
            if (valid && Number(frame.sequence) !== lastScopeSequence) {
                lastScopeSequence = Number(frame.sequence)
                scopeTarget = frame
                ++targetRevision
                followWaveformLevel(frame)
            } else if (!changed && !force) {
                return
            }
        }
        moving = true
        if (bars && !Constants.smoothVisuals)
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
                const displayRevisionBefore = displayRevision
                displayRevision = targetRevision
                if (!Constants.smoothVisuals || !scopeDisplay.trace || scopeOpacity <= 0.001) {
                    scopeDisplay = scopeTarget
                    scopeMix = 1
                } else {
                    previousScope = scopeDisplay
                    previousRevision = displayRevisionBefore
                    // Swap the reusable cache objects rather than copying arrays.
                    const spare = previousCache
                    previousCache = currentCache
                    currentCache = spare
                    scopeDisplay = scopeTarget
                    scopeMix = 0
                }
            }
            scopeMix = Constants.smoothVisuals ? Math.min(1, scopeMix + dt / Math.max(0.016, Constants.visualAttackMs / 1000)) : 1
            if (scopeMix === 1 && previousScope.trace) {
                previousScope = ({})
                previousRevision = -1
            }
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
        interval: canvas.bars ? Constants.visualFrameInterval : canvas.scopeFrameInterval
        repeat: true
        running: canvas.plotActive && canvas.moving
        onRunningChanged: if (!running) canvas.lastTick = 0
        onTriggered: canvas.advance()
    }
    Connections {
        target: Constants
        function onPaletteRevisionChanged() { canvas.updatePlot() }
        function onReduceMotionChanged() { canvas.updatePlot() }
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

    function createScopeCache() {
        return {revision: -2, budget: -1, count: 0,
                low: new Float32Array(384), high: new Float32Array(384),
                mean: new Float32Array(384),
                lowY: new Float32Array(384), highY: new Float32Array(384),
                meanY: new Float32Array(384), center: -1, amplitude: -1, gain: -1}
    }

    // Preserve the outer extrema when the view has fewer pixels than PCM
    // buckets. Only the visual mean is averaged; reported peak/RMS stay raw.
    function prepareScope(frame, cache, revision, plotWidth, center, amplitude) {
        const budget = Math.max(2, Math.min(384, Math.floor(plotWidth / (Constants.reduceMotion ? 2.2 : 1.5))))
        if (cache.revision !== revision || cache.budget !== budget) {
            const trace = frame.trace || []
            const lower = frame.minimum || []
            const upper = frame.maximum || []
            const sourceCount = Math.min(trace.length, lower.length, upper.length)
            const count = Math.min(sourceCount, budget)
            cache.count = count
            cache.revision = revision
            cache.budget = budget
            cache.gain = -1
            for (let i = 0; i < count; ++i) {
                const first = Math.floor(i * sourceCount / count)
                const end = Math.floor((i + 1) * sourceCount / count)
                let low = 1, high = -1, sum = 0
                for (let j = first; j < end; ++j) {
                    low = Math.min(low, Number(lower[j]))
                    high = Math.max(high, Number(upper[j]))
                    sum += Number(trace[j])
                }
                cache.low[i] = low
                cache.high[i] = high
                cache.mean[i] = sum / (end - first)
            }
        }
        if (cache.gain !== waveformGain || cache.center !== center || cache.amplitude !== amplitude) {
            const gain = waveformGain
            for (let i = 0; i < cache.count; ++i) {
                cache.lowY[i] = center - Math.max(-1, Math.min(1, cache.low[i] * gain)) * amplitude
                cache.highY[i] = center - Math.max(-1, Math.min(1, cache.high[i] * gain)) * amplitude
                cache.meanY[i] = center - Math.max(-1, Math.min(1, cache.mean[i] * gain)) * amplitude
            }
            cache.gain = gain
            cache.center = center
            cache.amplitude = amplitude
        }
        return cache
    }

    function scopeGradient(ctx, left, width) {
        const gradient = ctx.createLinearGradient(left, 0, left + width, 0)
        gradient.addColorStop(0, Constants.spectrumBase)
        gradient.addColorStop(0.55, Constants.spectrumMiddle)
        gradient.addColorStop(1, Constants.spectrumTip)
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

    function drawWaveform(ctx, frame, cache, revision, left, top, plotWidth, plotHeight, alpha, gradient, readout) {
        const showReadout = plotWidth >= 280 && plotHeight >= 110
        const graphTop = top + (showReadout ? 20 : 0)
        const graphHeight = Math.max(1, plotHeight - (showReadout ? 36 : 0))
        const center = graphTop + graphHeight / 2
        const amplitude = graphHeight * 0.46
        const data = prepareScope(frame, cache, revision, plotWidth, center, amplitude)
        const count = data.count
        if (count < 2 || alpha <= 0.001)
            return
        const step = plotWidth / (count - 1)
        const upper = data.highY, lower = data.lowY, trace = data.meanY

        // A single shared gradient and three batched paths. The faded
        // outgoing trace uses just its envelope and centerline.
        ctx.beginPath()
        ctx.moveTo(left, upper[0])
        for (let i = 1; i < count; ++i)
            ctx.lineTo(left + i * step, upper[i])
        for (let i = count - 1; i >= 0; --i)
            ctx.lineTo(left + i * step, lower[i])
        ctx.closePath()
        ctx.globalAlpha = alpha * 0.24
        ctx.fillStyle = gradient
        ctx.fill()

        ctx.strokeStyle = gradient
        if (readout && !Constants.reduceMotion) {
            ctx.beginPath()
            for (let i = 0; i < count; ++i) {
                const x = left + i * step
                ctx.moveTo(x, lower[i])
                ctx.lineTo(x, upper[i])
            }
            ctx.lineWidth = Math.max(1, Math.min(2, step))
            ctx.globalAlpha = alpha * 0.52
            ctx.stroke()
        }

        ctx.beginPath()
        ctx.moveTo(left, trace[0])
        for (let i = 1; i < count; ++i)
            ctx.lineTo(left + i * step, trace[i])
        ctx.lineJoin = "round"
        ctx.lineCap = "round"
        if (readout && !Constants.reduceMotion) {
            ctx.lineWidth = 5
            ctx.globalAlpha = alpha * 0.12
            ctx.stroke()
        }
        ctx.lineWidth = 1.8
        ctx.globalAlpha = alpha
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
            const showReadout = plotWidth >= 280 && plotHeight >= 110
            drawScopeGrid(ctx, horizontalInset, verticalInset + (showReadout ? 20 : 0),
                          plotWidth, Math.max(1, plotHeight - (showReadout ? 36 : 0)))
            const gradient = scopeGradient(ctx, horizontalInset, plotWidth)
            if (previousScope.trace && scopeMix < 1)
                drawWaveform(ctx, previousScope, previousCache, previousRevision,
                             horizontalInset, verticalInset, plotWidth, plotHeight,
                             scopeOpacity * (1 - scopeMix), gradient, false)
            drawWaveform(ctx, scopeDisplay, currentCache, displayRevision,
                         horizontalInset, verticalInset, plotWidth, plotHeight,
                         scopeOpacity * scopeMix, gradient, true)
        }
    }
}
