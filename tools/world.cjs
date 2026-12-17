// Shared coordinates in metres. North is -Z. Geometry also drives collision and audio.
function buildWorld(silt=false){
  const rng = seed => () => ((seed = Math.imul(seed,1664525)+1013904223>>>0)/4294967296)
  const rand=rng(1986), walls=[], rooms=[], doors=[], props=[], trees=[], caches=[], lamps=[]
  const pt=(x,z)=>({x,z}), dist=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z)
  const block=(x,z,w,d,h,kind='wall',y=0)=>walls.push({x,z,w,d,h,kind,y})
  // Cold blue, rose, mint, sodium. The lamp and its baked fitting share a tint.
  const lamp=(x,z,y,tint=1)=>lamps.push({x,z,y,tint})
  const fixtures=silt?[1,2,2,3,3,2,1]:[1,2,2,2,2,0,2]
  function hall(name,x,z,w,d,h,kind='mill',offset=0){
    const r={name,x,z,w,d,h,kind}; rooms.push(r)
    for(const s of [-1,1]){
      block(x+s*w/2,z,.4,d,h,kind)
      const f=z+s*d/2, gap=x+s*offset
      for(const side of [-1,1]){
        const len=w/2-side*s*offset-1.6
        block(gap+side*(1.6+len/2),f,len,.4,h,kind)
      }
      block(gap,f,3.2,.4,h-2.9,kind,2.9)
      doors.push({x:gap,z:f,w:3.2,d:.26,h:2.9,room:name,side:s})
      lamp(gap,f+s*.6,3.22,s<0?0:silt&&name==='Tithe barn'?2:1)
    }
    const fixture=fixtures[rooms.length-1]
    lamp(x,z,name==='Spindle works'?5.23:3.17,fixture)
    r.fixture=fixture
    caches.push({...pt(x+w*.29,z),'kind':'Crate'},{...pt(x-w*.28,z-1),kind:'Duffel'})
    if(name==='Tide chapel'){
      caches[0].x=1.84
      caches[1].x=-10.25
      return
    }
    block(x+w*.27,z+2.7,3,1.4,1.5,'cargo')
    block(x-w*.27,z-3.3,3,1.4,1,'cargo')
  }
  let spawns, exits, homes=[]
  if(silt){
    // The south road ends at a shrine. A ring of clearings links the timber
    // camps to the west and the two flooded pump houses to the east.
    hall('Tide chapel',-4,48,16,16,5,'barn',4)
    hall('Drain works',15,-12,22,20,10,'mill',-5)
    hall('Tithe barn',-39,28,16,18,6,'barn',-3)
    hall('Red sluice',40,16,18,14,5,'concrete',3)
    hall('Pine lodge',-51,-36,16,14,5,'barn',-3)
    hall('Saw mill',21,-56,18,16,6,'store',3)
    hall('Ferry shed',42,51,14,14,5,'store',-2)
    spawns=[pt(0,76),pt(-76,-18),pt(74,-63),pt(-24,-76),pt(76,76),pt(-73,56)]
    exits=[{...pt(-62,-67),name:'Dredge road'},{...pt(59,71),name:'Reed ferry'},
           {...pt(70,-12),name:'East sluice'},{...pt(-39,69),name:'Pyre path'}]
    homes=[[-11,28],[13,23],[9,-8],[17,-16],[22,-5],[13,-20],[35,14],[46,12],
           [35,3],[-40,23],[-35,5],[-49,-38],[43,48],[14,-43],[23,-54],[-38,43]].map(([x,z])=>pt(x,z))
    for(const [x,z,w,d] of [
      [-17,61,3,6],[16,57,6,3],[9,34,3,7],[-21,18,7,3],[-59,23,3,7],
      [-25,-16,3,7],[-56,-54,6,3],[-10,-48,7,3],[28,-34,7,3],[45,-23,3,6],
      [61,8,7,3],[29,33,3,7],[62,45,3,7],[22,10,7,3]
    ]){
      block(x,z,w,d,2.8,'container'); caches.push({...pt(x,z+d/2+1),kind:'Case'})
    }
    // Half-sunk pumping yard and the reinforced remains of a surge barrier.
    for(const [x,z] of [[-8,-12],[-8,-17],[31,-15],[31,-10],[53,22],[53,17],[29,51],[34,-59]])
      block(x,z,3,3,4,'tank')
    for(const [x,z,w,d,h] of [
      [19,39,1,8,2.4],[19,32,1,3,4.1],[23,28,9,1,2],[36,28,7,1,4.6],
      [49,28,6,1,1.4],[56,28,1,1,5],[62,28,1,1,3.4],[68,28,3,1,2.7],
      [-20,-30,9,1,2],[-16,-34,1,7,3.7],[-16,-42,1,2,1],[-32,-30,5,1,1.5],
      [8,-32,1,8,2],[12,-28,9,1,4.7],[21,-28,1,1,3.8],[43,-47,1,9,2.5],
      [-53,47,7,1,1.9],[-57,44,1,7,2.3]
    ])block(x,z,w,d,h,'ruin')
    for(const [x,z] of [[-6,69],[7,61],[9,45],[6,24],[18,15],[29,6],
                         [51,5],[54,29],[48,41],[60,58],[-20,41],[-42,14],
                         [-43,-9],[-36,-35],[-15,-51],[7,-54],[24,-35],[30,-20]]){
      lamp(x,z,5);props.push(pt(x,z));block(x,z,.18,.18,5.4,'post')
    }
    // Keep the two small clearings used by the original tree scatter.
    for(const e of exits)for(const sign of [-1,1])block(e.x+3*sign,e.z,.23,.25,4,'clearing')
    caches.push({...pt(-2,70),kind:'Field bag'},{...pt(3,62),kind:'Body'},
                {...pt(15,-9),kind:'Vault'},{...pt(41,12),kind:'Vault'},{...pt(-51,-40),kind:'Toolbox'})
  }else{
    hall('Relay 09',0,50,18,14,5,'mill',-4)
    hall('Spindle works',0,0,26,26,10,'mill',-6)
    hall('Bonded store',-42,12,19,24,7,'store',4)
    hall('Cold bunker',37,-26,21,16,4,'concrete',-4)
    hall('Tithe barn',-48,-44,19,16,6,'barn',4)
    hall('Exchange',-5,-57,20,14,6,'store',-3)
    hall('Pump house',54,28,14,13,5,'concrete',2)
    homes=[[-9,30],[12,21],[-7,5],[6,1],[8,-6],[-5,-10],[32,-27],[44,-30],
      [27,-15],[-42,8],[-42,-9],[-52,-43],[51,30],[-5,-48],[8,-56],[-49,38]].map(([x,z])=>pt(x,z))
    spawns=[pt(0,76),pt(-74,-25),pt(71,-60),pt(-26,-75),pt(76,76),pt(-70,55)]
    exits=[{...pt(-63,-72),name:'Pine railway'},{...pt(62,67),name:'Flood gate'},{...pt(68,-7),name:'East ferry'},{...pt(-56,69),name:'Farm road'}]
    for(const [x,z,w,d,h] of [[-22,35,9,8,16],[-31,39,7,12,10],[23,31,11,9,22],[29,43,9,8,14],[-23,-16,8,13,21],[-31,-21,7,6,9],[14,-45,10,11,19],[26,-57,8,13,13],[56,-48,8,9,14],[-63,-10,11,8,16]]) block(x,z,w,d,h,'flats')
    for(const [x,z,w,d] of [[-16,65,7,3],[17,61,3,7],[7,33,7,3],[-7,23,3,7],[20,10,3,6],[27,-5,7,3],[-30,3,3,7],[-41,-14,7,3],[-12,-30,6,3],[4,-34,6,3],[48,5,3,7],[-48,48,7,3],[12,-70,7,3],[-60,26,3,7]]){
      block(x,z,w,d,2.8,'container'); caches.push({...pt(x,z+d/2+1),kind:'Case'})
    }
    for(const [x,z] of [[-15,4],[-17,0],[16,-5],[18,-9],[-49,31],[-40,31],[32,18],[42,-47],[-60,-39]]){
      block(x,z,3,3,4,'tank')
    }
    for(const [x,z] of [[-11,68],[11,39],[-16,18],[18,20],[21,-18],[-19,-31],[7.91,-50],[-32,-32],[-64,38],[40,46],[55,-14],[0,-76]]){
      lamp(x,z,5);props.push(pt(x,z))
    }
    caches.push({...pt(-3,69),kind:'Field bag'},{...pt(4,62),kind:'Body'},{...pt(0,-6),kind:'Vault'},{...pt(37,-30),kind:'Vault'},{...pt(-47,-49),kind:'Toolbox'})
  }
  const inside=(p,b,pad=0)=>Math.abs(p.x-b.x)<b.w/2+pad&&Math.abs(p.z-b.z)<b.d/2+pad
  const room=p=>rooms.find(r=>inside(p,r))
  // Reserve the two old roads, door approaches, loot, and initial actor
  // positions. Minimum trunk spacing makes the thicker groves traversable.
  const reserved=[...spawns,...exits,...caches,...homes]
  for(let i=0;i<(silt?1120:920);i++){
    const x=rand()*178-89,z=rand()*178-89,p=pt(x,z)
    if(silt){
      if(Math.min(Math.abs(x),Math.abs(z))<5||trees.some(a=>dist(a,p)<2.35))continue
    }else if(Math.abs(x)<35&&Math.abs(z)<78)continue
    if(room(p)||walls.some(b=>inside(p,b,2))||reserved.some(a=>dist(a,p)<5))continue
    if(x>33&&z>0&&rand()<.7)continue
    trees.push({x,z,h:4+rand()*11,bare:x>33&&z>0||rand()<.16})
  }
  const solid=walls.filter(b=>!b.y)
  const blocked=(p,state,r=.36)=>Math.max(Math.abs(p.x),Math.abs(p.z))>86-r||solid.some(b=>inside(p,b,r))||doors.some((b,i)=>!state[i]&&inside(p,b,r))
  const bushes=[]
  for(let i=0;i<530;i++){
    let p=pt(rand()*168-84,rand()*168-84)
    if(silt && (Math.abs(p.z)<4.4||reserved.some(a=>dist(a,p)<3)))continue
    if(room(p)||blocked(p,doors.map(()=>true),1.6)||Math.abs(p.x)<(silt?4.4:9)||caches.some(a=>dist(a,p)<2))continue
    bushes.push({...p,h:.72+rand()*.94,w:2.2,d:2.2})
  }
  // A walk-in kiosk opens to the forecourt and the rear footpath. Add
  // after scatter so clearing its footprint never moves the other groves.
  if(!silt){
    for(let i=bushes.length-1;i>=0;--i){
      const {x,z}=bushes[i]
      if(x>7.6&&x<25.5&&z>-38.9&&z< -16.5)bushes.splice(i,1)
    }
    const station=(x,z,w,d,h,y=0)=>block(x,z,w,d,h,'station',y)
    // Signed metre coordinates are shared with the acoustic and hit tests.
    station(13.5,-34.75,.26,5,3.35)
    station(23.5,-34.75,.26,5,3.35)
    station(14.18,-32.25,1.36,.25,3.35)
    station(20.375,-32.25,6.25,.25,.92)
    station(20.375,-32.25,6.25,.25,1,2.35)
    station(16.05,-32.25,2.4,.25,.56,2.79)
    station(17.28,-32.25,.17,.25,3.35)
    station(17.18,-37.25,7.36,.25,3.35)
    station(23.22,-37.25,.56,.25,3.35)
    station(21.9,-37.25,2.08,.25,.56,2.79)
    station(18.5,-34.75,10.82,5.66,.31,3.35)
    station(20.45,-33.05,4.68,.75,.99)
    station(14.06,-35.96,.83,2.01,1.96)
    for(const side of [-1,1]){
      station(15.8+side*4.66,-28.57,.43,.43,4.25)
      station(15.8+side*2.66,-27.56,.89,.63,1.76)
    }
    station(15.8,-27.6,13,7.9,.55,4.25)
    station(22.7,-25.73,1.88,4.47,.91)
    station(22.7,-25.8,1.76,2.52,.54,.91)
    lamp(15.8,-26.8,4.13,2)
    lamp(16.05,-31.82,2.87)
    lamp(19.89,-34.6,2.98,2)
    caches.push({...pt(18.02,-35.72),kind:'Toolbox'})
    // A sealed switching hut beside the occupied broadcast hall.
    block(-18,51,7.92,5.242,3.58,'relay-shell')
    block(-18.979,53.854,3.31,.863,3.124,'relay-shell')
    block(-16.49,50.34,1.4,1.214,.707,'relay-shell',3.58)
    lamp(-18.979,54.274,2.916,2)
    for(let i=bushes.length-1;i>=0;--i)
      if(Math.abs(bushes[i].x+18)<5&&Math.abs(bushes[i].z-51)<4.36)bushes.splice(i,1)
  }
  // Keep a narrow strip of ground between the player and the landmarks.
  // Dense cover remains on both flanks. Cut the paths only after scattering
  // so that additional paths don't relocate the rest of the district.
  for(let i=0;i<rooms.length;i++){
    const r=rooms[i], entry=doors[2*i+1]
    const clearWidth=silt?[3,6,3,2.3,3.5,2.78,2]:[2,4,3.7,2.56,4,2,2]
    for(const set of [bushes,trees])for(let k=set.length-1;k>=0;--k){
      const p=set[k],z=p.z-entry.z
      if(z<0||z>13.7)continue
      const centre=entry.x+(r.x-entry.x)*Math.min(.84,z*.135)
      if(Math.abs(p.x-centre)<clearWidth[i]+z*.077) set.splice(k,1)
    }
  }
  // Lower service risers have a small, solid plinth. Give them an actual
  // footprint and clear the bases without moving any of the distant trees.
  const services = silt
      ? [[6.46,.53,2.44,2.44,3.54],[23.54,.53,2.44,2.44,3.54]]
      : [[48.97,36.52,1.79,1.73,2.21]]
  for(const [x,z,w,d,h] of services){
    const plinth={x,z,w,d,h,kind:'riser',y:0}
    walls.push(plinth)
    for(let list of [trees,bushes])
      for(let i=list.length-1;i>=0;--i)if(inside(list[i],plinth,.57))list.splice(i,1)
  }
  // Preserve the scatter sequence. The city has three taller cable poles.
  if(!silt){
    for(const {x,z} of props){
      const mast=(x===-11&&z===68)||(x===11&&z===39)||(x===18&&z===20)
      block(x,z,mast?.19:.17,mast?.19:.17,mast?10:5.34,'post')
    }
  }
  for(let i=walls.length-1;i>=0;i--)if(walls[i].kind==='clearing')walls.splice(i,1)
  // Put the jetty just beyond the junction, clear of the north/south cut.
  if(!silt)exits[2].x=70.22
  require('./thresholds.cjs').place(exits,trees,bushes,inside,block,silt)
  for(const b of trees){b.tree=true;b.w=b.d=.32}
  for(const b of bushes)b.bush=true
  // Kiosk openings remain permanently open. They must not change the
  // paired door numbers used by the network, prediction and saved raids.
  const kioskArea={x:18.5,z:-34.75,w:10,d:5,h:3.35},
        canopy={x:15.8,z:-27.6,w:13,d:7.9,h:4.25},
        apron={x:16.6,z:-29.9,w:16,d:16.2,h:0}
  const ports=[pt(16.05,-32.25),pt(21.9,-37.25),pt(20.4,-32.25)]
  const world={kioskArea,canopy,apron,ports,bushes,rng,dist,walls,rooms,doors,props,trees,caches,lamps,spawns,exits,inside,homes}
  world.dressing=require('./dress.cjs').plan(world,silt)
  world.roads=require('./roads.cjs')(world,silt)
  return world
}
module.exports=buildWorld()
module.exports.createSilt=()=>buildWorld(true)
