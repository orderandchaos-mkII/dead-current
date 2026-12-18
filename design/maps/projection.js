// Keep the hand-lettered 1000 × 550 artwork coordinate system separate
// from metres. Route costs, times, building plans and hit testing use
// survey coordinates. Only the final pass uses poster units.
'use strict'
const Paper=(()=>{
  const [x0,y0,s]=Survey.results.K.d.frame
  const x=a=>(a-x0)/s,y=b=>(b-y0)/s
  const metres=p=>({x:x0+p.x*s,y:y0+p.y*s})
  const point=([a,b])=>[x(a),y(b)]
  const mark=p=>({...p,x:x(p.x),y:y(p.y)})
  const path=line=>line.map(point)
  const walls=a=>({...mark(a),walls:a.walls.map(([u,v,i,j])=>[x(u),y(v),x(i),y(j)])})
  const box=a=>({...mark(a),w:a.w/s,h:a.h/s})
  const pin=p=>({...mark(p),building:box(p.building),target:mark(p.target),inRoom:mark(Frames.point(p))})
  const cache=new WeakMap()
  function project(g,b){
    if(cache.has(g))return cache.get(g)
    const {d}=g,f=b.fabric
    const district={...d,places:d.places.map(mark),starts:path(d.starts),exits:d.exits.map(walls),
      cut:d.cut.map(([i,j,w])=>[x(i),y(j),w/s]),water:d.water.map(([n,w,l])=>[n,w/s,path(l)]),boat:point(d.boat)}
    const fabric={...f,parcels:f.parcels.map(walls),yards:f.yards.map(walls),
      widths:Object.fromEntries(Object.entries(f.widths).map(([k,w])=>[k,w/s]))}
    const book={...b,d:district,fabric,plan:{houses:b.plan.houses.map(box)},
      access:{fronts:b.access.fronts.map(path),arrivals:Object.fromEntries(Object.entries(b.access.arrivals)
        .map(([k,a])=>[k,{links:a.links.map(path),path:path(a.path)}]))}}
    const graph={...g,d:district,cache:g.cache.map(mark),forks:g.forks.map(mark),
      nodes:Object.fromEntries(Object.entries(g.nodes).map(([k,n])=>[k,mark(n)])),
      edges:g.edges.map(e=>({...e,path:path(e.path),m:e.m/s}))}
    const output=[graph,book]
    cache.set(g,output)
    return output
  }
  return {x,y,s,project,point,mark,box,metres,pin,path}
})()
