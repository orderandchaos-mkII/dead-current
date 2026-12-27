// Local, orthographic contact sheets. Only visible subjects inflate. A software
// depth buffer gives every card the same view without a WebGL context per tile.
'use strict'
const StudioPreview = (() => {
  const cache = new Map()
  async function inflate(blob) {
    const bytes = Uint8Array.from(atob(blob), c => c.charCodeAt(0))
    const stream = new Blob([bytes]).stream().pipeThrough(new DecompressionStream('deflate'))
    return new Response(stream).arrayBuffer()
  }

  async function decode(key) {
    const [origin, unit, data] = DCGeometry[key]
    const src = new DataView(await inflate(data))
    const mesh = new Float32Array(src.byteLength / 21 * 12)
    for (let i = 0, j = 0; i < src.byteLength; i += 21, j += 12) {
      for (let a = 0; a < 9; a++) mesh[j + a] = origin[a % 3] + src.getInt16(i + 2*a, true)*unit
      for (let a = 0; a < 3; a++) mesh[j + 9 + a] = src.getUint8(i + 18 + a)
    }
    return mesh
  }

  function geometry(key) {
    if (!cache.has(key)) cache.set(key, decode(key))
    return cache.get(key)
  }

  // A cutaway uses the atlas solver's local cell centres, edge normals and
  // real door gaps. The low section height is for inspecting the furniture.
  function plan(row) {
    const {site, layout, level} = row
    const [ox,oz] = site.corner
    const c = Math.cos(site.angle), s = Math.sin(site.angle)
    const y = site.point[1]+level*site.height+(level ? 0 : .06)
    const vertices=[]
    function box(x,z,w,d,bottom,top,yaw,colour) {
      const u = Math.cos(yaw), v=Math.sin(yaw)
      function corner(dx,dz,h) {
        const xx=x+u*dx+v*dz, zz=z-v*dx+u*dz
        return [ox+c*xx+s*zz,y+h,oz-s*xx+c*zz]
      }
      const p=[]
      for (const h of [bottom,top]) p.push(corner(-w/2,-d/2,h),corner(w/2,-d/2,h),
        corner(w/2,d/2,h),corner(-w/2,d/2,h))
      function quad(a,b,c,d) {
        vertices.push(...p[a],...p[b],...p[c],...colour,...p[c],...p[d],...p[a],...colour)
      }
      quad(4,5,6,7)
      if (bottom===top) return
      for (let k=0;k<4;k++) quad(k,(k+1)%4,(k+1)%4+4,k+4)
    }
    for (const [x,z,rear] of layout.cells) {
      box(x,z,3,3,-.15,-.01,0,rear?[146,156,158]:[178,175,158])
    }
    const wall=[56,70,78]
    function run([x,z],[nx,nz],gap,colour) {
      const yaw=Math.atan2(nx,nz)
      if (!gap) box(x,z,3,.124,0,.39,yaw,colour)
      else for (const sign of [-1,1]) {
        const span=(3-gap)/2, shift=(3+gap)/4*sign
        if (span>0) box(x+nz*shift,z-nx*shift,span,.124,0,.39,yaw,colour)
      }
    }
    for (const [pt,normal,kind,width] of layout.edges) {
      run(pt,normal,kind==='door'?width:0,wall)
      const yaw=Math.atan2(...normal)
      if (kind==='door') box(...pt,width,.22,0,.03,yaw,[194,222,80])
      if (kind==='glass'||kind==='boards') box(...pt,width,.167,.39,.44,yaw,
        kind==='glass'?[84,200,213]:[178,108,60])
    }
    for (const [pt,normal,gap] of layout.walls) run(pt,normal,gap,[82,91,93])
    for (const [x,z,w,d,yaw] of layout.dividers) box(x,z,w,d,0,.39,yaw,[82,91,93])
    if (layout.stair) {
      const [x,z,w,d,yaw]=layout.stair
      for(let j=0;j<9;j++) {
        const t=(j-4)*d/9
        box(x+Math.sin(yaw)*t,z+Math.cos(yaw)*t,w,d/10,0,.02+j*.027,yaw,[194,151,70])
      }
    }
    return new Float32Array(vertices)
  }
  async function assemble(row, variant, showPlan=true) {
    if (!row.parts) return geometry(variant || row.key)
    const models = await Promise.all(row.parts.map(p => geometry(p[0])))
    const floor = showPlan ? plan(row) : new Float32Array()
    const all = new Float32Array(models.reduce((n, m) => n + m.length, floor.length))
    all.set(floor)
    let j = floor.length
    // The same +Y yaw and +Z front convention as World Studio's MeshStream.
    for (let p = 0; p < models.length; p++) {
      const [, x, y, z, yaw, scale] = row.parts[p]
      const mesh = models[p], c = Math.cos(yaw)*scale, s = Math.sin(yaw)*scale
      for (let i = 0; i < mesh.length; i += 12) {
        for (let a = i; a < i+9; a += 3) {
          all[j++] = x + c*mesh[a] + s*mesh[a+2]
          all[j++] = y + scale*mesh[a+1]
          all[j++] = z - s*mesh[a] + c*mesh[a+2]
        }
        for (let k = 9; k < 12; k++) all[j++] = mesh[i+k]
      }
    }
    return all
  }

  // Reuse the buffers across frames in the large turntable.
  const pool = {}
  function draw(canvas, mesh, opts) {
    const w = canvas.width, h = canvas.height
    if (!w || !h || !mesh.length) return
    const ctx = canvas.getContext('2d')
    const t = Math.PI*opts.yaw/180, f = Math.PI*opts.pitch/180
    const ct = Math.cos(t), st = Math.sin(t), cf = Math.cos(f), sf = Math.sin(f)
    if (!pool.proj || pool.proj.length < mesh.length) pool.proj = new Float32Array(mesh.length)
    const points = pool.proj
    let left = Infinity, right = -Infinity, top = Infinity, bottom = -Infinity
    for (let i = 0; i < mesh.length; i += 12) {
      for (let j = i; j < i+9; j += 3) {
        const x = mesh[j], y = mesh[j+1], z = mesh[j+2]
        const d = st*x + ct*z, u = x*ct - z*st, v = sf*d - cf*y
        points[j] = u
        points[j+1] = v
        points[j+2] = cf*d + sf*y
        left = Math.min(left, u)
        right = Math.max(right, u)
        top = Math.min(top, v)
        bottom = Math.max(bottom, v)
      }
    }
    const scale = Math.min(w*.83/Math.max(.00001,right-left), h*.79/Math.max(.00001,bottom-top))*opts.zoom
    const cx = w*.50 - (left+right)*.5*scale, cy = h*.50 - (top+bottom)*.5*scale
    if (!pool.image || pool.image.width !== w || pool.image.height !== h) {
      pool.image = ctx.createImageData(w, h)
      pool.depth = new Float32Array(w*h)
    }
    const pixels = pool.image.data, depth = pool.depth
    depth.fill(-Infinity)
    pixels.fill(0)
    for (let i = 0; i < mesh.length; i += 12) {
      const x = points[i]*scale+cx, y = points[i+1]*scale+cy, z = points[i+2]*scale
      const ax = points[i+3]*scale+cx-x, ay = points[i+4]*scale+cy-y, az = points[i+5]*scale-z
      const bx = points[i+6]*scale+cx-x, by = points[i+7]*scale+cy-y, bz = points[i+8]*scale-z
      const area = ax*by-ay*bx
      if (Math.abs(area)<.001) continue
      const x0 = Math.max(0, Math.ceil(x+Math.min(0, ax, bx)))
      const x1 = Math.min(w-1, Math.floor(x+Math.max(0, ax, bx)))
      const y0 = Math.max(0, Math.ceil(y+Math.min(0, ay, by)))
      const y1 = Math.min(h-1, Math.floor(y+Math.max(0, ay, by)))
      const nx = ay*bz-az*by, ny = az*bx-ax*bz
      const light = (-.47*nx-.79*ny+.39*area)*Math.sign(area)/Math.hypot(nx, ny, area)
      const shade = .80 + Math.max(0, light)*.39 + Math.min(0, light)*.20
      const red = mesh[i+9]*shade+4, green = mesh[i+10]*shade+5, blue = mesh[i+11]*shade+8
      const inv = 1/area
      for (let py = y0; py <= y1; py++) {
        for (let px = x0; px <= x1; px++) {
          const a = ((px-x)*by - (py-y)*bx)*inv
          if (a < 0 || a > 1) continue
          const b = ((py-y)*ax - (px-x)*ay)*inv
          if (b < 0 || a+b > 1) continue
          const d = z+az*a+bz*b, idx = py*w+px
          if (d < depth[idx]) continue
          depth[idx] = d
          const q = 4*idx
          pixels[q] = red
          pixels[q+1] = green
          pixels[q+2] = blue
          pixels[q+3] = 255
        }
      }
    }
    // Ink only geometry breaks, without drawing the triangulation.
    const jump = Math.max(4, h*.016)
    for (let i = w; i < w*h-w; i++) {
      const d = depth[i]
      if (d === -Infinity) continue
      if (d-depth[i+1]>jump || d-depth[i+w]>jump || d-depth[i-1]>jump || d-depth[i-w]>jump) {
        const k = 4*i
        pixels[k] = pixels[k]*.45 + 8
        pixels[k+1] = pixels[k+1]*.45 + 9
        pixels[k+2] = pixels[k+2]*.5 + 14
      }
    }
    ctx.putImageData(pool.image, 0, 0)
    ctx.save()
    ctx.globalCompositeOperation = 'destination-over'
    const span = (right-left)*scale, above = (bottom-top)*scale
    ctx.translate(w/2, h/2 + above*.476)
    ctx.scale(Math.max(span*.57, above*.22), h*.052)
    const grad = ctx.createRadialGradient(0,0,0,0,0,1)
    grad.addColorStop(0,'rgba(22,37,50,.29)')
    grad.addColorStop(1,'rgba(22,37,50,0)')
    ctx.fillStyle = grad
    ctx.fillRect(-1,-1,2,2)
    ctx.restore()
    if (opts.overlay) {
      const project=([x,y,z])=>[cx+(x*ct-z*st)*scale,cy+(sf*(x*st+z*ct)-cf*y)*scale]
      guides(ctx,opts.overlay,project,Math.max(1,canvas.width/canvas.clientWidth))
    }
  }

  // Authored positions use the same local pivot as the mesh. Raid floor
  // stock uses world coordinates and carries an independent approach point.
  function guides(ctx, row, project, px) {
    ctx.save()
    ctx.lineWidth=px
    ctx.lineJoin='round'
    ctx.strokeStyle='#e70050'
    ctx.font='bold '+Math.round(11*px)+'px monospace'
    ctx.textAlign='center'
    ctx.textBaseline='middle'
    function line(a,b) {
      ctx.beginPath()
      ctx.moveTo(...project(a))
      ctx.lineTo(...project(b))
      ctx.stroke()
    }
    function pin(point, text) {
      const [x,y]=project(point)
      ctx.beginPath()
      ctx.arc(x,y,(String(text).length===1?9:11)*px,0,Math.PI*2)
      ctx.fillStyle='#151e27'
      ctx.fill()
      ctx.stroke()
      ctx.fillStyle='#fff'
      ctx.fillText(text,x,y+.6*px)
    }
    if (row.cover) {
      ctx.globalAlpha=.68
      for (const [x,z,w,d,h,y,tag] of row.cover.boxes) {
        ctx.strokeStyle=tag<0?'#1572be':'#e60048'
        const corners=[]
        for (const q of [y,y+h]) {
          corners.push([x-w/2,q,z-d/2],[x+w/2,q,z-d/2],[x+w/2,q,z+d/2],[x-w/2,q,z+d/2])
        }
        for (let i=0;i<4;i++) {
          line(corners[i],corners[(i+1)%4])
          line(corners[i+4],corners[(i+1)%4+4])
          line(corners[i],corners[i+4])
        }
      }
    }
    row.ports?.forEach(p=>pin(p.position,p.name))
    row.surfaces?.forEach((p,i)=>pin(p,i+1))
    row.stock?.forEach(([x,z,,,ax,az,y],i)=>{
      const point=[x,y,z], approach=[ax,row.site.point[1]+row.level*row.site.height,az]
      line(point,approach)
      ctx.fillStyle='#ec0056'
      ctx.beginPath()
      ctx.arc(...project(approach),3*px,0,Math.PI*2)
      ctx.fill()
      pin(point,i+1)
    })
    ctx.restore()
  }

  // These are channel-packed data textures. Default to the red (value)
  // channel and permit inspection of the stored RGB in the detail pane.
  async function print(canvas, row, raw = false) {
    const image = new Image()
    image.src = 'data:image/webp;base64,'+DCPlates[row.key]
    await image.decode()
    canvas.width = image.width
    canvas.height = image.height
    canvas.style.aspectRatio = String(row.ratio)
    const ctx = canvas.getContext('2d')
    ctx.drawImage(image,0,0)
    if (row.mask && !raw) {
      const values = ctx.getImageData(0,0,canvas.width,canvas.height)
      const p = values.data
      for (let i = 0; i < p.length; i += 4) p[i+2] = p[i+1] = p[i]
      ctx.putImageData(values,0,0)
    }
  }

  function camera(row) {
    const [yaw, pitch] = row.view || [32, 24]
    return {yaw, pitch, zoom: 1}
  }

  // Restrict decompression and raster work to the visible part of the shelf.
  const queue = new Set()
  let scheduled = false
  function schedule() {
    if (scheduled || !queue.size) return
    scheduled = true
    requestAnimationFrame(async () => {
      const start = performance.now()
      for (const canvas of queue) {
        queue.delete(canvas)
        if (!canvas.isConnected) continue
        try {
          const row = canvas.record
          if (row.type === 'material') await print(canvas, row)
          else draw(canvas, await assemble(row), camera(row))
          canvas.dataset.ready = 'true'
        } catch (error) {
          canvas.replaceWith('Preview unavailable')
          console.error(error)
        }
        if (performance.now()-start > 9) break
      }
      scheduled = false
      schedule()
    })
  }
  const observer = new IntersectionObserver(entries => {
    for (const entry of entries) {
      const node = entry.target
      if (!entry.isIntersecting) queue.delete(node)
      else if (!node.dataset.ready) queue.add(node)
    }
    schedule()
  }, {rootMargin:'240px'})
  function thumbnails(container, records) {
    observer.disconnect()
    queue.clear()
    for (const element of container.querySelectorAll('canvas[data-key]')) {
      element.record = records.get(element.dataset.key)
      observer.observe(element)
    }
  }
  return {inflate, camera, assemble, draw, print, thumbnails}
})()
