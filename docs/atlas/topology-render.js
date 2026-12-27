'use strict'
// Each row uses a single depth buffer. The two edge masks describe the
// actual editable polygons on either side of the topology pass.
;(()=>{
  const radians=Math.PI/180
  const clamp=(v,lo,hi)=>Math.min(hi,Math.max(lo,v))
  const columns={all:[0,3],pair:[1,2],surface:[0,1],before:[1,1],after:[2,1]}
  // The rasteriser runs unchanged in a worker or in a page opened from disk.
  if(typeof document==='undefined'){
    self.onmessage=({data})=>{
      const frame=render(data.mesh,data.state,data.options)
      self.postMessage(frame,[frame.image.data.buffer])
    }
    return
  }
  const source=document.currentScript.src
  Field.topologyBlocks=[]
  const {assets,blockSize}=Field.topologyIndex
  const cache=new Map(),paints=new Map()

  async function inflate(text){
    const raw=Uint8Array.fromBase64?Uint8Array.fromBase64(text):Uint8Array.from(atob(text),c=>c.charCodeAt(0))
    const stream=new Blob([raw]).stream().pipeThrough(new DecompressionStream('gzip'))
    return new Response(stream).arrayBuffer()
  }

  async function paint(layer){
    if(!paints.has(layer)){
      await Field.script('topology/paint.js')
      if(!paints.has(layer)){
        const bytes=new Uint8Array(await inflate(Field.topologyPaint[layer-1]))
        if(bytes.length!==512*512*3)throw Error('Invalid paint layer')
        paints.set(layer,bytes)
      }
    }
    return paints.get(layer)
  }

  async function decode(index){
    const row=assets[index],block=Math.floor(index/blockSize)
    await Field.script('topology/'+Field.pad(block)+'.js?v=2')
    const data=new DataView(await inflate(Field.topologyBlocks[block][index%blockSize]))
    const count=data.getUint16(0,true),triangles=data.getUint16(2,true)
    if(count!==row.vertices||triangles!==row.faces+row.quads)throw Error('Stale mesh '+row.id)
    const xyz=new Float32Array(count*3),indices=new Uint16Array(triangles*3)
    const masks=new Uint8Array(triangles),layers=new Uint8Array(triangles)
    const normals=new Float32Array(triangles*9),colours=new Float32Array(triangles*9)
    const textures=[]
    let offset=4
    for(let i=0;i<xyz.length;i++,offset+=4)xyz[i]=data.getFloat32(offset,true)
    for(let i=0;i<triangles;i++){
      masks[i]=data.getUint8(offset++)
      const layer=layers[i]=data.getUint8(offset++)
      if(layer&&!textures[layer])textures[layer]=await paint(layer)
      for(let k=i*3;k<i*3+3;k++){
        const id=indices[k]=data.getUint16(offset,true)
        if(id>=count)throw Error('Invalid mesh index')
        offset+=2
        for(let j=0;j<3;j++)normals[3*k+j]=data.getInt8(offset++)/127
        if(layer){
          colours[3*k]=data.getUint16(offset,true)*(511/65535)
          colours[3*k+1]=data.getUint16(offset+2,true)*(511/65535)
          offset+=4
        }else{
          for(let j=0;j<3;j++)colours[3*k+j]=data.getUint8(offset++)
        }
      }
    }
    if(offset!==data.byteLength)throw Error('Incorrect mesh length')
    return {xyz,indices,masks,layers,normals,colours,textures}
  }

  function load(index){
    if(!cache.has(index)){
      if(cache.size>=16)cache.delete(cache.keys().next().value)
      cache.set(index,decode(index).catch(err=>{cache.delete(index);throw err}))
    }
    return cache.get(index)
  }

  function camera([yaw,pitch,roll=0]){
    const s=Math.sin(yaw*radians),c=Math.cos(yaw*radians)
    const t=Math.sin(pitch*radians),h=Math.cos(pitch*radians)
    const u=Math.cos(roll*radians),v=Math.sin(roll*radians)
    return [c*u+s*t*v,s*u-c*t*v,-h*v,c*v-s*t*u,s*v+c*t*u,h*u,s*h,-c*h,t]
  }

  function transform(input,matrix){
    const out=new Float32Array(input.length)
    const [a,b,c,d,e,f,g,h,i]=matrix
    for(let j=0;j<input.length;j+=3){
      const x=input[j],y=input[j+1],z=input[j+2]
      out[j]=x*a+y*b+z*c
      out[j+1]=x*d+y*e+z*f
      out[j+2]=x*g+y*h+z*i
    }
    return out
  }

  function project(points,w,h,{zoom=1,x=0,y=0}){
    let left=Infinity,right=-Infinity,low=Infinity,high=-Infinity
    for(let i=0;i<points.length;i+=3){
      left=Math.min(left,points[i]);right=Math.max(right,points[i])
      low=Math.min(low,points[i+1]);high=Math.max(high,points[i+1])
    }
    const fit=Math.min(w*.86/(right-left),h*.94/(high-low)),scale=fit*zoom
    const cx=(left+right)*.5,cy=(low+high)*.5
    // Cap the pan by the model's projected extents too. A slender asset
    // must remain in frame when a single panel fills a wide display.
    const dx=(right-left)*fit*(zoom-1)*.5,dy=(high-low)*fit*(zoom-1)*.5
    const ox=w*.5+clamp(x*w,-dx,dx),oy=h*.5+clamp(y*h,-dy,dy)
    for(let i=0;i<points.length;i+=3){
      points[i]=(points[i]-cx)*scale+ox
      points[i+1]=(cy-points[i+1])*scale+oy
      points[i+2]*=scale
    }
  }

  // Distance to an edge in screen pixels is its opposite barycentric weight
  // times the corresponding altitude. A missing side has no visible stroke.
  function wire(mask,a,b,c,width){
    const d=Math.min(mask&2?a:Infinity,mask&4?b:Infinity,mask&1?c:Infinity)
    return .9*Math.max(0,Math.min(1,width-d))
  }

  // Orthographic, double-sided rasterisation matches the inspection plate.
  // Each pixel is shaded once even when all three columns are visible.
  function raster(mesh,state,w,h,moving){
    const {indices,masks,layers,colours:col,textures}=mesh
    const basis=camera(state.view),pos=transform(mesh.xyz,basis),norm=transform(mesh.normals,basis)
    project(pos,w,h,state)
    const depth=new Float32Array(w*h).fill(-Infinity)
    const image=new ImageData(3*w,h),pixels=image.data
    const unit=Math.min(w,h)/500
    const width=.5+clamp(unit*(masks.length>2300?.49:.62),.38,1.62)
    for(let face=0;face<masks.length;face++){
      const k=face*3,a=indices[k]*3,b=indices[k+1]*3,c=indices[k+2]*3
      const ax=pos[a],ay=pos[a+1],bx=pos[b],by=pos[b+1],cx=pos[c],cy=pos[c+1]
      const x0=Math.max(0,Math.floor(Math.min(ax,bx,cx))),x1=Math.min(w-1,Math.ceil(Math.max(ax,bx,cx)))
      const y0=Math.max(0,Math.floor(Math.min(ay,by,cy))),y1=Math.min(h-1,Math.ceil(Math.max(ay,by,cy)))
      const area=(bx-ax)*(cy-ay)-(cx-ax)*(by-ay)
      if(Math.abs(area)<1e-6||x0>x1||y0>y1)continue
      const ha=Math.abs(area)/Math.hypot(by-cy,bx-cx)
      const hb=Math.abs(area)/Math.hypot(ay-cy,ax-cx)
      const hc=Math.abs(area)/Math.hypot(ay-by,ax-bx)
      const before=masks[face]&7,after=masks[face]>>3
      const p=k*3,q=p+3,r=p+6,tex=textures[layers[face]]
      const dxA=(by-cy)/area,dyA=(cx-bx)/area,dxB=(cy-ay)/area,dyB=(ax-cx)/area
      for(let y=y0;y<=y1;y++){
        let u=(x0+.5-cx)*dxA+(y+.5-cy)*dyA
        let v=(x0+.5-cx)*dxB+(y+.5-cy)*dyB
        for(let x=x0;x<=x1;x++,u+=dxA,v+=dxB){
          const t=1-u-v
          if(u<-.000001||v<-.000001||t<-.000001)continue
          const z=u*pos[a+2]+v*pos[b+2]+t*pos[c+2],at=y*w+x
          if(depth[at]>=z)continue
          depth[at]=z
          let nx=u*norm[p]+v*norm[q]+t*norm[r]
          let ny=u*norm[p+1]+v*norm[q+1]+t*norm[r+1]
          let nz=u*norm[p+2]+v*norm[q+2]+t*norm[r+2]
          const length=(nz<0?-1:1)/Math.sqrt(nx*nx+ny*ny+nz*nz+1e-12)
          nx*=length;ny*=length;nz*=length
          const key=Math.max(0,-.387*nx+.720*ny+.576*nz)
          const rim=Math.max(0,.548*nx+.676*ny-.494*nz)
          const up=.5+.5*ny,glow=(1-nz)*(1-nz)
          const light=.28+.2*up+.15*nz+.56*key+.26*rim
          const grey=.21+.83*light,shine=.19*up+.51*rim+.36*glow
          let red=u*col[p]+v*col[q]+t*col[r],green=u*col[p+1]+v*col[q+1]+t*col[r+1]
          let blue=u*col[p+2]+v*col[q+2]+t*col[r+2]
          if(tex){
            const i=(Math.round(green)*512+Math.round(red))*3
            red=tex[i];green=tex[i+1];blue=tex[i+2]
          }
          const power=.969*(light+.2)
          let j=(y*3*w+x)*4
          pixels[j]=red*power+5+up*5+43*shine
          pixels[j+1]=green*power+8.5+up*8.5+67*shine
          pixels[j+2]=blue*power+11+up*11+68*shine
          pixels[j+3]=255
          j+=w*4
          const old=wire(before,u*ha,v*hb,t*hc,width)
          pixels[j]=(232*grey+28*glow)*(1-old)+51*old
          pixels[j+1]=(185*grey+32*glow)*(1-old)+33*old
          pixels[j+2]=(153*grey+38*glow)*(1-old)+31*old
          pixels[j+3]=255
          j+=w*4
          const now=wire(after,u*ha,v*hb,t*hc,width)
          pixels[j]=(162*grey+28*glow)*(1-now)+7*now
          pixels[j+1]=(226*grey+32*glow)*(1-now)+41*now
          pixels[j+2]=(208*grey+38*glow)*(1-now)+45*now
          pixels[j+3]=255
        }
      }
    }
    if(!moving)shade(depth,pixels,w,h,Math.max(1,unit))
    return image
  }

  // Short-range depth shading brings out recesses and silhouettes. Skip this
  // finishing pass during an orbit and run it as soon as the pointer lifts.
  function shade(depth,pixels,w,h,unit){
    const offsets=[],xs=[],radii=[]
    for(let j=0;j<8;j++){
      const theta=j*Math.PI/4
      for(const radius of [1,3,7.5,15]){
        const dx=Math.round(unit*radius*Math.cos(theta))
        offsets.push(dx+w*Math.round(unit*radius*Math.sin(theta)))
        xs.push(dx)
        radii.push(unit*radius)
      }
    }
    for(let y=0;y<h;y++)for(let x=0;x<w;x++){
      const at=y*w+x,z=depth[at]
      if(z===-Infinity)continue
      let occlusion=0,outline=0
      for(let j=0;j<offsets.length;j+=4){
        let nearest=0
        for(let n=j;n<j+4;n++){
          if(x+xs[n]<0||x+xs[n]>=w)continue
          const dz=depth[at+offsets[n]]-z
          if(n===j&&dz< -5*unit)outline++
          if(dz>.55*radii[n]){
            const cover=Math.min(1,.5*dz/radii[n]-.275)*(1-dz/(70*unit))
            nearest=Math.max(nearest,cover)
          }
        }
        occlusion+=nearest
      }
      const ambient=1-.075*occlusion
      for(let panel=0;panel<3;panel++){
        const p=(3*y*w+panel*w+x)*4
        const light=ambient*(outline<2?1:1-(panel?.053:.094)*Math.min(5,outline))
        pixels[p]*=light;pixels[p+1]*=light;pixels[p+2]*=light
      }
    }
  }

  // Average integer blocks of samples for fine wires. Averaging the covered
  // samples separately keeps silhouettes clean against a dark background.
  function downsample(image,x0,w,h,samples){
    const out=new ImageData(w,h),src=image.data,dst=out.data
    const stride=image.width*4
    for(let y=0;y<h;y++){
      let start=y*stride*samples+x0*4
      for(let x=0;x<w;x++,start+=4*samples){
        let count=0,r=0,g=0,b=0
        for(let j=0;j<samples;j++)for(let k=start+j*stride,end=k+samples*4;k<end;k+=4){
          if(!src[k+3])continue
          count++
          r+=src[k];g+=src[k+1];b+=src[k+2]
        }
        if(!count)continue
        const i=(y*w+x)*4
        dst[i]=r/count;dst[i+1]=g/count;dst[i+2]=b/count
        dst[i+3]=255*count/(samples*samples)
      }
    }
    return out
  }

  function render(mesh,state,{mode,moving,width,height,density,exact}){
    const [first,total]=columns[mode]
    const cw=width/total
    // Bound the backing store on large monitors. All panels are cut from
    // the same shaded image. A fixed size is used for the PNG export.
    const limit=Math.min(Math.sqrt((moving?180000:1050000)/(cw*height)),2350/cw)
    const ratio=exact?1:Math.min(moving?1:density,limit)
    const samples=exact||moving?1:Math.max(1,Math.min(3,Math.floor(limit/ratio)))
    const w=Math.max(1,Math.round(cw*ratio)),h=Math.max(1,Math.round(height*ratio))
    const image=raster(mesh,state,w*samples,h*samples,moving)
    if(samples===1)return {image,width:w*total,left:-first*w}
    return {image:downsample(image,first*w*samples,w*total,h,samples),width:w*total,left:0}
  }

  function display(canvas,{image,width,left}){
    if(canvas.width!==width)canvas.width=width
    if(canvas.height!==image.height)canvas.height=image.height
    canvas.getContext('2d').putImageData(image,left,0)
  }

  function draw(canvas,mesh,state,{mode='all',moving=false,width,height}={}){
    const options={mode,moving,exact:!!width,density:devicePixelRatio||1,
      width:width||canvas.clientWidth,height:height||canvas.clientHeight}
    if(options.width&&options.height)display(canvas,render(mesh,state,options))
  }

  // Send one still frame at a time. Only the newest request for a visible
  // canvas survives scrolling, repeated rotations and changes of view.
  function painter(){
    const queue=new Map()
    let worker=null,current=null
    if(window.Worker&&location.protocol!=='file:'){
      try{worker=new Worker(source)}catch{} // Some embedded browsers restrict workers.
    }
    function cancel(canvas){
      queue.delete(canvas)
      if(current?.canvas===canvas)current.cancelled=true
    }
    function finish(result){
      if(!current)return
      const {canvas,mesh,state,options,done,cancelled}=current
      current=null
      if(!cancelled){
        display(canvas,result||render(mesh,state,options))
        done()
      }
      next()
    }
    function next(){
      if(current||!queue.size)return
      current=queue.values().next().value
      const {canvas,mesh,state,options}=current
      queue.delete(canvas)
      if(worker)worker.postMessage({mesh,state,options})
      else finish()
    }
    if(worker){
      worker.onmessage=e=>finish(e.data)
      worker.onerror=e=>{
        e.preventDefault()
        worker.terminate()
        worker=null
        if(current)finish()
      }
    }
    function update(canvas,mesh,state,mode,moving,done){
      cancel(canvas)
      const width=canvas.clientWidth,height=canvas.clientHeight
      if(!width||!height)return
      // A cheap preview tracks the pointer and is visible while the full
      // resolution render finishes, even during fast catalogue scrolling.
      draw(canvas,mesh,state,{mode,moving:moving||!!worker})
      if(moving||!worker)return done()
      const options={mode,width,height,density:devicePixelRatio||1}
      queue.set(canvas,{canvas,mesh,state,options,done})
      next()
    }
    return {update,cancel,stop(){
      queue.clear()
      worker?.terminate()
      current=null
    }}
  }

  Field.topologyRenderer={load,draw,columns,painter}
})()
