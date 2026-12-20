// Compile the survey and the building plans for the native game, web preview and atlas.
// Coordinates are metres. Never read or replace the original two raid files.
'use strict'
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {compact}=require('./compact.cjs')
const {mesh,convert}=require('./mesh.cjs')
const {land}=require('./land.cjs')
const {buildings}=require('./buildings.cjs')
const {streets}=require('./streets.cjs')
const {encounters}=require('./encounters.cjs')
const {plots}=require('./plots.cjs')
const {plan}=require('./plan.cjs')
const {boots}=require('./catalogue.cjs')
const catalogue=require('../../art/containers/catalogue.json')
const names=Object.fromEntries(catalogue.map(c=>[c.pool,c.name]))
const round=x=>Math.round(x*1e4)/1e4
const quote=s=>JSON.stringify(s.replace(/’/g,"'").replace(/–/g,'-'))
const world=(f,u,v)=>{const [x,,z]=f.pt(u,0,v);return convert(x,z)}
function layout(key){
  const {b,d,g,pins,bounds,point}=compact(key)
  const rows=Object.fromEntries(('blocks trunks bushes cover aisles rooms doors spawns approaches homes nests rivals visits watches exits lamps sites pathSegments crossings crossingWidths crossingPosts cameras links prizes').split(' ').map(k=>[k,[]]))
  rows.sites.length=32
  const ctx={g,b,d,program:plan(key),pins,bounds,point,cars:[],installations:[],mesh:mesh(),rows,key,world,quote}
  function block(x,z,w,h,t,y=0,sheet=0){
    rows.blocks.push([...convert(x,z),h,w,t,y,sheet])
    if(!y&&ctx.shadow&&sheet!==-1)ctx.shadow(x,z,w,h)
  }
  function hull(f,x,z,w,h,t,y=0,sheet=0){
    // Sample the exact outline. Bounding a stack of rotated slabs fills
    // the space beyond the short ends and can seal the side of a doorway.
    const s=Math.abs(Math.sin(f.theta)),c=Math.abs(Math.cos(f.theta))
    if(s*c<.00001){
      const [a,,v]=f.pt(x,0,z)
      block(a,v,c*w+s*h,s*w+c*h,t,y,sheet)
      return
    }
    const swap=s*w+c*h>c*w+s*h
    const poly=[[-1,-1],[1,-1],[1,1],[-1,1]].map(([i,j])=>{
      const [a,,v]=f.pt(x+i*w/2,0,z+j*h/2)
      return swap?[v,a]:[a,v]
    })
    const cuts=poly.map(p=>p[0]).sort((a,b)=>a-b)
    const precision=Math.min(w,h)>2?.32:Math.min(.155,Math.max(.07,Math.min(w,h)*.72))
    for(let k=1;k<cuts.length;k++){
      const l=cuts[k-1],r=cuts[k],mid=(l+r)/2
      if(r-l<.003)continue
      const edges=[]
      for(let i=0;i<4;i++){
        const [a,b]=poly[i],[u,v]=poly[(i+1)%4]
        if((a<mid)===(u<mid))continue
        const slope=(v-b)/(u-a)
        edges.push({slope,at:p=>b+(p-a)*slope})
      }
      const [one,two]=edges
      const count=Math.max(1,Math.ceil((r-l)*Math.max(Math.abs(one.slope),Math.abs(two.slope))/precision))
      const step=(r-l)/count
      for(let i=0;i<count;i++){
        const a=l+(i+.5)*step,lo=one.at(a),hi=two.at(a),b=(lo+hi)*.5,d=Math.abs(hi-lo)
        if(swap)block(b,a,d,step+.006,t,y,sheet)
        else block(a,b,step+.006,d,t,y,sheet)
      }
    }
  }
  const lamp=(f,u,v,y,colour)=>rows.lamps.push([...world(f,u,v),y,colour])
  const put=(site,fixed)=>{
    if(fixed!=null){assert.ok(!rows.sites[fixed]);rows.sites[fixed]=site;return fixed}
    const next=rows.sites.findIndex((v,i)=>!v&&![0,30,31].includes(i))
    if(next===-1)return rows.sites.push(site)-1
    rows.sites[next]=site
    return next
  }
  function site(f,pt,xyz,pool,label,id){
    const [x,z]=world(f,...pt),[a,u]=world(f,xyz[0],xyz[1])
    const angle=Math.hypot(a-x,u-z)<.01?f.theta-Math.PI/2:Math.atan2(x-a,z-u)
    const axis=(Math.round(angle*2/Math.PI)+8)%4
    return put([x,z,quote(names[pool]||label),a,Math.round(xyz[2]*64)/64,u,axis,'Pool::'+pool],id)
  }
  // Candidate points are chosen on the same side of collision as gameplay.
  function clear(x,z,r=.46){
    if(x<bounds[0]+1||x>bounds[2]-1||z<bounds[1]+1||z>bounds[3]-1)return false
    const [a,b]=convert(x,z)
    for(const [u,v,w,h,,y] of rows.blocks)
      if(!y&&Math.abs(a-u)<w/2+r&&Math.abs(b-v)<h/2+r)return false
    return true
  }
  function near(x,z,r=.46,max=10){
    const step=max<=1.5?.038:.25
    for(let i=0;i<=max/step;i++){
      const m=i===0?1:Math.max(16,Math.ceil(i*4.4))
      for(let j=0;j<m;j++){
        const u=x+i*step*Math.cos(j*2*Math.PI/m),v=z+i*step*Math.sin(j*2*Math.PI/m)
        if(clear(u,v,r))return [u,v]
      }
    }
    throw Error('No free point near '+[x,z])
  }
  Object.assign(ctx,{block,hull,put,site,lamp,near,clear})
  ctx.pads=require('./services.cjs').sites(key)
  land(ctx)
  rows.routes=ctx.corridors.map(l=>[convert(l.a.x,l.a.y),convert(l.b.x,l.b.y)])
  buildings(ctx)
  // Export walkable work positions as well as both sides of each sill.
  // Group by the actual footprint so the route audit can detect escapes
  // that would require leaving the building and coming in another door.
  // Locate the audio source just in front of the live middle rack, in
  // native world coordinates. It must follow the shop if its plot moves.
  rows.receivers=[]
  for(const plot of ctx.plots)if(plot.crts){
    const live=plot.crts.filter(([id,,,,,,,,on])=>id>=27&&id<38&&on)
    assert.ok(live.length>=3,'Venn needs a bank of working sets')
    const [,x,y,z,nx,nz]=live[Math.floor(live.length/2)]
    rows.receivers.push([[x+.32*nx,z+.32*nz],[nx,nz],y])
  }
  let first=0
  rows.workplaces=[]
  rows.interiors=ctx.plots.map(h=>{
    const count=h.doors.length,work=h.work||[],angle=h.angle*Math.PI/180
    assert.ok(count>=2,h.id+' needs two exits')
    assert.ok(h.ceiling>2.9,h.id+' needs a ceiling above the door lintel')
    assert.ok(!h.cells||h.cells.length===work.length,h.id+' missing work position')
    const row=[first,count,rows.workplaces.length,work.length,convert(h.x,h.z),
      h.w*.5,h.d*.5,Math.sin(angle),Math.cos(angle),h.ceiling]
    first+=count
    rows.workplaces.push(...work)
    return row
  })
  assert.equal(first,rows.thresholds.length)
  streets(ctx)
  require('./rim.cjs').rim(ctx)
  rows.perimeter=ctx.boundary.map(([,x,z,u,v])=>[convert(x,z),convert(u,v)])
  encounters(ctx)
  require('./streetscape.cjs').streetscape(ctx)
  plots(ctx)
  require('./services.cjs').reserve(ctx)
  require('./addresses.cjs').schedule(ctx)
  assert.equal(ctx.stops.length,2,'Keep one return pair per district')
  assert.equal(ctx.stops[0].sign,-ctx.stops[1].sign)
  assert.deepEqual(ctx.missed,[],'Unplaced street stock')
  require('./services.cjs').services(ctx)
  require('./aprons.cjs').aprons(ctx)
  require('./lines.cjs').circuit(ctx)
  require('./gutter.cjs').gutter(ctx)
  require('./waterfront.cjs').waterfront(ctx)
  require('./skyline.cjs').skyline(ctx)
  require('./transmission.cjs').transmission(ctx)
  require('./telegraph.cjs').telegraph(ctx)
  require('./growth.cjs').growth(ctx)
  require('./urban-growth.cjs').urban(ctx)
  rows.sources=require('./acoustics.cjs').acoustics(ctx).map(([x,y,z,kind,seed])=>[convert(x,z),y,kind,seed])
  require('./switchboard.cjs').complete(ctx)
  boots(ctx)
  // The Porter carries a compact signed index in its emergence pose.
  // Keep those bag sites in the original prefix, separate from the
  // 16-bit store register used by pickups, containers and remains.
  ctx.stockStart=rows.sites.length
  require('./stores.cjs').stockRooms(ctx)
  // The drawing uses a circular pack. The native player carries a square
  // clearance. Back off at oblique surfaces without moving any finds.
  for(const row of rows.sites){
    const [x,z,,u,,v]=row
    if((x===u&&z===v)||ctx.clear(500-z,275+x,.39))continue
    const [a,b]=ctx.near(500-z,275+x,.37,1.12)
    const [i,j]=convert(a,b)
    assert.ok((i-u)*(x-u)+(j-v)*(z-v)>.08,'Wrong side of counter')
    row[0]=i;row[1]=j
  }
  for(const [k,n] of Object.entries({rooms:7,doors:14,cameras:12,prizes:7,crossings:6,spawns:6,approaches:6,exits:4,nests:12,visits:12,rivals:4,homes:16,watches:16}))
    assert.equal(rows[k].filter(Boolean).length,n,k)
  assert.ok(rows.sites.length<=1280,'Increase the full district site budget')
  for(const site of rows.sites.slice(128))assert.ok(!['Pool::Duffel','Pool::Field','Pool::Suitcase'].includes(site[7]))
  for(let i=0;i<rows.sites.length;i++)assert.ok(rows.sites[i],'Missing site '+i)
  require('./views.cjs').survey(ctx)
  console.log(key,Object.fromEntries(Object.entries(rows).map(([k,a])=>[k,a.length])))
  return ctx
}
function cpp(row){
  if(Array.isArray(row))return '{'+row.map(cpp).join(',')+'}'
  if(typeof row==='string'||typeof row==='boolean')return String(row)
  assert.ok(Number.isFinite(row))
  const n=round(row)
  return Number.isInteger(n)?String(n):String(n)+'f'
}
function exportLayout(ctx,filename){
  ctx.mesh.write(filename,ctx.surface)
  const {key,plots,rows,bounds,mesh}=ctx
  const ids=plots.map(r=>r.id)
  assert.equal(ids.length,new Set(ids).size)
  assert.deepEqual(ids.sort(),ctx.b.plan.houses.map(h=>h.id).sort())
  const {spawns,approaches,exits,sites,doors,rooms,nests,rivals,visits,watches,crossings,phones,breakers,lifts,views}=rows
  const groups=mesh.groups
  const sha256=require('node:crypto').createHash('sha256').update(fs.readFileSync(filename)).digest('hex')
  // The private geometry index sits beside layout.cpp. Only public positions
  // and access classes are distilled from it for the site.
  fs.writeFileSync(path.join(path.dirname(filename),key+'.json'),JSON.stringify({
    key,sha256,bounds,plots,frontages:ctx.frontages,groups,spawns,approaches,exits,sites,doors,rooms,nests,rivals,visits,watches,crossings,phones,breakers,lifts,views
  },(k,v)=>typeof v==='number'?round(v):v)+'\n')
  const lines=['static Layout make'+ctx.key+'(){','    Layout m;']
  for(const [k,values] of Object.entries(ctx.rows)){
    const array=k.startsWith('crossing')
    if(!values.length)continue
    const val=values.map(cpp).join(',\n')
    lines.push('    m.'+k+' = '+(array?'{':'')+'{\n'+val+'\n};'.replace('};',array?'}};':'};'))
  }
  lines.push('    return m;','}')
  const heights=[]
  for(let i=0;i<ctx.heights.length;i+=160)heights.push(ctx.heights.subarray(i,i+160).join(','))
  return {source:lines.join('\n'),terrain:'{\n'+heights.join(',\n')+'\n}'}
}
function bake(dir){
  fs.mkdirSync(dir,{recursive:true})
  const K=exportLayout(layout('K'),path.join(dir,'kestrel.bin.gz'))
  const S=exportLayout(layout('S'),path.join(dir,'silt.bin.gz'))
  // Export Kestrel II directly from the Native Rust World Studio binary!
  const k2Inc=path.join(dir,'kestrel2_layout.inc')
  const k2Gz=path.join(dir,'kestrel2.bin.gz')
  const studioBin=path.join(__dirname,'..','studio-rs','target','release','dead-current-studio')
  if(fs.existsSync(studioBin)){
    const {execFileSync}=require('node:child_process')
    execFileSync(studioBin,['--export-game',dir],{stdio:'inherit'})
    const rawBin=path.join(dir,'kestrel2.bin')
    if(fs.existsSync(rawBin)){
      fs.writeFileSync(k2Gz,require('node:zlib').gzipSync(fs.readFileSync(rawBin),{level:3}))
      fs.unlinkSync(rawBin)
    }
  }
  const hasK2=fs.existsSync(k2Inc)&&fs.existsSync(k2Gz)
  assert.ok(hasK2,'Missing Kestrel II export ('+k2Inc+' / '+k2Gz+') — run dead-current-studio --export-game')
  const content=['#include "game.hpp"','namespace dc::terrain {',
    'int16_t samples[3][side*side]={',
    K.terrain+',',
    S.terrain+',',
    '#define DC_K2_EMIT_HEIGHTS',
    '#include "kestrel2_layout.inc"',
    '#undef DC_K2_EMIT_HEIGHTS',
    '};','}',
    'namespace dc::trial {',
    K.source,
    S.source,
    '#define DC_K2_EMIT_LAYOUT',
    '#include "kestrel2_layout.inc"',
    '#undef DC_K2_EMIT_LAYOUT',
    'Layout &mutableLayout(int area){static Layout k=makeK(),s=makeS(),k2=makeK2();return area==2?k2:area==1?s:k;}',
    'const Layout &layout(int area){return mutableLayout(area);}',
    '}']
  fs.writeFileSync(path.join(dir,'layout.cpp'),content.join('\n')+'\n')
}
if(require.main===module)bake(process.argv[2]||'build/districts')
module.exports={layout,bake}
