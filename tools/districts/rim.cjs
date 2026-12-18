// Walk clockwise with the district on your right. Each segment is the
// physical *inside* face of a landmark. The engine's world limits remain
// outside it, as a final guard for data errors and remote floor transfers.
'use strict'
const {C,tint,unit,cross,sub}=require('./mesh.cjs')
const assert=require('node:assert/strict')
const rings={
 K:[
  [121.1,68],['gate',159,68],['shed',207,68],['rock',247,84],['rock',286,76],['rock',305,71],
  ['wall',361,71],['shed',404,71],['rock',465,76],['rock',493,85],['drain',551,85],
  ['rock',583,98],['rock',643,81],['rock',688,78],['wall',718,78],['drain',747,78],
  ['shed',803,78],['wall',803,69],['gate',861,69],['drain',877,69],
  // Walls of the salt sheds make the west abutment of the floodway.
  ['drain',877,118],['wall',877,176],['shed',877,222],['wall',871,222],
  ['shed',871,261],['wall',871,328],['drain',871,410],['drain',876,441],['drain',876,481],
  ['gate',814,481],['wall',798,474],['shed',749,474],['wall',727,474],
  ['rock',681,462],['rock',648,471],['rock',614,480],['rock',564,474],['rock',530,466],
  ['rock',478,475],['drain',435,475],['rock',404,476],['rock',340,472],['wall',314,472],
  ['rock',259,460],['rock',187,472],['wall',166,479],['gate',121.1,479],
  // The sharp back of K-016 runs parallel to the old dock at the edge of the survey.
  ['wall',121.1,400],['shed',121.1,325],['wall',121.1,284],['shed',121.1,170],
  ['wall',121.1,142],['drain',121.1,113],['shed',121.1,68]
 ],
 S:[
  [125,70],['gate',170,70],['rock',213,87],['rock',253,72],['rock',293,77],
  ['rock',350,71],['rock',412,72],['rock',442,90],['rock',505,76],['rock',543,83],
  ['drain',572,83],['rock',605,74],['wall',663,70],['shed',716,70],['wall',780,70],
  ['rock',817,72],['gate',874,72],
  ['wall',874,114],['rock',869,159],['rock',869,201],['wall',874,227],['shed',874,310],
  ['rock',865,329],['drain',865,363],['shed',875,367],['wall',875,411],['rock',860,452],
  ['gate',856,472],['gate',814,472],['drain',775,469],['drain',691,474],['drain',607,464],
  ['rock',561,444],['rock',517,451],['rock',480,432],['rock',428,445],['rock',404,468],
  ['drain',365,453],['drain',324,465],['rock',276,474],['drain',215,474],['drain',173,470],
  ['gate',128,470],['wall',128,412],['rock',126,365],['rock',129,335],['wall',125,306],
  ['wall',125,291],['rock',126,246],['rock',127,201],['shed',122,195],['shed',122,119],
  ['rock',125,70]
 ]
}
function rim(ctx){
  const {mesh,key,height,hull}=ctx
  const points=rings[key]
  const edges=ctx.boundary=[]
  let count=0
  for(let j=1;j<points.length;j++){
    const [x,z]=points[j-1].slice(-2),[type,u,v]=points[j]
    const L=Math.hypot(x-u,z-v)
    assert.ok(L>1)
    edges.push([type,x,z,u,v])
    const f=mesh.frame(x,z,Math.atan2(v-z,u-x))
    const n=Math.max(1,Math.round(L/8)),step=L/n
    if(type!=='rock'){
      mesh.begin(0,'boundary returns')
      // Close the return down to the terrain. A narrow bevel hides the
      // change in material on corners without an extra pillar in the run.
      const g=height(x,z)
      f.box(0,g-.67,-.315,.48,4.39,.634,C.tar,3)
      f.box(0,g+3.71,-.315,.46,.162,.696,C.smoke,3)
    }
    const hAt=t=>{const [i,,k]=f.pt(t,0,0);return height(i,k)}
    const relief=t=>hAt(t)+5.6+.65*Math.sin(t*.47+j)+.74*Math.cos(t*.218+1.21*j)
    // A single run is built from a continuous strip, with empty space
    // behind the crest for silhouettes. Only structural faces block shots.
    const facade=type==='shed'
    for(let i=0;i<n;i++){
      if(i%4===0)mesh.begin(0,'outer works')
      const start=i*step,end=(i+1)*step,mid=(i+.5)*step
      const local=f.local(mid,0)
      const a=hAt(start),b=hAt(end),c=hAt(mid)
      const lo=Math.min(a,b,c)-.93,hi=Math.max(a,b,c)
      const t=count++,s=t%4
      if(type==='rock'){
        cut(ctx,f,start,end,hAt,relief,t)
        continue
      }
      const level=facade?Math.max(a,b,c)+7.61+(j%4)*1.68:hi+(type==='drain'?3.69:type==='gate'?5.63:3.46)
      const depth=facade?9.7:1.1
      let base=type==='drain'?C.moss:facade?[C.iron,C.clay,C.smoke,C.plum][j%4]:C.iron
      // A tapered plane would need a stepped follower for player and AI.
      // With a vertical face both use the same cut in the earth.
      local.box(0,lo,-depth/2,step,level-lo,depth,tint(base,.93+.027*s),facade?56:55)
      hull(local,0,-.42,step,.84,level-c)
      local.box(-step/2+.13,lo,.059,.26,level-lo,.143,C.tar,3)
      local.box(0,level,-.42,step,.18,1.15,C.smoke,3)
      if(facade){
        const steel=j%2?C.rust:C.iron
        for(let r=0;r<2;r++){
          const fY=level-2.32-2.94*r,w=step*.708
          local.box(0,fY,.049,w,1.514,.105,C.ink,3)
          for(let l=0;l<5;l++){
            const lit=(l+r*4+t)%13===3
            local.box((l-2)*w/5,fY+.087,.118,w/5-.092,1.303,.056,lit?(j%2?C.mint:C.rose):C.glass,lit?1:0)
          }
          local.box(0,fY-.058,.14,w+.19,.104,.174,steel,3)
        }
        if(i===Math.floor(n/2)){
          local.box(0,level+.026,-4,3,2.32,3.2,C.tar,54)
          local.pipe([-.83,level,-4],[-.83,level+5,-4],.68,C.iron,13,8,.49,true)
          local.pipe([-.83,level+4.26,-4],[-.83,level+4.54,-4],.545,C.rose,1,8)
        }
        if((i+j)%3===0){
          local.pipe([step*.38,c,.19],[step*.38,level+.24,.19],.11,steel,13,6)
          local.poster(-step*.19,c+.98,.063,1.13,1.68,(t*5)%24)
        }
      }else if(type==='drain'){
        // Barwork is backed by a real closed sluice, visible in the gaps.
        local.box(0,lo,.024,step-.6,level-.61-lo,.037,C.ink,0)
        const slots=Math.round(step/.43)
        for(let k=1;k<slots;k++)local.box((k/slots-.5)*(step-.6),lo,.105,.094,level-.59-lo,.115,C.iron,13)
        local.box(0,level-.625,.112,step,.125,.16,C.rust,13)
        local.box(0,level-.425,.044,step,.118,.084,s===2?C.gold:C.blue,0)
      }else if(type==='gate'){
        local.box(0,lo,.053,step-.39,level-lo-.58,.113,C.tar,13)
        for(let u=.25;u<level-lo-.87;u+=.32)local.box(0,lo+u,.139,step-.41,.058,.057,C.iron,13)
        local.box(0,c+1.47,.174,step-.14,.23,.107,C.rust)
        local.box(0,c+1.541,.235,step-.4,.063,.024,C.gold)
        for(const r of [-1,1])local.pipe([-.46,c+2.34+.4*r,.21],[.46,c+2.34-.4*r,.21],.079,C.rose,1,4)
      }else{
        local.box(0,hi+.941,.041,step,.226,.126,s===3?C.rust:C.moss)
        for(let a=0;a<3;a++)local.box((a-1)*.63,hi+1.812,.021,.46,.132,.066,C.chalk)
        if((i+j)%3===0)local.poster(-step*.27,c+.862,.145,1.256,1.755,(j+3*i)%24)
        for(let w=0;w<2;w++)local.pipe([-step/2,level+.31+w*.22,-.38],[step/2,level+.31+w*.22,-.38],.027,C.tar,13,3)
        local.box(-step/2+.13,level,-.39,.074,.68,.1,C.iron)
      }
    }
  }
  assert.deepEqual(edges.at(-1).slice(-2),points[0])
}
function cut(ctx,f,left,right,hAt,relief,t){
  const n=4,step=(right-left)/n
  const face=[C.smoke,C.iron,C.plum,C.moss,C.iron,C.smoke]
  function section(x){
    const base=hAt(x)
    const crest=relief(x)
    return [f.pt(x,base-1.82,0),f.pt(x,base+1.6+.46*Math.cos(x*1.23),0),
      f.pt(x,base+3.14+.59*Math.sin(x*.94),-.23),
      f.pt(x,crest,-2.76+.65*Math.cos(x)),f.pt(x,crest+.871,-8.74)]
  }
  for(let i=0;i<n;i++){
    const a=left+i*step,b=a+step,m=(a+b)*.5
    const A=section(a),B=section(b),hi=relief(m)
    for(let r=0;r<4;r++){
      const tone=r===3?C.moss:face[(i*2+t+r)%6]
      const tri=(a,b,c,v)=>ctx.mesh.tri(a,b,c,tint(tone,v),unit(cross(sub(b,a),sub(c,a))),0)
      tri(A[r],B[r],A[r+1],.79+.058*r)
      tri(B[r],B[r+1],A[r+1],.893+.04*r)
    }
    // The vertical lower rock is the collision face. The receding top
    // is behind it, so a shot over a low portion must stay unobstructed.
    ctx.hull(f,m,-.51,step,1.02,Math.min(A[2][1],B[2][1])-hAt(m))
    if(i===0||i===n-1){
      const profile=i===0?A:B
      for(let j=1;j<4;j++)ctx.mesh.tri(profile[0],profile[j],profile[j+1],C.iron)
    }
    if((t+3*i)%4===1){
      const tree=f.local(m,-5,0,hi-.73)
      tree.pipe([0,0,0],[0,7,0],.183,C.wood,0,5,.063)
      for(let h=0;h<4;h++)tree.pipe([0,2.3+h*1.11,0],[0,5+h*1.05,0],2.18-h*.352,h%2?C.moss:C.leaf,0,6,.045,true)
    }
  }
}
function inside(ring,x,z){
  let ok=false
  for(const [,a,b,c,d] of ring)
    if((b>z)!==(d>z)&&x<(c-a)*(z-b)/(d-b)+a)ok=!ok
  return ok
}
module.exports={rim,rings,inside}
