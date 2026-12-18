// An orthographic inspection camera for the offline catalogue. Draw from
// the same indexed faces that enter the game bake, never a thumbnail mesh.
'use strict'
const Model=(()=>{
  const D=Math.PI/180
  const palette=Object.values(StreetKit.inks).map(rgb=>rgb.match(/../g).map(v=>parseInt(v,16)))
  const lit=['glow','led'].map(k=>Object.keys(StreetKit.inks).indexOf(k))
  const cache=new WeakMap()
  function model(m){
    if(cache.has(m))return cache.get(m)
    const xyz=[],faces=[]
    const low=[Infinity,Infinity,Infinity],high=low.map(v=>-v)
    for(let k=0;k<m.verts.length;k+=3){
      const p=m.verts.slice(k,k+3).map(v=>v/1000)
      xyz.push(p)
      p.forEach((v,j)=>{low[j]=Math.min(low[j],v);high[j]=Math.max(high[j],v)})
    }
    for(const [part,values] of Object.entries(m.parts)){
      for(let k=0;k<values.length;k+=4)
        faces.push([...values.slice(k,k+4),part==='lid'])
    }
    const mid=low.map((v,j)=>(v+high[j])/2)
    const dims=low.map((v,j)=>high[j]-v)
    const clear=xyz.map(([x,y,z])=>Math.hypot(x-mid[0],z-mid[2]))
    const span=Math.max(...clear)
    const data={xyz,faces,mid,dims,span}
    cache.set(m,data)
    return data
  }
  function paint(canvas,m,yaw=m.view[0],pitch=m.view[1],open=0,small=false,scale=1){
    const ctx=canvas.getContext('2d',{willReadFrequently:true}),W=canvas.width,H=canvas.height
    const {xyz,faces,mid,dims,span}=model(m)
    const sn=Math.sin(yaw*D),cs=Math.cos(yaw*D),st=Math.sin(pitch*D),ct=Math.cos(pitch*D)
    const zoom=scale*Math.min(W*.844/(2*span),H*(small?.76:.69)/(dims[1]+.33*span))
    const transform=([x,y,z])=>{
      const u=cs*(x-mid[0])-sn*(z-mid[2]),v=sn*(x-mid[0])+cs*(z-mid[2]),t=y-mid[1]
      return [W*.5+u*zoom,H*.493+(v*st-t*ct)*zoom,t*st+v*ct]
    }
    const points=xyz.map(transform)
    const moved=m.hinge&&open?xyz.map(([x,y,z])=>{
      const [,a,b]=m.hinge,s=Math.sin(open*1.31),c=Math.cos(open*1.31)
      return transform([x,a+(y-a)*c+(z-b)*s,b+(z-b)*c-(y-a)*s])
    }):points
    ctx.clearRect(0,0,W,H)
    // Contact shadow. Consistent winding keeps superimposed faces filled.
    const flat=xyz.map(([x,y,z])=>transform([x-.29*y,0,z-.23*y]))
    ctx.beginPath()
    for(const [i,j,k] of faces){
      const [x,y]=flat[i],[u,v]=flat[j],[s,t]=flat[k]
      if((u-x)*(t-y)<(s-x)*(v-y))continue
      ctx.moveTo(x,y);ctx.lineTo(u,v);ctx.lineTo(s,t);ctx.closePath()
    }
    ctx.fillStyle='#231e323a';ctx.fill()
    const pixels=ctx.getImageData(0,0,W,H),col=pixels.data
    const zbuf=new Float32Array(W*H).fill(-100)
    const dirs=new Float32Array(W*H)
    for(const [i,j,k,index,lid] of faces){
      const p=lid?moved:points
      const [ax,ay,az]=p[i],[bx,by,bz]=p[j],[cx,cy,cz]=p[k]
      const ux=bx-ax,uy=by-ay,uz=(bz-az)*zoom,vx=cx-ax,vy=cy-ay,vz=(cz-az)*zoom
      const area=ux*vy-uy*vx
      if(Math.abs(area)<.05)continue
      const x0=Math.max(0,Math.floor(Math.min(ax,bx,cx))),x1=Math.min(W-1,Math.ceil(Math.max(ax,bx,cx)))
      const y0=Math.max(0,Math.floor(Math.min(ay,by,cy))),y1=Math.min(H-1,Math.ceil(Math.max(ay,by,cy)))
      const nx=uy*vz-uz*vy,ny=uz*vx-ux*vz
      const n=Math.sign(area)/Math.hypot(nx,ny,area)
      const light=Math.max(0,(nx*-.43-ny*.73+area*.51)*n)
      const amount=lit.includes(index)?1.35:light<.17?.59:light<.58?.815:1.05
      const color=palette[index]
      const r=color[0]*amount,g=color[1]*amount,b=color[2]*amount+(1-amount)*26
      for(let y=y0;y<=y1;y++){
        let u=((x0+.5-ax)*vy-(y+.5-ay)*vx)/area
        let v=((y+.5-ay)*ux-(x0+.5-ax)*uy)/area
        for(let x=x0;x<=x1;x++,u+=vy/area,v-=uy/area){
          if(u<0||v<0||u+v>1)continue
          const z=az+u*(bz-az)+v*(cz-az),idx=y*W+x
          if(z<zbuf[idx])continue
          zbuf[idx]=z
          dirs[idx]=light
          const a=idx*4
          col[a]=r;col[a+1]=g;col[a+2]=b;col[a+3]=255
        }
      }
    }
    const pad=Math.min(3,Math.max(1,Math.round(W/930))),cut=Math.max(.024,5/zoom)
    for(let y=pad;y<H-pad;y++)for(let x=pad;x<W-pad;x++){
      const i=y*W+x
      if(zbuf[i]===-100)continue
      const side=Math.min(zbuf[i-pad],zbuf[i+pad],zbuf[i-pad*W],zbuf[i+pad*W])
      const hard=Math.max(Math.abs(dirs[i]-dirs[i+1]),Math.abs(dirs[i]-dirs[i+W]))
      // Opposite samples cancel the slope of a continuous roof or bonnet.
      const edge=Math.max(2*zbuf[i]-zbuf[i-pad]-zbuf[i+pad],2*zbuf[i]-zbuf[i-pad*W]-zbuf[i+pad*W])
      const ink=side===-100?.94:edge>cut?.8:hard>.43?.44:0
      if(!ink)continue
      col[4*i]=17*ink+(1-ink)*col[4*i]
      col[4*i+1]=18*ink+(1-ink)*col[4*i+1]
      col[4*i+2]=38*ink+(1-ink)*col[4*i+2]
    }
    ctx.putImageData(pixels,0,0)
  }
  return {model,paint}
})()
