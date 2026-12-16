#!/usr/bin/env node
// Relief inks in the district's own coordinate system. 384 texels cover
// 4 m. X and Y wrap. The coloured wash is chosen later by the game.
// R is engraved light/dark, G exposes the undercoat, B retains moisture.
'use strict'
const fs=require('node:fs'), zlib=require('node:zlib'), path=require('node:path')
const size=384, pitch=size*3, clamp=x=>Math.min(255,Math.max(0,Math.round(x)))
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
  // Three masonry bonds. Each unit gets its own registration, recessed
  // joint, short sunward lip and a handful of ragged corners.
  if(mat===0 || mat===1 || mat===4){
    const ceramic=mat===0, cast=mat===1
    let w=cast?192:ceramic?32:48,h=cast?96:ceramic?24:16
    for(let y=0;y<N;y+=h)for(let i=0;i<N;i+=w){
      const x=i+(!ceramic&&!cast&&y/h%2?w/2:0)
      let light=choose(149,190)
      if(!cast&&random()<.054)light-=32
      for(let v=0;v<h;v++)for(let u=0;u<w;u++){
        const r=w-1-u,t=h-1-v,d=Math.min(u,v,r,t)
        const bevel=(u===1||v===h-2)?38:(v===1||u===w-2)?-27:0
        let lit=light+bevel
        if(cast)lit-=Math.max(0,13-Math.min(u,t))*(1.94+random())
        if(!d)lit=(cast?41:ceramic?80:68)+random()*16
        put(x+u,y+v,lit,0,ceramic?116+v:cast?28:46)
      }
      if(cast){
        for(let dx of [14,174])for(let dy of [11,81])bolt(x+dx,y+dy,3)
        hatch(x+3,y+3,choose(12,38),choose(11,21))
        stroke(x+3,y+2,x+w-3,y+2,1,68,59,123,.13)
        for(let j=0;j<6;j++)flake(x+choose(0,w),y+choose(-2,2),choose(3,11),choose(3,8),95)
      } else if(random()<.19) {
        hatch(x+2,y+2,choose(5,15),choose(5,11))
      }
      if(ceramic&&random()<.37)stroke(x+4,y+h-4,x+11,y+h-4,1,217,0,216,.25)
    }
    for(let i=0;i<(cast?5:ceramic?3:6);i++)crack(choose(0,N),choose(0,N),choose(4,13))
  }
  if(mat===2) {
    // Folds in a painted steel shutter, riveted to two horizontal rails.
    for(let j=0;j<N;j++)for(let i=0;i<N;i++){
      const u=i%32,v=j%192
      let shade=167+Math.floor(i/32)%3*5
      if(u<7)shade=[52,38,69,92,216,203,137][u]
      if(v<5)shade=[45,58,91,225,152][v]
      put(i,j,shade,0,u<3?162:98)
    }
    for(let j=0;j<N;j+=192)for(let i=0;i<N;i+=32){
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
    for(let x=0;x<N;x+=24){
      const light=choose(134,194),knot=choose(0,N),cx=choose(7,17)
      for(let j=0;j<N;j++)for(let i=0;i<24;i++){
        const dy=(j-knot+576)%384-192, dx=i-cx, r=dx*dx+.1*dy*dy
        let lit=light+(i%5===1?-5:0)
        if(i<4)lit=[29,52,110,222][i]
        if(i===23)lit=71
        if(r<26)lit=r<7?54:r<13?183:r<20?87:143
        put(x+i,j,lit,0,30)
      }
      for(let k=0;k<16;k++){
        const cx0=x+choose(4,22),y=choose(0,N)
        stroke(cx0,y,cx0+choose(-1,2),y+choose(7,103),1,light*choose(52,84)*.01,13,28,.09)
      }
      for(let j=0;j<N;j+=192){
        bolt(x+10,j+8,2)
        if(random()<.2){
          stroke(x,j,x+23,j+1,2,42)
          hatch(x+3,j+3,14,11)
        }
      }
    }
  }
  if(mat===5){
    // Wired glass. A diagonal reflected strip, cloudy water trails,
    // intermittent lead and hairline breaks. No simulated view through cover.
    for(let j=0;j<N;j++)for(let i=0;i<N;i++){
      let lo=(i*2-j+768)%384
      const shade=lo<85?198:lo<104?132:lo<119?184:109
      const wire=(i+j)%23===0||((i-j+384)%23===0)
      put(i,j,shade-(wire?24:0)+20*Math.cos(j*Math.PI*2/N),0,170)
    }
    for(let k=0;k<116;k++){
      let x=choose(0,N),y=choose(0,N)
      stroke(x,y,x-1,y-choose(4,69),choose(1,4),choose(107,179),0,190,.12)
    }
    for(let k=0;k<7;k++)crack(choose(0,N),choose(0,N),choose(4,12))
    return pixels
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
  return pixels
}
function bake(){
  const layers=Array.from({length:6},(_,i)=>sheet(i))
  return Buffer.concat(layers)
}
if(require.main===module){
  const blob=zlib.gzipSync(bake(),{level:9})
  fs.writeFileSync(output,blob)
  console.log('Six wall plates, '+blob.length+' bytes packed')
}
module.exports={bake,size}
