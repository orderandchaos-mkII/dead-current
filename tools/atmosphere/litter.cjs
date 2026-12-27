#!/usr/bin/env node
// Bake small, independent mip layers for the street scraps. All print
// fragments are cut from the game's own 24-layer print shop. No extra
// fonts, libraries, downloads or art dependencies.
'use strict'
const fs = require('node:fs'), path = require('node:path'), zlib = require('node:zlib')
const assets = path.resolve(__dirname,'../../assets')
const source = zlib.gunzipSync(fs.readFileSync(path.join(assets,'prints.bin.gz')))
const target = path.join(assets,'litter.bin.gz')
const size = 128, count = 40
const pixels = Buffer.alloc(size*size*count*4)
const clip = x=>Math.max(0,Math.min(1,x))
const blend = (x,y,a)=>x+(y-x)*a
const smooth = t=>(t=clip(t),t*t*(3-2*t))
const tint = (a,b,k)=>a.map((c,i)=>blend(c,b[i],k))
const sq=x=>x*x
const ink=[37,34,40], bone=[224,201,160], chalk=[237,221,189], rust=[120,51,26]
const accents=[[198,31,72],[29,95,141],[37,117,103],[184,93,26]]
const randSeed = seed=>{
  let a=seed>>>0
  return ()=>((a=(Math.imul(a,1664525)+1013904223)>>>0)/4294967296)
}
function field(r){
  const vals=Float32Array.from({length:128*128},r)
  const at=(x,y)=>vals[(x&127)+128*(y&127)]
  return (x,y)=>{
    const a=Math.floor(x),b=Math.floor(y),u=smooth(x-a),v=smooth(y-b)
    return blend(blend(at(a,b),at(a+1,b),u),blend(at(a,b+1),at(a+1,b+1),u),v)
  }
}
function print(art,x,y){
  let a=3*(art*65536+Math.floor(clip(y)*255)*256+Math.floor(clip(x)*255))
  return [source[a],source[a+1],source[a+2]]
}
// The layer layout is also used by Scraps::scrap in the game.
function make(id){
  const kind=id>>2, v=id%4, seed=10127+id*7919
  const r=randSeed(seed), wash=field(r), red=accents[v]
  const corner=r()<.5, cut=r()*.24+.09, oilX=r(), oilY=r()
  const tearY=r()*.67+.11, code=Array.from({length:31},r)
  const printed = [[2,13,19,11],[16,1,17,12],[12,18,14,10],[0,20,13,15]]
  const folds=Array.from({length:kind===4?13:6},()=>{
    let a=r()*Math.PI
    return [Math.cos(a),Math.sin(a),r()-.5,.004+r()*.011,r()*.29+.12]
  })
  const grit=Array.from({length:29},()=>[r(),r(),.006+sq(r())*.064,.32+.61*r()])
  for(let j=0;j<size;j++)for(let i=0;i<size;i++){
    const x=(i+.5)/size,y=(j+.5)/size,X=x-.5,Y=y-.5
    let fleck=r(),coarse=wash(4*x,4*y),mottle=wash(14*x,14*y)
    let grain=wash(59*x,59*y),fibre=wash(x*43,y*143)
    let chip=.049*(grain-.43)+.059*(mottle-.42)+.015*fleck
    let border=Math.min(x,1-x,y,1-y)
    let edge=border-chip*.58
    let crease=0
    // The edge of a fold has a fine bright fibre and a much wider dirty side.
    for(const [a,b,h,w,k] of folds){
      let t=(a*X+b*Y-h+.009*mottle)/w
      crease+=k*(Math.max(0,1-Math.abs(t))-.75*Math.max(0,1-Math.abs(t-1.54)*.52))
    }
    const ridge=wash(x*3.2+.02*grain,y*2.2+.09*mottle)
    const stain=Math.sqrt(sq((x-oilX)*.69)+sq((y-oilY)*.93))-.16-.17*coarse+.074*(mottle-.5)+chip*.23
    let sh=1+crease*.88+.13*(coarse-.5)+.25*(mottle-.5)+.22*(grain-.5)+.14*(fleck-.5)
    let c=bone
    if(kind===0){
      // Curl, drying edge, waxy ribs and missing bites on each leaf.
      let mid=X-.081*Math.sin(5*y+v)
      let rib=Math.abs(mid)*.64-y
      let veins=Math.pow(.5+.5*Math.cos(45*rib+1.7*mottle),12)
      edge=Math.min(edge,.48*Math.pow(Math.sin(Math.PI*y),.67)-Math.abs(mid)-chip)
      c=[[232,161,68],[177,76,32],[132,141,57],[203,112,28]][v]
      c=tint(c,[74,44,24],.76*smooth((.17-edge)*6.4)+.18*ridge)
      sh+=.27*veins+.42*Math.max(0,1-Math.abs(mid)*46)-.21*Math.sin(7*mid)
    }else if(kind===1){
      // Shredded cedar and broken bark.
      const furrow=wash(26*x+1.72*coarse,2*y)
      c=tint([67,39,24],[202,129,66],furrow)
      sh+=.49*(wash(63*x+1.87*coarse,5*y)-.5)
      edge-=.097*wash(x*12,y*4)
    }else if(kind===2){
      // Thermal till roll. Uneven dot matrix lines, amount column, rule
      // and a faded bar code. Some ink is lost to the damp.
      c=tint(chalk,[150,159,148],.42*coarse)
      const row=Math.floor(y*30)
      const type=wash(Math.floor(x*36),row)
      if(y<.17&&x>.068&&x<.93)c=y<.089?red:ink
      if(y>.18 && y<.73 && y*30-row<.63 && x>.08 && x<.91 &&
        (x<.21+.45*code[row] || x>.74) && type>.27)c=tint(c,ink,.47+.41*type)
      if(y>.75&&y<.78)c=ink
      if(y>.814&&y<.932&&x>.142&&x<.84&&code[Math.floor(30*x)]>.54)c=ink
      edge-=.027*(.5+.5*Math.cos(86*x))
    }else if(kind===3){
      // Punched transit stock with a partial station graphic.
      c=tint(bone,red,.1+.19*mottle)
      if(y<.65)c=print(printed[0][v],x,.019+.88*y)
      if(y>.66&&y<.725)c=red
      if(y>.787&&y<.916&&x>.07&&x<.89&&code[Math.floor(28*x)]>.22)c=ink
      if(y>.74&&y<.76&&Math.sin(x*80)<.42)edge=-1
      edge=Math.min(edge,Math.hypot(x-.77,y-.85)-.065)
    }else if(kind===4){
      // Wrinkled foil, crimped edges and an opened seam.
      c=print(printed[1][v],.11+x*.77,.095+y*.84)
      if(y<.092||y>.913)c=tint(ink,chalk,.52+.22*Math.cos(x*99))
      if(x<.122)c=tint(red,ink,.3)
      edge-=.023*(.5+.5*Math.cos(76*x))
      sh+=.33*crease+.38*(wash(12*x,2*y)-.5)
    }else if(kind===5){
      // Torn sections of street posters with exposed pulp.
      c=print(printed[2][v],x*.85+v*.033,y*.84+.08)
      edge=Math.min(edge,.74+.14*coarse-x+.23*y-1.8*chip)
    }else if(kind===6){
      // Frayed packing tape.
      c=tint(red,bone,.22*mottle)
      if(Math.abs(X)>.35)c=ink
      if(((x*.83+y*6)%1)<.34)c=tint(c,chalk,.74)
      edge-=.078*wash(x*40,y*5)
    }else if(kind===7){
      // Tattered sack with a shipping stencil and old tape.
      c=tint([194,147,92],[127,86,55],ridge)
      if(Math.abs(X)>.39)c=tint(c,ink,.34)
      if(y>.19 && y<.403 && x>.17 && x<.83)c=tint(red,ink,.41)
      if(y>.197 && y<.398 && Math.abs(X)<.17&&Math.abs(X)+.11<y-.065)c=bone
      if(y>.49&&y<.76&&x>.22&&x<.791)c=tint(c,chalk,.67)
      if(y>.537&&y<.681&&x>.27&&x<.74&&code[Math.floor(x*29)]>.51)c=ink
      sh+=.16*Math.cos(129*x)
      edge-=.017+.052*mottle
    }else if(kind===8){
      // A rolled can label with the bare metal showing through the enamel.
      c=print(printed[3][v],y,x)
      if(y<.068 || y>.931)c=red
      if(ridge+.33*grain+.25*fleck>1.063)c=tint([110,109,99],chalk,.76*grain)
      edge=1
    }else{
      // Unprinted stock for runtime crops. The grain belongs to the
      // torn edge, independently of the section of the printed sheet.
      c=tint([239,235,225],bone,.22+.49*ridge)
    }
    if(kind!==8){
      const torn=corner?x:1-x
      edge=Math.min(edge,torn+(v%2?y:1-y)*1.2-cut-chip)
      edge=Math.min(edge,Math.abs(y-tearY+.21*x+.34*chip)+x*.29-.055)
      if(edge<.022 && kind>=2)c=tint(c,bone,.67)
    }
    // Tyre dirt, rust flecks, water tide lines, missing ink and paper fibres.
    sh-=.33*(1-smooth(border*6))*(.5+ridge)
    sh-=.38*smooth(6.4*(.44-ridge)+.86*(.45-grain))
    sh-=.26*Math.max(0,1-52*Math.abs(stain))
    if(stain<.005)c=tint(c,rust,.19+.26*coarse)
    for(const [u,w,s,k] of grit){
      const d=sq((x-u)/s)+sq((y-w)/(s*.61))
      if(d<.56+mottle+.47*grain)sh-=k*(1-smooth(.67*d))
    }
    if(kind!==0 && kind!==1){
      let lost=clip(.23*(1-ridge)+Math.max(0,4*(.83*grain+.41*fleck-.97)))
      c=tint(c,kind===8?chalk:bone,lost*.88)
    }
    sh+=.17*(fibre-.5)
    if(grain>.86 && mottle>.74 && kind!==8)edge=-1
    const a=4*((id*size+j)*size+i)
    for(let t=0;t<3;t++)pixels[a+t]=Math.round(clip((c[t]*Math.max(.2,sh)+[4,6,10][t])/255)*255)
    pixels[a+3]=Math.round(255*smooth(edge*size+.43))
  }
}
for(let i=0;i<count;i++)make(i)
if(process.argv.includes('--check')){
  if(!zlib.gunzipSync(fs.readFileSync(target)).equals(pixels))throw Error('Rebuild litter.bin.gz')
}else fs.writeFileSync(target,zlib.gzipSync(pixels,{level:9}))
if(process.argv.includes('--proof')){
  const grid=Buffer.alloc(3*size*size*36)
  for(let n=0;n<36;n++)for(let i=0;i<size;i++)for(let j=0;j<size;j++){
    const a=4*((n*size+j)*size+i)
    const b=3*((Math.floor(n/6)*size+j)*6*size+(n%6)*size+i)
    for(let c=0;c<3;c++)grid[b+c]=blend([22,27,31][c],pixels[a+c],pixels[a+3]/255)
  }
  process.stdout.write('P6\n'+size*6+' '+size*6+'\n255\n')
  process.stdout.write(grid)
}
