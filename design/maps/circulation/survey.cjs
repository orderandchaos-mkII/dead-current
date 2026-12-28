// Compare the playable stair cores to their original positions and verify both guides.
// Run "node survey.cjs" to check the plate, or add --update to refresh its survey.
'use strict'
const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')
const root = path.resolve(__dirname, '../../..')
const read = file => fs.readFileSync(path.join(root, file), 'utf8')
const near = (a, b, tolerance = .002) => assert.ok(Math.abs(a-b) < tolerance, a+' != '+b)
const round = n => Math.round(n*100)/100
const degrees = n => Math.atan(n)*180/Math.PI
const file = path.join(__dirname,'index.html')
const html = fs.readFileSync(file, 'utf8')
const tag = /(<script id="survey" type="application\/json">)([\s\S]*?)(<\/script>)/
const baseline = JSON.parse(html.match(tag)[2])
const book = require('./floors.cjs').current()
const stairs = read('tools/studio-rs/src/stairs.rs')
const physics = read('src/stairs.cpp').replace(/\s/g, '')
// The pink drawings use the earlier one-bay model retained by the towers.
for (const line of ['START: f32 = -1.18','TURN: f32 = 0.30','END: f32 = 1.18',
                    'HALF: f32 = 1.08','(storey / 0.43).ceil()', '.clamp(7, 11)', '[1.03, rise']) {
  assert.ok(stairs.includes(line), 'Review geometry '+line)
}
for (const part of ['turn+radius-.04f','radius+.065f','back-radius','width-radius','bits,h,.36f']) {
  assert.ok(physics.includes(part), 'Review actor '+part)
}
assert.match(read('src/trial-data.hpp'),/level\?storey\*level:\.06f/)
const records = {}
for (const [letter, district] of [['H','highcross'],['P','blackpine']]) {
  const raw = read('docs/atlas/data-'+letter+'.js')
  const atlas = JSON.parse(raw.slice(raw.indexOf('{')))
  const pins = new Map(atlas.markers.map(m => [m.id,m]))
  const homes = atlas.footprints.filter(b => b.access==='interior' && b.floors>1)
  const cores = atlas.markers.filter(m => m.layer==='stair'&&!m.tower)
  assert.equal(homes.length, cores.length)
  const camera = new Map(read('design/maps/'+district+'/floors.txt').trim().split(/\r?\n/).map(s => {
    const parts = s.split(/\s+/)
    return [parts[0].toUpperCase(),Number(parts.at(-1))]
  }))
  const layout = 'build/raids/districts/'+district+'_layout.inc'
  // The authored camera deck readings quantise to the same nominal 100 mm storeys.
  // A district build, when present, lets us verify all those heights independently.
  let live
  if (fs.existsSync(path.join(root,layout))) {
    live = read(layout).split('m.stairs = {')[1].split('};')[0].trim().split('\n')
      .map(s=>s.match(/-?\d+(?:\.\d+)?(?:e-?\d+)?/gi).map(Number))
    assert.equal(live.length,cores.length)
  }
  let links=0, corners=0, supplies=0
  const slopes=[]
  for (const [i,core] of cores.entries()) {
    const destinations = core.supplies.map(id=>pins.get(id))
    const b = homes.find(f=>f.id===destinations[0].inside)
    assert.ok(b && destinations.every(p=>p.inside===b.id && p.level>0 && p.stair===core.id))
    assert.equal(core.levels,b.floors)
    assert.equal(b.solids.length,1)
    const a=b.angle*Math.PI/180, c=Math.cos(a), s=Math.sin(a)
    const local=(x,z)=>[round((x-b.x)*c+(z-b.z)*s),round((z-b.z)*c-(x-b.x)*s)]
    const address=letter+b.address
    const previous=baseline[address]
    const building=book[address]
    assert.equal(building.route.form,core.form,address)
    assert.equal(building.levels.length,b.floors,address)
    assert.equal(building.levels.slice(1).reduce((n,l)=>n+l.stock.length,0),destinations.length,address)
    assert.equal(building.route.arrivals.length,core.arrivals.length,address)
    const [x,y]=previous.old
    const [u,v]=local(core.x,core.z)
    near(u,building.spec[3],.012)
    near(v,building.spec[4],.012)
    const checkPoint=([x,z],[a,c])=>{
      const [u,v]=local(x,z)
      near(a-b.w/2,u,.014)
      near(c-b.d/2,v,.014)
    }
    checkPoint(core.foot,building.route.departure)
    core.arrivals.forEach((point,i)=>checkPoint(point,building.route.arrivals[i]))
    const axis=local(core.axis[0]+b.x,core.axis[1]+b.z)
    near(Math.hypot(...axis),1)
    const h=Math.round((camera.get(b.address+'-1')+.06)*10)/10
    if (live) {
      const row=live[i]
      ;[core.x,core.z,...core.axis].forEach((v,j)=>near(v,row[j]))
      near(h,row[5])
      assert.equal(b.floors,row[6])
    }
    if (b.w/2-Math.abs(x)===1.5 && b.d/2-Math.abs(y)===1.5) corners++
    for (let f=1;f<b.floors;f++) {
      near(camera.get(b.address+'-'+f),f*h-.06,.04)
      slopes.push(degrees((h-(f===1?.06:0))/2.96))
      links++
    }
    supplies+=destinations.length
    assert.ok(!records[address])
    records[address]={
      name:b.use, floors:b.rooms, h, size:[b.w,b.d], old:previous.old,
      doors:b.doors.map(([px,pz,,,w])=>[...local(px,pz),round(w)]),
      pins:destinations.length, jobs:destinations.filter(p=>p.layer==='job').map(p=>p.code)
    }
  }
  console.log({district,cores:cores.length,oldCorners:corners,links,supplies,oldOver50:slopes.filter(x=>x>50).length,
    oldMin:round(Math.min(...slopes)),oldMax:round(Math.max(...slopes)),live:!!live})
}
const data = Object.entries(records).map(([k,r])=>JSON.stringify(k)+':'+JSON.stringify(r)).join(',\n')
const output = html.replace(tag, (_,start,old,end)=>start+'\n{\n'+data+'\n}\n'+end)
assert.deepEqual(Object.keys(records).sort(),Object.keys(book).sort())
if (process.argv.includes('--update')) fs.writeFileSync(file,output)
else assert.ok(output===html, 'Stale survey. Review and run node survey.cjs --update.')

// Optional drawing checks use the same Playwright installation as the atlas.
async function checkBrowser() {
  const {chromium} = require(path.join(root,'tools/site/node_modules/playwright'))
  const browser = await chromium.launch({headless:true})
  const errors=[]
  try {
    const page = await browser.newPage({offline:true})
    page.on('pageerror', e=>errors.push(e.message))
    await page.goto(require('node:url').pathToFileURL(file).href)
    const result=await page.evaluate(async()=>{
      const expect=(ok,id,what)=>{if (!ok) throw Error(id+' · '+what)}
      const labels=[...document.querySelectorAll('[id]')].map(n=>n.id)
      expect(new Set(labels).size===labels.length,'study','duplicate ID')
      expect($('shaft').querySelector('svg'),'lifts','shaft section')
      let changes=0, comparisons=0
      for (const id of ids) {
        const b=survey[id]
        const [u,v]=b.doors.at(-1)
        const across=Math.abs(u)>b.size[0]/2-.4
        expect(b.doors.some(([px,py])=>across ? px*u<0 && Math.abs(py-v)<.02 :
                                                   py*v<0 && Math.abs(px-u)<.02),id,'opposite door')
        for(let j=0;j<b.floors.length-1;j++) {
          const a=model(id,j)
          const {r,n,k,h,g,x,y,q,D,W}=a
          expect(Math.abs(r*n*k-h)<.00001,id,'height')
          expect(Math.abs(kinds[a.kind][0]-g)<.001,id,'going')
          const lane=a.w+.20
          const long=['line','single'].includes(a.shape)
          const W0=long?lane:a.shape==='angle'||a.shape==='wrap'?2*a.land+a.run:
            a.shape==='branch'?3*lane+.20:2*lane+(a.shape==='well'?1.50:.10)
          const D0=long?k*a.run+(k+1)*a.land:a.run+2*a.land
          expect(Math.abs(W0-W)<.01&&Math.abs(D0-D)<.01,id,'envelope of flights and landings')
          expect((k>1?n<=12:n<=16) && r>=.15 && r<=kinds[a.kind][1]+.00001,id,'risers')
          expect(2*r+g>=.55 && 2*r+g<=.70,id,'going')
          expect(b.floors.length<3 || ['return','branch','well'].includes(a.shape),id,'stacking')
          const dx=(q%2?D:W)/2, dy=(q%2?W:D)/2
          expect(b.size[0]/2-Math.abs(x)-dx>=.3 && b.size[1]/2-Math.abs(y)-dy>=.3,id,'boundary')
          expect(Math.abs(W-floors[id].bounds[0])<.003&&Math.abs(D-floors[id].bounds[1])<.003,id,'outline')
          expect(Math.abs(a.land-floors[id].route.landing)<.002,id,'landing')
          for (const [xx,yy,w] of b.doors) {
            const gap=Math.hypot(Math.max(0,Math.abs(xx-x)-dx), Math.max(0,Math.abs(yy-y)-dy))
            expect(gap>0,id,'door')
          }
          draw(id,j)
          for(const [k,ix] of [['floorA',j],['floorB',j+1]]) {
            expect($(k).querySelectorAll('circle').length===floors[id].levels[ix].stock.length*4,id,'loot pins')
          }
          if(!j){
            await $('photo').decode()
            expect($('photo').naturalWidth>=960,id,'game photograph')
            expect($('photo').naturalWidth*9===$('photo').naturalHeight*16,id,'aspect ratio')
            expect($('shaftLabel').textContent.includes('out of service')===!!floors[id].route.lift,id,'lift description')
          }
          for (const mode of ['foot','lobby','down']) {
            $('view').value=mode
            drawEyes(a)
            expect(!/NaN|undefined|Infinity/.test($('panel-stairs').innerHTML),id,'drawing')
            comparisons++
          }
          changes++
        }
      }
      for (const key of ['car','ramp','escalator']) {
        for (const choice of $(key).options) {
          $(key).value=choice.value
          $(key).dispatchEvent(new Event('change'))
          expect(!/NaN|undefined|Infinity/.test($(key).closest('section').innerHTML),key,'drawing')
        }
      }
      return {changes,comparisons}
    })
    assert.equal(result.changes,Object.values(records).reduce((n,b)=>n+b.floors.length-1,0))
    for(const [button,element] of [['floorA','svg'],['photoLink','img']]) {
      await page.locator('#'+button).click()
      assert.ok(await page.locator('dialog[open] #wider '+element).isVisible())
      await page.keyboard.press('Escape')
    }
    for(const width of [320,390,768,1360]) {
      await page.setViewportSize({width,height:850})
      for(const slug of ['HB01','lifts','travel','notes']) {
        await page.goto(require('node:url').pathToFileURL(file).href+'#'+slug)
        await page.locator('#panel-'+(slug==='HB01'?'stairs':slug)+' h1').waitFor({timeout:2500})
        assert.ok(await page.evaluate(()=>document.body.scrollWidth<=innerWidth+1),slug+' at '+width)
      }
    }
    assert.deepEqual(errors,[])
    console.log('Furnished plans and drawings checked offline',result)
  } finally {
    await browser.close()
  }
}
if (process.argv.includes('--browser')) checkBrowser().catch(err=>{console.error(err); process.exitCode=1})
