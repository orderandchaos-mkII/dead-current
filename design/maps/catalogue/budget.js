'use strict'
// Keep each dated replay independent of the geometry counts refreshed by the catalogue generator.
const Budget = (() => {
  const cap = Math.floor((2**24-1)/3)
  const samples = {
    highcross: {build:4414786, image:'H-avenue'},
    blackpine: {build:4221305, image:'P-works'}
  }
  const number = n => n.toLocaleString('en-GB')
  function gauge(used, max) {
    return '<div class="gauge '+(used/max>.9?'hot':'')+'"><i style="width:'+Math.min(100,100*used/max)+'%"></i></div>'
  }
  function table(headers, rows) {
    return '<div class="table-wrap"><table><thead><tr>'+headers.map(s=>'<th>'+s+'</th>').join('')+
      '</tr></thead><tbody>'+rows.map(r=>'<tr>'+r.map(n=>'<td>'+n+'</td>').join('')+'</tr>').join('')+
      '</tbody></table></div>'
  }

  function presets(targets) {
    const {rows}=DCHandheld
    const frames=rows.reduce((total,r)=>total+Number(r.frames),0)
    const districts=[...new Set(rows.map(r=>r.district))]
    return '<article class="handheld"><div class="eyebrow">30 Dec 2026 · '+rows[0].gpu+'</div>'+
      '<h2>Six presets at 1280&nbsp;×&nbsp;800</h2>'+
      '<p>Each district repeats the same raid in both preset orders. The 40 FPS target allows <b>25 ms</b> per frame. These '+number(frames)+' gameplay frames measure this Mac. Steam Deck hardware still needs a separate run.</p>'+
      (targets.some(d=>d.triangles!==samples[d.id].build)?'<p>The geometry has changed since the preset trials.</p>':'')+
      '<div class="budget-pair">'+districts.map(name=>'<section><h3>'+name+'</h3>'+
        table(['Preset','Scene','P95','Over 25 ms','Tracked'],rows.filter(r=>r.district===name).map(r=>[
          r.profile,r.scene.replace('x',' × '),Number(r.p95_ms).toFixed(2)+' ms',
          number(+r.over_25ms)+' / '+number(+r.frames),Number(r.payload_MiB).toFixed(1)+' MiB'
        ]))+'</section>').join('')+'</div>'+
      '<p>95% of frames finished within the P95 time across both passes. Tracked memory includes the loaded buffers and textures. The scene scales independently of the HUD.</p>'+
      '<div class="pair"><a class="text-btn" href="graphics-presets.csv" download>Preset results CSV ↓</a><a class="text-btn" href="BUDGET.md#handheld-resolution">Per-pass timings ↗</a></div></article>'
  }

  function view(maps, records) {
    const targets = maps.filter(d=>samples[d.id])
    const cards = targets.map(d => {
      const s = samples[d.id], mesh = Math.min(96,d.triangles*48/1048576)
      const shared = (d.sharedTriangles*72+d.placementsShared*32)/1048576
      const expensive = new Map()
      for (const [key,,,,,,,,layer] of d.placements) {
        if (layer !== 4) expensive.set(key, (expensive.get(key)||0)+1)
      }
      const costs = Array.from(expensive, ([key,n])=>[records.get(key),n,records.get(key).triangles*n])
        .sort((a,b)=>b[2]-a[2]).slice(0,5)
      return '<article><img alt="" src="../archive/briefing-thumbnails/'+s.image+'.webp">'+
        '<div class="eyebrow">District mesh · '+number(d.batches)+' batches</div><h2>'+d.title+'</h2>'+
        '<div class="pair"><strong>'+number(d.triangles)+' triangles</strong><b>'+(100*d.triangles/cap).toFixed(1)+'% of limit</b></div>'+
        gauge(d.triangles,cap)+'<p>'+number(cap-d.triangles)+' V16 triangles left. The static page cache uses '+mesh.toFixed(1)+' MiB.</p>'+
        '<p>'+number(d.placementsShared)+' placements share '+d.sharedModels+' meshes. Their vertices and transforms use '+shared.toFixed(1)+' MiB.</p>'+
        '<h3>Largest repeated props</h3>'+table(['Model','Copies','Source tris'],costs.map(([r,n,tri])=>[
          '<button class="text-btn" data-open="'+r.key+'">'+r.title+'</button>',number(n),number(tri)]))+
        '<p>Studio triangles before packing. Runtime pickups and generated architecture are excluded.</p></article>'
    })
    const times = DCTimings.map(r=>[r.district, r.profile+' · '+r.resolution.replace('x',' × '),number(+r.frames),
      ...[r.p50_ms,r.p95_ms,r.p99_ms,r.max_ms].map(ms=>ms+' ms'),(r.payload/1048576).toFixed(1)+' MiB'])
    const high = DCTimings.filter(r=>r.web)
    return '<div class="budget">'+presets(targets)+'<div class="budget-top">'+cards.join('')+'</div>'+
      '<article><div class="eyebrow">26 Dec 2026 · M2 Max · instancing and visibility</div><h3>Earlier frame times and graphics allocations</h3>'+
      '<p>This baseline predates the street lighting, tree and militia placement changes.</p>'+
      table(['District','Profile','Frames','Median','P95','P99','Worst','Payload'],times)+
      '<p>The 60 Hz target allows <b>16.67 ms</b> per frame. Each native replay rendered every simulation tick, including combat, sound, HUD and a GPU finish. The table excludes warm-up, display sync, menus and network latency. These results describe this machine.</p>'+
      '<p>Graphics payload includes live buffers and texture levels after opening the map. Driver padding, the default framebuffer and transient allocations add to that total. The target is <b>512 MiB</b>.</p>'+
      table(['District','Profile','Prior P95','P95 draws','P95 triangles','Page misses'],DCTimings.map(r=>[r.district,r.profile,r.prior_p95+' ms',r.p95_draws,number(+r.p95_triangles),r.page_faults]))+
      '<p>Page misses count synchronous requests during replay after loading. More small draws can lower the triangle count while raising CPU time.</p>'+
      '<div class="pair"><a class="text-btn" href="visibility.csv" download>Native results CSV ↓</a><a class="text-btn" href="graphics-allocations.csv" download>Graphics allocations CSV ↓</a><a class="text-btn" href="BUDGET.md">Measurement notes ↗</a></div>'+
      '<h3>Militia arrival at ten seconds</h3>'+
      table(['District','Native original','Staggered','Current','Chrome original','Staggered','Current'],
        high.map(r=>[r.district,...[r.original,r.staggered,r.opening_peak_ms,r.web.original,r.web.staggered,r.web.opening_peak_ms].map(ms=>ms+' ms')]))+
      '<p>Worst frame from 9.5 to 11.25 seconds. The native column measures work through GPU completion. Chrome measures intervals between frames. This test checked one garrison member and one circuit guard per tick from ten seconds onward.</p>'+
      '<h3>Browser pacing</h3>'+table(['District','Average','P95 frame interval','P95 main thread + mix','Wasm heap'],
      high.map(({district,web})=>[district,web.average_hz+' Hz',web.p95_interval_ms+' ms',web.p95_step_mix_ms+' ms',web.heap_MiB+' MiB']))+
      '<p>Twelve-second Chrome runs at High, 1600 × 900, using Metal. The Wasm heap is separate from graphics memory.</p>'+
      '<div class="pair"><a class="text-btn" href="webgl-visibility.csv" download>Browser results CSV ↓</a><a class="text-btn" href="frame-times.csv" download>Native arrival study CSV ↓</a><a class="text-btn" href="browser-times.csv" download>Chrome arrival study CSV ↓</a></div></article>'+
      '<div class="budget-pair"><article><div class="eyebrow">Geometry</div><h3>Budget the whole district</h3>'+
      '<p>V16 uses 16 bytes per vertex and 48 bytes per unindexed triangle. The exporter rejects a cursor at 2²⁴, allowing <b>'+number(cap)+' triangles</b> including the sky triangle. Buildings, terrain, fences, props and detail share this total.</p>'+
      '<p>The exporter groups matching furniture and vehicles after paint and material checks. Each shared mesh lives outside the V16 limit. Its visible copies still cost triangles to draw.</p></article>'+
      '<article><div class="eyebrow">Print room</div><h3>256 of 256 wall layers occupied</h3>'+gauge(256,256)+
      '<p>20 shared layers, 145 Highcross plates and 91 Blackpine plates. At 384² RGB8 with mips this is about <b>144 MiB</b> on every map. Reuse existing plates or pack several signs into one sheet.</p>'+
      '<p>The browser game download includes both districts and totals '+(DCHandheld.download/1e6).toFixed(1)+' MB. Only the current district uploads its geometry.</p></article></div></div>'
  }
  return {cap, view}
})()
