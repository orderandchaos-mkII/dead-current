'use strict'
// Roofs are features, not point markers. Pick the actual rotated rectangle
// and draw each doorway in the same local frame that made the game wall.
Field.blocks=function(d,landmarks){
  const keys={
    interior:['Interior','#ff937d'],foyer:['Street interior','#97dfbe'],sealed:['Sealed','#d3baa0']
  }
  const title={flats:'Apartments',store:'Shop',room:'Works',house:'House',shed:'Storehouse',farm:'Farm building',plant:'Plant',civic:'Civic building'}
  const near=(a,b)=>(a.x-b.x)**2+(a.z-b.z)**2
  const plots=d.footprints.map(h=>{
    const r=h.angle*Math.PI/180,c=Math.cos(r),s=Math.sin(r)
    const place=landmarks[h.pin]||d.sites.reduce((a,b)=>near(a,h)<near(b,h)?a:b)
    const name=h.pin?place.name:h.use||title[h.kind]||'Building'
    const doors=h.doors.map(([x,z,nx,nz,width,gate])=>({
      x:(x-h.x)*c+(z-h.z)*s,z:-(x-h.x)*s+(z-h.z)*c,
      angle:Math.atan2(nz,nx)-r,width,gate
    }))
    return {...h,name,near:place.id,layer:'building',c,s,r,doors,reach:Math.hypot(h.w,h.d)/2,
      type:keys[h.access][0],colour:keys[h.access][1]}
  })
  const homes=Object.fromEntries(plots.filter(h=>h.pin).map(h=>[h.pin,h]))
  const labels=Object.entries(keys).filter(([kind])=>plots.some(h=>h.access===kind)).map(([kind,[k,c]])=>
    `<span style="--wash:${c}">${k} <b>${plots.filter(h=>h.access===kind).length}</b></span>`).join('')
  const key=`<div class="roof-key">${labels}</div>`
  function at(x,z,allowed){
    return plots.find(h=>{
      const u=x-h.x,v=z-h.z
      return Math.abs(h.c*u+h.s*v)<=h.w/2 && Math.abs(h.c*v-h.s*u)<=h.d/2 && (!allowed||allowed.includes(h))
    })
  }
  function details(p){
    const h=p.layer==='building'?p:homes[p.id]
    if(!h)return ''
    const count=h.doors.length,n=h.doors.filter(a=>a.gate>=0).length
    const desc=h.access==='sealed'?'No entry':count+' entrance'+(count===1?'':'s')+(n?' · '+n+' sliding':'')
    return `<div class="structure" style="--wash:${h.colour}"><div><strong>${h.type}</strong><span>${desc}</span></div>
      <div><span>${Number(h.w.toFixed(1))} × ${Number(h.d.toFixed(1))} m</span><span>${h.access==='sealed'&&h.floors>1?h.floors+' storeys':h.floors>1?'Two levels':title[h.kind]}</span></div></div>`
  }
  function outline(t,h,X,Y,scale,on){
    t.save()
    t.translate(X,Y);t.rotate(h.r)
    const w=h.w*scale,l=h.d*scale
    t.beginPath();t.rect(-w/2,-l/2,w,l)
    if(on){
      t.fillStyle=h.colour+'40';t.fill()
      t.strokeStyle='#101418';t.lineWidth=4.4;t.stroke()
    }
    t.strokeStyle=on?'#fff6df':h.colour+'da';t.lineWidth=on?2:.95;t.stroke()
    if(on||scale>1.95)for(const q of h.doors){
      t.save();t.translate(q.x*scale,q.z*scale);t.rotate(q.angle)
      const u=Math.max(3,q.width*scale*.5)
      // Width follows the actual clear opening. The arrow points inside.
      const r=on?8:5
      t.beginPath();t.moveTo(0,-u);t.lineTo(0,u)
      t.strokeStyle='#071114';t.lineWidth=5;t.stroke()
      t.strokeStyle=q.gate>=0?'#ffd283':'#edfff8';t.lineWidth=2.5;t.stroke()
      t.beginPath();t.moveTo(2,0);t.lineTo(2+r,-r*.72);t.lineTo(2+r,r*.72);t.closePath()
      t.strokeStyle='#0e121a';t.lineWidth=2.4;t.stroke()
      t.fillStyle=q.gate>=0?'#ffd283':'#edfff8';t.fill()
      t.restore()
    }
    t.restore()
  }
  function draw(t,sx,sy,px,sw,sh,all,match,selected,hover){
    const chosen=p=>p?.layer==='building'?p:homes[p?.id]
    const active=chosen(selected),over=chosen(hover)
    const drawOne=(h,on)=>{
      const x=sx(h.x),y=sy(h.z),r=h.reach*px+12
      if(x+r<0||x-r>sw||y+r<0||y-r>sh)return
      outline(t,h,x,y,px,on)
    }
    if(all||match)for(const h of match||plots)if(h.layer==='building'&&h!==active&&h!==over)drawOne(h,false)
    if(active)drawOne(active,true)
    if(over&&over!==active)drawOne(over,true)
  }
  const pop=h=>`<span class="block-type" style="--wash:${h.colour}">${h.type}</span>`
  return {plots,details,key,at,draw,pop}
}
