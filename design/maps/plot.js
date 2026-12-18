'use strict'
const Plot=(()=>{
  const ink='#0e111e',text='#fff2da',mint='#83ffcc',rose='#ff6389',ice='#98d9ff',amber='#ffdb85'
  const c=document.querySelector('#plot'),ctx=c.getContext('2d',{alpha:false})
  const texture=document.createElement('canvas')
  texture.width=c.width;texture.height=c.height
  let t=ctx,loaded=''
  function fill(x,y,w,h,colour){t.fillStyle=colour;t.fillRect(x,y,w,h)}
  function dot(x,y,r,colour,border=null,width=1.6){
    t.beginPath();t.arc(x,y,r,0,2*Math.PI)
    if(colour){t.fillStyle=colour;t.fill()}
    if(border){t.lineWidth=width;t.strokeStyle=border;t.stroke()}
  }
  function stroke(path,colour,w=1,dash=[],solid=false){
    t.beginPath();t.moveTo(...path[0])
    for(let i=1;i<path.length;i++)t.lineTo(...path[i])
    if(solid){t.closePath();t.fillStyle=colour;t.fill()}
    else{t.strokeStyle=colour;t.lineWidth=w;t.setLineDash(dash);t.stroke();t.setLineDash([])}
  }
  const line=(x,y,u,v,col,w,dash)=>stroke([[x,y],[u,v]],col,w,dash)
  function label(title,x,y,col=text,size=13,align='center',box=false,font='Led'){
    t.font=(font==='Space'?'bold ':'')+size+'px '+font+',sans-serif'
    t.textAlign=align;t.textBaseline='middle'
    const w=t.measureText(title).width
    if(box)fill(x-(align==='center'?w/2:align==='right'?w:0)-4,y-size*.68,w+8,size*1.32,'#100f1bef')
    t.fillStyle=col;t.fillText(title,x,y+1)
  }
  function geography(g,b){
    Ground.draw(texture,g,b,true)
    loaded=g.d.key
  }
  function route(g,a,col,dash=[],width=3.2){
    for(const e of a)stroke(g.edges[e].path,'#100f1da8',width+3)
    for(const e of a)stroke(g.edges[e].path,col,width,dash)
  }
  function position(g,trace,sec){
    for(const step of trace){
      const e=g.edges[step.edge]
      if(sec>step.end)continue
      const path=step.via===e.a?e.path:e.path.slice().reverse()
      let left=Math.max(0,(sec-step.begin)/(step.end-step.begin))*e.m
      for(let k=1;k<path.length;k++){
        const [x,y]=path[k-1],[u,v]=path[k],span=Math.hypot(u-x,v-y)
        if(left<=span)return [x+(u-x)*left/span,y+(v-y)*left/span]
        left-=span
      }
      return path.at(-1)
    }
    const e=g.edges[trace.at(-1).edge]
    return e.a===trace.at(-1).via?e.path.at(-1):e.path[0]
  }
  function draw({g,book,busy,route:run,minute,colour,alternate,chosen,closed,watch,special}){
    if(loaded!==g.d.key)geography(g,book)
    ;[g,book]=Paper.project(g,book)
    const d=g.d
    t.setTransform(1,0,0,1,0,0)
    t.drawImage(texture,0,0);t.setTransform(2,0,0,2,0,0)
    t.lineCap='round';t.lineJoin='round'
    const weight=book.traffic.visit
    if(busy){
      fill(0,0,1000,550,'#100e2099')
      for(const e of [...g.edges].sort((a,b)=>weight[a.id]-weight[b.id])){
        const n=weight[e.id]
        if(n>1)stroke(e.path,n>18?'#ff497d':n>10?'#ffa058':n>5?'#ffdf90b0':'#86dcffa0',Math.min(12,1+n*.34))
      }
    }
    for(const a of d.places){
      const hot=a.danger==='surge',nest=a.danger==='nest',post=a.danger==='post'
      if(hot||post||nest){
        const glow=hot?rose:nest?'#e499ff':amber,r=hot?54:nest?45:35
        const gradient=t.createRadialGradient(a.x,a.y,0,a.x,a.y,r)
        gradient.addColorStop(0,glow+'6d');gradient.addColorStop(1,glow+'05')
        dot(a.x,a.y,r,gradient)
        t.setLineDash([4,5]);dot(a.x,a.y,r,null,glow+'ad',1.5);t.setLineDash([])
      }
    }
    if(!busy){
      if(alternate)route(g,alternate.edges,ice,[7,6],3.3)
      run.legs.forEach((l,i)=>route(g,l.edges,i===0?text:colour,[],3.3))
    }
    if(special)for(const a of g.cache){
      stroke([[a.x-4,a.y],[a.x,a.y-4],[a.x+4,a.y],[a.x,a.y+4]],'#ffd26a',0,[],true)
    }
    for(const [i,f] of g.forks.entries()){
      const col=!busy&&i===closed?rose:!busy&&watch===i?amber:text
      const active=busy?chosen===i:run.gates.some(v=>v.id===i)
      dot(f.x,f.y,active?12.4:10.5,active?(busy?rose:colour):ink,active?ink:col,1.3)
      label(!busy&&i===closed?'×':String(i+1),f.x,f.y,active?ink:col,15)
      if(busy)label(book.traffic.spans[i].traffic+'%',f.x+20,f.y,amber,14,'left',true)
    }
    if(!busy){
      for(const a of run.stops.filter(t=>t.id[0]==='C')){
        const {x,y}=g.nodes[a.id];dot(x,y,5.2,colour,ink)
      }
    }
    const [bx,by]=d.boat
    dot(bx,by,6,ink,ice,1.55)
    line(bx-3,by,bx+3,by,ice,1.5)
    for(let i=0;i<6;i++){
      const [x,y]=d.starts[i],active=!busy&&run.spawn==='P'+i
      const s=i<3?1:-1
      stroke([[x-s*6,y-8],[x+s*9,y],[x-s*6,y+8]],active?text:'#a392ac',0,[],true)
      label((i<3?'W':'E')+(i%3+1),x+s*16,y,active?text:'#c3b9cd',13,i<3?'left':'right',true)
    }
    for(const [i,e] of d.exits.entries()){
      const left=i<2,elig=busy||Routes.exits(run.spawn).includes('X'+i)
      const col=elig?mint:'#aca1b5'
      fill(e.x-7,e.y-7,14,14,ink)
      t.strokeStyle=col;t.lineWidth=2;t.strokeRect(e.x-6,e.y-6,12,12)
      label(e.name.toUpperCase(),e.x+(left?15:-15),Math.max(15,Math.min(535,e.y)),col,14,left?'left':'right',true)
    }
    for(const a of d.places){
      const active=!busy&&run.stops.some(s=>s.id===a.id)
      const col=active?colour:text
      const y=a.y+(a.y>472||a.id==='K2'?-29:29)
      dot(a.x,a.y,6.2,col,ink,2)
      if(active)dot(a.x,a.y,11,null,col,1.4)
      label(a.name.toUpperCase(),a.x,y,col,14,'center',true,'Space')
    }
    if(!busy){
      const [x,y]=position(g,run.trace,minute)
      dot(x,y,10.5,'#090916ea',text,1.4);dot(x,y,5.6,colour)
    }
    const bar=100/Paper.s
    fill(418,2,bar+65,21,'#131221dc');line(431,12,431+bar,12,text,1.4)
    for(const u of [431,431+bar*.5,431+bar])line(u,9,u,15,text,1.5)
    label('100 m',441+bar,12,text,11,'left')
    label('↑ N',505+bar,12,text,12,'center',true)
  }
  function scale(all){
    t.setTransform(2,0,0,2,0,0)
    fill(0,0,1000,550,'#191923')
    const sets=[
      ['Current districts',172,172,text],['District trial',760,418,mint],['Customs',985,544,rose],
      ['Factory',138,143,rose],['Woods',1304,1292,rose],['Shoreline',1481,950,rose],
      ...[0,1,5].map(j=>[...all.arc[j].slice(0,3),ice])
    ]
    sets.forEach(([name,w,h,colour],i)=>{
      const x=i%3*328+19,y=Math.floor(i/3)*181+8
      const s=.098
      const cy=y+139
      for(let j=0;j<16;j++)line(x+j*9.8,cy-136,x+j*9.8,cy,'#64597255',.6)
      for(let j=0;j<14;j++)line(x,cy-j*9.8,x+147,cy-j*9.8,'#64597255',.6)
      fill(x,cy-h*s,w*s,h*s,colour+'52')
      t.strokeStyle=colour;t.lineWidth=1.45;t.strokeRect(x,cy-h*s,w*s,h*s)
      label(name,x+162,y+80,colour,15,'left',false,'Space')
      label(w+' × '+h+' m',x+162,y+102,text,13,'left')
      label(i<2?'BLOCKOUT':i<6?'STARTS + EXITS':'ORIENTED SPAN',x+162,y+127,'#bdb3ca',11,'left')
      line(x,y+161,x+305,y+161,'#53495f',.7)
    })
  }
  return {draw,scale,position}
})()
