// Live WebGL2 3D Flyover Viewport — matches Dead Current's painterly material aesthetic!
// Supports WASD + Q/E + Mouse Flyover, Orbit, Roof Cutaway Slicer, Day/Dusk/Night lighting,
// and live 2D camera frustum sync.

const VERT_SRC = `#version 300 es
precision highp float;
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNorm;
layout(location=2) in vec3 aCol;
layout(location=3) in float aMat;
layout(location=4) in float aLayer;

uniform mat4 uViewProj;
out vec3 vPos;
out vec3 vNorm;
out vec3 vCol;
flat out int vMat;
flat out int vLayer;

void main() {
  vPos = aPos;
  vNorm = aNorm;
  vCol = aCol;
  vMat = int(aMat + 0.5);
  vLayer = int(aLayer + 0.5);
  gl_Position = uViewProj * vec4(aPos, 1.0);
}
`

const FRAG_SRC = `#version 300 es
precision highp float;
in vec3 vPos;
in vec3 vNorm;
in vec3 vCol;
flat in int vMat;
flat in int vLayer;

uniform vec3 uEye;
uniform float uCutY;
uniform int uShowRoofs;
uniform int uShowMarkers;
uniform int uLighting; // 0 = Day, 1 = Dusk (Dead Current), 2 = Midnight Neon
uniform float uTime;

out vec4 fragColor;

float hash21(vec2 p) {
  p = fract(p * vec2(123.34, 456.21));
  p += dot(p, p + 45.32);
  return fract(p.x * p.y);
}

float noise(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(
    mix(hash21(i), hash21(i + vec2(1.0, 0.0)), f.x),
    mix(hash21(i + vec2(0.0, 1.0)), hash21(i + vec2(1.0, 1.0)), f.x),
    f.y
  );
}

void main() {
  if (vLayer == 2 && uShowRoofs == 0) discard;
  if (vLayer == 3 && uShowMarkers == 0) discard;
  // Clip BOTH walls (1) and roofs/ceilings (2) at uCutY so roofs can NEVER float above sliced walls!
  if ((vLayer == 1 || vLayer == 2) && vPos.y > uCutY) discard;

  vec3 N = normalize(vNorm);
  vec3 V = normalize(uEye - vPos);
  vec3 col = vCol;

  // Procedural Dead Current material detail (brick, planks, tile, concrete, corrugated, glass, water)
  vec2 uv = abs(N.y) > 0.6 ? vPos.xz : vec2(abs(N.x) > 0.5 ? vPos.z : vPos.x, vPos.y);
  float n1 = noise(uv * 1.4);
  float n2 = noise(uv * 6.5);

  if (vMat == 58) { // Kiln brick
    float row = floor(uv.y * 5.0);
    vec2 b = fract(vec2(uv.x * 2.5 + mod(row, 2.0) * 0.5, uv.y * 5.0));
    float mortar = step(0.08, b.x) * step(0.11, b.y);
    col *= mix(0.65, 0.92 + 0.16 * hash21(vec2(floor(uv.x * 2.5), row)), mortar);
  } else if (vMat == 57 || vMat == 71) { // Timber planks
    float plank = fract((vMat == 71 ? uv.x : uv.y) * 4.0);
    float seam = smoothstep(0.02, 0.08, plank) * smoothstep(0.02, 0.08, 1.0 - plank);
    col *= (0.82 + 0.18 * seam) * (0.9 + 0.18 * n2);
  } else if (vMat == 56) { // Corrugated steel
    float rib = 0.88 + 0.14 * sin(uv.x * 36.0);
    col *= rib;
  } else if (vMat == 55) { // Cast concrete slabs
    vec2 s = fract(uv * 0.55);
    float seam = smoothstep(0.015, 0.05, min(s.x, s.y));
    col *= (0.84 + 0.16 * seam) * (0.92 + 0.14 * n1);
  } else if (vMat == 54 || vMat == 11) { // Glazed tile / floor slab
    vec2 t = fract(uv * 1.0);
    float grid = smoothstep(0.02, 0.06, min(t.x, t.y));
    col *= 0.88 + 0.14 * grid;
  } else if (vMat == 2) { // World ground & roads
    col *= 0.88 + 0.18 * n1 + 0.08 * n2;
    // Subtle 3m editor grid guide on empty grass
    vec2 g = abs(fract(vPos.xz / 3.0 + 0.5) - 0.5);
    float gl = 1.0 - smoothstep(0.004, 0.016, min(g.x, g.y));
    col = mix(col, col + vec3(0.04, 0.07, 0.08), gl * 0.55);
  } else if (vMat == 6) { // Reflective canal water
    float rip = sin(vPos.x * 2.4 + uTime * 1.6) * cos(vPos.z * 2.1 - uTime * 1.2);
    float fres = pow(1.0 - max(0.0, dot(N, V)), 2.5);
    col = mix(col * (0.9 + 0.15 * rip), vec3(0.32, 0.55, 0.72), 0.25 + 0.5 * fres);
  } else if (vMat == 59) { // Architectural glass
    float fres = pow(1.0 - abs(dot(N, V)), 2.0);
    col = mix(col, vec3(0.45, 0.68, 0.82), 0.22 + 0.45 * fres);
  }

  // Emissive neon / lamps / CRT screens / markers
  bool radiant = (vMat == 1 || vMat == 74);
  if (radiant) {
    float boost = uLighting == 2 ? 1.45 : (uLighting == 1 ? 1.25 : 1.05);
    col *= boost;
  } else {
    // Painterly lighting presets (0=Day, 1=Dusk, 2=Midnight Neon)
    vec3 sunDir = normalize(uLighting == 0 ? vec3(0.45, 0.82, 0.35) : vec3(-0.55, 0.68, 0.48));
    vec3 sunCol = uLighting == 0 ? vec3(1.02, 0.98, 0.92) :
                  uLighting == 1 ? vec3(0.95, 0.72, 0.68) : vec3(0.30, 0.42, 0.68);
    vec3 skyAmb = uLighting == 0 ? vec3(0.42, 0.48, 0.56) :
                  uLighting == 1 ? vec3(0.28, 0.31, 0.46) : vec3(0.10, 0.14, 0.24);
    vec3 gndAmb = uLighting == 0 ? vec3(0.22, 0.21, 0.20) :
                  uLighting == 1 ? vec3(0.14, 0.12, 0.19) : vec3(0.06, 0.06, 0.11);

    float ndl = dot(N, sunDir);
    float diff = smoothstep(-0.35, 0.85, ndl);
    vec3 amb = mix(gndAmb, skyAmb, N.y * 0.5 + 0.5);
    // Subtle height AO near ground/floors
    float ao = 0.82 + 0.18 * smoothstep(0.0, 1.8, vPos.y);
    col *= (amb + sunCol * diff * 0.88) * ao;

    // Subtle rim light in Dusk / Neon mode
    if (uLighting >= 1) {
      float rim = pow(1.0 - max(0.0, dot(N, V)), 3.0);
      col += vec3(0.12, 0.28, 0.36) * rim * (uLighting == 2 ? 0.55 : 0.28);
    }
  }

  // Distance fog matching lighting mood (extended so distant dock cranes & estuary bridge glow through dusk mist!)
  float dist = length(uEye - vPos);
  float fogStart = uLighting == 0 ? 230.0 : 175.0;
  float fogEnd = uLighting == 0 ? 760.0 : 620.0;
  float fogF = smoothstep(fogStart, fogEnd, dist);
  vec3 fogCol = uLighting == 0 ? vec3(0.60, 0.69, 0.78) :
                uLighting == 1 ? vec3(0.24, 0.25, 0.42) : vec3(0.05, 0.07, 0.14);
  col = mix(col, fogCol, fogF);

  fragColor = vec4(col, 1.0);
}
`

function compileShader(gl, type, src) {
  const s = gl.createShader(type)
  gl.shaderSource(s, src)
  gl.compileShader(s)
  if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) {
    throw new Error(gl.getShaderInfoLog(s))
  }
  return s
}

function mat4Perspective(fovRad, aspect, near, far) {
  const f = 1 / Math.tan(fovRad * 0.5)
  const nf = 1 / (near - far)
  return new Float32Array([
    f / aspect, 0, 0, 0,
    0, f, 0, 0,
    0, 0, (far + near) * nf, -1,
    0, 0, 2 * far * near * nf, 0
  ])
}

function mat4LookAt(eye, target, up) {
  let zx = eye[0] - target[0], zy = eye[1] - target[1], zz = eye[2] - target[2]
  let zl = Math.hypot(zx, zy, zz) || 1; zx /= zl; zy /= zl; zz /= zl
  let xx = up[1] * zz - up[2] * zy, xy = up[2] * zx - up[0] * zz, xz = up[0] * zy - up[1] * zx
  let xl = Math.hypot(xx, xy, xz) || 1; xx /= xl; xy /= xl; xz /= xl
  const yx = zy * xz - zz * xy, yy = zz * xx - zx * xz, yz = zx * xy - zy * xx
  return new Float32Array([
    xx, yx, zx, 0,
    xy, yy, zy, 0,
    xz, yz, zz, 0,
    -(xx * eye[0] + xy * eye[1] + xz * eye[2]),
    -(yx * eye[0] + yy * eye[1] + yz * eye[2]),
    -(zx * eye[0] + zy * eye[1] + zz * eye[2]),
    1
  ])
}

function mat4Mul(a, b) {
  const out = new Float32Array(16)
  for (let c = 0; c < 4; c++) {
    for (let r = 0; r < 4; r++) {
      out[c * 4 + r] =
        a[0 * 4 + r] * b[c * 4 + 0] +
        a[1 * 4 + r] * b[c * 4 + 1] +
        a[2 * 4 + r] * b[c * 4 + 2] +
        a[3 * 4 + r] * b[c * 4 + 3]
    }
  }
  return out
}

export class Viewport3D {
  constructor(canvas, onCameraMove) {
    this.canvas = canvas
    this.onCameraMove = onCameraMove
    this.gl = canvas.getContext('webgl2', { antialias: true, preserveDrawingBuffer: true })
    if (!this.gl) throw new Error('WebGL2 is required for 3D flyover viewport')
    const gl = this.gl

    const vs = compileShader(gl, gl.VERTEX_SHADER, VERT_SRC)
    const fs = compileShader(gl, gl.FRAGMENT_SHADER, FRAG_SRC)
    this.prog = gl.createProgram()
    gl.attachShader(this.prog, vs)
    gl.attachShader(this.prog, fs)
    gl.linkProgram(this.prog)
    if (!gl.getProgramParameter(this.prog, gl.LINK_STATUS)) {
      throw new Error(gl.getProgramInfoLog(this.prog))
    }

    this.uViewProj = gl.getUniformLocation(this.prog, 'uViewProj')
    this.uEye = gl.getUniformLocation(this.prog, 'uEye')
    this.uCutY = gl.getUniformLocation(this.prog, 'uCutY')
    this.uShowRoofs = gl.getUniformLocation(this.prog, 'uShowRoofs')
    this.uShowMarkers = gl.getUniformLocation(this.prog, 'uShowMarkers')
    this.uLighting = gl.getUniformLocation(this.prog, 'uLighting')
    this.uTime = gl.getUniformLocation(this.prog, 'uTime')

    this.worldVbo = this._createChunk()
    this.buildingChunks = new Map() // id -> { fp, cx, cz, r, shell: {vao,vbo,count}, interior: {vao,vbo,count} }
    this.totalTris = 0
    this.cutY = 999
    this.showRoofs = true
    this.showMarkers = true
    this.lighting = 1 // 0=Day, 1=Dusk, 2=Midnight Neon

    // Flyover camera state
    this.cam = { x: 26, y: 22, z: 42, yaw: -2.4, pitch: -0.45 }
    this.keys = new Set()
    this.dragging = false
    this.dragMode = 'look'
    this.lastMouse = [0, 0]
    this.focused = false

    this._bindControls()
    this._startLoop()
  }

  _createChunk() {
    const gl = this.gl
    const vao = gl.createVertexArray()
    const vbo = gl.createBuffer()
    gl.bindVertexArray(vao)
    gl.bindBuffer(gl.ARRAY_BUFFER, vbo)
    const stride = 11 * 4
    gl.enableVertexAttribArray(0); gl.vertexAttribPointer(0, 3, gl.FLOAT, false, stride, 0)
    gl.enableVertexAttribArray(1); gl.vertexAttribPointer(1, 3, gl.FLOAT, false, stride, 12)
    gl.enableVertexAttribArray(2); gl.vertexAttribPointer(2, 3, gl.FLOAT, false, stride, 24)
    gl.enableVertexAttribArray(3); gl.vertexAttribPointer(3, 1, gl.FLOAT, false, stride, 36)
    gl.enableVertexAttribArray(4); gl.vertexAttribPointer(4, 1, gl.FLOAT, false, stride, 40)
    gl.bindVertexArray(null)
    return { vao, vbo, count: 0 }
  }

  _uploadChunk(chunk, floatData) {
    const gl = this.gl
    gl.bindBuffer(gl.ARRAY_BUFFER, chunk.vbo)
    gl.bufferData(gl.ARRAY_BUFFER, floatData, gl.DYNAMIC_DRAW)
    chunk.count = floatData.length / 11
  }

  _freeChunk(chunk) {
    const gl = this.gl
    gl.deleteBuffer(chunk.vbo)
    gl.deleteVertexArray(chunk.vao)
  }

  // Incremental GPU sync: only uploads dirty/new buildings; untouched buildings stay on GPU!
  syncChunks(worldFloatData, buildings, buildFn, forceAll = false) {
    this._uploadChunk(this.worldVbo, worldFloatData)
    const alive = new Set()
    let tris = this.worldVbo.count / 3
    let rebuiltCount = 0

    for (const b of buildings) {
      alive.add(b.id)
      const wb = b.worldBounds || b.bounds
      const r = Math.hypot(wb.w, wb.d) * 0.5
      let entry = this.buildingChunks.get(b.id)
      if (!entry) {
        entry = { fp: null, cx: wb.cx, cz: wb.cz, r, shell: this._createChunk(), interior: this._createChunk() }
        this.buildingChunks.set(b.id, entry)
      }
      if (forceAll || entry.fp !== b.fp) {
        const { shell, interior } = buildFn(b)
        this._uploadChunk(entry.shell, shell)
        this._uploadChunk(entry.interior, interior)
        entry.fp = b.fp
        entry.cx = wb.cx; entry.cz = wb.cz; entry.r = r
        rebuiltCount++
      }
      tris += (entry.shell.count + entry.interior.count) / 3
    }
    for (const [id, entry] of this.buildingChunks.entries()) {
      if (!alive.has(id)) {
        this._freeChunk(entry.shell)
        this._freeChunk(entry.interior)
        this.buildingChunks.delete(id)
      }
    }
    this.totalTris = Math.round(tris)
    return { totalTris: this.totalTris, rebuiltCount }
  }

  topDownAt(x, z, height = 56) {
    this.cam.x = x
    this.cam.y = height
    this.cam.z = z + 4
    this.cam.yaw = Math.PI
    this.cam.pitch = -1.42
    this.onCameraMove?.(this.cam)
  }

  focusPoint(x, z, dist = 24, height = 18) {
    this.cam.x = x + dist * 0.72
    this.cam.y = height
    this.cam.z = z + dist * 0.72
    this.cam.yaw = Math.atan2(x - this.cam.x, z - this.cam.z)
    this.cam.pitch = -Math.atan2(height - 2, Math.hypot(x - this.cam.x, z - this.cam.z))
    this.onCameraMove?.(this.cam)
  }

  setCameraPos(x, z) {
    this.cam.x = x
    this.cam.z = z
    this.onCameraMove?.(this.cam)
  }

  _bindControls() {
    const c = this.canvas
    c.addEventListener('contextmenu', e => e.preventDefault())
    c.addEventListener('pointerdown', e => {
      c.setPointerCapture(e.pointerId)
      this.focused = true
      this.dragging = true
      this.dragMode = (e.button === 1 || e.shiftKey) ? 'pan' : 'look'
      this.lastMouse = [e.clientX, e.clientY]
    })
    c.addEventListener('pointermove', e => {
      if (!this.dragging) return
      const dx = e.clientX - this.lastMouse[0]
      const dy = e.clientY - this.lastMouse[1]
      this.lastMouse = [e.clientX, e.clientY]
      if (this.dragMode === 'look') {
        this.cam.yaw -= dx * 0.0055
        this.cam.pitch = Math.max(-1.48, Math.min(1.35, this.cam.pitch - dy * 0.0055))
      } else {
        const speed = Math.max(0.05, this.cam.y * 0.004)
        const rx = Math.cos(this.cam.yaw), rz = -Math.sin(this.cam.yaw)
        const fx = Math.sin(this.cam.yaw), fz = Math.cos(this.cam.yaw)
        this.cam.x -= (rx * dx + fx * dy) * speed
        this.cam.z -= (rz * dx + fz * dy) * speed
      }
      this.onCameraMove?.(this.cam)
    })
    c.addEventListener('pointerup', () => { this.dragging = false })
    c.addEventListener('wheel', e => {
      e.preventDefault()
      // Smooth damped macOS trackpad + mouse wheel dolly (proportional to deltaY, clamped!)
      const raw = e.deltaMode === 1 ? e.deltaY * 16 : e.deltaY
      const clamped = Math.max(-50, Math.min(50, raw))
      const step = -clamped * Math.max(0.015, this.cam.y * 0.0024)
      const fx = Math.sin(this.cam.yaw) * Math.cos(this.cam.pitch)
      const fy = Math.sin(this.cam.pitch)
      const fz = Math.cos(this.cam.yaw) * Math.cos(this.cam.pitch)
      this.cam.x += fx * step
      this.cam.y = Math.max(1.5, Math.min(280, this.cam.y + fy * step))
      this.cam.z += fz * step
      this.onCameraMove?.(this.cam)
    }, { passive: false })

    window.addEventListener('keydown', e => {
      if (e.target.tagName === 'INPUT' || e.target.tagName === 'SELECT' || e.target.tagName === 'TEXTAREA') return
      if (this.focused || this.dragging) {
        const k = e.key.toLowerCase()
        if (['w', 'a', 's', 'd', 'q', 'e', 'arrowup', 'arrowdown', 'arrowleft', 'arrowright', 'shift'].includes(k)) {
          this.keys.add(k)
        }
      }
    })
    window.addEventListener('keyup', e => {
      this.keys.delete(e.key.toLowerCase())
    })
    window.addEventListener('pointerdown', e => {
      if (e.target !== this.canvas) this.focused = false
    })
  }

  _startLoop() {
    let lastT = performance.now()
    const tick = (now) => {
      const dt = Math.min(0.05, (now - lastT) * 0.001)
      lastT = now
      this._updateFlyover(dt)
      this._render(now * 0.001)
      requestAnimationFrame(tick)
    }
    requestAnimationFrame(tick)
  }

  _updateFlyover(dt) {
    if (!this.keys.size) return
    const speed = (this.keys.has('shift') ? 38 : 16) * dt
    const fx = Math.sin(this.cam.yaw) * Math.cos(this.cam.pitch)
    const fy = Math.sin(this.cam.pitch)
    const fz = Math.cos(this.cam.yaw) * Math.cos(this.cam.pitch)
    const rx = -Math.cos(this.cam.yaw), rz = Math.sin(this.cam.yaw)
    let moved = false
    if (this.keys.has('w') || this.keys.has('arrowup'))    { this.cam.x += fx * speed; this.cam.y += fy * speed; this.cam.z += fz * speed; moved = true }
    if (this.keys.has('s') || this.keys.has('arrowdown'))  { this.cam.x -= fx * speed; this.cam.y -= fy * speed; this.cam.z -= fz * speed; moved = true }
    if (this.keys.has('d') || this.keys.has('arrowright')) { this.cam.x += rx * speed; this.cam.z += rz * speed; moved = true }
    if (this.keys.has('a') || this.keys.has('arrowleft'))  { this.cam.x -= rx * speed; this.cam.z -= rz * speed; moved = true }
    if (this.keys.has('e')) { this.cam.y += speed; moved = true }
    if (this.keys.has('q')) { this.cam.y -= speed; moved = true }
    if (moved) {
      this.cam.y = Math.max(1.4, Math.min(200, this.cam.y))
      this.onCameraMove?.(this.cam)
    }
  }

  _render(t) {
    const gl = this.gl
    const dpr = Math.min(2, window.devicePixelRatio || 1)
    const cw = Math.max(1, Math.floor(this.canvas.clientWidth * dpr))
    const ch = Math.max(1, Math.floor(this.canvas.clientHeight * dpr))
    if (this.canvas.width !== cw || this.canvas.height !== ch) {
      this.canvas.width = cw
      this.canvas.height = ch
    }
    gl.viewport(0, 0, cw, ch)
    const sky = this.lighting === 0 ? [0.60, 0.69, 0.78] :
                this.lighting === 1 ? [0.22, 0.23, 0.39] : [0.04, 0.06, 0.13]
    gl.clearColor(sky[0], sky[1], sky[2], 1)
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT)
    gl.enable(gl.DEPTH_TEST)
    gl.disable(gl.CULL_FACE)

    const eye = [this.cam.x, this.cam.y, this.cam.z]
    const tx = this.cam.x + Math.sin(this.cam.yaw) * Math.cos(this.cam.pitch)
    const ty = this.cam.y + Math.sin(this.cam.pitch)
    const tz = this.cam.z + Math.cos(this.cam.yaw) * Math.cos(this.cam.pitch)
    const view = mat4LookAt(eye, [tx, ty, tz], [0, 1, 0])
    const proj = mat4Perspective(52 * Math.PI / 180, cw / ch, 0.25, 1200)
    const vp = mat4Mul(proj, view)

    gl.useProgram(this.prog)
    gl.uniformMatrix4fv(this.uViewProj, false, vp)
    gl.uniform3fv(this.uEye, eye)
    gl.uniform1f(this.uCutY, this.cutY)
    gl.uniform1i(this.uShowRoofs, this.showRoofs ? 1 : 0)
    gl.uniform1i(this.uShowMarkers, this.showMarkers ? 1 : 0)
    gl.uniform1i(this.uLighting, this.lighting)
    gl.uniform1f(this.uTime, t)

    // 1. Draw world ground, roads, walls, props & markers
    if (this.worldVbo.count > 0) {
      gl.bindVertexArray(this.worldVbo.vao)
      gl.drawArrays(gl.TRIANGLES, 0, this.worldVbo.count)
    }

    // 2. Draw per-building shells + distance-culled interiors (115m LOD — matches native C++ engine!)
    const intReach = this.cutY < 50 ? 175 : 115
    for (const entry of this.buildingChunks.values()) {
      if (entry.shell.count > 0) {
        gl.bindVertexArray(entry.shell.vao)
        gl.drawArrays(gl.TRIANGLES, 0, entry.shell.count)
      }
      if (entry.interior.count > 0) {
        const d = Math.hypot(eye[0] - entry.cx, eye[2] - entry.cz)
        if (d < intReach + entry.r) {
          gl.bindVertexArray(entry.interior.vao)
          gl.drawArrays(gl.TRIANGLES, 0, entry.interior.count)
        }
      }
    }
    gl.bindVertexArray(null)
  }
}
