// Survey the finished interior instead of guessing a height from an asset
// name. Horizontal surfaces and clutter are sampled in the building frame.
// The small grid is discarded after one building. None of this runs in play.
'use strict'
const units=20
function surfaces(mesh,p){
  const raw=mesh.packed(p.start,p.end),yaw=p.angle*Math.PI/180
  const c=Math.cos(yaw),s=Math.sin(yaw)
  const nx=Math.ceil(p.w*units),nz=Math.ceil(p.d*units)
  const top=new Int16Array(nx*nz).fill(-1),flat=new Int16Array(nx*nz).fill(-1)
  const X=[],Z=[],H=[]
  for(let j=0;j<raw.length;j+=48){
    const h0=raw.readInt16LE(j+2),h1=raw.readInt16LE(j+18),h2=raw.readInt16LE(j+34)
    if(Math.min(h0,h1,h2)>130||Math.max(h0,h1,h2)<0)continue
    for(let i=0;i<3;i++){
      const n=j+i*16
      const x=500-raw.readInt16LE(n+4)/64-p.x,z=275+raw.readInt16LE(n)/64-p.z
      X[i]=(x*c+z*s)*units+nx/2-.5
      Z[i]=(z*c-x*s)*units+nz/2-.5
      H[i]=raw.readInt16LE(n+2)
    }
    const x0=Math.max(0,Math.round(Math.min(...X))),x1=Math.min(nx-1,Math.round(Math.max(...X)))
    const z0=Math.max(0,Math.round(Math.min(...Z))),z1=Math.min(nz-1,Math.round(Math.max(...Z)))
    const a=X[1]-X[0],b=Z[1]-Z[0],d=X[2]-X[0],e=Z[2]-Z[0],det=a*e-b*d
    const level=H[0]===H[1]&&H[1]===H[2]&&raw.readInt8(j+10)>125
    const high=Math.max(...H)
    for(let z=z0;z<=z1;z++)for(let x=x0;x<=x1;x++){
      const k=z*nx+x
      if(Math.abs(det)<.001){
        // Thin vertical faces (wire, lip of a drawer).
        const dx=X[0]-x,dz=Z[0]-z
        if(Math.abs(dx*e-dz*d)<=.59*(Math.abs(d)+Math.abs(e))+.01)
          top[k]=Math.max(top[k],high)
        continue
      }
      const u=((x-X[0])*e-(z-Z[0])*d)/det,v=((z-Z[0])*a-(x-X[0])*b)/det
      if(u<-.0001||v<-.0001||u+v>1.0001)continue
      const h=level?H[0]:Math.round(H[0]+u*(H[1]-H[0])+v*(H[2]-H[0]))
      top[k]=Math.max(top[k],h)
      if(level)flat[k]=Math.max(flat[k],h)
    }
  }
  return {top,flat,nx,nz,c,s}
}

// A fixture can have an empty gap in front of it that is too tight to
// enter. Flood the actual floor from the inner thresholds with navigation
// clearance before rating surfaces. Grid steps follow the collision axes.
function walkIn(p,clear,c,s){
  const step=.16
  const w=Math.ceil((p.w*Math.abs(c)+p.d*Math.abs(s))/step)+2
  const d=Math.ceil((p.w*Math.abs(s)+p.d*Math.abs(c))/step)+2
  const l=p.x-w*step/2,b=p.z-d*step/2
  const floor=new Int8Array(w*d),queue=new Int32Array(w*d)
  const index=(x,z)=>Math.round((z-b)/step)*w+Math.round((x-l)/step)
  let n=0
  function mark(i){
    if(floor[i]!==0)return
    floor[i]=-1
    const x=l+(i%w)*step,z=b+Math.floor(i/w)*step
    if(Math.abs((x-p.x)*c+(z-p.z)*s)>p.w*.5-.36||
       Math.abs((z-p.z)*c-(x-p.x)*s)>p.d*.5-.36||!clear(x,z,.398))return
    floor[i]=1
    queue[n++]=i
  }
  for(const [x,z,u,v] of p.doors)mark(index(x-u*.86,z-v*.86))
  for(let i=0;i<n;i++){
    const k=queue[i]
    mark(k-1);mark(k+1);mark(k-w);mark(k+w)
  }
  return (x,z)=>floor[index(x,z)]===1
}

// A four-sided, padded footprint must be supported all the way to the
// corners. Check an open lane from the approach to the front of the item.
function survey(mesh,p,clear){
  const {top,flat,nx,nz,c,s}=surfaces(mesh,p)
  const at=(i,j)=>{
    const x=(i+.5-nx*.5)/units,z=(j+.5-nz*.5)/units
    return [p.x+x*c-z*s,p.z+x*s+z*c]
  }
  const accessible=walkIn(p,clear,c,s)
  const counters=[],walls=[]
  function fits(k,x,z,r,t){
    if(x<r||z<t||x+r>=nx||z+t>=nz)return false
    const h=top[k]
    for(let j=-t;j<=t;j++)for(let i=-r;i<=r;i++){
      const q=k+j*nx+i
      if(flat[q]!==h||top[q]!==h)return false
    }
    return true
  }
  const faces=[[0,1],[-1,0],[0,-1],[1,0]]
  function approach(k,x,z,h,i,wall){
    const [u,v]=faces[i],step=u+nx*v
    let distance=0
    for(let j=1;j<=30;j++){
      const a=x+u*j,b=z+v*j
      if(a<1||a>=nx-1||b<1||b>=nz-1)return null
      const t=top[k+j*step]
      if(t>(wall?Math.max(h+1,5):h+1))return null
      if(t<13&&!distance)distance=j
      if(distance&&t>=13)return null
    }
    if(!distance||distance>(wall?4:14))return null
    const [X,Z]=at(x,z)
    for(const [a,b,,,w] of p.doors)
      if(Math.hypot(a-X,b-Z)<(wall?w*.5+1.18:1.1))return null
    for(const j of [29,26,33,36]){
      const [a,b]=at(x+j*u,z+j*v)
      if(accessible(a,b)&&clear(a,b,.43)&&clear((a+X)/2,(b+Z)/2,.082))
        return {x:X,z:Z,a,b,height:h/64,yaw:p.angle*Math.PI/180+i*Math.PI/2,edge:distance}
    }
    return null
  }
  for(let z=5;z<nz-5;z+=3)for(let x=5;x<nx-5;x+=3){
    const k=z*nx+x,h=top[k]
    if(h<25||h>88||flat[k]!==h||!fits(k,x,z,3,3))continue
    for(let i=0;i<4;i++){
      const pt=approach(k,x,z,h,i,false)
      if(!pt)continue
      const fitsFace=(a,b)=>i%2?fits(k,x,z,b,a):fits(k,x,z,a,b)
      pt.gun=fitsFace(12,5)
      pt.case=fitsFace(7,5)
      pt.box=fitsFace(6,4)
      counters.push(pt)
    }
  }
  // A backed floor bay can take a rack or a service crate. Keep the
  // player lane and both sides of every doorway free.
  for(let i=0;i<4;i++){
    const [u,v]=faces[i],length=i%2?nz:nx,depth=i%2?nx:nz
    const step=u+nx*v
    for(let t=12;t<length-12;t+=4){
      for(let inset=9;inset<=20;inset++){
        const x=u?u>0?inset:depth-1-inset:t,z=v?v>0?inset:depth-1-inset:t
        const k=z*nx+x,h=top[k]
        if(h<0||h>7||flat[k]!==h)continue
        const fitsFace=(a,b)=>i%2?fits(k,x,z,b,a):fits(k,x,z,a,b)
        if(!fitsFace(6,4))continue
        const pt=approach(k,x,z,h,i,true)
        if(!pt)continue
        pt.wide=fitsFace(14,7)
        pt.rack=fitsFace(10,6)
        pt.case=fitsFace(7,5)
        pt.back=0
        for(let j=1;j<=inset;j++)if(top[k-j*step]>63){pt.back=j/units;break}
        if(!pt.back)continue
        walls.push(pt)
        if(pt.wide)break
      }
    }
  }
  return {counters,walls}
}
module.exports={survey}
