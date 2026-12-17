// Waypoints carry names where a real decision is possible. Intermediate
// vertices follow a kerb, rail or foot trail and are never implicit joins.
function network(d,blueprint){
  const pts={},edges=[],sides={},routes=[],forks=[],spans=[],cache=[]
  function site(id,x,y,type='bend',name=''){
    if(pts[id]||!Number.isFinite(x+y))throw Error('Duplicate or bad site '+id)
    pts[id]={id,x,y,type,name}
    return id
  }
  const pos=(xy)=>xy.split(',').map(Number)
  function way(kind,line,tag='',purpose='',extra={}){
    const sections=[]
    let a,path=[]
    for(let token of line.trim().split(/\s+/)){
      if(/^\d/.test(token)){path.push(pos(token));continue}
      const [id,at]=token.split('@')
      if(at)site(id,...pos(at))
      if(!pts[id])throw Error('Undefined '+token+' in '+line)
      if(a){
        if(a===id||sides[a+':'+id])throw Error('Duplicate link '+a+':'+id)
        sections.push(edges.length)
        edges.push({a,b:id,path,kind,...extra})
        sides[a+':'+id]=sides[id+':'+a]=true
      }
      path=[];a=id
    }
    if(path.length||!sections.length)throw Error('Bad route '+line)
    if(tag)routes.push({kind,name:tag,purpose,sections})
  }
  const trail=(line)=>way('path',line)
  for(const [i,p] of d.starts.entries())site('P'+i,...p,'spawn',(i<3?'West ':'East ')+(i%3+1))
  for(const [i,e] of d.exits.entries()){
    site('X'+i,e.x,e.y,'exit',e.name)
    site('A'+i,...e.apron)
    site('T'+i,...e.inner.at(-1))
    way('path','X'+i+' '+e.outer.join(' ')+' A'+i)
    way('path','X'+i+' '+e.inner[0]+' T'+i)
  }
  for(const p of d.places)site(p.id,p.x,p.y,'place',p.name)
  site('boat',d.boat[0],d.boat[1],'boat',d.boat[2])
  // Each waterway has a fast, visible line and a slower passage with
  // a different sound, arrival angle and piece of hard cover.
  for(let i=0;i<6;i++){
    const [left,right,lowA,lowB,kind,step,path,quiet]=d.spans[i]
    const a=site('W'+i,...left,'bank'),b=site('E'+i,...right,'bank')
    const u=site('B'+i,...lowA,'bank'),v=site('D'+i,...lowB,'bank')
    const m=(x,y)=>.5*(x+y)
    forks.push({x:m(left[0],right[0]),y:m(left[1],right[1]),a,b,u,v})
    way(kind,a+' '+(path||'')+' '+b,'','',{gate:i,deck:true,watch:[24,42,52,54,39,26][i]})
    way('board',u+' '+(quiet||'')+' '+v,'','',{gate:i,deck:false,watch:[4,4,4,5,3,5][i],delay:step})
  }
  for(const [i,c] of d.drops.entries())cache.push(site('C'+i,...c,'cache','Dead drop '+(i+1)))
  blueprint({site,way,trail})
  for(const [i,[l,r]] of d.bends.entries()){
    const f=forks[i]
    f.left=l;f.right=r
    for(const [x,y] of [[l,f.a],[l,f.u],[r,f.b],[r,f.v]])if(!sides[x+':'+y])throw Error('No branch '+x+' '+y)
  }
  for(const [key,label] of Object.entries(d.stops)){
    const p=pts[key]
    if(!p||p.type!=='bend')throw Error('Bad stop '+key)
    p.name=label;p.type='rest'
  }
  for(const [id,p] of Object.entries(pts)){
    const connections=edges.filter(e=>e.a===id||e.b===id)
    if(!connections.length||p.x<0||p.y<0||p.x>1000||p.y>550)throw Error('Disconnected point '+id)
    if(p.type==='place'&&connections.length!==3)throw Error('Door count '+id)
  }
  // A bank assignment follows connected streets. It must stay constant
  // until a marked crossing is traversed, even at a meander.
  const bank={}
  function visit(start,i){
    const stack=[start]
    while(stack.length){
      const n=stack.pop()
      if(n in bank){if(bank[n]!==i)throw Error('Unmarked way across '+n);continue}
      bank[n]=i
      for(const e of edges)if(e.gate==null&&(e.a===n||e.b===n))stack.push(e.a===n?e.b:e.a)
    }
  }
  visit('P0',0);visit('P3',1)
  for(const [id,node] of Object.entries(pts)){
    node.bank=bank[id]
    if(node.bank===undefined)throw Error('Island '+id)
  }
  return {points:Object.values(pts),edges,cache,forks,routes}
}
module.exports=network
