#!/usr/bin/env node
// Relief inks in the district's own coordinate system. 384 texels cover
// 4 m. X and Y wrap. The coloured wash is chosen later by the game.
// R is engraved light/dark, G exposes the undercoat, B retains moisture.
'use strict'
const fs=require('node:fs'), zlib=require('node:zlib'), path=require('node:path')
const layers=8, size=384, pitch=size*3, clamp=x=>Math.min(255,Math.max(0,Math.round(x)))
const output=path.resolve(__dirname,'../assets/walls.bin.gz')
function sheet(mat){
  let seed=123456+mat*7837
  const random=()=>((seed=(Math.imul(1664525,seed)+1013904223)>>>0)/4294967296)
  const N=size, pixels=Buffer.alloc(pitch*N)
  const index=(x,y)=>((x%N+N)%N)*3+((y%N+N)%N)*pitch
  const choose=(a,b)=>a+Math.floor(random()*(b-a))
  function put(x,y,shade,chip=0,wet=0){
    let k=index(x,y)
    pixels[k]=clamp(shade)
    pixels[k+1]=clamp(chip)
    pixels[k+2]=clamp(wet)
  }
  // Broken dry strokes. No antialiased white fringe around the black key.
  function stroke(x,y,u,v,w,shade,chip=0,wet=0,skip=0){
    const nx=u-x,ny=v-y,steps=Math.max(1,Math.ceil(Math.max(Math.abs(nx),Math.abs(ny))))
    for(let j=0;j<=steps;j++){
      if(skip && random()<skip)continue
      const i=Math.round(x+nx*j/steps),k=Math.round(y+ny*j/steps)
      const width=Math.abs(nx)>Math.abs(ny)
      for(let n=0;n<w;n++)put(i+(width?0:n),k+(width?n:0),shade,chip,wet)
    }
  }
  function flake(x,y,w,h,amount){
    let p=0
    for(let j=0;j<h;j++){
      p+=choose(-1,2)
      let width=Math.round(w*(.5- Math.abs(j/h-.5))*(.85+random()))
      stroke(x+p-width,y+j-1,x+p+width,y+j-1,1,216,0,27,.41)
      stroke(x+p-width,y+j,x+p+width,y+j,1,82+random()*54,amount,63,.1)
    }
    for(let j=0;j<3;j++)put(x+choose(-w,w),y+choose(-4,h+3),64,amount,66)
  }
  function bolt(x,y,r){
    for(let j=-r;j<=r;j++)for(let i=-r;i<=r;i++){
      const d=i*i+j*j
      if(d<=r*r)put(x+i,y+j,d>(r-1)*(r-1)?(j<0?235:53):d<r?45:89,27,175)
    }
    stroke(x-1,y-r,x-1,y-r-choose(3,19),1,100,45,227,.17)
  }
  function crack(x,y,count){
    let s=choose(-5,6)
    for(let j=0;j<count;j++){
      s=Math.min(6,Math.max(-6,s+choose(-4,5)))
      let u=x+s,v=y-choose(3,11)
      stroke(x+1,y,u+1,v,1,219,7,0,.42)
      stroke(x,y,u,v,1+(j<count/3?1:0),53+j*5,18,89)
      if(j===3 && count>=7)crack(x,y,3)
      x=u;y=v
    }
  }
  function hatch(x,y,w,h){
    for(let k=0;k<w;k+=choose(3,6)){
      let dy=Math.max(1,Math.round(h*(.99-k/w)*(.64+random())))
      stroke(x+k,y,x+k+dy*.45,y+dy,1,77,22,44,.15)
    }
  }
  // Etch into the existing plate. Leave the main course, grain or folds
  // underneath the marks. Every helper wraps, including a scar over an edge.
  function etch(x,y,delta,loss=0,water=0){
    const k=index(x,y)
    pixels[k]=clamp(pixels[k]+delta)
    pixels[k+1]=Math.max(pixels[k+1],loss)
    pixels[k+2]=Math.max(pixels[k+2],water)
  }
  function pit(x,y,radius,loss,water){
    const flat=choose(1,3)
    for(let j=-radius;j<=radius;j++){
      const half=Math.round(Math.sqrt(radius*radius-j*j)*(.62+random()*.47))
      for(let i=-half;i<=half;i++){
        if(random()<.083)continue
        const lip=j===-radius||i===-half
        etch(x+i,y+j,lip?34:-34-flat*12,lip?0:loss,lip?0:water)
      }
    }
  }
  function runoff(x,y,len,loss){
    // One dark channel and a broken, pale ridge of deposits beside it.
    const side=choose(0,2)?1:-1
    let u=x
    for(let j=0;j<len;j++){
      const head=1-j/len
      if(random()<.06)u+=choose(-1,2)
      if(random()<.55+.45*head){
        etch(u,y-j,-8-24*head,Math.round(loss*head),148)
        if(j<.44*len)etch(u-side,y-j,-11,Math.round(loss*.36),119)
        if(random()<.53)etch(u+side,y-j,13,0,172)
      }
    }
  }
  function wear(){
    if(mat===0||mat===1||mat===4){
      const cast=mat===1,brick=mat===4
      // Small air holes in shuttered concrete. Clusters are large enough
      // to survive minification. The glazed tile chips at grout crossings.
      for(let i=0;i<(cast?229:brick?152:40);i++){
        const x=choose(0,N),y=choose(0,N)
        if(mat===0){
          pit(x-x%24+2,y-y%24+2,choose(1,4),121,93)
          continue
        }
        const radius=choose(2,12)
        for(let j=0;j<choose(4,11);j++){
          const u=x+choose(-radius,radius),v=y+choose(-radius,radius)
          etch(u,v,-choose(30,95),25,133)
          etch(u-1,v-1,35)
        }
        if(i%5===0)pit(x,y,choose(1,4),brick?76:41,168)
      }
      if(cast){
        for(let y=0;y<N;y+=96)for(let x=0;x<N;x+=192)
          for(const dx of [14,174])runoff(x+dx,y+78,choose(11,67),89)
      }
    }else if(mat===2||mat===6){
      // Rivet blooms on folded steel, grazing scrapes across the rolling
      // direction on machinery. Oxide is duller than the exposed edge.
      if(mat===2){
        for(let y=0;y<N;y+=192)for(let x=15;x<N;x+=24){
          if(random()<.68)runoff(x,y+8,choose(8,89),choose(42,113))
        }
      }
      for(let i=0;i<(mat===2?49:68);i++){
        const x=choose(0,N),y=choose(0,N),slope=(random()-.5)*.45
        const span=choose(5,44),coarse=choose(2,7)
        for(let k=0;k<coarse;k++){
          const start=choose(0,span),end=choose(start,span+3)
          const base=y+choose(-3,4)
          for(let j=start;j<end;j++){
            if(random()<.26)continue
            const v=base+Math.round(slope*j)
            etch(x+j,v,-32,74,86)
            if(random()<.51)etch(x+j,v-1,43,19,183)
          }
        }
        if(i%3===0){
          const r=choose(1,4)
          pit(x,y,r,208,108)
          runoff(x,y-r,choose(6,38),147)
        }
      }
    }else if(mat===3){
      // A split follows the grain, then forks. Narrow torn fibres catch
      // the light on one bank of the crack.
      for(let x=0;x<N;x+=16){
        for(let i=0;i<4;i++){
          const u=x+choose(4,13),y=choose(0,N),len=choose(8,76)
          for(let j=0;j<len;j++){
            const offset=Math.round(1.2*Math.sin(j*.062))
            etch(u+offset,y-j,-47,49,89)
            if(j%5)etch(u+offset+1,y-j,28)
            if(j<len*.37)etch(u+offset-1,y-j,-18,21)
          }
        }
      }
    }else if(mat===5){
      // Beads and short, slow runs. The blue mask is gated by the rain
      // and shelter map at render time.
      for(let i=0;i<217;i++){
        const x=choose(0,N),y=choose(0,N)
        put(x,y,119,0,254)
        put(x-1,y-1,204,0,252)
        if(i%5===0)stroke(x,y+1,x,y+choose(3,13),1,149,0,217,.14)
      }
    }else if(mat===7){
      // Clusters of crushed flint and torn-out pockets. Most of the tar
      // stays quiet. Broken-up shoulders retain more water than the crown.
      for(let i=0;i<159;i++){
        const x=choose(0,N),y=choose(0,N),span=choose(4,18)
        for(let j=0;j<12;j++){
          const u=x+choose(-span,span),v=y+choose(-span,span)
          const large=j<3,cut=choose(30,83)
          etch(u,v,-cut,39,153)
          etch(u,v-1,cut-13)
          if(large){
            etch(u+1,v,-cut,18,126)
            etch(u+1,v-1,cut-17)
            etch(u,v+1,-19,13,122)
          }
        }
        if(i%4===0)pit(x,y,choose(2,5),64,157)
      }
      // Branched fractures and patching compound, with an exposed lip.
      for(let i=0;i<9;i++){
        let x=choose(0,N),y=choose(0,N),slope=(random()-.5)*2
        const len=choose(20,110)
        for(let j=0;j<len;j++){
          const v=Math.round(y)
          if(j%10===0)slope= Math.max(-1,Math.min(1,slope+(random()-.5)))
          if(j===15 && i%3===0)crack(x,v,4)
          if(random()<.24)etch(x,v-2,47)
          etch(x,v-1,-19,38,94)
          etch(x,v,-76,123,191)
          if(j<len*.47)etch(x,v+1,-37,86,142)
          x++;y+=slope+choose(-1,2)*.57
        }
      }
    }
    return pixels
  }
  // Three masonry bonds. Each unit gets its own registration, recessed
  // joint, short sunward lip and a handful of ragged corners.
  if(mat===0 || mat===1 || mat===4){
    const ceramic=mat===0, cast=mat===1
    let w=cast?192:ceramic?24:24,h=cast?96:ceramic?24:8
    for(let y=0;y<N;y+=h)for(let i=0;i<N;i+=w){
      const x=i+(!ceramic&&!cast&&y/h%2?w/2:0)
      let light=choose(160,201)
      if(!cast&&random()<.054)light-=32
      const brick=mat===4
      for(let v=0;v<h;v++)for(let u=0;u<w;u++){
        const r=w-1-u,t=h-1-v,d=Math.min(u,v,r,t)
        // One recessed seam shared by successive courses. Preserve the
        // face of the small units when minified along a long wall.
        const bevel=u===1||t===0?brick?17:32:v===1||r===0?brick?-14:-24:0
        let lit=light+bevel,chip=0,wet=ceramic?143:cast?32:48
        if(cast){
          lit-=Math.max(0,12-Math.min(u,t))*(1.53+random())
          if(v%24<2)lit-=16
          if(u%67===0 && v%24<16)lit-=12
        }
        if(brick && random()<.156)lit+=choose(-31,24)
        if(u===0||v===0){
          lit=(cast?48:ceramic?84:92)+choose(0,17)
          wet=cast?98:ceramic?51:119
        }else if(brick && d<2 && random()<.026){
          lit=63
          chip=67
        }
        put(x+u,y+v,lit,chip,wet)
      }
      if(cast){
        for(let dx of [14,174])for(let dy of [11,81])bolt(x+dx,y+dy,3)
        hatch(x+3,y+3,choose(12,38),choose(11,21))
        stroke(x+3,y+2,x+w-3,y+2,1,68,59,123,.13)
        for(let j=0;j<6;j++)flake(x+choose(0,w),y+choose(-2,2),choose(3,11),choose(3,8),95)
      } else if(random()<(brick?.031:.145)) {
        hatch(x+2,y+2,choose(5,15),choose(5,11))
      }
      if(ceramic&&random()<.37)stroke(x+4,y+h-4,x+11,y+h-4,1,217,0,216,.25)
    }
    for(let i=0;i<(cast?5:ceramic?3:6);i++)crack(choose(0,N),choose(0,N),choose(4,13))
  }
  if(mat===2) {
    // Folds in a painted steel shutter, riveted to two horizontal rails.
    for(let j=0;j<N;j++)for(let i=0;i<N;i++){
      const u=i%24,v=j%192
      let shade=167+Math.floor(i/24)%4*4
      if(u<9)shade=[98,69,75,89,134,214,228,204,186][u]
      if(v<5)shade=[45,58,91,225,152][v]
      put(i,j,shade,0,u<4?68:u<9?201:105)
    }
    for(let j=0;j<N;j+=192)for(let i=0;i<N;i+=24){
      bolt(i+15,j+10,2)
      hatch(i+6,j+5,choose(6,14),choose(12,35))
      for(let m=0;m<4;m++){
        const x=i+choose(2,9)
        stroke(x,j+191,x,j+191-choose(3,57),choose(1,3),113,choose(16,162),174,.17)
      }
    }
  }
  if(mat===3){
    // Cut boards. The rings turn the grain around knots.
    for(let x=0;x<N;x+=16){
      const light=choose(134,194),knot=choose(0,N),cx=choose(5,12)
      for(let j=0;j<N;j++)for(let i=0;i<16;i++){
        const dy=(j-knot+576)%384-192, dx=i-cx, r=dx*dx+.1*dy*dy
        const turn=1.65*Math.sin(.85*dx)/(1.+r*.012)
        const ring=Math.sin(2.43*i+turn+.61*Math.cos(2*Math.PI*j/N))
        let lit=light+Math.round(ring*3)*4
        if(i<3)lit=[56,126,207][i]
        if(i===15)lit=124
        if(r<26)lit=r<7?54:r<13?183:r<20?87:143
        put(x+i,j,lit,0,30)
      }
      for(let k=0;k<16;k++){
        const cx0=x+choose(4,15),y=choose(0,N)
        stroke(cx0,y,cx0+choose(-1,2),y+choose(7,103),1,light*choose(52,84)*.01,13,28,.09)
      }
      for(let j=0;j<N;j+=192){
        bolt(x+10,j+8,2)
        if(random()<.2){
          stroke(x,j,x+15,j+1,2,42)
          hatch(x+3,j+3,14,11)
        }
      }
    }
  }
  if(mat===5){
    // A fine continuous reinforcement grid behind drops. The environment
    // reflection moves with the viewer and lives in the fragment shader.
    for(let j=0;j<N;j++)for(let i=0;i<N;i++){
      const wire=(i+j)%16===0||((i-j+384)%16===0)
      const frost=12*Math.cos(j*Math.PI*2/N)+6*Math.cos((i-j)*Math.PI/96)
      put(i,j,159+(wire?-35:Math.round(frost/4)*4),0,wire?124:170)
    }
    for(let k=0;k<125;k++){
      const x=choose(0,N),y=choose(0,N),h=choose(5,71)
      stroke(x,y,x-1,y-h,choose(1,3),146,7,230,.11)
      stroke(x+1,y-h,x+1,y-h+choose(1,5),1,224,0,244)
      put(x,y-h-1,84,3,253)
    }
    for(let i=0;i<340;i++){
      const x=choose(0,N),y=choose(0,N)
      put(x,y,105,0,209)
      put(x+1,y+1,206,2,222)
    }
    if(random()<.9)crack(choose(0,N),choose(0,N),7)
    return wear()
  }
  if(mat===6){
    // Rolled metal, dry brush across the machinery enamel, local bare
    // steel and staining. The blue channel controls reflected light.
    for(let j=0;j<N;j++){
      const shade=choose(157,172)
      for(let i=0;i<N;i++)put(i,j,shade,0,154)
      for(let k=0;k<7;k++){
        const x=choose(0,N)
        stroke(x,j,x+choose(5,39),j,1,choose(145,189),0,choose(96,167),.18)
      }
    }
    for(let k=0;k<46;k++){
      const x=choose(0,N),y=choose(0,N)
      stroke(x,y,x-1,y-choose(3,31),choose(1,4),150,47,182,.14)
      flake(x,y,choose(1,5),choose(2,7),choose(92,207))
    }
    for(let k=0;k<26;k++){
      const x=choose(0,N),y=choose(0,N)
      const u=x+choose(3,38),v=y+choose(-7,10)
      stroke(x,y,u,v,1,112,147,200,.12)
      stroke(x,y+1,u,v+1,1,232,33,228,.39)
    }
    return wear()
  }
  if(mat===7){
    // Broken aggregate, tar-filled cracks, wet seams and pale chippings.
    // Quantised values keep the repeatable tile cheap to ship to browsers.
    for(let j=0;j<N;j++)for(let i=0;i<N;i++){
      const pebble=random()
      put(i,j,pebble<.35?137:pebble<.87?158:185,0,pebble<.35?119:63)
    }
    for(let k=0;k<1350;k++){
      const x=choose(0,N),y=choose(0,N)
      const light=choose(164,217)
      stroke(x,y,x+choose(1,4),y+choose(0,2),1,light,32,24)
      put(x,y-1,103,35,138)
    }
    for(let i=0;i<5;i++)crack(choose(0,N),choose(0,N),choose(6,17))
    for(let j=0;j<14;j++){
      const x=choose(0,N),y=choose(0,N)
      stroke(x,y,x+choose(1,5),y+choose(5,36),choose(2,5),108,164,208,.12)
    }
    return wear()
  }
  for(let j=0;j<(mat===0?36:mat===1?61:99);j++){
    const w=choose(2,mat===0?5:11)
    flake(choose(0,N),choose(0,N),w,choose(2,mat===3?24:8),choose(110,230))
  }
  // Low frequency scuffs tie the rows together. Keep the plate compressible.
  for(let k=0;k<150;k++){
    let x=choose(0,N),y=choose(0,N)
    for(let j=0;j<choose(6,47);j++){
      let i=index(x+choose(0,2),y-j)
      pixels[i]=clamp(pixels[i]*.79)
      pixels[i+2]=Math.max(97,pixels[i+2])
    }
  }
  return wear()
}
function bake(){
  return require('./surface-finish.cjs').apply('walls',Buffer.concat(Array.from({length:layers},(_,i)=>sheet(i))))
}
if(require.main===module){
  const blob=zlib.gzipSync(bake(),{level:9})
  fs.writeFileSync(output,blob)
  console.log('Eight finish plates, '+blob.length+' bytes packed')
}
module.exports={bake,size,layers}
