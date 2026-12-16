// Patrol marks are local dressing. A flag indicates a district post, never
// the current position of its crew. All props rest on existing structures.
'use strict'
const source=require('node:path').resolve(__dirname,'../art/watch')
const limits={'authority-flag':590,'sentry-radio':440,'watch-log':260,'ration-tin':180}
function build(name,{palette,tri}){
  const faces=require('./blender-props.cjs').load(name,palette,source)
  if(!faces)throw Error('Missing Blender mesh art/watch/'+name+'.json')
  for(const {points,key} of faces)tri(...points,key)
}
function plan(world,silt,{small,N,S,E}){
  const colour=(x,z,yaw,y=2.16,scale=1.16)=>small('authority-flag',x,z,yaw,y,scale)
  const log=(x,z,yaw,y=1.11)=>small('watch-log',x,z,yaw,y)
  // Leave the tagged centre of each bench clear for the searchable item.
  // The two machinists' sets tuck under the lamp hoods.
  function bench(fixture,cx,cz,yaw,x,tinX,turn=0) {
    const seat=world.caches.find(p=>p.fixture===fixture&&Math.hypot(p.sx-cx,p.sz-cz)<.9)
    if(!seat)throw Error('No duty bench at '+[cx,cz])
    const place=(name,u,d,angle,scale=1)=>small(name,
      cx+u*Math.cos(yaw)+d*Math.sin(yaw),cz-u*Math.sin(yaw)+d*Math.cos(yaw),
      yaw+angle,seat.sy+.003,scale)
    const changing=fixture==='changing-bench'
    place('sentry-radio',x,changing?.067:.098,turn,.775)
    place('ration-tin',tinX,changing?.114:.225,turn-.223)
  }
  if(silt){
    colour(-.63,39.802,N,2.24,1.41) // Tide chapel road
    log(.038,39.799,N)
    colour(14.53,-1.801,S,2.31,1.37) // Drain works
    bench('workbench',17.31,-21.12,S,.56,.07,-.156)
    colour(39.84,8.801,N,2.03)      // Red sluice
    // The raised lip of the sluice controls is 57 mm above the cargo top.
    small('sentry-radio',35.74,13.158,-.133,1.06,.824)
    small('ration-tin',35.251,13.231,.28,1.06)
    colour(-38.81,18.801,N)         // Tithe barn
    log(-38.27,18.785,N)
  }else{
    colour(-7.751,26.532,S,1.012,1.062) // Relay road container
    log(-5.971,26.532,S)
    colour(-8.684,13.199,S,3.58,1.32)   // Spindle works
    bench('workbench',-12.01,10.23,E,.54,.071,.214)
    colour(29.206,-17.801,S,1.687,1.128) // Cold bunker
    bench('changing-bench',31.52,-33.22,S,.643,-.59,-.153)
    colour(-48.978,-.199,N)              // Bonded store
    log(-48.408,-.201,N)
  }
}
module.exports={limits,build,plan}
