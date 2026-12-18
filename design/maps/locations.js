'use strict'
const Locations=(()=>{
  const pairs={
    K:['pine-and-glass','rail-and-weighbridge','siphon-and-ash','railway-and-farm','ferry-and-flood','freight-roads'],
    S:['charcoal-and-boom','intake-and-bell','drowned-and-stakes','dredge-and-pyre','sluice-and-reed','timber-roads']
  }
  const pic=(path,name)=>`<a class="plate" href="${path}" title="Open full study"><img alt="${name}" loading="lazy" width="1024" height="1024" src="${path}"></a>`
  const image=(k,label)=>pic('../../art/districts/approaches/'+k+'.png',label)
  const head=(name,sub)=>`<div class="cap red">${sub}</div><h2>${name}</h2>`
  function diagram(g,f,lot,source,detail=false){
    const {x,y}=source,p=Survey.profiles[lot.material],radius=detail?25:32
    let svg=`<svg class="plotlet" viewBox="${x-radius} ${y-radius} ${radius*2} ${radius*2}" role="img" aria-label="Plan of ${source.name}. North is up."><rect x="${x-radius}" y="${y-radius}" width="${radius*2}" height="${radius*2}" fill="#1c1c2c"/>`
    const line=(points,w,c,dash='')=>`<polyline points="${points.join(' ')}" stroke-width="${w}" stroke="${c}" fill="none" stroke-linejoin="round" ${dash?'stroke-dasharray="'+dash+'"':''}/>`
    const circle=(xx,yy,r,c)=>`<circle cx="${xx}" cy="${yy}" r="${r}" fill="${c}"/>`
    const label=(xx,yy,text,c,size=2.1,align='middle')=>`<text x="${xx}" y="${yy}" font-family="Led,monospace" font-size="${size}" text-anchor="${align}" fill="${c}">${text}</text>`
    for(let i=-3;i<=3;i++)for(const j of [-1,1]){
      svg+=line(j<0?[[x+i*10,y-radius],[x+i*10,y+radius]]:[[x-radius,y+i*10],[x+radius,y+i*10]],.12,'#3b3249')
    }
    for(const e of g.edges){
      if(!e.path.some(([u,v])=>Math.hypot(x-u,y-v)<=radius*3))continue
      const k=f.kind[e.id]
      svg+=line(e.path,f.widths[k],k==='path'?'#665575':k==='rail'?'#48384f':'#516572')
      svg+=line(e.path,.2,'#acc0c3','1.2 .9')
    }
    if(source.size){
      const [w,h]=source.size
      svg+=`<rect x="${x-w/2}" y="${y-h/2}" width="${w}" height="${h}" stroke="#c1b8d9" stroke-width=".45" fill="#49425b"/>`
      svg+=label(x,y+1,source.id,'#f7efdc',2.5)
      for(const [m,[xx,yy]] of [source.caseAt,source.benchAt,source.relicAt].entries()){
        svg+=circle(xx,yy,1.17,'#0c1019')+circle(xx,yy,.86,['#f2fff6','#71ffce','#ff7393'][m])
      }
    }else svg+=circle(x,y,1.5,'#76f3bd')
    for(const [x0,y0,x1,y1] of lot.walls){
      const n=Math.ceil(Math.hypot(x1-x0,y1-y0)/p.bay)
      svg+=line([[x0,y0],[x1,y1]],1.3,'#110f16')+line([[x0,y0],[x1,y1]],Math.max(.47,p.thick),p.colour)
      for(let i=0;i<=n;i++)svg+=circle(x0+(x1-x0)*i/n,y0+(y1-y0)*i/n,.48,p.colour)
    }
    for(const [i,a] of (lot.openings||[]).entries()){
      svg+=circle(a.x,a.y,1.74,'#80fbd2')+label(a.x,a.y+.8,i+1,'#1e1722',2.4)
    }
    const left=x-radius+2,base=y+radius-2
    return svg+line([[left,base-.85],[left,base],[left+10,base],[left+10,base-.85]],.25,'#fff9ea')+
      label(left+5,base-1.6,'10 m','#fff9ea',1.7)+label(x+radius-3,y-radius+4,'N ↑','#fff9ea')+'</svg>'
  }
  function render(g,b){
    const {d,fabric:f,result:r}=b,plates=pairs[d.key],s=d.key==='S'
    const names=Object.keys(f.counts)
    const sum=k=>Math.round(Object.values(f.counts).reduce((n,row)=>n+row[k],0)).toLocaleString('en-GB')
    const yards=s?['charcoal-and-trimmer','hut-and-winch','orchard-and-salt']:['frost-and-ballast','scale-and-garage','pond-and-dock']
    const chapters=['Sites','Crossings','Exits','Roads','Walls','Starts']
    let html=`<nav class="chapters">${chapters.map(c=>`<a href="#art" data-part="${c}">${c}</a>`).join('')}</nav>
      <p class="strap">${d.strap}</p>
      <div class="lochead" id="loc-Sites">${head('The compounds','01   /   Existing district studies')}</div>
      <p>Each pair shows the street and the room beyond it. Open the painting for the original. Each 64 m plan preserves the old building footprint, with paths to the three entries. <strong>White</strong> marks a container, <span class="mint">mint</span> a work surface and <span class="red">pink</span> a relic fixture.</p>`
    html+=d.places.map((a,i)=>{
      const lot=f.parcels[i]
      return `<article id="plate-${a.id}" class="sheet">${pic(a.image,a.name+' exterior and interior')}
        ${diagram(g,f,lot,a)}
        <div class="copy stack">${head(a.name,a.id+'   /   '+a.landmark)}
        <p><strong>${lot.material}.</strong> ${lot.detail}</p>
        <div class="stack cuts">${lot.openings.map((o,i)=>`<span class="split"><span class="mint mono">0${i+1} / ${o.name}</span> <span class="cap">${f.widths[f.kind[o.edge]]} m ${f.kind[o.edge]}</span></span>`).join('')}</div>
        <p>${a.decision} ${a.retreat}</p><div><button class="inline" data-room="${a.id}">Plan a run ↗</button></div>
        </div></article>`
    }).join('')
    if(f.station)html+=`<article class="diptych">${pic(f.station.image,f.station.name+' exterior and interior')}<div class="stack">${head(f.station.name,'Along the lorry road')}
      <p>Drivers filled up before the duty weighbridge. The canopy is visible under the railway bank. Two dropped kerbs let a tanker turn off the road. Put the air line beside the tyres and sink the inspection drain between the pump islands.</p>
      <p>Keep everyday supplies in the kiosk. The best reason to cross this forecourt with a full bag is the line of sight under the pumps.</p></div></article>`
    html+=`<div class="lochead" id="loc-Crossings">${head('At the water','02   /   Art direction for each pair')}</div><div class="plates">`
    for(let i=0;i<3;i++){
      const a=d.rows.slice(i*2,i*2+2)
      html+=`<article id="plate-pass${i}" class="stack">${image(plates[i],a[0][0]+' above '+a[1][0])}
        ${a.map(([name,sound,line,l1,l2,r1,r2],j)=>`<div><h3>${2*i+j+1} · ${name}</h3><p>${line}</p><p class="small"><strong>${sound}.</strong> ${l1} and ${l2.toLowerCase()} to the west. ${r1} and ${r2.toLowerCase()} to the east.</p></div>`).join('')}</article>`
    }
    html+='</div>'
    html+=`<div class="lochead" id="loc-Exits">${head('The last few metres','03   /   Two regular exits for each start')}</div>
      <p>See the landmark early. Hide the hold itself behind a turn. The sightline study checks the middle and corners of a 1.8 m hold against the whole district. Its furthest clear sample is ${r.sight.far} m away. Each small plan is 50 m across.</p>`
    for(let i=0;i<=1;i++){
      const pair=d.exits.slice(2*i,2*i+2)
      html+=`<article class="exits sheet">${image(plates[3+i],pair[0].name+' above '+pair[1].name)}
        ${pair.map((e,j)=>`<div class="explain">${diagram(g,f,e,e,true)}<div class="stack">
          ${head(e.name,(j?'Below':'Above')+'   /   '+e.material)}
          <p><strong>${e.sign}</strong> ${e.detail}</p></div></div>`).join('')}</article>`
    }
    html+=`<article class="diptych">${image('last-service','Cable tender above and Bell skiff below')}<div class="stack">${head(d.boat[2],(s?'Below':'Above')+'   /   Last boat')}
      <p>${s?'The chapel chain runs back to a bell on the west bank. Three low planks are greasy with silt.':'The maintenance stair drops from the east bank. The winch keeps turning after the line goes slack.'}</p>
      <p>Last ferry chit. One optional boarding in the final two minutes. Call from the landing, wait behind the wall and feed the ticket through the punch on boarding. The small motor is quiet. The call carries across the water.</p>
      <p>Keep the two ordinary exits. Leave the crossing off the player’s exit list until the boat answers. No narrative objective depends on this boat.</p></div></article>`
    html+=`<div class="lochead" id="loc-Roads">${head('Before the flood','04   /   Roads and paths')}</div>
    <article class="diptych">${image(plates[5],s?'Timber yard and funeral lane':'Filling station and freight yard')}
    <div class="stack"><p>${d.notes[0]} ${d.notes[1]}</p>
    <p>${s?'The log pond feeds the boom below the mill. The intake takes a side channel. The ferry shed’s former route followed the basin behind the bus road.':'The orchard end of the signal line passes under the freight main. The storm drain skirts the bonded yard before passing below the stock road. The ferry sits on the eastern floodway.'}</p>
    <p>Kerbs run only along paved frontages. Drop them at each driveway. Let gravel sort into wheel tracks on unpaved roads. Follow the ruts with drains, culverts at the low points and short plank runs on the wet approaches. A footpath needs a reason to turn.</p></div></article>
    <div class="gates">${f.routes.map(r=>`<section><div class="cap">${r.kind} / ${f.widths[r.kind]} m</div><h3>${r.name}</h3><p>${r.purpose}</p></section>`).join('')}</div>
    <div class="lochead" id="loc-Walls">${head('Property lines','05   /   '+sum('metres')+' m of boundaries   /   '+sum('bays')+' bays')}</div>
    <p>Use full spans between posts. Turn the last panel into a return or brace. Stop the footing at the threshold. Keep enough clearance for a player to round each corner. Watch the approach through a mesh gate. At a solid return, check both sides before committing.</p>
    <div class="gates">${names.map(name=>{
      const v=Survey.profiles[name],n=f.counts[name]
      return `<section style="border-color:${v.colour}"><div class="cap">${v.h} m tall / ${Math.round(v.thick*1000)} mm / ${n.metres} m run</div><h3>${name}</h3><p>${v.form}</p><p><strong>Cover.</strong> ${v.cover}</p><p><strong>Sound.</strong> ${v.sound}</p></section>`
    }).join('')}</div>
    <div class="lochead" id="loc-Starts">${head('First impressions','06   /   Sight and footing')}</div>
    <p>The top view faces inland from the west. The lower one looks back from the east. The first stretch stays clear along each shoulder before the path forks.</p>
    <div class="plates">${yards.map((file,i)=>{
      const row=[f.yards[i],f.yards[i+3]]
      return `<article class="stack">${image(file,row[0].name+' above '+row[1].name)}${row.map((y,j)=>`<section><div class="cap">${j?'East':'West'} ${i+1}   /   ${y.material}</div><h3>${y.name}</h3><p>${y.detail}</p></section>`).join('')}<p class="small">Cross at ${d.rows[i*2][0]} or ${d.rows[i*2+1][0]}.</p></article>`
    }).join('')}</div>`
    return html
  }
  document.addEventListener('click',e=>{
    const id=e.target.closest('[data-part]')?.dataset.part
    if(id){e.preventDefault();document.getElementById('loc-'+id).scrollIntoView()}
  })
  return {render}
})()
