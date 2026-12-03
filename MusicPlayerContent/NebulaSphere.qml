import QtQuick
import MusicPlayer

Canvas {
    id: sphere
    objectName: "nebulaSphere"
    required property var player
    property bool inputActive: true

    readonly property real extent: Math.min(width, height)
    readonly property bool highDetail: extent >= 340 && !Constants.reduceMotion
    readonly property int latitudeCount: highDetail ? 20 : 12
    readonly property int longitudeCount: highDetail ? 48 : 28
    readonly property var mesh: createMesh(latitudeCount, longitudeCount)
    readonly property int vertexCount: mesh.vertices.length
    readonly property bool plotActive: inputActive && visible && Window.window !== null
        && Window.window.visible && Window.window.visibility !== Window.Minimized
        && Qt.application.state !== Qt.ApplicationSuspended
        && Qt.application.state !== Qt.ApplicationHidden
    property var targets: Array(32).fill(0)
    property var levels: Array(32).fill(0)
    property real targetEnergy: 0
    property real audioEnergy: 0
    property real bass: 0
    property real treble: 0
    property real angle: 0.42
    property real phase: 0
    property bool signalActive: false
    property bool settling: false
    property double lastFrame: 0

    // Latitude/longitude topology with shared poles and a closed seam.
    // The mesh is built once per quality change, not on every audio frame.
    function createMesh(rings, segments) {
        const vertices = [{x: 0, y: 1, z: 0, u: 0, v: 0}]
        const edges = []
        for (let j = 1; j < rings; ++j) {
            const theta = Math.PI * j / rings
            const y = Math.cos(theta), radial = Math.sin(theta)
            for (let i = 0; i < segments; ++i) {
                const phi = 2 * Math.PI * i / segments
                vertices.push({x: radial * Math.cos(phi), y: y,
                               z: radial * Math.sin(phi), u: phi, v: j / rings})
            }
        }
        const south = vertices.length
        vertices.push({x: 0, y: -1, z: 0, u: 0, v: 1})
        for (let j = 1; j < rings; ++j) {
            const row = 1 + (j - 1) * segments
            for (let i = 0; i < segments; ++i) {
                const here = row + i, next = row + (i + 1) % segments
                edges.push([here, next])
                if (j === 1)
                    edges.push([0, here])
                if (j < rings - 1) {
                    edges.push([here, here + segments])
                    // Sparse diagonal links give a faceted, geodesic feel.
                    if ((i + j) % 2 === 0)
                        edges.push([here, row + segments + (i + 1) % segments])
                } else {
                    edges.push([here, south])
                }
            }
        }
        return {vertices: vertices, edges: edges}
    }

    function resetAudio() {
        targets = Array(32).fill(0)
        levels = Array(32).fill(0)
        targetEnergy = audioEnergy = bass = treble = 0
        signalActive = settling = false
        lastFrame = 0
    }

    Timer {
        id: gapHold
        interval: Constants.visualHoldMs
        onTriggered: sphere.collect(true)
    }
    function collect(force) {
        if (!plotActive)
            return
        const bands = player.playing ? player.spectrum : []
        if (!bands.length && !force && Constants.smoothVisuals) {
            if (!gapHold.running) gapHold.start()
            return
        }
        gapHold.stop()
        const scope = player.scopeFrame || ({})
        let peak = 0, sum = 0
        const next = Array(32).fill(0)
        for (let i = 0; i < 32; ++i) {
            const value = Number(bands[i] || 0)
            next[i] = Math.sqrt(Math.max(0, Math.min(1, Number.isFinite(value) ? value : 0)))
            peak = Math.max(peak, next[i])
            sum += next[i]
        }
        const rms = player.playing ? Math.max(0, Math.min(1, Number(scope.rms) || 0)) : 0
        signalActive = player.playing && (peak > 0.018 || rms > 0.001)
        if (!signalActive)
            next.fill(0)
        targets = next
        targetEnergy = signalActive ? Math.min(1, Math.max(rms * 2.7, sum / 32, peak * 0.40)) : 0
        settling = true
        if (!Constants.smoothVisuals) advance()
    }

    function advance() {
        const now = Date.now()
        const dt = lastFrame ? Math.max(0.008, Math.min(0.10, (now - lastFrame) / 1000)) : 0.033
        lastFrame = now
        let moving = false, low = 0, high = 0
        for (let i = 0; i < 32; ++i) {
            const target = targets[i], value = levels[i]
            let next = Constants.visualStep(value, target, dt)
            if (Math.abs(next - target) < 0.001)
                next = target
            levels[i] = next
            moving = moving || next !== target
            if (i < 7) low += next
            if (i >= 21) high += next
        }
        bass = low / 7
        treble = high / 11
        audioEnergy = Constants.visualStep(audioEnergy, targetEnergy, dt)
        if (Math.abs(audioEnergy - targetEnergy) < 0.001)
            audioEnergy = targetEnergy
        settling = moving || audioEnergy !== targetEnergy
        if (signalActive && !Constants.reduceMotion) {
            angle = (angle + dt * (0.22 + bass * 0.48)) % (2 * Math.PI)
            phase = (phase + dt * (0.9 + treble * 1.7)) % (20 * Math.PI)
        }
        requestPaint()
    }

    onPlotActiveChanged: {
        gapHold.stop()
        lastFrame = 0
        if (plotActive) {
            collect()
            requestPaint()
        }
    }
    onWidthChanged: if (plotActive) requestPaint()
    onHeightChanged: if (plotActive) requestPaint()
    onMeshChanged: if (plotActive) requestPaint()
    Component.onCompleted: {
        if (plotActive) {
            collect()
            requestPaint()
        }
    }
    Connections {
        target: sphere.player
        enabled: sphere.plotActive
        function onAudioChanged() { sphere.collect() }
        function onStateChanged() { sphere.collect() }
    }
    Connections {
        target: Constants
        function onSmoothVisualsChanged() { if (sphere.plotActive) sphere.collect(!Constants.smoothVisuals) }
        function onPaletteRevisionChanged() { if (sphere.plotActive) sphere.requestPaint() }
        function onReduceMotionChanged() {
            sphere.lastFrame = 0
            if (sphere.plotActive) sphere.requestPaint()
        }
    }
    Timer {
        interval: Constants.visualFrameInterval
        repeat: true
        running: sphere.plotActive && (sphere.signalActive || sphere.settling)
        onRunningChanged: if (!running) sphere.lastFrame = 0
        onTriggered: sphere.advance()
    }

    function project(radius, cx, cy) {
        const vertices = mesh.vertices
        const result = new Array(vertices.length)
        const spin = Constants.reduceMotion ? 0.42 : angle
        const tilt = Constants.reduceMotion ? 0.24 : 0.24 + 0.12 * Math.sin(phase * 0.5)
        const c = Math.cos(spin), s = Math.sin(spin), ct = Math.cos(tilt), st = Math.sin(tilt)
        const motion = Constants.reduceMotion ? 0.45 : 1
        const time = Constants.reduceMotion ? 0 : phase
        for (let i = 0; i < vertices.length; ++i) {
            const p = vertices[i]
            // Latitude maps low frequencies near the lower hemisphere to
            // high frequencies near the upper one; adjacent bands interpolate.
            const band = (1 - p.v) * 31
            const first = Math.floor(band), fraction = band - first
            const level = levels[first] * (1 - fraction) + levels[Math.min(31, first + 1)] * fraction
            const poleFade = Math.sin(Math.PI * p.v)
            const wave = 0.5 + 0.5 * Math.sin(4 * p.u + p.v * 10 - time) * poleFade
            const ripple = Math.sin(p.u * 7 - p.v * 13 + time * 1.6) * treble * 0.035 * poleFade
            const deform = 1 + motion * (bass * 0.11 + level * (0.035 + wave * 0.15) + ripple)
            const x = p.x * deform, y = p.y * deform, z = p.z * deform
            const rx = x * c + z * s, rz = z * c - x * s
            const ry = y * ct - rz * st, depth = y * st + rz * ct
            const perspective = 3.8 / (3.8 - depth)
            const light = Math.max(0, Math.min(1, 0.52 + (-rx * 0.25 + ry * 0.38 + depth * 0.45) * 0.65))
            result[i] = {x: cx + rx * radius * perspective, y: cy - ry * radius * perspective,
                         z: depth, light: light, level: level}
        }
        return result
    }

    function drawMesh(ctx, points, front) {
        // Batch into four depth/light classes instead of drawing per edge.
        const edges = mesh.edges
        for (let bucket = 0; bucket < 4; ++bucket) {
            const tint = Constants.visualizerGradient(front ? 0.25 + bucket * 0.25 : bucket * 0.18)
            const opacity = front ? 0.23 + bucket * 0.18 + audioEnergy * 0.09 : 0.045 + bucket * 0.038
            ctx.strokeStyle = Constants.withAlpha(tint, opacity)
            ctx.lineWidth = front ? 0.75 + bucket * 0.14 : 0.65
            ctx.beginPath()
            for (const edge of edges) {
                const a = points[edge[0]], b = points[edge[1]]
                if (((a.z + b.z) >= 0) !== front)
                    continue
                if (Math.min(3, Math.floor((a.light + b.light) * 2)) !== bucket)
                    continue
                ctx.moveTo(a.x, a.y)
                ctx.lineTo(b.x, b.y)
            }
            ctx.stroke()
        }
    }

    function drawParticles(ctx, points, radius) {
        const size = Math.max(0.75, Math.min(2.1, radius * 0.010))
        for (let bucket = 0; bucket < 3; ++bucket) {
            ctx.fillStyle = Constants.withAlpha(Constants.visualizerGradient(0.45 + bucket * 0.275),
                                                0.34 + bucket * 0.28)
            ctx.beginPath()
            for (let i = 0; i < points.length; ++i) {
                const p = points[i]
                if (p.z < -0.12 || Math.min(2, Math.floor(p.light * 3)) !== bucket)
                    continue
                const dot = size * (0.72 + p.light * 0.45 + p.level * 0.65)
                ctx.moveTo(p.x + dot, p.y)
                ctx.arc(p.x, p.y, dot, 0, Math.PI * 2)
            }
            ctx.fill()
        }
    }

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        ctx.clearRect(0, 0, width, height)
        if (extent < 30)
            return
        const cx = width / 2, cy = height / 2
        const radius = extent * 0.315
        const points = project(radius, cx, cy)

        // Theme-aware atmospheric halo and a translucent shaded core. No
        // postprocessing or external graphics engine is required.
        const haloRadius = radius * 1.48
        const halo = ctx.createRadialGradient(cx, cy, radius * 0.45, cx, cy, haloRadius)
        halo.addColorStop(0, Constants.withAlpha(Constants.spectrumMiddle, 0))
        halo.addColorStop(0.43, Constants.withAlpha(Constants.spectrumBase, 0.09 + audioEnergy * 0.14))
        halo.addColorStop(0.72, Constants.withAlpha(Constants.spectrumMiddle, 0.055 + bass * 0.13))
        halo.addColorStop(1, Constants.withAlpha(Constants.spectrumTip, 0))
        ctx.fillStyle = halo
        ctx.beginPath()
        ctx.arc(cx, cy, haloRadius, 0, Math.PI * 2)
        ctx.fill()

        drawMesh(ctx, points, false)
        const core = ctx.createRadialGradient(cx - radius * 0.28, cy - radius * 0.35, 0,
                                               cx, cy, radius * 1.02)
        core.addColorStop(0, Constants.withAlpha(Constants.spectrumMiddle, 0.26 + audioEnergy * 0.16))
        core.addColorStop(0.65, Constants.withAlpha(Constants.spectrumBase, 0.13))
        core.addColorStop(1, Constants.withAlpha(Constants.surfaceSunken, 0))
        ctx.fillStyle = core
        ctx.beginPath()
        ctx.arc(cx, cy, radius * 1.02, 0, Math.PI * 2)
        ctx.fill()

        drawMesh(ctx, points, true)
        drawParticles(ctx, points, radius)
    }
}
