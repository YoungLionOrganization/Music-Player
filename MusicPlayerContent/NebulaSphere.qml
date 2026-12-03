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
    readonly property int particleCount: highDetail ? 144 : 48
    readonly property int edgeCount: mesh.edges.length
    readonly property var dust: createDust(particleCount)
    readonly property int renderInterval: Constants.reduceMotion ? 50 : 33
    readonly property bool plotActive: inputActive && visible && Window.window !== null
        && Window.window.visible && Window.window.visibility !== Window.Minimized
        && Qt.application.state !== Qt.ApplicationSuspended
        && Qt.application.state !== Qt.ApplicationHidden
    property var targets: new Float32Array(32)
    property var levels: new Float32Array(32)
    property real targetEnergy: 0
    property real audioEnergy: 0
    property real bass: 0
    property real midEnergy: 0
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
                    // Triangulate the high-quality surface; keep compact geometry light.
                    if (highDetail || (i + j) % 2 === 0)
                        edges.push([here, row + segments + (i + 1) % segments])
                } else {
                    edges.push([here, south])
                }
            }
        }
        for (const p of vertices) {
            p.band = Math.floor((1 - p.v) * 31)
            p.fraction = (1 - p.v) * 31 - p.band
            p.pole = Math.sin(Math.PI * p.v)
            // Precompute spatial harmonics. Each frame needs only global
            // temporal sin/cos values, not multiple trig calls per vertex.
            const a = 4 * p.u + p.v * 10
            const b = 7 * p.u - p.v * 13
            const c = 3 * p.u - p.v * 8
            p.aSin = Math.sin(a); p.aCos = Math.cos(a)
            p.bSin = Math.sin(b); p.bCos = Math.cos(b)
            p.cSin = Math.sin(c); p.cCos = Math.cos(c)
        }
        const n = vertices.length
        return {vertices: vertices, edges: edges,
                x: new Float32Array(n), y: new Float32Array(n),
                z: new Float32Array(n), light: new Float32Array(n),
                level: new Float32Array(n),
                edgeHead: new Int32Array(8), edgeNext: new Int32Array(edges.length),
                dotHead: new Int32Array(3), dotNext: new Int32Array(n)}
    }

    function createDust(count) {
        // Deterministic directions, speeds and radii: no frame-to-frame
        // randomness or particle allocations during playback.
        let seed = 73129
        function random() {
            seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0
            return seed / 4294967296
        }
        const particles = []
        for (let i = 0; i < count; ++i) {
            const theta = random() * 2 * Math.PI
            particles.push({angle: theta, orbit: 1.02 + random() * 0.52,
                            flatten: 0.64 + random() * 0.36,
                            speed: 0.2 + random() * 0.65,
                            brightness: random(), size: 0.55 + random() * 1.25})
        }
        return {particles: particles, x: new Float32Array(count),
                y: new Float32Array(count), size: new Float32Array(count),
                head: new Int32Array(3), next: new Int32Array(count)}

    }

    function resetAudio() {
        targets.fill(0)
        levels.fill(0)
        targetEnergy = audioEnergy = bass = midEnergy = treble = 0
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
        let peak = 0, sum = 0
        const next = targets
        for (let i = 0; i < 32; ++i) {
            const value = Number(bands[i] || 0)
            next[i] = Math.sqrt(Math.max(0, Math.min(1, Number.isFinite(value) ? value : 0)))
            peak = Math.max(peak, next[i])
            sum += next[i]
        }
        const rms = player.playing ? Math.max(0, Math.min(1, Number(player.scopeRms) || 0)) : 0
        signalActive = player.playing && (peak > 0.018 || rms > 0.001)
        if (!signalActive)
            next.fill(0)
        targetEnergy = signalActive ? Math.min(1, Math.max(rms * 2.7, sum / 32, peak * 0.40)) : 0
        settling = true
    }

    function advance() {
        const now = Date.now()
        const dt = lastFrame ? Math.max(0.008, Math.min(0.10, (now - lastFrame) / 1000)) : 0.033
        lastFrame = now
        let moving = false, low = 0, mid = 0, high = 0
        for (let i = 0; i < 32; ++i) {
            const target = targets[i], value = levels[i]
            let next = Constants.visualStep(value, target, dt)
            if (Math.abs(next - target) < 0.001)
                next = target
            levels[i] = next
            moving = moving || Math.abs(levels[i] - target) > 0.001
            if (i < 7) low += next
            else if (i < 21) mid += next
            else high += next
        }
        bass = low / 7
        midEnergy = mid / 14
        treble = high / 11
        audioEnergy = Constants.visualStep(audioEnergy, targetEnergy, dt)
        if (Math.abs(audioEnergy - targetEnergy) < 0.001)
            audioEnergy = targetEnergy
        settling = moving || audioEnergy !== targetEnergy
        if (signalActive && !Constants.reduceMotion) {
            angle = (angle + dt * (0.22 + bass * 0.48)) % (2 * Math.PI)
            // Continuous phase also keeps non-integer dust orbit speeds seamless.
            phase += dt * (0.9 + treble * 1.7)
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
        interval: sphere.renderInterval
        repeat: true
        running: sphere.plotActive && (sphere.signalActive || sphere.settling)
        onRunningChanged: if (!running) sphere.lastFrame = 0
        onTriggered: sphere.advance()
    }

    function project(radius, cx, cy) {
        const m = mesh, vertices = m.vertices
        const spin = Constants.reduceMotion ? 0.42 : angle
        const time = Constants.reduceMotion ? 0 : phase
        const tilt = 0.24 + 0.12 * Math.sin(time * 0.5)
        const c = Math.cos(spin), s = Math.sin(spin), ct = Math.cos(tilt), st = Math.sin(tilt)
        const motion = Constants.reduceMotion ? 0.45 : 1
        const sa = Math.sin(time), ca = Math.cos(time)
        const sb = Math.sin(time * 1.6), cb = Math.cos(time * 1.6)
        const sc = Math.sin(time * 0.7), cc = Math.cos(time * 0.7)
        const expansion = 1 + motion * bass * 0.12
        m.edgeHead.fill(-1)
        m.dotHead.fill(-1)
        for (let i = 0; i < vertices.length; ++i) {
            const p = vertices[i]
            const level = levels[p.band] * (1 - p.fraction) + levels[Math.min(31, p.band + 1)] * p.fraction
            const swell = (p.aSin * ca - p.aCos * sa) * p.pole
            const fine = (p.bSin * cb + p.bCos * sb) * p.pole
            const broad = (p.cSin * cc + p.cCos * sc) * p.pole
            // Bass expands the volume; mids drive broad organic folds;
            // treble introduces fine ripples without moving the poles.
            const deform = expansion + motion * (level * (0.055 + 0.10 * swell)
                             + midEnergy * 0.14 * broad + treble * 0.047 * fine)
            const x = p.x * deform, y = p.y * deform, z = p.z * deform
            const rx = x * c + z * s, rz = z * c - x * s
            const ry = y * ct - rz * st, depth = y * st + rz * ct
            const perspective = 3.8 / (3.8 - depth)
            const light = Math.max(0, Math.min(1, 0.52 + (-rx * 0.25 + ry * 0.38 + depth * 0.45) * 0.65))
            m.x[i] = cx + rx * radius * perspective
            m.y[i] = cy - ry * radius * perspective
            m.z[i] = depth
            m.light[i] = light
            m.level[i] = level
            if (depth >= -0.12 && (highDetail || i % 2 === 0)) {
                const bucket = Math.min(2, Math.floor(light * 3))
                m.dotNext[i] = m.dotHead[bucket]
                m.dotHead[bucket] = i
            }
        }
        // Classify edges once. Linked index buckets avoid eight full scans,
        // per-frame arrays, sorting and individual stroke calls.
        for (let i = 0; i < m.edges.length; ++i) {
            const a = m.edges[i][0], b = m.edges[i][1]
            const bucket = (m.z[a] + m.z[b] >= 0 ? 4 : 0)
                         + Math.min(3, Math.floor((m.light[a] + m.light[b]) * 2))
            m.edgeNext[i] = m.edgeHead[bucket]
            m.edgeHead[bucket] = i
        }
        return m
    }

    function drawMesh(ctx, m, front) {
        const offset = front ? 4 : 0
        for (let bucket = 0; bucket < 4; ++bucket) {
            const tint = Constants.visualizerGradient(front ? 0.30 + bucket * 0.23 : bucket * 0.16)
            const bright = Constants.mix(tint, Constants.spectrumTip, front ? 0.24 : 0.08)
            const opacity = front ? 0.25 + bucket * 0.17 + audioEnergy * 0.11 : 0.045 + bucket * 0.040
            ctx.strokeStyle = Constants.withAlpha(bright, Math.min(1, opacity))
            ctx.lineWidth = front ? 0.62 + bucket * 0.17 : 0.55
            ctx.beginPath()
            for (let i = m.edgeHead[offset + bucket]; i >= 0; i = m.edgeNext[i]) {
                const a = m.edges[i][0], b = m.edges[i][1]
                ctx.moveTo(m.x[a], m.y[a])
                ctx.lineTo(m.x[b], m.y[b])
            }
            if (front && highDetail && bucket === 3) {
                ctx.globalAlpha = 0.12 + bass * 0.10
                ctx.lineWidth = 3.1
                ctx.stroke()
                ctx.globalAlpha = 1
                ctx.lineWidth = 0.62 + bucket * 0.17
            }
            ctx.stroke()
        }
    }

    function drawParticles(ctx, m, radius) {
        const size = Math.max(0.65, Math.min(1.8, radius * 0.008))
        for (let bucket = 0; bucket < 3; ++bucket) {
            const tint = Constants.visualizerGradient(0.48 + bucket * 0.26)
            ctx.fillStyle = Constants.withAlpha(tint, 0.34 + bucket * 0.26)
            ctx.beginPath()
            for (let i = m.dotHead[bucket]; i >= 0; i = m.dotNext[i]) {
                const dot = size * (0.65 + m.light[i] * 0.45 + m.level[i] * 0.8)
                ctx.rect(m.x[i] - dot / 2, m.y[i] - dot / 2, dot, dot)
            }
            ctx.fill()
        }
    }

    function drawHaze(ctx, cx, cy, radius) {
        // A handful of soft gradients approximate layered nebula gas.
        // No per-pixel noise, blur pass, or particle sprites.
        const count = highDetail ? 5 : 3
        const t = Constants.reduceMotion ? 0 : phase
        for (let i = 0; i < count; ++i) {
            const a = i * 2.399963 + t * (i % 2 ? -0.09 : 0.07)
            const drift = radius * (0.40 + 0.13 * Math.sin(a * 2 + t))
            const x = cx + Math.cos(a) * drift, y = cy + Math.sin(a) * drift * 0.76
            const r = radius * (0.66 + 0.12 * Math.sin(a + t) + bass * 0.12)
            const tint = Constants.visualizerGradient(i / Math.max(1, count - 1))
            const haze = ctx.createRadialGradient(x, y, 0, x, y, r)
            haze.addColorStop(0, Constants.withAlpha(tint, 0.075 + midEnergy * 0.13))
            haze.addColorStop(0.45, Constants.withAlpha(tint, 0.040 + audioEnergy * 0.06))
            haze.addColorStop(1, Constants.withAlpha(tint, 0))
            ctx.fillStyle = haze
            ctx.fillRect(x - r, y - r, r * 2, r * 2)
        }
    }

    function drawDust(ctx, cx, cy, radius, front) {
        const d = dust, t = Constants.reduceMotion ? 0 : phase
        d.head.fill(-1)
        for (let i = 0; i < d.particles.length; ++i) {
            const p = d.particles[i]
            const a = p.angle + t * p.speed
            const depth = Math.sin(a)
            if ((depth >= 0) !== front)
                continue
            const r = radius * (p.orbit + bass * 0.085)
            d.x[i] = cx + Math.cos(a) * r
            d.y[i] = cy + depth * r * p.flatten
            const brightness = p.brightness * (0.70 + 0.30 * Math.sin(t * 2 + p.angle)) + treble * 0.28
            d.size[i] = p.size * (0.75 + treble * 0.5)
            const bucket = Math.max(0, Math.min(2, Math.floor(brightness * 3)))
            d.next[i] = d.head[bucket]
            d.head[bucket] = i
        }
        for (let bucket = 0; bucket < 3; ++bucket) {
            const tint = Constants.visualizerGradient(0.3 + bucket * 0.35)
            ctx.fillStyle = Constants.withAlpha(tint, (front ? 0.25 : 0.12) + bucket * (front ? 0.24 : 0.10))
            ctx.beginPath()
            for (let i = d.head[bucket]; i >= 0; i = d.next[i]) {
                const size = d.size[i]
                ctx.rect(d.x[i] - size / 2, d.y[i] - size / 2, size, size)
            }
            ctx.fill()
            if (front && highDetail && bucket === 2 && treble > 0.12) {
                ctx.strokeStyle = Constants.withAlpha(Constants.spectrumTip, 0.24 + treble * 0.40)
                ctx.lineWidth = 0.7
                ctx.beginPath()
                for (let i = d.head[bucket]; i >= 0; i = d.next[i]) {
                    if (i % 5 !== 0) continue
                    const x = d.x[i], y = d.y[i], r = d.size[i] * 2.1
                    ctx.moveTo(x - r, y); ctx.lineTo(x + r, y)
                    ctx.moveTo(x, y - r); ctx.lineTo(x, y + r)
                }
                ctx.stroke()
            }
        }
    }

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        ctx.clearRect(0, 0, width, height)
        if (extent < 30)
            return
        const cx = width / 2, cy = height / 2
        const radius = extent * 0.285
        const points = project(radius, cx, cy)

        // Theme-aware atmospheric halo and a translucent shaded core. No
        // postprocessing or external graphics engine is required.
        const haloRadius = radius * 1.70
        const halo = ctx.createRadialGradient(cx, cy, radius * 0.45, cx, cy, haloRadius)
        halo.addColorStop(0, Constants.withAlpha(Constants.spectrumMiddle, 0))
        halo.addColorStop(0.43, Constants.withAlpha(Constants.spectrumBase, 0.12 + audioEnergy * 0.16))
        halo.addColorStop(0.72, Constants.withAlpha(Constants.spectrumMiddle, 0.07 + bass * 0.16))
        halo.addColorStop(1, Constants.withAlpha(Constants.spectrumTip, 0))
        ctx.fillStyle = halo
        ctx.beginPath()
        ctx.arc(cx, cy, haloRadius, 0, Math.PI * 2)
        ctx.fill()

        drawHaze(ctx, cx, cy, radius)
        drawDust(ctx, cx, cy, radius, false)
        drawMesh(ctx, points, false)
        const coreRadius = radius * (0.77 + bass * 0.15)
        const whiteHot = Constants.mix(Constants.spectrumTip,
                                      Constants.isDark ? Constants.white : Constants.spectrumMiddle, 0.62)
        const core = ctx.createRadialGradient(cx - radius * 0.13, cy - radius * 0.18, 0,
                                               cx, cy, coreRadius)
        core.addColorStop(0, Constants.withAlpha(whiteHot, 0.62 + audioEnergy * 0.30))
        core.addColorStop(0.20, Constants.withAlpha(Constants.spectrumTip, 0.34 + bass * 0.35))
        core.addColorStop(0.50, Constants.withAlpha(Constants.spectrumMiddle, 0.18 + audioEnergy * 0.22))
        core.addColorStop(0.80, Constants.withAlpha(Constants.spectrumBase, 0.10))
        core.addColorStop(1, Constants.withAlpha(Constants.spectrumBase, 0))
        ctx.fillStyle = core
        ctx.fillRect(cx - coreRadius, cy - coreRadius, coreRadius * 2, coreRadius * 2)

        drawMesh(ctx, points, true)
        drawParticles(ctx, points, radius)
        drawDust(ctx, cx, cy, radius, true)
    }
}
