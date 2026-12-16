'use strict'
// Start each walk facing its path. Keep mass at its edge, where a gatehouse,
// wharf or retaining wall shields the arrival without closing the way out.
const {relief}=require('./facades.cjs')
module.exports=function arrivals(world,silt,{W,E,N,S,booth,litter,print,solid,lamp,art}) {
  world.approaches=(silt ? [[0,60],[-72.76,-25.5],[65,-65],[-35.7,-70.3],[74,67],[-75.3,48.4]] :
    [[0,61.5],[-72.5,-31.3],[60,-59],[-15.4,-68.3],[76.34,71],[-66.84,50.06]]).map(([x,z])=>({x,z}))
  // Keep trunks outside the initial walking lane. Preserve the canopy
  // on both verges and the bushes that screen each entry from the side.
  for(let j=world.trees.length-1;j>=0;j--){
    const p=world.trees[j]
    if(world.spawns.some((a,i)=>{
      const target=world.approaches[i], l=Math.hypot(target.x-a.x,target.z-a.z)
      const u=(target.x-a.x)/l,v=(target.z-a.z)/l
      const x=p.x-a.x,z=p.z-a.z,d=x*u+z*v
      return d>0 && d<10 && Math.abs(x*v-z*u)<.72+.22*d
    }))world.trees.splice(j,1)
  }
  const tar=[.045,.041,.082], zinc=[.312,.382,.382], brass=[.69,.452,.2],
    charcoal=[.101,.125,.16], chalk=[.669,.618,.484],oxide=[.38,.176,.135],
    rose=[1,.079,.326], ice=[.191,.754,.998], jade=[.237,1,.657],amber=[1,.513,.156]
  const finishes={
    brick:[58,[.422,.245,.214],oxide],
    sea:[56,[.129,.281,.286],zinc],
    yard:[55,[.412,.419,.46],zinc],
    log:[57,[.347,.226,.163],brass]
  }
  // Bays are level and stepped on sloping ground. Each panel shares its
  // collision top with the visible coping. Wider piers hide the steps and
  // carry the feeder boxes, votive lamps and fittings on the occupied side.
  function run(x,z,yaw,style,count,h,tag='',power=0,pitch=2.17,sharedPier=-1){
    const [mat,wall,trim]=finishes[style]
    const side=yaw===N||yaw===W?-1:1,cross=yaw===W||yaw===E
    const point=(u,d=0)=>[x+side*(cross?d:u),z+side*(cross?-u:d)]
    const half=pitch*count*.5
    const boxAt=(u,d,w,depth,height,name)=>{
      const [a,b]=point(u,d)
      return solid(a,b,cross?depth:w,cross?w:depth,height,name)
    }
    const panelY=j=>h+(style==='brick'&&j===count-1&&!tag?-.43:0)
    for(let i=0;i<count;i++)boxAt(pitch*(i+.5)-half,0,pitch,.326,panelY(i),'arrival-'+style)
    const end=power<0?-half:half
    const hood=Math.abs(power)
    const piers=[]
    for(let i=0;i<=count;i++){
      if(i===sharedPier)continue
      const u=pitch*i-half
      piers[i]=boxAt(u,0,.284,.491,h+(u===end&&hood?.58:.176),'arrival-pier')
    }
    const bulb=hood && lamp(...point(end,.384),h+.338,hood===1?1:hood===2?2:hood===3?3:0)
    art(x,z,half+1.3,({tri,box,terrain})=>{
      const local=(u,y,d,w,high,deep,c,m=0)=>{
        const [a,b]=point(u,d)
        box(a,y,b,cross?deep:w,high,cross?w:deep,c,m)
      }
      const lift=u=>terrain.height(...point(u))
      function mount(name,u,y,z,s=1,t=s){
        const [a,b]=point(u,z)
        relief(tri,name,a,y,b,side,s,t,s,cross)
      }
      for(let j=0;j<count;j++){
        const u=pitch*(j+.5)-half,base=lift(u),cap=base+panelY(j)
        const low=Math.min(base,lift(u-pitch/2),lift(u+pitch/2))-.32
        local(u,low,0,pitch-.011,cap-low-.124,.326,wall,mat)
        local(u,cap-.124,0,pitch,.062,.389,tar)
        local(u,cap-.062,0,pitch,.062,.401,trim)
        if(style==='log'){
          for(const f of [.48,1.59]){
            local(u,base+f,.192,pitch,.088,.076,tar)
            local(u,base+f+.055,.205,pitch,.031,.071,trim)
          }
        }else if(style==='sea'){
          local(u,cap-.47,.168,pitch,.185,.029,oxide)
          local(u,cap-.32,.174,pitch,.018,.032,chalk)
          for(let side of [-1,1]) local(u+side*.56,low,.177,.063,cap-.144-low,.083,charcoal)
        }else if(style==='yard'){
          local(u,cap-.611,.17,pitch,.301,.024,tar)
          for(let s of [-.69,-.35,0,.35,.69])local(u+s,cap-.552,.189,.144,.162,.03,s===0?chalk:brass)
        }
        if(tag && j===Math.floor(count/2)){
          if(tag==='vigil')mount('vigil',u,base+.223,.179,.436,.47)
          else {
            local(u,cap-.115,.223,.119,.612,.07,tar)
            for(let r of [-1,1])local(u+r*.505,cap-.118,.187,.091,.524,.077,charcoal)
            mount('stop-'+tag,u,cap+.004,.228)
          }
        }else if(style==='yard' && !j)mount('feeder',u,base+.287,.172,.78)
      }
      for(let j=0;j<=count;j++){
        if(j===sharedPier)continue
        const u=j*pitch-half,ground=lift(u)
        const lit=hood && u===end
        // A stepped wall needs coping above both neighbours. Emit the same
        // height for the physical post and the light in the district record.
        const left=j?lift(u-pitch*.5)+panelY(j-1):ground+h
        const right=j<count?lift(u+pitch*.5)+panelY(j):ground+h
        const high=Math.max(ground+h,left,right)+(lit?.58:.176)
        piers[j].h=high-ground
        if(lit)bulb.y=high-.242-terrain.height(bulb.x,bulb.z)
        local(u,ground-.28,0,.273,high-ground+.197,.456,charcoal)
        local(u,ground-.189,.205,.13,high-ground+.05,.068,trim)
        local(u,high-.091,0,.351,.091,.53,tar)
        if(lit){
          if(hood===1) mount('rail-lamp',u,high-.77,.231,.868)
          else{
            local(u,high-.44,.314,.261,.346,.233,tar)
            local(u,high-.412,.347,.212,.265,.22,hood===2?jade:hood===3?amber:ice,1)
            local(u,high-.219,.357,.246,.037,.236,tar)
          }
        }
      }
    })
  }
  if(!silt){
    // Last bus to Relay 09. The shelter back screens the east housing estate.
    booth('bus-shelter',5.81,73.88,W)
    lamp(5.87,73.88,2.286,2)
    print(18,6.453,1.029,73.06,.739,1.038,W,true)
    print(11,6.452,.629,74.383,.975,1.29,W,false,-.037)
    litter(4.62,74.8,7,1.12)
    art(5.81,73.88,2.7,({tri})=>relief(tri,'stop-09',4.938,2.167,74.983,-1,.976,.976,.976,true))
    // The shelter protects the boarding end. The adjoining switch housings
    // screen the diagonal from the far side of the freight ring.
    run(5.32,67.59,W,'yard',3,2.47,'',0,1.82)
    run(-68.64,-24.36,W,'yard',4,2.42,'yard',-1)
    run(-65.47,-38.2,S,'yard',2,2.57)
    litter(-71.03,-24.2,8,1.24)
    // The two hillside paths split around the back of the lift house.
    run(70.57,-54.37,N,'sea',3,3.04,'lift',-4)
    run(73.825,-53.29,E,'sea',1,2.46,'',0,2.16,1)
    run(70.55,70.076,E,'sea',8,2.34,'quay',3)
    run(-64.17,56.02,W,'brick',3,2.73,'vigil',-3)
    run(-70.63,48.68,S,'brick',2,1.98,'',2)
  }else{
    // Parish boundary, pine yard, windbreak, floodgate and the logging cut.
    run(-5.41,72.94,E,'brick',3,2.12,'vigil',3)
    run(4.11,61.02,S,'brick',1,2.28,'vigil',0,2.62)
    run(-70.74,-15.25,W,'log',4,3.19,'pine',-2)
    run(-67.71,-21.82,W,'log',2,2.76)
    run(-24.1,-69.74,N,'log',2,1.97,'',3)
    run(-17.86,-73.3,W,'log',3,2.26,'pine',-2)
    run(69.44,71.64,E,'sea',7,2.37,'quay',4)
    // A pair of broken floodwall pilings at the distant bend.
    run(71,56.5,S,'sea',2,2.17,'',0,1.76)
    run(-66.88,54.64,W,'log',3,3.19,'',2)
    run(-68.51,51.385,S,'log',2,2.16,'pine',0,1.63,2)
    litter(-70.02,55.62,8,1.15)
  }
}
