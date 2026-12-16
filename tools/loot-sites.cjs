// Physical pick-ups. These are simulation sites, independent of the static
// district triangles. New spots append after the sealed caches so saves,
// contracts and level dressing always refer to the same original sites.
'use strict'
const departments={
  Clinic:['Medical trolley','First aid trolley','Medic locker'],
  Works:['Machinist bench','Foundry rack','Farm bench','Pump bench','Motor rack','Farm rack',
         'Repair bench','Joinery bench','Mill rack','Freight rack','Cellar hatch'],
  Signal:['Electrical bench','Relay shelf','Operator seat','Dispatch bench','Ticket office','Gate controls'],
  Rations:['Pantry shelf','Shop shelf','Stock shelf','Kiosk shelf','Grain rack','Ferry shelf'],
  Watch:['Changing bench','Shift locker','Staff locker','Cabin locker'],
  Effects:['Lost property','Shift bench','Staff seat','Usher seat','Waiting bench','Left luggage',
           'Family shelf','Coat pocket','Cardigan pocket'],
  Votive:['Votive shelf']
}
// Per-district choices in order of room pairs, shipping yards and supply
// points. The first 32 positions are shared by contract and routing data.
const catalogue=require('../art/containers/catalogue.json')
const containers=Object.fromEntries(catalogue.map(({pool,name,size:[w,h,d]})=>[pool,[name,w/2,d/2,h]]))
containers.Body=['Body',.33,.85,.29]
const kestrelStock=[
  'Freight','Duffel', 'WeaponCrate','Recorder', 'Pod','Duffel','WeaponCrate','Medic',
  'Produce','Reliquary','Cash','Suitcase','Drum','Tackle',
  'Utility','Cooler','Suitcase','WeaponCase','Utility','Locker','Freight',
  'Service','Medic','Files','WeaponCase','Tackle','Drum','Utility',
  'Field','Body','Vault','Vault','Service','Service'
]
const marshStock=[
  'Reliquary','Duffel', 'WeaponCrate','Recorder','Pod','Produce','WeaponCrate','Medic',
  'Suitcase','Duffel','Service','Files','Freight','Tackle',
  'Cooler','Utility','Cash','WeaponCase','Produce','Drum','Suitcase',
  'Utility','Locker','Service','WeaponCase','Cooler','Drum','Utility',
  'Field','Body','Vault','Vault','Service'
]
function plan(world,silt){
  const stock=silt?marshStock:kestrelStock
  const sites=world.caches.map((p,i)=>{
    if(p.kind==='Dead drop')return {...p}
    if(!p.fixture){
      const pool=stock[i]
      if(!containers[pool])throw Error('Choose a container for '+p.kind)
      const room=world.rooms.find(r=>world.inside(p,r))
      const sy=room ? .028 : (!silt&&world.inside(p,world.kioskArea) ? .004 : 0)
      return {...p,kind:containers[pool][0],pool,sx:p.x,sz:p.z,sy,axis:room&&p.z>room.z?2:0}
    }
    if(i<stock.length)throw Error('Container conflicts with '+p.kind)
    const pool=Object.keys(departments).find(k=>departments[k].includes(p.kind))
    if(!pool)throw Error('Choose a stock table for '+p.kind)
    return {...p,pool}
  })
  // Hand-placed standing point and stop on the actual shelf. Axis points
  // out from a fixture. Floor spills can be reached from any direction.
  const ledge=(pool,kind,sx,sy,sz,axis,x,z)=>sites.push({kind,pool,sx,sy,sz,axis,x,z})
  const floor=(pool,kind,x,z,y=0)=>ledge(pool,kind,x,y,z,0,x,z)
  if(!silt){
    ledge('Rations','Relay shelf',8.155,.768,45.81,3,6.899,45.81)
    ledge('Effects','Shelter seat',-7.39,.523,35.68,1,-5.92,35.68)
    ledge('Signal','Foundry rack',12.13,1.698,-9.92,3,10.6765,-9.92)
    ledge('Watch','Freight rack',-50.52,.978,4.03,1,-49.0665,4.03)
    ledge('Works','Freight rack',-50.52,.258,18.73,1,-49.0665,18.73)
    ledge('Signal','Dispatch carton',-47.74,1.426,15.62,2,-47.59,14.22)
    ledge('Watch','Bunker desk',35.17,.808,-33.12,0,35.42,-32.04)
    ledge('Clinic','Medical trolley',45.94,.298,-20.04,2,45.94,-21.316)
    ledge('Works','Grain rack',-39.42,.978,-47.62,3,-40.8735,-47.62)
    ledge('Rations','Pantry shelf',-13.915,.768,-52.13,1,-12.659,-52.13)
    ledge('Effects','Cash desk',-.04,.808,-51.62,2,-.04,-52.85)
    ledge('Works','Kiosk shelf',20.12,1.254,-36.714,0,20.12,-35.458)
    floor('Rations','Vending spill',-9.86,44.17)
    floor('Watch','Road post',-5.8,27.11)
    floor('Works','Tractor wheel',-49.79,-34.15)
    floor('Clinic','Rear of van',-13.08,-47.55)
    floor('Works','Lorry tailgate',-28.15,25.15)
    floor('Effects','Petrol apron',11.64,-25.55,.004)
    floor('Votive','Barn offering',-44.32,-50.9,.028)
  }else{
    ledge('Votive','Chapel pew',-6.65,.5,45.18,2,-6.65,44.21)
    ledge('Effects','Chapel pew',-2.43,.5,50.79,2,-2.43,49.96)
    ledge('Votive','Altar',-4.07,1.039,41.65,0,-4.07,42.86)
    ledge('Signal','Motor rack',25.06,1.698,-16.09,3,23.6065,-16.09)
    ledge('Clinic','Medical trolley',23.43,.298,-3.36,2,23.43,-4.636)
    ledge('Rations','Farm rack',-31.95,.978,26.03,3,-33.4035,26.03)
    ledge('Watch','Cabin locker',31.74,1.348,13.11,1,33.0458,13.11)
    ledge('Clinic','First aid trolley',47.18,.298,21.86,2,47.18,20.584)
    ledge('Effects','Sofa cushion',-56.12,.516,-33.15,2,-56.12,-34.55)
    ledge('Rations','Pantry shelf',-43.795,1.278,-37.56,3,-45.051,-37.56)
    ledge('Signal','Mill rack',26.64,.978,-62.98,0,26.64,-61.5265)
    ledge('Effects','Ferry shelf',48.165,.768,48.36,3,46.909,48.36)
    floor('Works','Generator plinth',6.44,-5.22,.028)
    floor('Watch','Tractor wheel',-34.51,39.45)
    floor('Rations','Vending spill',46.26,10.84,.028)
    floor('Works','Lorry tailgate',14.1,-45.2)
    floor('Rations','Ferry vending spill',40.91,45.78,.028)
    floor('Clinic','Waiting room',41.95,56.92,.028)
    floor('Watch','Rear of freight',-20.33,20.29)
  }
  return sites
}

// Contact comes from the quantised mesh the renderer uses, including
// streets, props and room slabs. A missing deck is a bake error. A vertical
// ray from the roof would incorrectly put lower-shelf items on the top tier.
function contacts(packed){
  const grid=new Map(), key=(x,z)=>x+z*1024
  const p=new Int16Array(packed.buffer,packed.byteOffset,packed.length/2)
  for(let i=24;i<p.length;i+=24){
    const y=p[i+1]
    if(p[i+9]!==y||p[i+17]!==y||y>640||packed.readInt8(2*i+10)<110)continue
    const ax=p[i],az=p[i+2],bx=p[i+8],bz=p[i+10],cx=p[i+16],cz=p[i+18]
    const area=(bx-ax)*(cz-az)-(bz-az)*(cx-ax)
    if(!area)continue
    for(let z=Math.min(az,bz,cz)>>8;z<=(Math.max(az,bz,cz)>>8);z++)
      for(let x=Math.min(ax,bx,cx)>>8;x<=(Math.max(ax,bx,cx)>>8);x++){
        const k=key(x,z)
        if(!grid.has(k))grid.set(k,[])
        grid.get(k).push(i)
      }
  }
  return (x,z)=>{
    const hits=new Set()
    for(const i of grid.get(key(Math.floor(x),Math.floor(z)))||[]){
      const edge=(a,b)=>(p[b]-p[a])*(z*256-p[a+2])-(p[b+2]-p[a+2])*(x*256-p[a])
      const a=edge(i,i+8),b=edge(i+8,i+16),c=edge(i+16,i)
      if(Math.min(a,b,c)>=-1e-6||Math.max(a,b,c)<=1e-6)hits.add(p[i+1]/256)
    }
    return [...hits].sort((a,b)=>a-b)
  }
}
function measure(world,silt,packed,report=false){
  const heights=contacts(packed)
  const sites=plan(world,silt)
  const solids=world.walls.filter(b=>!b.y).concat(world.trees,world.doors)
  let errors=0
  for(const [i,p] of sites.entries()){
    if(!p.pool)continue
    const hits=heights(p.sx,p.sz)
    const height=hits.slice().sort((a,b)=>Math.abs(a-p.sy)-Math.abs(b-p.sy))[0]
    const problems=[]
    if(height===undefined||Math.abs(height-p.sy)>.012)problems.push('height '+p.sy+' -> '+hits.join(','))
    const [,width,depth,tall]=containers[p.pool]||[null,.1,.1,.3]
    let supported=0,clutter=0
    for(const dx of [-width,0,width])for(const dz of [-depth,0,depth]){
      const levels=heights(p.sx+dx,p.sz+dz)
      if(levels.includes(height))supported++
      if(levels.some(h=>h>height+.006&&h<height+tall))clutter++
    }
    if(supported<9)problems.push('supported '+supported+'/9')
    if(clutter)problems.push('clutter '+clutter)
    const blocker=solids.find(b=>world.inside(p,b,.48))
    if(blocker)problems.push('blocked by '+(blocker.asset||blocker.kind||'trunk')+' '+blocker.x+','+blocker.z)
    if(world.bushes.some(b=>world.inside(p,b,.3)))problems.push('brush')
    if(problems.length){
      errors++
      console.error(i,p.kind,p.sx,p.sz,problems.join(' / '))
    }
    p.sy=height
  }
  if(!report && errors)throw Error(errors+' unsupported pick-up sites')
  return sites
}
module.exports={plan,measure,contacts,containers}
