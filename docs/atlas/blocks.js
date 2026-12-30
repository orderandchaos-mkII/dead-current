'use strict'
// Roofs are features, not point markers. Pick the actual rotated rectangle
// and draw each doorway in the same local frame that made the game wall.
Field.blocks=function(d,landmarks){
  const keys={
    interior:['Enterable','#ff937d'],foyer:['Ground floor only','#97dfbe'],sealed:['Sealed','#d3baa0']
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
    const solids=h.solids.map(([x,z,w,d])=>[(x-h.x)*c+(z-h.z)*s,(z-h.z)*c-(x-h.x)*s,w,d])
    // Adjacent bays share an edge. Cancel both copies to draw just the
    // outside perimeter, including recesses and loading bays.
    const border=new Map()
    for(const [x,z,w,d] of solids){
      const u=x-w/2,v=z-d/2,a=u+w,b=v+d
      for(const [x1,y1,x2,y2] of [[u,v,a,v],[a,v,a,b],[a,b,u,b],[u,b,u,v]]){
        const id=[x1+x2,y1+y2].map(n=>Math.round(n*100)).join(',')
        if(!border.delete(id))border.set(id,[x1,y1,x2,y2])
      }
    }
    return {...h,solids,edges:[...border.values()],name,near:place.id,layer:'building',c,s,r,doors,reach:Math.hypot(h.w,h.d)/2,
      type:keys[h.access][0],colour:keys[h.access][1]}
  })
  const homes=Object.fromEntries(plots.map(h=>[h.id,h]))
  for(const h of plots)if(h.pin)homes[h.pin]=h
  const quantity=(n,unit)=>n+' '+unit+(n===1?'':'s')
  const access=Object.entries(keys).filter(([kind])=>plots.some(h=>h.access===kind))
  const open=plots.every(h=>h.access==='interior')
  const label=open?'Enterable buildings':'Buildings'
  // The Highcross skyline includes sealed towers. Count only the
  // floors and doors that a raider can actually reach.
  const enterable=plots.filter(h=>h.access!=='sealed')
  const floors=enterable.reduce((sum,h)=>sum+h.floors,0)
  const entrances=enterable.reduce((sum,h)=>sum+h.doors.length,0)
  const summary=quantity(floors,'floor')+' · '+quantity(entrances,'entrance')
  // A colour key only adds information when the district has different access types.
  const key=access.length>1?`<div class="roof-key">${access.map(([kind,[k,c]])=>
    `<span style="--wash:${c}">${k} <b>${plots.filter(h=>h.access===kind).length}</b></span>`).join('')}</div>`:''
  function at(x,z,allowed){
    return plots.find(h=>{
      const u=x-h.x,v=z-h.z
      return (!allowed||allowed.includes(h)) && h.solids.some(([x,z,w,d])=>
        Math.abs(h.c*u+h.s*v-x)<=w/2 && Math.abs(h.c*v-h.s*u-z)<=d/2)
    })
  }
  function details(p){
    const h=p.layer==='building'?p:homes[p.id]
    if(!h)return ''
    const count=h.doors.length,n=h.doors.filter(a=>a.gate>=0).length
    const lock=d.markers.find(q=>q.layer==='lock'&&q.inside===h.id)
    const desc=h.access==='sealed'?'No entry':quantity(count,'entrance')+(lock?' · Locked':n?' · '+n+' sliding':'')
    const floors=h.height?Number(h.height.toFixed(1))+' m tall':quantity(h.floors,'floor')
    const directory=h.rooms?.length>1?h.rooms.map((room,i)=>
      `<div class="floor-row"><b>${i?'L'+i:'G'}</b><span>${room}</span></div>`).join(''):''
    const ground=(kind,index)=>{
      const plot=kind==='plot',name=(plot?d.land.parcels:d.land.shared)[index].name
      const action=plot?'Show whole plot':'Show shared space'
      return `<button type="button" class="ground-row ${kind}" data-${kind}="${index}" aria-label="${action} · ${name}">
        <b>${plot?'Plot':'Shared'}</b><span>${name}</span>${Field.icon('focus')}</button>`
    }
    const access=lock?`<button type="button" class="ground-row" data-pin="${lock.id}"><b>${Field.icon('lock')}</b><span>${lock.keyName}</span>${Field.icon('next')}</button>`:''
    const site=access+ground('plot',h.parcel)+h.courts.map(i=>ground('court',i)).join('')
    const paths=count?'<div class="door-paths">Paths to entrances</div>':''
    const levels=h.staircase?`<button class="steps" data-pin="${h.staircase}" title="Stairs and floor plans" aria-label="${floors} · Stairs and floor plans">${Field.icon('stair')}${floors}${Field.icon('next')}</button>`:`<span>${floors}</span>`
    return `<div class="structure" style="--wash:${h.colour}"><div><strong>${h.type}</strong><span>${desc}</span></div>
      <div><span>${Number(h.w.toFixed(1))} × ${Number(h.d.toFixed(1))} m</span>${levels}</div>${site}${paths}${directory}</div>`
  }
  function outline(t,h,X,Y,scale,on){
    t.save()
    t.translate(X,Y);t.rotate(h.r)
    if(on){
      t.beginPath()
      for(const [x,z,w,d] of h.solids)t.rect((x-w/2)*scale,(z-d/2)*scale,w*scale,d*scale)
      t.fillStyle=h.colour+'40';t.fill()
    }
    t.beginPath()
    for(const [x,z,u,v] of h.edges){t.moveTo(x*scale,z*scale);t.lineTo(u*scale,v*scale)}
    if(on){t.strokeStyle='#101418';t.lineWidth=4.4;t.stroke()}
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
  function surroundings(t,h,X,Y,scale){
    // The outline describes ownership. Only a surveyed wall or fence
    // receives a solid line. Leave the gate and broken bays open.
    const parcel=d.land.parcels[h.parcel]
    const trace=xy=>{
      t.moveTo(X(xy[0]),Y(xy[1]))
      for(let i=2;i<xy.length;i+=2)t.lineTo(X(xy[i]),Y(xy[i+1]))
    }
    t.save()
    const area=(site,colour)=>{
      t.beginPath()
      for(const polygon of site.rings)for(const ring of polygon){trace(ring);t.closePath()}
      t.fillStyle=colour+'20';t.fill('evenodd')
      t.strokeStyle=colour+'cf';t.lineWidth=1.35;t.setLineDash([5,4]);t.stroke();t.setLineDash([])
    }
    area(parcel,'#ffcb8b')
    for(const i of h.courts)area(d.land.shared[i],'#b3e596')
    if(scale>1.2){
      for(const [kind,height,xy] of d.land.edges){
        if(Math.hypot(h.x-xy[0],h.z-xy[1])>h.reach+47)continue
        if(['gate','slide','break','torn','scar'].includes(kind))continue
        t.beginPath();trace(xy)
        t.lineWidth=height>=1.5?4:3;t.strokeStyle='#081619';t.stroke()
        t.lineWidth=height>=1.5?2:1.25;t.strokeStyle='#d6cbb5';t.stroke()
      }
    }
    t.beginPath()
    for(const path of h.paths)trace(path)
    t.lineWidth=4.5;t.strokeStyle='#0a2229e8';t.stroke()
    t.lineWidth=2.15;t.strokeStyle='#79ffe0';t.stroke()
    for(const path of h.paths){
      t.beginPath();t.arc(X(path.at(-2)),Y(path.at(-1)),3.3,0,2*Math.PI)
      t.fillStyle='#79ffe0';t.fill();t.lineWidth=1.4;t.strokeStyle='#062225';t.stroke()
    }
    t.restore()
  }
  function draw(t,sx,sy,px,sw,sh,all,match,selected,hover){
    const chosen=p=>p?.layer==='building'?p:homes[p?.inside||p?.id]
    const active=chosen(selected),over=chosen(hover)
    const drawOne=(h,on)=>{
      const x=sx(h.x),y=sy(h.z),r=h.reach*px+12
      if(x+r<0||x-r>sw||y+r<0||y-r>sh)return
      outline(t,h,x,y,px,on)
    }
    if(active)surroundings(t,active,sx,sy,px)
    if(all||match)for(const h of match||plots)if(h.layer==='building'&&h!==active&&h!==over)drawOne(h,false)
    if(active)drawOne(active,true)
    if(over&&over!==active)drawOne(over,true)
  }
  const pop=h=>`<span class="block-type" style="--wash:${h.colour}">${h.type}</span>`
  return {plots,details,label,summary,key,at,draw,pop}
}
