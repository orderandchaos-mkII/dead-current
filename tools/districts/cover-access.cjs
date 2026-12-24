// Usage: node tools/districts/cover-access.cjs build [previous/districts]
// The current plan supplies the sample locations for both runs. Only use
// archived exports with the same street layout and coordinate frame.
'use strict'
const fs=require('node:fs')
const path=require('node:path')
const {execFileSync}=require('node:child_process')
const build=path.resolve(process.argv[2]||'build')
const current=path.join(build,'districts')
const previous=process.argv[3]&&path.resolve(process.argv[3])
const program=path.join(build,'district-cover-access'+(process.platform==='win32'?'.exe':''))
const stations=[]

function inside(x,z,polygon){
  let result=false
  for(let i=0,j=polygon.length-1;i<polygon.length;j=i++){
    const [a,b]=polygon[i],[u,v]=polygon[j]
    if((b>z)!==(v>z)&&x<(u-a)*(z-b)/(v-b)+a)result=!result
  }
  return result
}
function sample(area,map){
  const points=g=>g.points.map(p=>[p.x,p.z])
  const water=map.ground.filter(g=>g.groundType.includes('water')).map(points)
  const wet=(x,z)=>water.some(poly=>inside(x,z,poly))
  function add(kind,x,z,tx,tz){
    stations.push({area,district:map.name,kind,x,z,tx,tz})
  }
  // Probe the middle and each traffic lane every two metres. Count a
  // raised causeway with water off both kerbs as a crossing.
  for(const g of map.ground.filter(g=>['road_tarmac','alley_lane'].includes(g.groundType))){
    const pts=points(g)
    for(let i=1;i<pts.length;i++){
      const [x,z]=pts[i-1],[u,v]=pts[i],length=Math.hypot(u-x,v-z)
      if(length<14&&pts.length<4)continue
      const a=(u-x)/length,b=(v-z)/length
      for(let d=1;d<length;d+=2){
        const cx=x+a*d,cz=z+b*d
        const crossing=wet(cx,cz)||(wet(cx-5*b,cz+5*a)&&wet(cx+5*b,cz-5*a))
        const kind=crossing?'crossings':g.groundType==='road_tarmac'?'roads':'lanes'
        for(const lateral of [0,.32*g.width,-.32*g.width])
          add(kind,cx-b*lateral,cz+a*lateral,a,b)
      }
    }
  }
  // Yards are not directional. Take both axes of a 3 m grid and discard
  // interiors, water, tiny pads and repetitions where ground layers overlap.
  const seen=new Set()
  for(const g of map.ground){
    if(!g.closed||g.noAutoWfc||!/dock_apron|concrete_yard|carpark|plaza|cobble|gravel/.test(g.groundType))continue
    const polygon=points(g),xs=polygon.map(p=>p[0]),zs=polygon.map(p=>p[1])
    const left=Math.min(...xs),right=Math.max(...xs),top=Math.min(...zs),bottom=Math.max(...zs)
    if((right-left)*(bottom-top)<170)continue
    const kind=/cobble|plaza/.test(g.groundType)?'plazas':'yards'
    for(let x=Math.ceil((left+1)/3)*3;x<right-.5;x+=3){
      for(let z=Math.ceil((top+1)/3)*3;z<bottom-.5;z+=3){
        const key=x+','+z
        if(seen.has(key)||!inside(x,z,polygon)||wet(x,z)||map.lots.some(b=>inside(x,z,b.plan)))continue
        seen.add(key)
        add(kind,x,z,0,1)
        add(kind,x,z,1,0)
      }
    }
  }
}

for(const [i,key] of ['Y','B','M'].entries()){
  sample(i,JSON.parse(fs.readFileSync(path.join(current,key+'.json'),'utf8')))
}
const input=stations.map(({area,x,z,tx,tz},i)=>[i,area,x,z,tx,tz].join(' ')).join('\n')+'\n'
function probe(dir){
  const lines=execFileSync(program,[dir],{input,encoding:'utf8',maxBuffer:16*1024*1024})
  const data=new Map()
  for(const row of lines.trim().split('\n')){
    const [index,a,b,c,d]=row.split(' ').map(Number)
    if(![a,b,c,d].every(Number.isFinite)||!stations[index])throw Error('Invalid sample '+row)
    data.set(index,{crouched:[a,c],prone:[b,d]})
  }
  return data
}
const releases=previous?[probe(previous),probe(current)]:[probe(current)]
const matched=stations.map((_,i)=>i).filter(i=>releases.every(r=>r.has(i)))
console.log('Walkable station axes',releases.map(r=>r.size).join(' → '),' / shared',matched.length)
for(const district of [...new Set(stations.map(s=>s.district)),null]){
  const rows=[]
  for(const kind of ['crossings','roads','lanes','yards','plazas']){
    const selected=matched.filter(i=>stations[i].kind===kind&&(!district||stations[i].district===district))
    if(!selected.length)continue
    const trials=2*selected.length
    const rate=(stance,limit)=>releases.map(edition=>{
      let hits=0
      for(const i of selected)for(const d of edition.get(i)[stance])if(d>=0&&d<=limit)hits++
      return (100*hits/trials).toFixed(1)+'%'
    }).join(' → ')
    rows.push({kind,trials,'crouched 4 m':rate('crouched',4),'crouched 6.4 m':rate('crouched',6.4),
               'prone 6.4 m':rate('prone',6.4)})
  }
  if(!rows.length)throw Error('No common walkable positions for '+district)
  console.log(district||'All districts')
  console.table(rows)
}
