import QtQuick
import MusicPlayer

Item {
    id: view
    required property var player
    required property string mode
    property bool inputActive: true
    readonly property bool waterfall: mode === "waterfall"
    readonly property int bandCount: 96
    readonly property int visibleColumns: 128
    readonly property int scrollPadding: 4
    readonly property int historyLimit: visibleColumns + scrollPadding
    property real scrollOffset: 0
    property int pendingColumns: 0
    readonly property int paletteLevels: 64
    readonly property bool activePlot: inputActive && visible && Window.window !== null
        && Window.window.visible && Window.window.visibility !== Window.Minimized
        && (Constants.mobileVisualBudget ? Qt.application.state === Qt.ApplicationActive
            : Qt.application.state !== Qt.ApplicationSuspended && Qt.application.state !== Qt.ApplicationHidden)
    property var history: []
    property int historyHead: 0
    property int historyCount: 0
    property double lastSequence: -1
    property double generation: -1
    readonly property real maximumHz: 16000
    property real inputMaximumHz: 16000
    property real intervalSeconds: 0.04
    property var stereoFrames: []
    property var stereo: ({})
    property bool dirty: false
    property bool stereoFading: false
    property real stereoOpacity: 0
    property real stereoTarget: 0
    property real correlationDisplay: 0
    property double lastTick: 0
    property bool pendingBreak: false
    function appendHeat(row) {
        history[historyHead] = row
        historyHead = (historyHead + 1) % historyLimit
        historyCount = Math.min(historyCount + 1, historyLimit)
        ++pendingColumns
    }
    function insertBreak() {
        if (historyCount > 0)
            appendHeat(new Uint8Array(bandCount))
    }
    readonly property bool showLabels: width >= 280 && height >= 140
    readonly property real leftInset: showLabels ? 48 : 4
    readonly property real topInset: showLabels ? 23 : 4
    readonly property real rightInset: showLabels ? 38 : 4
    readonly property real bottomInset: showLabels ? 23 : 4
    readonly property real plotWidth: Math.max(1, width - leftInset - rightInset)
    readonly property real plotHeight: Math.max(1, height - topInset - bottomInset)
    readonly property var heatPalette: Array.from({length: paletteLevels + 1}, (_, i) => {
        const t = i / paletteLevels
        return t < 0.25 ? Constants.mix(Constants.surfaceSunken, Constants.spectrumBase, t / 0.25)
                        : Constants.visualizerGradient((t - 0.25) / 0.75)
    })

    function reset() {
        history = []
        historyHead = historyCount = 0
        lastSequence = generation = -1
        scrollAnimation.stop()
        scrollOffset = 0
        pendingColumns = 0
        pendingBreak = false
        stereoFrames = []
        stereo = ({})
        dirty = true
    }

    function collect() {
        if (!activePlot)
            return
        if (waterfall) {
            const frame = player.spectrogramFrame
            if (frame.generation === undefined) {
                if (Constants.smoothVisuals) pendingBreak = true
                else reset()
                dirty = true
                return
            }
            const rows = frame.rows || []
            if (!rows.length)
                return
            const nextHz = Number(frame.maximumHz) || 16000
            const nextInterval = Number(frame.interval) || 0.04
            const nextGeneration = Number(frame.generation)
            const sequence = Number(frame.sequence)
            if (generation !== nextGeneration) {
                // A new track is a new FFT stream. Rows are mapped to a common
                // frequency axis, so even a sample-rate change keeps history.
                if (!Constants.smoothVisuals)
                    reset()
                else
                    pendingBreak = true
                generation = nextGeneration
                lastSequence = -1
            }
            inputMaximumHz = Math.min(maximumHz, nextHz)
            intervalSeconds = nextInterval
            if (sequence === lastSequence)
                return
            if (lastSequence >= 0 && sequence - lastSequence !== rows.length)
                pendingBreak = true
            if (pendingBreak) {
                insertBreak()
                pendingBreak = false
            }
            for (const row of rows) {
                if (row.length !== bandCount)
                    continue
                const levels = new Uint8Array(bandCount)
                for (let i = 0; i < bandCount; ++i) {
                    const frequency = 40 * Math.pow(maximumHz / 40, (i + 0.5) / bandCount)
                    if (frequency > inputMaximumHz) continue
                    const sourceBand = Math.max(0, Math.min(bandCount - 1,
                        Math.floor(Math.log(frequency / 40) / Math.log(inputMaximumHz / 40) * bandCount)))
                    const level = Math.max(0, Math.min(1, (Number(row[sourceBand]) + 80) / 80))
                    // Smooth color display only; never fabricate extra time slices.
                    levels[i] = Math.round(level * paletteLevels)
                }
                appendHeat(levels)
            }
            lastSequence = sequence
        } else {
            const frame = player.stereoFrame
            const nextGeneration = frame.generation === undefined ? -1 : Number(frame.generation)
            if (nextGeneration !== generation && !Constants.smoothVisuals)
                stereoFrames = []
            generation = nextGeneration
            stereo = frame
            stereoTarget = player.playing && frame.hasSignal ? 1 : 0
            if (stereoTarget) {
                stereoFrames.push(frame)
                const limit = Constants.smoothVisuals ? Math.max(2, Math.min(8, Math.round(Constants.visualReleaseMs / 70))) : 1
                while (stereoFrames.length > limit)
                    stereoFrames.shift()
            }
            if (!Constants.smoothVisuals) {
                stereoOpacity = stereoTarget
                correlationDisplay = Number(frame.correlation) || 0
                if (!stereoTarget) stereoFrames = []
            }
            stereoFading = true
        }
        dirty = true
    }

    onModeChanged: { reset(); collect() }
    onActivePlotChanged: {
        lastTick = 0
        if (activePlot) collect()
        else scrollAnimation.stop()
    }
    Component.onCompleted: collect()

    Connections {
        target: view.player
        enabled: view.activePlot
        function onAudioChanged() { view.collect() }
        function onStateChanged() {
            if (!view.waterfall && !view.player.playing) {
                view.stereoTarget = 0
                view.stereoFading = true
                view.dirty = true
            }
        }
    }
    Connections {
        target: Constants
        function onPaletteRevisionChanged() {
            heat.requestPaint()
            overlay.requestPaint()
        }
        function onSmoothVisualsChanged() {
            if (!Constants.smoothVisuals) { scrollAnimation.stop(); view.scrollOffset = 0 }
            if (!Constants.smoothVisuals && view.stereoFrames.length > 1)
                view.stereoFrames = [view.stereoFrames[view.stereoFrames.length - 1]]
            view.collect()
            heat.requestPaint()
            overlay.requestPaint()
        }
    }
    Timer {
        interval: view.waterfall ? (Constants.reduceMotion ? 50 : 40) : Constants.visualFrameInterval
        repeat: true
        running: view.activePlot && (view.dirty || (!view.waterfall && view.stereoFading))
        onRunningChanged: if (!running) view.lastTick = 0
        onTriggered: {
            const now = Date.now()
            const dt = view.lastTick ? Math.max(0.008, Math.min(0.10, (now - view.lastTick) / 1000)) : 0.016
            view.lastTick = now
            view.dirty = false
            if (view.waterfall) {
                if (view.pendingColumns > 0) {
                    scrollAnimation.stop()
                    view.scrollOffset = Constants.smoothVisuals ? Math.min(view.scrollPadding, view.scrollOffset + view.pendingColumns) : 0
                    view.pendingColumns = 0
                    if (view.scrollOffset > 0) scrollAnimation.start()
                }
                heat.requestPaint()
            } else {
                view.stereoOpacity = Constants.visualStep(view.stereoOpacity, view.stereoTarget, dt)
                const target = view.stereo.correlationValid ? Number(view.stereo.correlation) : 0
                view.correlationDisplay += (target - view.correlationDisplay) * Constants.visualBlend(dt)
                if (Math.abs(target - view.correlationDisplay) < 0.001)
                    view.correlationDisplay = target
                view.stereoFading = view.stereoOpacity !== view.stereoTarget || view.correlationDisplay !== target
                if (view.stereoOpacity === 0) view.stereoFrames = []
            }
            overlay.requestPaint()
        }
    }

    // Render the heatmap at its data resolution, not the screen resolution.
    // Scaling the resulting texture avoids thousands of large fill operations.
    NumberAnimation {
        id: scrollAnimation
        target: view
        property: "scrollOffset"
        to: 0
        duration: Constants.smoothVisuals ? Math.max(40, Math.min(180, Constants.visualAttackMs)) : 0
        easing.type: Easing.Linear
    }
    Item {
        x: view.leftInset
        y: view.topInset
        width: view.plotWidth
        height: view.plotHeight
        visible: view.waterfall
        clip: true
        Canvas {
            id: heat
            visible: view.waterfall
            x: (view.scrollOffset - view.scrollPadding) * view.plotWidth / view.visibleColumns
            y: 0
            width: view.historyLimit
            height: view.bandCount
            smooth: Constants.smoothVisuals
            transform: Scale {
                origin.x: 0
                origin.y: 0
                xScale: view.plotWidth / view.visibleColumns
                yScale: view.plotHeight / heat.height
            }
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                ctx.fillStyle = Constants.surfaceSunken
                ctx.fillRect(0, 0, width, height)
                const oldest = (view.historyHead + view.historyLimit - view.historyCount) % view.historyLimit
                for (let column = 0; column < view.historyCount; ++column) {
                    const row = view.history[(oldest + column) % view.historyLimit]
                    const x = view.historyLimit - view.historyCount + column
                    let first = 0
                    while (first < view.bandCount) {
                        const level = row[first]
                        let end = first + 1
                        while (end < view.bandCount && row[end] === level)
                            ++end
                        if (level > 0) {
                            ctx.fillStyle = view.heatPalette[level]
                            ctx.fillRect(x, view.bandCount - end, 1, end - first)
                        }
                        first = end
                    }
                }
            }
        }
    }

    Canvas {
        id: overlay
        anchors.fill: parent
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.clearRect(0, 0, width, height)
            if (width < 20 || height < 20)
                return
            if (view.waterfall)
                view.drawWaterfallAxes(ctx)
            else
                view.drawStereo(ctx)
        }
    }

    function drawWaterfallAxes(ctx) {
        const x = leftInset, y = topInset, w = plotWidth, h = plotHeight
        ctx.strokeStyle = Constants.borderSubtle
        ctx.lineWidth = 1
        ctx.strokeRect(x, y, w, h)
        if (!showLabels)
            return
        ctx.font = "11px sans-serif"
        ctx.textBaseline = "middle"
        ctx.textAlign = "left"
        ctx.fillStyle = Constants.textSecondary
        ctx.fillText(qsTr("WATERFALL · LOG FFT"), x, 10)
        if (inputMaximumHz < maximumHz && w >= 260) {
            ctx.textAlign = "center"
            ctx.fillText(qsTr("Input limit: %1 kHz").arg((inputMaximumHz / 1000).toFixed(1)), x + w / 2, 10)
        }
        ctx.textAlign = "right"
        const frequencies = h < 190 ? [40, 200, 1000, 5000, 16000] : [40, 100, 250, 500, 1000, 2000, 5000, 10000, 16000]
        for (const frequency of frequencies) {
            if (frequency > maximumHz)
                continue
            const fy = y + h * (1 - Math.log(frequency / 40) / Math.log(maximumHz / 40))
            ctx.fillStyle = Constants.textSecondary
            ctx.fillText(frequency >= 1000 ? (frequency / 1000) + "k" : String(frequency), x - 5, fy)
            ctx.strokeStyle = Constants.withAlpha(Constants.textPrimary, 0.10)
            ctx.beginPath(); ctx.moveTo(x, fy); ctx.lineTo(x + w, fy); ctx.stroke()
        }
        ctx.textBaseline = "top"
        ctx.textAlign = "left"
        ctx.fillText("−" + (visibleColumns * intervalSeconds).toFixed(1) + " s", x, y + h + 4)
        ctx.textAlign = "center"
        ctx.fillText("−" + (visibleColumns * intervalSeconds / 2).toFixed(1), x + w / 2, y + h + 4)
        ctx.textAlign = "right"
        ctx.fillText(qsTr("Now"), x + w, y + h + 4)
        const legendX = x + w + 7
        const legend = ctx.createLinearGradient(0, y + h, 0, y)
        legend.addColorStop(0, Constants.surfaceSunken)
        legend.addColorStop(0.25, Constants.spectrumBase)
        legend.addColorStop(0.6625, Constants.spectrumMiddle)
        legend.addColorStop(1, Constants.spectrumTip)
        ctx.fillStyle = legend
        ctx.fillRect(legendX, y, 7, h)
        ctx.fillStyle = Constants.textSecondary
        ctx.textAlign = "left"
        ctx.textBaseline = "middle"
        ctx.fillText("0", legendX + 10, y + 5)
        ctx.fillText("−40", legendX + 10, y + h / 2)
        ctx.fillText("−80", legendX + 10, y + h - 5)
        ctx.textAlign = "right"
        ctx.fillText("dBFS", width - 3, 10)
    }

    function drawStereo(ctx) {
        const labels = showLabels
        const size = Math.max(1, Math.min(width - (labels ? 44 : 8), height - (labels ? 66 : 8)))
        const radius = size * 0.46
        const cx = width / 2, cy = labels ? (height - 24) / 2 : height / 2
        ctx.lineWidth = 1
        ctx.strokeStyle = Constants.withAlpha(Constants.borderStrong, 0.55)
        for (const r of [radius * 0.5, radius]) {
            ctx.beginPath(); ctx.arc(cx, cy, r, 0, 2 * Math.PI); ctx.stroke()
        }
        ctx.beginPath()
        ctx.moveTo(cx - radius, cy); ctx.lineTo(cx + radius, cy)
        ctx.moveTo(cx, cy - radius); ctx.lineTo(cx, cy + radius)
        const d = radius / Math.sqrt(2)
        ctx.moveTo(cx - d, cy - d); ctx.lineTo(cx + d, cy + d)
        ctx.moveTo(cx - d, cy + d); ctx.lineTo(cx + d, cy - d)
        ctx.stroke()
        const gradient = ctx.createRadialGradient(cx, cy, 0, cx, cy, radius)
        gradient.addColorStop(0, Constants.spectrumTip)
        gradient.addColorStop(0.55, Constants.spectrumMiddle)
        gradient.addColorStop(1, Constants.spectrumBase)
        ctx.fillStyle = gradient
        const frames = Constants.smoothVisuals ? stereoFrames : stereoFrames.slice(-1)
        for (let i = 0; i < frames.length; ++i) {
            const frame = frames[i], side = frame.side || [], mid = frame.mid || []
            const count = Math.min(side.length, mid.length)
            if (count < 2)
                continue
            ctx.globalAlpha = stereoOpacity * (i + 1) / frames.length * 0.86
            const dot = i === frames.length - 1 ? 1.8 : 1.2
            ctx.beginPath()
            // Plot real paired samples, not invented lines between decimated
            // samples. Four short-lived frames simulate phosphor persistence.
            for (let j = 0; j < count; ++j)
                ctx.rect(cx + side[j] * radius - dot / 2, cy - mid[j] * radius - dot / 2, dot, dot)
            ctx.fill()
        }
        ctx.globalAlpha = 1
        if (!labels)
            return
        ctx.font = "11px sans-serif"
        ctx.textBaseline = "middle"
        ctx.fillStyle = Constants.textSecondary
        ctx.textAlign = "center"
        ctx.fillText(qsTr("MONO / MID"), cx, cy - radius - 10)
        ctx.fillText(qsTr("SIDE"), cx - radius - 12, cy)
        ctx.fillText(qsTr("SIDE"), cx + radius + 12, cy)
        ctx.textAlign = "left"
        ctx.fillText(qsTr("VECTORSCOPE") + (stereo.mono ? " · " + qsTr("Mono input") : ""), 8, 10)
        const barX = 18, barY = height - 21, barW = width - 36
        const correlation = correlationDisplay
        ctx.fillStyle = Constants.surfaceRaised
        ctx.fillRect(barX, barY, barW, 4)
        ctx.fillStyle = Constants.borderStrong
        ctx.fillRect(barX + barW / 2, barY - 2, 1, 8)
        if (stereo.correlationValid) {
            ctx.fillStyle = correlation < 0 ? Constants.warning : Constants.spectrumMiddle
            ctx.fillRect(barX + (correlation + 1) * barW / 2 - 2, barY - 3, 4, 10)
        }
        ctx.fillStyle = Constants.textSecondary
        ctx.textAlign = "left"; ctx.fillText("−1", barX, height - 7)
        ctx.textAlign = "center"; ctx.fillText(qsTr("Correlation") + " " + (stereo.correlationValid ? Number(stereo.correlation).toFixed(2) : "—"), width / 2, height - 7)
        ctx.textAlign = "right"; ctx.fillText("+1", width - barX, height - 7)
        if (width >= 430) {
            const db = v => Number(v) > 0.0001 ? (20 * Math.log10(Number(v))).toFixed(1) : "−∞"
            ctx.textAlign = "right"
            ctx.fillText("L " + db(stereo.leftPeak) + " / R " + db(stereo.rightPeak) + " dBFS", width - 8, 10)
        }
    }
}
