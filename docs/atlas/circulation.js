// Building metres from the same plan as the playable stair. The arrows
// point uphill. A divided stair has two real exits, and the centre of a
// lightwell is open. Avoid a single opaque symbol over the whole lobby.
function floorElement(parent,tag,attrs,text) {
  const el=document.createElementNS('http://www.w3.org/2000/svg',tag)
  for(const [k,v] of Object.entries(attrs))el.setAttribute(k,v)
  if(text)el.textContent=text
  parent.append(el)
  return el
}
function drawFurnishedFloor(root,book,index,points,selected) {
  const add=floorElement,{levels,size:[w,d],entrances,route}=book
  const room=levels[index]
  const wall='#132732'
  const line=(x1,y1,x2,y2,stroke,width,parent=root)=>
    add(parent,'line',{x1,y1,x2,y2,stroke,'stroke-width':width})
  add(root,'rect',{width:w,height:d,fill:'#faf9f2'})
  for(let i=3;i<w;i+=3)line(i,0,i,d,'#dadfdc',.03)
  for(let i=3;i<d;i+=3)line(0,i,w,i,'#dadfdc',.03)
  for(const [x,y,u,v] of room.walls)line(x,y,u,v,wall,.18)
  if(!index)for(const [x,y,nx,ny] of entrances){
    const angle=Math.atan2(nx,-ny)*180/Math.PI
    add(root,'path',{d:'M-.48 -.95H.48L0 -.15Z',fill:'#00755e',
      transform:'translate('+x+' '+y+') rotate('+angle+')'})
  }
  for(const [list,fill,stroke] of [[room.kit,'#d8deda','#82969a'],[room.equipment,'#94a6b1','#526066'],[room.solid,wall,wall]]){
    for(const [x,y,width,height,theta] of list){
      add(root,'rect',{x:-width/2,y:-height/2,width,height,fill,stroke,'stroke-width':.04,
        transform:'translate('+x+' '+y+') rotate('+(-theta*180/Math.PI)+')'})
    }
  }
  drawCirculation(root,route,index,levels.length)
  for(const [x,y,u,v,key] of room.stock){
    const pin=add(root,'g',{})
    add(pin,'title',{},points?points[key].name:key)
    const dot=(cx,cy,r,fill)=>add(pin,'circle',{cx,cy,r,fill})
    line(x,y,u,v,'#92203e',.075,pin)
    if(points) {
      pin.setAttribute('data-search',key)
      pin.setAttribute('role','button')
      pin.setAttribute('tabindex','0')
      pin.setAttribute('aria-label',points[key].name+' · '+key)
      add(pin,'circle',{cx:x,cy:y,r:.73,fill:'transparent'})
      if(selected===key) add(pin,'circle',{cx:x,cy:y,r:.68,fill:'none',stroke:'#9b153e','stroke-width':.12})
    }
    const k=points?1.45:1
    dot(x,y,.26*k,'#fff')
    dot(x,y,.205*k,'#ca1849')
    dot(u,v,.15*k,'#9b2546')
    dot(u,v,.085*k,'#fffbf0')
  }
}
function drawCirculation(root,plan,level,levels) {
  const add=floorElement
  const group=add(root,'g',{'aria-label':plan.form+' stair'})
  add(group,'title',{},plan.form+' stair · '+plan.risers+' risers per flight')
  const ink='#263c57',edge='#456582'
  const line=(p,d,stroke=ink,w=.06)=>add(p,'path',{d,fill:'none',stroke,'stroke-width':w})
  if(plan.lift) {
    const {shaft,lobby,door,kind}=plan.lift
    function floorRect([x,y,w,h,a],attrs) {
      const g=add(group,'g',{transform:'translate('+x+' '+y+') rotate('+(-a*180/Math.PI)+')'})
      add(g,'rect',{x:-w/2,y:-h/2,width:w,height:h,...attrs})
      return g
    }
    const apron=floorRect(lobby,{fill:'#e8bf7340',stroke:'#ae7626','stroke-width':.05,'stroke-dasharray':'.16 .1'})
    add(apron,'title',{},'Keep clear')
    const bay=floorRect(shaft,{fill:'#f5e0b4',stroke:ink,'stroke-width':.09})
    add(bay,'title',{},kind+' · closed')
    const w=shaft[2]*.5-.06,h=shaft[3]*.5-.06
    line(bay,'M'+(-w)+' '+(-h)+'L'+w+' '+h+' M'+w+' '+(-h)+'L'+(-w)+' '+h,edge,.055)
    line(bay,'M'+(-door*.5)+' '+(shaft[3]*.5)+'h'+door,'#a85615',.16)
  }
  for(const [x,y,w,h,a] of plan.holes) {
    add(group,'rect',{x:-w/2,y:-h/2,width:w,height:h,fill:ink,
      transform:'translate('+x+' '+y+') rotate('+(-a*180/Math.PI)+')'})
  }
  for(const [[x,y],[u,v],width,from,to] of plan.runs) {
    const l=Math.hypot(u-x,v-y)
    const g=add(group,'g',{transform:'translate('+x+' '+y+') rotate('+Math.atan2(v-y,u-x)*180/Math.PI+')'})
    add(g,'rect',{x:0,y:-width/2,width:l,height:width,fill:from===to?'#e0e7f0':'#c8deec',stroke:edge,'stroke-width':.035})
    if(from===to)continue
    for(let j=1;j<plan.risers-1;j++)line(g,'M'+l*j/(plan.risers-1)+' '+(-width/2)+'v'+width,edge,.035)
    const tip=l-.18
    const d='M.18 0H'+tip+' m-.28 -.2L'+tip+' 0l-.28 .2'
    line(g,d,'#fff',.18)
    line(g,d,ink,.09)
  }
  for(const [[x,y],[u,v],gate] of plan.guards) {
    if(gate===1&&level>0 || gate===2&&level+1<levels)continue
    line(group,'M'+x+' '+y+'L'+u+' '+v,ink,.105)
  }
}
