import QtQuick
import MusicPlayer

Canvas {
    id: sphere
    objectName: "nebulaSphere"
    required property var player
    property bool inputActive: true

    readonly property real extent: Math.min(width, height)
    // Three bounded geodesic quality tiers. Drop one tier if JS/Canvas
    // submission repeatedly exceeds its frame budget; never oscillate while playing.
    property int qualityPenalty: 0
    property int slowFrames: 0
    property real paintCost: 0
    property int measuredFrames: 0
    readonly property int requestedDetail: Constants.reduceMotion || extent < 270 ? 2
        : Constants.mobileVisualBudget ? (extent < 520 ? 2 : 3) : extent < 520 ? 3 : 4
    readonly property int detailLevel: Math.max(2, requestedDetail - qualityPenalty)
    readonly property bool highDetail: detailLevel >= 3
    readonly property var mesh: createMesh(detailLevel)
    readonly property int vertexCount: mesh.vertices.length
    readonly property int particleCount: detailLevel === 4 ? 192 : detailLevel === 3 ? 96 : 32
    readonly property int edgeCount: mesh.edges.length
    readonly property int faceCount: mesh.faceCount
    readonly property var dust: createDust(particleCount)
    readonly property int renderInterval: Constants.scopeFrameInterval
    readonly property int lightBuckets: 8
    // Keep the whole shell luminous in dark themes; use saturated ink
    // rather than white highlights on a light background.
    readonly property color plasmaTint: Constants.mix(Constants.spectrumMiddle, Constants.spectrumTip, 0.35)
    readonly property color plasmaHighlight: Constants.mix(Constants.spectrumTip,
        Constants.isDark ? Constants.white : Constants.spectrumBase, Constants.isDark ? 0.28 : 0.12)
    readonly property bool plotActive: inputActive && visible && Window.window !== null
        && Window.window.visible && Window.window.visibility !== Window.Minimized
        && (Constants.mobileVisualBudget ? Qt.application.state === Qt.ApplicationActive
            : Qt.application.state !== Qt.ApplicationSuspended && Qt.application.state !== Qt.ApplicationHidden)
    property var targets: new Float32Array(32)
    property var levels: new Float32Array(32)
    property real targetEnergy: 0
    property real audioEnergy: 0
    property real bass: 0
    property real midEnergy: 0
    property real bassBaseline: 0
    property real pulseEnergy: 0
    property real treble: 0
    property real angle: 0.42
    property real phase: 0
    property bool signalActive: false
    property bool settling: false
    property double lastFrame: 0

    // Subdivide a regular icosahedron. Shared midpoint indices produce
    // an isotropic, closed triangular surface without grid lines or poles.
    function createMesh(detail) {
        const phi = (1 + Math.sqrt(5)) / 2
        const raw = [[-1,phi,0],[1,phi,0],[-1,-phi,0],[1,-phi,0],
                     [0,-1,phi],[0,1,phi],[0,-1,-phi],[0,1,-phi],
                     [phi,0,-1],[phi,0,1],[-phi,0,-1],[-phi,0,1]]
        const vertices = []
        function add(x, y, z) {
            const l = Math.sqrt(x*x + y*y + z*z)
            vertices.push({x:x/l, y:y/l, z:z/l})
            return vertices.length - 1
        }
        for (const v of raw) add(v[0],v[1],v[2])
        let faces = [[0,11,5],[0,5,1],[0,1,7],[0,7,10],[0,10,11],
                     [1,5,9],[5,11,4],[11,10,2],[10,7,6],[7,1,8],
                     [3,9,4],[3,4,2],[3,2,6],[3,6,8],[3,8,9],
                     [4,9,5],[2,4,11],[6,2,10],[8,6,7],[9,8,1]]
        for (let pass = 0; pass < detail; ++pass) {
            const shared = new Map()
            function midpoint(a,b) {
                const key = Math.min(a,b)*8192 + Math.max(a,b)
                if (shared.has(key)) return shared.get(key)
                const p=vertices[a], q=vertices[b]
                const i=add(p.x+q.x,p.y+q.y,p.z+q.z)
                shared.set(key,i)
                return i
            }
            const next=[]
            for (const f of faces) {
                const a=f[0],b=f[1],c=f[2]
                const ab=midpoint(a,b),bc=midpoint(b,c),ca=midpoint(c,a)
                next.push([a,ab,ca],[b,bc,ab],[c,ca,bc],[ab,bc,ca])
            }
            faces=next
        }
        const edges=[], unique=new Set()
        function edge(a,b) {
            const key=Math.min(a,b)*8192+Math.max(a,b)
            if (!unique.has(key)) { unique.add(key); edges.push([a,b]) }
        }
        for (const f of faces) { edge(f[0],f[1]); edge(f[1],f[2]); edge(f[2],f[0]) }
        for (const p of vertices) {
            // Smooth Cartesian wave fields have no seam or polar distortion.
            const band=Math.max(0,Math.min(31,15.5*(1+0.54*p.y+0.46*p.x)))
            p.band=Math.floor(band); p.fraction=band-p.band
            const a=5.8*p.x+3.1*p.y-4.6*p.z
            const b=-8.2*p.x+6.4*p.y+5.1*p.z
            const c=3.7*p.x-5.9*p.y+4.8*p.z
            const d=12.3*p.x+8.7*p.y+10.4*p.z
            p.aSin=Math.sin(a); p.aCos=Math.cos(a)
            p.bSin=Math.sin(b); p.bCos=Math.cos(b)
            p.cSin=Math.sin(c); p.cCos=Math.cos(c)
            p.dSin=Math.sin(d); p.dCos=Math.cos(d)
        }
        const n=vertices.length
        return {vertices:vertices, edges:edges, faceCount:faces.length,
                x:new Float32Array(n), y:new Float32Array(n),
                z:new Float32Array(n), light:new Float32Array(n), level:new Float32Array(n),
                edgeHead:new Int32Array(16), edgeNext:new Int32Array(edges.length),
                dotHead:new Int32Array(3), dotNext:new Int32Array(n)}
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
            particles.push({angle: theta, orbit: 0.90 + random() * 0.60,
                            flatten: 0.35 + random() * 0.65,
                            inclination: random() * Math.PI * 2,
                            speed: 0.2 + random() * 0.65,
                            brightness: random(), size: 0.55 + random() * 1.25})
        }
        for (const p of particles) {
            p.cosInclination = Math.cos(p.inclination)
            p.sinInclination = Math.sin(p.inclination)
        }
        return {particles: particles, x: new Float32Array(count),
                y: new Float32Array(count), size: new Float32Array(count),
                head: new Int32Array(6), next: new Int32Array(count)}

    }

    function resetAudio() {
        targets.fill(0)
        levels.fill(0)
        targetEnergy = audioEnergy = bass = midEnergy = treble = 0
        bassBaseline = pulseEnergy = 0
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
        // Detect bass rises against a slow envelope; a sustained loud note
        // does not repeatedly flash. All intensity remains bounded.
        const impulse = Math.max(0, Math.min(1, (bass-bassBaseline)*3.2))
        bassBaseline += (bass-bassBaseline)*(1-Math.exp(-dt/0.42))
        pulseEnergy = Constants.smoothVisuals
            ? Math.max(impulse,pulseEnergy*Math.exp(-dt/0.19)) : impulse
        if (pulseEnergy < 0.002) pulseEnergy=0
        audioEnergy = Constants.visualStep(audioEnergy, targetEnergy, dt)
        if (Math.abs(audioEnergy - targetEnergy) < 0.001)
            audioEnergy = targetEnergy
        settling = moving || audioEnergy !== targetEnergy || pulseEnergy > 0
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
            slowFrames = 0
            measuredFrames = 0
            collect()
            requestPaint()
        }
    }
    onWidthChanged: if (plotActive) requestPaint()
    onHeightChanged: if (plotActive) requestPaint()
    onMeshChanged: if (plotActive) requestPaint()
    onRequestedDetailChanged: { qualityPenalty = 0; slowFrames = 0; paintCost = 0; measuredFrames = 0 }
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
        const sd = Math.sin(time * 1.13), cd = Math.cos(time * 1.13)
        const expansion = 1 + motion * (bass * 0.065 + pulseEnergy * 0.025)
        const activity = Math.min(1, audioEnergy * 1.25 + midEnergy * 0.45 + bass * 0.30)
        m.edgeHead.fill(-1)
        m.dotHead.fill(-1)
        for (let i = 0; i < vertices.length; ++i) {
            const p = vertices[i]
            const level = levels[p.band] * (1 - p.fraction) + levels[Math.min(31, p.band + 1)] * p.fraction
            const swell = p.aSin * ca - p.aCos * sa
            const fine = p.bSin * cb + p.bCos * sb
            const broad = p.cSin * cc + p.cCos * sc
            // Broad folds shape the silhouette even for quiet music;
            // interacting fields produce the reference's rippled shell.
            const ripple = p.dSin * cd - p.dCos * sd
            // Broad undulation plus smaller traveling folds. Compress
            // extremes so a loud transient cannot turn the orb into a star.
            const fold = 0.085*swell + 0.065*broad + 0.042*fine
            const detail = (0.014 + treble*0.024)*ripple
            const displacement = activity * (fold + detail)
                + level * (0.018 + 0.032*fine)
            const deform = expansion + motion * 0.23 * Math.tanh(displacement / 0.23)
            const x = p.x * deform, y = p.y * deform, z = p.z * deform
            const rx = x * c + z * s, rz = z * c - x * s
            const ry = y * ct - rz * st, depth = y * st + rz * ct
            const perspective = 5.2 / (5.2 - depth)
            // Limit the contrast between the rim and the center. A
            // smooth traveling energy field replaces abrupt white patches.
            const rim = 1 - Math.min(1, Math.abs(depth / deform))
            const current = 0.5 + 0.5 * (0.6*swell + 0.4*fine)
            const light = Math.max(0, Math.min(1, 0.42 + rim*0.22
                         + current*0.20 + level*0.10 + activity*0.06))
            m.x[i] = cx + rx * radius * perspective
            m.y[i] = cy - ry * radius * perspective
            m.z[i] = depth
            m.light[i] = light
            m.level[i] = level
            if (depth >= -0.12 && i % (detailLevel === 4 ? 5 : 3) === 0) {
                const bucket = Math.min(2, Math.floor(light * 3))
                m.dotNext[i] = m.dotHead[bucket]
                m.dotHead[bucket] = i
            }
        }
        // Classify edges once. Linked index buckets avoid eight full scans,
        // per-frame arrays, sorting and individual stroke calls.
        for (let i = 0; i < m.edges.length; ++i) {
            const a = m.edges[i][0], b = m.edges[i][1]
            const bucket = (m.z[a] + m.z[b] >= 0 ? lightBuckets : 0)
                         + Math.min(lightBuckets-1, Math.floor((m.light[a] + m.light[b]) * lightBuckets/2))
            m.edgeNext[i] = m.edgeHead[bucket]
            m.edgeHead[bucket] = i
        }
        return m
    }

    // Called by the QML smoke test only. Check projected geometry and
    // linked draw buckets without adding work to the normal paint loop.
    function verifyProjection(): bool {
        const m=project(100,0,0)
        prepareDust(0,0,100)
        function complete(head,next,count) {
            const seen=new Uint8Array(count)
            let visited=0
            for (const first of head) {
                for (let i=first;i>=0;i=next[i]) {
                    if (i>=count || seen[i]) return false
                    seen[i]=1
                    ++visited
                }
            }
            return visited===count
        }
        for (let i=0;i<m.vertices.length;++i) {
            const z=m.z[i], perspective=5.2/(5.2-z)
            const r=Math.hypot(m.x[i]/(100*perspective),m.y[i]/(100*perspective),z)
            if (!Number.isFinite(r) || r<0.76 || r>1.34) return false
        }
        return complete(m.edgeHead,m.edgeNext,m.edges.length)
            && complete(dust.head,dust.next,dust.particles.length)
    }

    function drawMesh(ctx, m, front) {
        const offset = front ? lightBuckets : 0
        const dense = detailLevel === 4
        // A thin, low-contrast emissive underlay for the entire front
        // surface, not a heavy multi-pass outline on a few bright bands.
        // Reuse each edge path for both strokes.
        for (let bucket = 0; bucket < lightBuckets; ++bucket) {
            const head = m.edgeHead[offset + bucket]
            if (head < 0) continue
            const light = (bucket+0.5)/lightBuckets
            const tint = Constants.mix(plasmaTint, plasmaHighlight, 0.22+light*0.54)
            const opacity = front ? 0.40+light*0.20+audioEnergy*0.07
                                  : 0.12+light*0.08
            const stroke = front ? (dense ? 0.42 : 0.65)+light*0.15 : (dense ? 0.36 : 0.50)
            ctx.beginPath()
            for (let i=head; i>=0; i=m.edgeNext[i]) {
                const a=m.edges[i][0], b=m.edges[i][1]
                ctx.moveTo(m.x[a],m.y[a])
                ctx.lineTo(m.x[b],m.y[b])
            }
            if (front && highDetail) {
                ctx.strokeStyle=Constants.withAlpha(plasmaTint,0.10+audioEnergy*0.05)
                ctx.lineWidth=dense ? 1.75 : 2.15
                ctx.stroke()
            }
            ctx.strokeStyle=Constants.withAlpha(front ? tint : plasmaTint,opacity)
            ctx.lineWidth=stroke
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
        // Overlapping elliptical clouds create diffuse blue/gold/violet
        // gas without a texture, pixel shader, or full-screen blur.
        const count = detailLevel === 4 ? 6 : highDetail ? 4 : 2
        const t = Constants.reduceMotion ? 0 : phase
        for (let i = 0; i < count; ++i) {
            const a = i * 2.399963 + t * (i % 2 ? -0.055 : 0.045)
            const drift = radius * (0.65 + 0.12 * Math.sin(a * 2 + t*0.3))
            const x = cx + Math.cos(a) * drift, y = cy + Math.sin(a) * drift * 0.82
            const r = radius * (0.72 + 0.10 * Math.sin(a + t*0.4) + bass * 0.12)
            const tint = Constants.visualizerGradient(i / Math.max(1, count - 1))
            ctx.save()
            ctx.translate(x,y)
            ctx.rotate(a+0.7)
            ctx.scale(1.30,0.72)
            const haze = ctx.createRadialGradient(0,0,0,0,0,r)
            haze.addColorStop(0, Constants.withAlpha(tint, 0.13 + midEnergy * 0.13))
            haze.addColorStop(0.48, Constants.withAlpha(tint, 0.065 + audioEnergy * 0.08))
            haze.addColorStop(1, Constants.withAlpha(tint, 0))
            ctx.fillStyle = haze
            ctx.fillRect(-r,-r,r*2,r*2)
            ctx.restore()
        }
    }

    function drawFilaments(ctx, cx, cy, radius) {
        if (!highDetail)
            return
        // A few flowing, open wisps outside the shell. Batched strokes
        // and a broad faint under-stroke imitate scattered light.
        const t = Constants.reduceMotion ? 0 : phase
        const count = detailLevel === 4 ? 6 : 3
        ctx.beginPath()
        for (let i=0;i<count;++i) {
            const offset=i*2.399963+t*0.12
            for (let j=0;j<=28;++j) {
                const u=j/28, a=offset+u*1.85
                const taper=Math.sin(Math.PI*u)
                const r=radius*(1.00+0.27*u+0.12*Math.sin(a*4+t*0.7+i)*taper
                               +audioEnergy*0.12*taper)
                const x=cx+Math.cos(a)*r
                const y=cy+Math.sin(a)*r*(0.82+0.10*Math.cos(i))
                if (!j) ctx.moveTo(x,y); else ctx.lineTo(x,y)
            }
        }
        ctx.strokeStyle=Constants.withAlpha(Constants.spectrumMiddle,0.045+audioEnergy*0.07)
        ctx.lineWidth=6
        ctx.stroke()
        ctx.strokeStyle=Constants.withAlpha(Constants.spectrumTip,0.10+treble*0.14)
        ctx.lineWidth=0.8
        ctx.stroke()
    }

    function prepareDust(cx, cy, radius) {
        const d=dust,t=Constants.reduceMotion ? 0 : phase
        d.head.fill(-1)
        for (let i=0;i<d.particles.length;++i) {
            const p=d.particles[i]
            const a=p.angle+t*p.speed
            const depth=Math.sin(a)
            // Different inclinations and orbital radii form a distributed
            // particle cloud rather than a flat ring.
            const r=radius*(p.orbit+bass*0.035+pulseEnergy*0.045)
            const ox=Math.cos(a)*r,oy=depth*r*p.flatten
            d.x[i]=cx+ox*p.cosInclination-oy*p.sinInclination
            d.y[i]=cy+ox*p.sinInclination+oy*p.cosInclination
            const shimmer=0.77+0.23*Math.sin(t*1.3+p.angle)
            const brightness=p.brightness*shimmer+treble*0.20
            d.size[i]=p.size*(0.72+treble*0.35+pulseEnergy*0.18)
            const bucket=(depth>=0 ? 3 : 0)+Math.max(0,Math.min(2,Math.floor(brightness*3)))
            d.next[i]=d.head[bucket]
            d.head[bucket]=i
        }
    }

    function drawDust(ctx, front) {
        const d=dust,offset=front ? 3 : 0
        for (let bucket=0;bucket<3;++bucket) {
            const head=d.head[offset+bucket]
            if (head<0) continue
            const tint=Constants.mix(plasmaTint,plasmaHighlight,0.15+bucket*0.30)
            ctx.fillStyle=Constants.withAlpha(tint,(front ? 0.32 : 0.15)+bucket*(front ? 0.19 : 0.12))
            ctx.beginPath()
            for (let i=head;i>=0;i=d.next[i]) {
                const size=d.size[i],x=d.x[i],y=d.y[i]
                ctx.moveTo(x+size,y)
                ctx.arc(x,y,size,0,Math.PI*2)
            }
            ctx.fill()
            if (front && highDetail && bucket===2) {
                // Small soft halos on a bounded subset, never a full blur.
                ctx.fillStyle=Constants.withAlpha(plasmaTint,0.07+treble*0.08+pulseEnergy*0.06)
                ctx.beginPath()
                for (let i=head;i>=0;i=d.next[i]) {
                    if (i%4!==0) continue
                    const x=d.x[i],y=d.y[i],r=d.size[i]*2.8
                    ctx.moveTo(x+r,y)
                    ctx.arc(x,y,r,0,Math.PI*2)
                }
                ctx.fill()
            }
        }
    }

    onPaint: {
        const started = Date.now()
        const ctx = getContext("2d")
        ctx.reset()
        ctx.clearRect(0, 0, width, height)
        if (extent < 30)
            return
        const cx = width / 2, cy = height / 2
        const radius = extent * 0.32
        const points = project(radius, cx, cy)
        prepareDust(cx,cy,radius)

        // Theme-aware atmospheric halo and a translucent shaded core. No
        // postprocessing or external graphics engine is required.
        const haloRadius = radius * 1.52
        const halo = ctx.createRadialGradient(cx, cy, radius * 0.45, cx, cy, haloRadius)
        halo.addColorStop(0, Constants.withAlpha(Constants.spectrumMiddle, 0.055))
        halo.addColorStop(0.43, Constants.withAlpha(Constants.spectrumBase, 0.10 + audioEnergy * 0.11 + pulseEnergy*0.07))
        halo.addColorStop(0.72, Constants.withAlpha(Constants.spectrumMiddle, 0.08 + bass * 0.08 + pulseEnergy*0.045))
        halo.addColorStop(1, Constants.withAlpha(Constants.spectrumTip, 0))
        ctx.fillStyle = halo
        ctx.beginPath()
        ctx.arc(cx, cy, haloRadius, 0, Math.PI * 2)
        ctx.fill()

        drawHaze(ctx, cx, cy, radius)
        drawFilaments(ctx, cx, cy, radius)
        drawDust(ctx,false)
        drawMesh(ctx, points, false)
        const coreRadius = radius * (1.01 + bass * 0.07 + pulseEnergy*0.035)
        const whiteHot = Constants.mix(Constants.spectrumTip,
                                      Constants.isDark ? Constants.white : Constants.spectrumMiddle, 0.62)
        const core = ctx.createRadialGradient(cx - radius * 0.13, cy - radius * 0.18, 0,
                                               cx, cy, coreRadius)
        core.addColorStop(0, Constants.withAlpha(whiteHot, 0.13 + audioEnergy * 0.09))
        core.addColorStop(0.20, Constants.withAlpha(Constants.spectrumTip, 0.16 + bass * 0.10))
        core.addColorStop(0.50, Constants.withAlpha(Constants.spectrumMiddle, 0.14 + audioEnergy * 0.09))
        core.addColorStop(0.80, Constants.withAlpha(Constants.spectrumBase, 0.12))
        core.addColorStop(1, Constants.withAlpha(Constants.spectrumBase, 0))
        ctx.fillStyle = core
        ctx.fillRect(cx - coreRadius, cy - coreRadius, coreRadius * 2, coreRadius * 2)

        drawMesh(ctx, points, true)
        drawParticles(ctx, points, radius)
        drawDust(ctx,true)

        // Measure CPU-side painting/submission only, not GPU presentation.
        // Adapt after sustained overruns, and defer mesh replacement until
        // the current paint callback has completed.
        if (plotActive && signalActive && detailLevel > 2 && !Constants.reduceMotion) {
            const elapsed = Date.now() - started
            paintCost = measuredFrames ? paintCost * 0.90 + elapsed * 0.10 : elapsed
            ++measuredFrames
            if (measuredFrames > 12) {
                slowFrames = paintCost > renderInterval * 0.72 ? slowFrames + 1 : Math.max(0,slowFrames-2)
                if (slowFrames >= 16) {
                    slowFrames = 0
                    measuredFrames = 0
                    Qt.callLater(function() {
                        if (sphere.plotActive && sphere.detailLevel > 2)
                            ++sphere.qualityPenalty
                    })
                }
            }
        }
    }
}
