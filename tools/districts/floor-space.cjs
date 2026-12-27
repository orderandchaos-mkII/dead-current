// The floor book is in building metres. Shutters, cameras, loot and
// manufacturing equipment come from the north-up world survey.
'use strict'
const assert=require('node:assert/strict')
function space(x,z,w,d,theta){
  const c=Math.cos(theta),s=Math.sin(theta)
  const vector=(u,v)=>[c*u+s*v,c*v-s*u]
  function local([u,v,...rest]){
    const [a,b]=vector(u-x,v-z)
    return [a+w/2,b+d/2,...rest]
  }
  function inside(point){
    const [a,b]=local(point)
    return a>=0 && a<=w && b>=0 && b<=d
  }
  function camera([a,b,u,v]){
    return [...local([a,b]),...local([u,v])]
  }
  return {x,z,w,d,theta,local,vector,inside,camera}
}
function lot([[x,z],[u,v],[r,b],[m,n]]){
  const w=Math.hypot(u-x,v-z),d=Math.hypot(r-u,b-v)
  const f=space((x+r)/2,(z+b)/2,w,d,Math.atan2(v-z,u-x))
  const [dx,dz]=f.local([m,n])
  assert(w>0&&d>0&&Math.hypot(dx,dz-d)<.005,'Invalid district footprint')
  return f
}
module.exports={space,lot}
