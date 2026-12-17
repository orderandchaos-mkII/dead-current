// Each site has an outer skin, an inner finish and a pigment under the ink.
// 54 glazed tile, 55 formwork, 56 pressed steel, 57 timber, 58 brick, 59 wired glass.
'use strict'
const finishes={
  'Relay 09':      [55,54,[.435,.468,.509]],
  'Spindle works': [58,58,[.481,.321,.324]],
  'Bonded store':  [56,58,[.279,.393,.423]],
  'Cold bunker':   [55,54,[.366,.435,.427]],
  'Tithe barn':    [57,57,[.435,.271,.213]],
  'Exchange':      [54,54,[.46,.449,.449]],
  'Pump house':    [55,54,[.411,.453,.473]],
  'Tide chapel':   [57,57,[.544,.449,.379]],
  'Drain works':   [55,58,[.449,.387,.372]],
  'Red sluice':    [55,56,[.475,.313,.304]],
  'Pine lodge':    [57,57,[.377,.266,.202]],
  'Saw mill':      [56,57,[.297,.365,.357]],
  'Ferry shed':    [57,54,[.318,.423,.397]]
}
function finish(r){
  if(!Object.hasOwn(finishes,r.name))throw Error('Unpainted location '+r.name)
  return finishes[r.name]
}
module.exports={finish}

const fs=require('node:fs'), zlib=require('node:zlib')
const kit=name=>JSON.parse(zlib.gunzipSync(fs.readFileSync(__dirname+'/../art/models/native/'+name+'.json.gz')))
const crossings=kit('crossings')
const templates={...kit('frontages'),...crossings}
const required=['guide','motor','brace','visor','vent','relay','spindle','ferry','drain','gauge',
  'vigil','exchange','mast','tower','volt','cold','feeder','rail-lamp',
  'slab-roots','slab-comb','slab-jaw','signal-mast',
  'stop-09','stop-yard','stop-quay','stop-pine','stop-lift',...Object.keys(crossings)]
for(const name of required){
  const mesh=templates[name]
  if(!mesh||!mesh.t.length||mesh.t.length>800||mesh.v.some(v=>v.length!==3||
      v.some(n=>!Number.isFinite(n)||Math.abs(n)>12))||mesh.p.some(p=>p.length!==4||
      p.some(n=>!Number.isInteger(n)||n<0||n>255)||p[3]>1))
    throw Error('Invalid Blender relief '+name)
  for(const [a,b,c,k] of mesh.t)
    if(!mesh.v[a]||!mesh.v[b]||!mesh.v[c]||!mesh.p[k])throw Error('Bad indices in '+name)
}
// The authoring file lays the objects out on a shelf. Map placement
// uses their mounting planes. Triangles join the existing spatial cells.
function relief(tri,name,x,y,z,side=1,w=1,h=w,depth=w,cross=false){
  const {p,v,t}=templates[name]
  const points=v.map(([u,r,d])=>cross?[x+side*depth*d,y+h*r,z-side*w*u]:[x+side*w*u,y+h*r,z+side*depth*d])
  for(let [a,b,c,k] of t){
    const A=points[a],B=points[b],C=points[c]
    const u=B[0]-A[0],v=B[1]-A[1],s=B[2]-A[2],i=C[0]-A[0],j=C[1]-A[1],l=C[2]-A[2]
    const normal=[v*l-s*j,s*i-u*l,u*j-v*i],m=Math.hypot(...normal)
    if(m<=1e-8)continue
    tri(A,B,C,p[k].slice(0,3).map(n=>n/255),normal.map(n=>n/m),p[k][3])
  }
}
module.exports.relief=relief
module.exports.crossings=crossings

function draw({W,silt,tri,box,quad,tint}){
  const tar=[.047,.048,.085],steel=[.17,.225,.269],zinc=[.378,.422,.429],
    black=[.018,.022,.043],oxide=[.412,.168,.118],bone=[.812,.729,.517],
    reed=[.284,.16,.097],copper=[.097,.381,.376],pink=[1,.098,.383],mint=[.25,.956,.687]
  const place=(...args)=>relief(tri,...args)
  // Two strips form a shaded rain pipe without a row of tiny cylinders.
  function line(x,y,X,Y,z,w,colour){
    const k=w*.5/Math.hypot(x-X,y-Y),a=(Y-y)*k,b=(x-X)*k
    quad([x+a,y+b,z],[X+a,Y+b,z],[X-a,Y-b,z],[x-a,y-b,z],colour,[0,0,1])
  }
  function linePair(x,y,X,Y,z,w,shade=steel){
    line(x,y,X,Y,z,w,tar)
    line(x-w*.136,y+w*.105,X-w*.136,Y+w*.105,z+.011,w*.42,shade)
  }
  function feed(x,y,X,Y,z,sag,w){
    function at(j){
      const t=j/9
      return [x+(X-x)*t,y+(Y-y)*t-sag*t*(1-t)*4]
    }
    for(let i=0;i<9;i++)line(...at(i),...at(i+1),z,w,black)
  }
  let index=0
  for(const room of W.rooms){
    const {x,z,w,h,d,kind}=room,j=index++, timber=kind==='barn'
    const front=z+d/2,sidewall=x+w/2
    const east=sidewall-.531,west=x-w/2+.531
    // The entry lights, acoustic mouths and slide clearances all refer to the same two sockets.
    for(const side of [-1,1]){
      const door=W.doors[2*j+(side>0?1:0)]
      if(door.room!==room.name||door.side!==side)throw Error('Unpaired room threshold')
      const ax=door.x,az=door.z
      for(const s of [-1,1]){
        const u=ax+s*1.812
        if(timber){
          box(u,.01,az,.394,3.24,.577,tar)
          box(u,.073,az+side*.304,.237,3.08,.109,reed,57)
          for(let v of [.376,2.53])box(u,v,az+side*.308,.34,.26,.174,steel)
        }else{
          place('guide',u,.01,az+side*.214,side)
          box(u,.017,az-side*.228,.293,2.912,.203,tar)
          box(u,.23,az-side*.34,.131,2.34,.051,steel)
        }
      }
      if(!timber)place('motor',ax,2.895,az+side*.202,side,1,room.name==='Bonded store'?.646:1)
      // Both sills stop below the floor collision tolerance.
      box(ax,.031,az,3.222,.021,.547,steel)
      box(ax,.053,az,3.148,.009,.061,tar)
      if(!timber&&side<0){
        place('vent',ax+Math.sign(x-ax)*3.216,2.935,az-.211,side,.851)
      }
    }
    const a=W.doors[2*j+1].x
    if(!timber){
      for(let u of [west,east])place('brace',u,0,front+.205,1,.92,h/4,.881)
      // A deep eave, drip edge and broken cable from the riser to the motor.
      box(x,h-.376,front+.29,w+.452,.235,.302,tar)
      box(x,h-.336,front+.453,w-.31,.055,.045,steel)
      const pipe=a>x?west+.49:east-.49
      box(pipe,.177,front+.245,.169,h-.323,.171,iron(j))
      for(let y=.44;y<h-.33;y+=2.147)box(pipe,y,front+.28,.251,.154,.178,tar)
      const end=pipe+Math.sign(a-pipe)*Math.min(3.21,Math.abs(a-pipe)*.34)
      feed(pipe,h-.548,end,h-.536,front+.351,.324,.043)
      feed(pipe,h-.636,end,h-.536,front+.328,.551,.026)
      box(end,h-.807,front+.276,.256,.462,.169,steel)
      if(j===1){
        // Projecting lintels and stacks of vertical pilasters break up
        // the tall sawtooth walls. Keep the ends off the entrance.
        for(let m=1;m<5;m++) {
          const u=x+(m/5-.5)*w
          if(Math.abs(u-a)>2.14)place('brace',u,.041,front+.209,1,1.09,h/4-.025,1)
          else box(u,3.799,front+.3,.31,h-3.8,.166,tar)
        }
        box(x,5.476,front+.44,w-.23,.221,.566,tar)
        box(x,5.665,front+.512,w-.21,.098,.619,steel)
        place('visor',a,3.542,front+.193)
      }
      if(room.name==='Relay 09'){
        place('relay',a,3.552,front+.217,1,.951,.892,1)
        place('visor',x+.178,3.317,front+.203,1,.77,.753,.938)
        box(x+.211,1.268,front+.35,3.451,.119,.355,steel)
        for(const side of [-1,1]){
          box(x+.18+side*1.581,1.334,front+.303,.152,1.978,.215,steel)
        }
      }
      if(room.name==='Spindle works'){
        place('spindle',x+3.242,3.386,front+.479,1,.993,1.103,1)
        for(const u of [east-1.702,west+1.08])place('vent',u,3.813,front+.214)
        linePair(x+7.535,4.172,east-.77,4.172,front+.382,.108)
      }
      if(room.name==='Cold bunker'){
        place('cold',x+4.625,.806,front+.212,1,1,.92,1)
        place('vent',x+1,1.73,front+.22,1,1.51)
        linePair(x+1.5,2.996,x+8.344,2.996,front+.331,.143)
      }
      if(room.name==='Bonded store'){
        for(let k=0;k<11;k++){
          box(a-7.7,.4+.452*k,front+.289,5.791,.103,.068,tar)
          box(a-7.7,.473+.452*k,front+.293,5.791,.071,.078,steel)
        }
        place('cold',a-7.65,1.966,front+.361,1,.79)
      }
      if(room.name==='Exchange')place('exchange',x+4.082,4.137,front+.221)
      if(room.name==='Pump house'){
        place('gauge',west+.724,.353,front+.231,1,.75)
        place('vent',x-.886,1.211,front+.207,1,1.662,1,1)
      }
      if(room.name==='Drain works'){
        box(x+3.134,6.483,front+.398,9.122,2.644,.129,tar)
        box(x+3.134,6.623,front+.47,8.894,2.376,.059,steel)
        place('drain',x+3.134,6.786,front+.512,1,1.328,1.231,1)
        place('gauge',x-1.58,5.912,front+.219)
        place('vent',x-6.147,6.56,front+.218,1,2.91,2.058,1)
      }
      if(room.name==='Ferry shed')place('ferry',a,3.857,front+2.371,1,.923,.833,1)
      if(room.name==='Red sluice')place('gauge',east-1.078,.31,front+.217)
      // Corners read on the way out, too. Narrow strips hug the wall.
      for(let side of [-1,1]){
        const sx=x+side*(w/2+.22)
        box(sx,.131,z,.096,.26,d-.16,tar)
        for(let u of [-.32,.32]){
          box(sx,.14,z+d*u,.14,h-.14,.28,steel)
          box(sx+side*.072,.77,z+d*u,.046,.174,.32,oxide)
        }
      }
    }else{
      // A pair of stout braces and end grain in the shadow of the roof.
      for(let s of [-1,1]){
        const u=x+s*(w/2-.847)
        box(u,0,front+.276,.319,h,.231,tar)
        box(u-.021,.307,front+.382,.24,h-.52,.11,reed,57)
        if(Math.abs(a-u)>4.4)linePair(u,h-2.452,u-s*2.21,h-.317,front+.286,.267,reed)
      }
      if(room.name==='Tide chapel'){
        for(let s of [-1,1]){
          place('vigil',x+s*4.642,h+.099,front+.261,1,.954,.76,1)
          linePair(x+s*1.89,h+4.741,x+s*.211,h+7.407,front+.341,.166,reed)
        }
        place('vigil',x-3.4,.721,front+.215)
        place('vigil',x+3.54,.734,z-d/2+.22,1,.86)
        place('vigil',x+6.05,.734,z-d/2+.22,1,.86)
      }
    }
  }
  if(!silt) {
    // Light boxes on real towers only. Leave the skyline unlit in the marsh.
    for(const [j,b] of W.walls.filter(b=>b.kind==='flats').entries()){
      const side=b.x<0?1:-1
      const x=b.x+side*(b.w*.5-.841)
      const face=b.z+b.d*.5+.141
      if(j%3!==1){
        place(j%2===0?'tower':'mast',x,3.58,face,1,1.026,Math.min(2,(b.h-3.9)/5.7),1)
        for(let v of [4.256,b.h-1.096])box(x,v,face-.025,1.56,.146,.263,tar)
      }
    }
    place('volt',19.148,2.481,-32.11,1,.839,.79,.692)
  }
  function iron(j){return j===3?oxide:steel}
}
module.exports.draw=draw
