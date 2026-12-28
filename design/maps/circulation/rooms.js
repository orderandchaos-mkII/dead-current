// Fitted floors share their coordinates with the district guide. Keep the
// search position and the stance separate, particularly on shop counters.
function showFloor(box, site, index) {
  const b=floors[site], floor=b.levels[index], [w,d]=b.size
  const scale=Math.min(474/w,351/d)
  const label=survey[site].floors[index]
  const name=(index?'Level '+index:'Ground')+' · '+label
  const root=document.getElementById(box)
  root.previousElementSibling.querySelector('h2').textContent=name
  root.previousElementSibling.querySelector('.scale').textContent=floor.stock.length+
    (floor.stock.length===1?' search':' searches')
  root.innerHTML=svg(508,390,name,group('translate('+
    ((508-w*scale)/2)+' '+((374-d*scale)/2)+') scale('+scale+')','')+ruler(12,384,scale,6))
  drawFurnishedFloor(root.firstChild.firstChild,b,index)
  root.setAttribute('aria-label','Enlarge '+name)
  const counts=new Map()
  for(const [,,,,item] of floor.stock)counts.set(item,(counts.get(item)||0)+1)
  root.nextElementSibling.textContent=counts.size?
    Array.from(counts,([item,n])=>item+(n>1?' × '+n:'')).join(' · '):'No search points on this floor.'
}

function showBuilt(id,level) {
  const {route}=floors[id]
  const image=document.getElementById('photo')
  image.src=typeof nativeShots==='undefined'?'views/'+id+'.webp':nativeShots[id]
  image.alt=survey[id].name+' · stair as seen in the native game'
  const label=document.getElementById('shaftLabel')
  if(route.lift) {
    const {kind,shaft,door}=route.lift
    const type=kind==='Dumbwaiter'?kind:kind+' lift'
    label.textContent=type+' · '+m(shaft[2])+' × '+m(shaft[3])+' shaft · '+mm(door)+' doors · out of service'
  } else label.textContent='Stair access only'
  showFloor('floorA',id,level)
  showFloor('floorB',id,level+1)
}
