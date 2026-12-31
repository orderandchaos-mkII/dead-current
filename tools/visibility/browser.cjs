// Run from the repo with the existing tools/site Playwright installation.
// Uses the shipped Wasm and WebGL bridge, a fresh in-memory profile and a
// loopback-only asset server. No data is fetched from the deployed site.
'use strict'
const fs=require('node:fs')
const path=require('node:path')
const http=require('node:http')
const {chromium}=require('../site/node_modules/playwright')
const root=path.resolve(process.argv[2]||'docs/play')
const manifest=JSON.parse(fs.readFileSync(path.join(root,'manifest.json'),'utf8'))
const allowed=new Set(['runtime.js','manifest.json',...manifest.map(f=>f.path)])
const server=http.createServer((req,res)=>{
  if(req.url==='/'){
    res.setHeader('Content-Type','text/html')
    return res.end('<canvas width=1600 height=900></canvas><script src="/runtime.js"></script>')
  }
  const name=req.url.slice(1)
  if(!allowed.has(name)||name.includes('..')||name.startsWith('/')){
    res.writeHead(404);return res.end()
  }
  res.setHeader('Content-Type',name.endsWith('.js')?'text/javascript':'application/octet-stream')
  fs.createReadStream(path.join(root,name)).pipe(res)
})

async function run([area,layers,surfaces,presets,compact,vegetation,profile]) {
  const gl=document.querySelector('canvas').getContext('webgl2',{antialias:false,alpha:false,depth:true})
  if(!gl)throw Error('WebGL 2 unavailable')
  const info=gl.getExtension('WEBGL_debug_renderer_info')
  const gpu=info?gl.getParameter(info.UNMASKED_RENDERER_WEBGL):gl.getParameter(gl.RENDERER)
  const manifest=await (await fetch('manifest.json')).json()
  const data=new Map()
  await Promise.all(manifest.map(async asset=>{
    const file=await (await fetch(asset.path)).arrayBuffer()
    if(file.byteLength!==asset.bytes)throw Error('Short asset '+asset.path)
    data.set(asset.path.replace(/^data\//,'assets/'),new Uint8Array(file))
  }))
  let calls=0,copies=0,triangles=0,uploads=0
  const draw=gl.drawArrays.bind(gl),group=gl.drawArraysInstanced.bind(gl)
  gl.drawArrays=(mode,first,count)=>{
    calls++
    if(mode===gl.TRIANGLES)triangles+=count/3
    draw(mode,first,count)
  }
  gl.drawArraysInstanced=(mode,first,count,n)=>{
    calls++;copies+=n;triangles+=count*n/3
    group(mode,first,count,n)
  }
  const upload=gl.bufferSubData.bind(gl)
  gl.bufferSubData=(target,offset,data)=>{
    if(data.byteLength===393216)uploads++
    upload(target,offset,data)
  }
  const storage={getItem:()=>null,setItem:()=>{}}
  let width=0,shadow=0,poles=0,floors=0
  let canopy=null,canopyUploads=0
  const sheets=[]
  if(compact){
    const query=gl.getParameter.bind(gl)
    gl.getParameter=id=>id===gl.MAX_TEXTURE_SIZE?2048:query(id)
  }
  if(presets || profile){
    const allocate=gl.texImage2D.bind(gl),array=gl.texImage3D.bind(gl)
    gl.texImage2D=(...args)=>{
      if(compact && Math.max(args[3],args[4])>2048)throw Error('Oversize texture')
      if(args[2]===gl.R8 && args[3]===2048 && args[4]===2048){
        if(canopy || area!==4 || args[8]?.byteLength!==2048*2048)throw Error('Unexpected canopy upload')
        canopy=gl.getParameter(gl.TEXTURE_BINDING_2D)
        canopyUploads++
      }
      if(args[2]===gl.DEPTH_COMPONENT24)width=args[3]
      if(args[2]===gl.DEPTH_COMPONENT16){
        if(gl.getParameter(gl.ACTIVE_TEXTURE)===gl.TEXTURE12)poles=args[3]
        else shadow=args[3]
      }
      allocate(...args)
    }
    const release=gl.deleteTexture.bind(gl)
    gl.deleteTexture=texture=>{
      if(texture===canopy)canopy=null
      release(texture)
    }
    gl.texImage3D=(...args)=>{
      if(args[3]===768 && args[4]===768 && args[5]===2)floors++
      array(...args)
    }
  }
  const api=await window.DeadCurrent.create(data.get('dead-current.wasm'),data,storage,gl)
  data.delete('dead-current.wasm')
  if(layers!==null){
    if(!api.dcLab)throw Error('Use the private atmosphere test build')
    api.dcLab(layers)
  }
  // The normal raid routes face a nearly bare road at deployment. Use
  // starts overlooking dense verges for the frozen foliage comparison.
  const seed=vegetation||profile?(area===3?2:17):(area===3?772:5119)
  api.dcInit(seed,1600,900,1)
  if(!api.dcChooseMap(area))throw Error('Cannot select map')
  const tick=()=>{api.dcStep(1/60);api.dcMix(800)}
  tick()
  const key=code=>{api.dcKey(code,1,0,0);api.dcKey(code,0,0,0)}
  if(presets && area===3){
    // Check a full and split UI atlas at identical camera times. Compare
    // tile colours so small differences in mip filtering are harmless.
    const pixels=new Uint8Array(1600*900*4)
    const inspect=page=>{
      tick()
      if(api.dcPage()!==page)throw Error('Expected page '+page)
      gl.readPixels(0,0,1600,900,gl.RGBA,gl.UNSIGNED_BYTE,pixels)
      const boxes=new Uint32Array(32*18*3)
      for(let y=0;y<900;y++)for(let x=0;x<1600;x++){
        const tile=(Math.floor(y/50)*32+Math.floor(x/50))*3
        const offset=(y*1600+x)*4
        for(let c=0;c<3;c++)boxes[tile+c]+=pixels[offset+c]
      }
      sheets.push(Array.from(boxes,v=>v/2500))
    }
    key(43);inspect(7);key(41);tick()
    for(const down of [1,0])api.dcPointer(422/1280,666/720,0,0,1,down,0)
    inspect(10);key(41);tick()
    key(16);inspect(16);key(41);tick()
  }
  for(let i=0;i<2;i++){api.dcKey(40,1,0,0);api.dcKey(40,0,0,0);tick()}
  if(api.dcPage()!==1)throw Error('Deployment failed')
  const frame=()=>new Promise(requestAnimationFrame)
  if(profile){
    // A new page for every time sample keeps the spawn, route and elapsed
    // raid time fixed. This path has no diagnostic buffer readbacks.
    const [name,steps,scene]=profile
    for(let i=0;i<Math.abs(steps);i++)
      for(const code of [11,18,steps>0?79:80,40,11])key(code)
    api.dcStep(0)
    if(width!==scene || api.dcPage()!==1)
      throw Error('Unexpected scene width '+width+' for '+name)
  }
  if(presets){
    // Switch with the same keys as a player, keeping the same raid and
    // context. Test both directions, including a return from Cinematic.
    const sequence=[]
    const plants=[]
    let reference
    if(vegetation){
      // Read the actual eye-pass WebGL buffers. A draw count alone cannot
      // distinguish shifted or substituted plants. Omit the lights and the
      // optional near-depth pass. The layout matches district-instances.hpp.
      const instanced=gl.drawArraysInstanced
      const materials=new Map()
      const read=(attribute,offset,out)=>{
        const buffer=gl.getVertexAttrib(attribute,gl.VERTEX_ATTRIB_ARRAY_BUFFER_BINDING)
        const previous=gl.getParameter(gl.COPY_READ_BUFFER_BINDING)
        gl.bindBuffer(gl.COPY_READ_BUFFER,buffer)
        gl.getBufferSubData(gl.COPY_READ_BUFFER,offset,out)
        gl.bindBuffer(gl.COPY_READ_BUFFER,previous)
        return out
      }
      gl.drawArraysInstanced=(mode,first,count,n)=>{
        if(gl.getParameter(gl.COLOR_WRITEMASK)[0] && gl.getParameter(gl.DRAW_BUFFER0)!==gl.NONE){
          if(!materials.has(first))materials.set(first,read(0,24*first+21,new Uint8Array(1))[0])
          const material=materials.get(first)
          if(material>=154 && material<=158){
            if(!plants.length){
              const program=gl.getParameter(gl.CURRENT_PROGRAM)
              const lens=gl.getUniform(program,gl.getUniformLocation(program,'lens'))
              if(Math.abs(lens[1]/lens[0]-gl.canvas.width/gl.canvas.height)>1e-6)
                throw Error('Camera aspect changed at scene width '+width)
            }
            const offset=gl.getVertexAttribOffset(5,gl.VERTEX_ATTRIB_ARRAY_POINTER)
            plants.push({material,first,count,n,values:[...read(5,offset,new Uint32Array(n*8))]})
          }
        }
        instanced(mode,first,count,n)
      }
    }
    for(const [name,keys,w,s,expected] of [
      ['Medium',0,1600,1536,0],['High',79,1600,1920,1],['Ultra',79,1777,2304,1],
      ['Ultra',[81,44],1600,2304,1],['Cinematic',79,1600,3072,1],
      ['Cinematic',[81,44],2400,3072,1],['Eco',79,768,2,1],['Low',79,960,2,1],
      ['Medium',79,1600,1536,1],['Low',80,960,2,1],['Eco',80,768,2,1],
      ['Cinematic',80,2400,3072,2],['Medium',21,1600,1536,2]
    ]){
      await frame()
      if(keys)for(const code of [11,18,keys,40,11].flat())key(code)
      if(api.dcPage()!==1)throw Error('Failed to resume '+name)
      // Draw two frames on the same tile, including film off and on.
      for(let pass=0;pass<2;pass++){
        key(65);calls=copies=triangles=0
        if(vegetation){
          plants.length=0
          api.dcStep(0)
          if(!plants.some(b=>b.material<=155))throw Error('No dense cover in '+name)
          const batches=JSON.stringify(plants)
          if(reference===undefined)reference=batches
          if(reference!==batches)throw Error('Changed plant draws in '+name+' at '+width)
        }else tick()
        const error=gl.getError()
        const roadSide=({High:512,Ultra:768,Cinematic:1024})[name]||1
        const litPines=area===4 && (name==='Ultra'||name==='Cinematic')
        if(!!canopy!==litPines)throw Error('Wrong canopy residency in '+area+' on '+name)
        if(error || gl.isContextLost() || !copies || Math.min(w,compact?2048:w)!==width ||
           Math.min(s,compact?2016:s)!==shadow || expected!==floors || poles!==roadSide)
          throw Error(JSON.stringify({name,pass,error,width,shadow,poles,floors,copies}))
      }
      const roots=plants.reduce((n,batch)=>n+batch.n,0)
      const dense=plants.reduce((n,batch)=>n+(batch.material<=155?batch.n:0),0)
      sequence.push({name,width,shadow,poles,calls,triangles,...(vegetation?{roots,dense}:{})})
    }
    if(canopyUploads!==(area===4?2:0))throw Error('Canopy reloaded between upper presets')
    return {area,gpu,floors,canopyUploads,sequence,sheets,compact}
  }
  if(surfaces){
    // Track the same pale patch used in the Blackpine panel take. Light
    // changes during the sweep, so compare a small neighbourhood rather
    // than requiring each pixel to keep its exact brightness.
    const patch=(i)=>{
      if(api.dcSurface(1,i)!==0)throw Error('Wet lens in closed room')
      const data=new Uint8Array(316*40*4)
      gl.readPixels(320,654,316,40,gl.RGBA,gl.UNSIGNED_BYTE,data)
      return data
    }
    const ref=patch(0)
    const travel=[5,10,13,14,15,18,23,28].map(i=>{
      const data=patch(i)
      let best=Infinity,offset=0
      for(let shift=-3;shift<235;shift++){
        let error=0
        for(let y=0;y<40;y+=2)for(let x=262;x<306;x+=2){
          const k=(y*316+x)*4+1
          error+=Math.abs(data[k-4*shift]-ref[k])
        }
        if(error<best){best=error;offset=shift}
      }
      return offset
    })
    const expected=[31,107,166,187,166,107,31,0]
    if(travel.some((v,i)=>Math.abs(v-expected[i])>5))throw Error('Paint slipped '+travel)
    let film=null
    const texture=gl.texSubImage2D.bind(gl)
    gl.texSubImage2D=(...args)=>{
      if(args[4]===800 && args[5]===450 && args[6]===gl.RED)film=args[8]
      texture(...args)
    }
    const coverage=()=>{
      let n=0
      for(const x of film)if(x>4)n++
      return n
    }
    const wet=[]
    for(let i=0;i<420;i++){
      if(i%12===0)await frame()
      const status=api.dcSurface(0,i)
      if(i>30 && status!==1)throw Error('Rain reset at '+i)
      if(i>=120 && i%30===0)wet.push(coverage())
    }
    if(Math.min(...wet)<100)throw Error('Rain disappeared '+wet)
    const sleeves=[],sleeveEdges=[]
    for(const [w,h] of [[1600,900],[1440,900],[1200,900],[1680,720],[3192,1742]]){
      gl.canvas.width=w
      gl.canvas.height=h
      api.dcResize(w,h)
      if(api.dcSurface(0,421)!==1)throw Error('Rain lost on resize')
      const image=document.createElement('canvas')
      image.width=w
      image.height=Math.floor(h*.4)
      const ctx=image.getContext('2d',{willReadFrequently:true})
      ctx.drawImage(gl.canvas,0,image.height-h)
      // In this fixed pistol pose the pearl sleeve crosses a dark road.
      // The exposed elbow cap used to give it a vertical edge for the
      // bottom 5% of the view. Ignore isolated highlights on the visor.
      const edge=fraction=>{
        const y=image.height-1-Math.round(h*fraction)
        const {data}=ctx.getImageData(0,y,w/2,1)
        let run=0
        for(let x=Math.floor(w/2-.34*h);x<w/2;x++){
          const i=4*x
          const cloth=data[i]>145 && data[i+1]>127 && data[i]>data[i+2]+9
          run=cloth?run+1:0
          if(run===5)return x-4
        }
        throw Error('Missing left sleeve at '+w+'x'+h)
      }
      const bottom=edge(.005),above=edge(.045)
      if(above-bottom<h*.024)throw Error('Cut-off sleeve at '+w+'x'+h)
      sleeveEdges.push({w,h,bottom,above})
      sleeves.push({w,h,url:image.toDataURL('image/png')})
    }
    if(gl.isContextLost()||gl.getError())throw Error('WebGL error')
    return {area,gpu,travel,wet,sleeveEdges,sleeves}
  }
  let last=await frame()
  const times=[],intervals=[],opening=[],openingTimes=[]
  uploads=0
  for(let i=0;i<720;i++){
    if(i===75)calls=copies=triangles=0
    const now=await frame()
    if(i===0 || i===300)api.dcKey(26,1,0,0)
    if(i===215 || i===515)api.dcKey(26,0,0,0)
    if(i===150 || i===430)api.dcPointer(.5,.5,0,0,1,1,0,1)
    if(i===167 || i===450)api.dcPointer(.5,.5,0,0,1,0,0,1)
    api.dcPointer(.5,.5,i===240||i===510?1150:3*Math.cos(i*.023),Math.sin(i*.032)*.9,0,0,0,0)
    const start=performance.now()
    tick()
    const dt=performance.now()-start
    if(i>=75){times.push(dt);intervals.push(now-last)}
    if(i>=570 && i<=675){opening.push(now-last);openingTimes.push(dt)}
    last=now
    if(api.dcPage()!==1)throw Error('Left raid at tick '+i)
  }
  if(gl.isContextLost()||gl.getError())throw Error('WebGL error')
  const round=n=>Math.round(n*100)/100
  const p95=list=>round([...list].sort((a,b)=>a-b)[Math.ceil(list.length*.95)-1])
  const total=intervals.reduce((a,b)=>a+b,0),frames=intervals.length
  return {area,gpu,frames,...(profile?{profile:profile[0],width,seed}:{}),
    average_hz:round(frames*1000/total),p95_interval_ms:p95(intervals),
    p95_step_mix_ms:p95(times),opening_peak_ms:round(Math.max(...opening)),
    opening_peak_step_mix_ms:round(Math.max(...openingTimes)),heap_MiB:round(api.memory.buffer.byteLength/1048576),
    max_interval_ms:round(Math.max(...intervals)),calls:round(calls/frames),triangles:Math.round(triangles/frames),
    copies,uploads,...(layers===null?{}:{layers,wakes:api.dcWakes(),plumes:api.dcPlumes()})}
}

async function main(){
  await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve))
  const browser=await chromium.launch({channel:process.env.DC_CHROME||'chrome',headless:true,
    args:['--enable-gpu',...(process.platform==='darwin'?['--use-angle=metal']:[])]})
  try{
    const surfaces=process.argv[3]==='surfaces'
    const vegetation=process.argv[3]==='vegetation'
    const profiles=process.argv[3]==='profiles'
    const presets=process.argv[3]==='presets'||vegetation
    const layers=surfaces?31:presets||profiles||process.argv[3]===undefined?null:Number(process.argv[3])
    if(layers!==null && (!Number.isInteger(layers)||layers<0||layers>31))throw Error('Unknown layers')
    let fullSheets
    const settings=[['Eco',-2,768],['Low',-1,960],['Medium',0,1600],['High',1,1600],
      ['Ultra',2,1777],['Cinematic',3,2400]]
    const cases=profiles?settings.flatMap(p=>[[3,false,p],[4,false,p]]):
      surfaces?[[4,false]]:presets?[[3,false],[3,true],[4,false],[4,true]]:[[3,false],[4,false]]
    for(const [area,compact,profile] of cases){
      const page=await browser.newPage({viewport:{width:1600,height:900}})
      page.on('pageerror',err=>console.error(err.message))
      await page.goto('http://127.0.0.1:'+server.address().port)
      const {sleeves,sheets,...result}=await page.evaluate(run,[area,layers,surfaces,presets,compact,vegetation,profile])
      if(presets && area===3){
        if(!compact)fullSheets=sheets
        else result.uiDelta=sheets.map((tiles,i)=>{
          const delta=tiles.map((v,j)=>Math.abs(v-fullSheets[i][j]))
          const peak=Math.max(...delta),mean=delta.reduce((a,b)=>a+b,0)/tiles.length
          if(peak>8 || mean>.5)throw Error('UI atlas mismatch '+JSON.stringify({i,peak,mean}))
          return {peak,mean}
        })
      }
      if(sleeves && process.env.DC_STUDY_SHOTS)for(const {w,h,url} of sleeves){
        fs.writeFileSync(path.join(process.env.DC_STUDY_SHOTS,'sleeves-'+w+'x'+h+'.png'),Buffer.from(url.split(',')[1],'base64'))
      }
      console.log(JSON.stringify({chrome:browser.version(),...result}))
      await page.close()
    }
  } finally {await browser.close()}
}
main().catch(e=>{console.error(e);process.exitCode=1}).finally(()=>server.close())
