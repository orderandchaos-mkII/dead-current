// World-scale relief for the three district print runs. These are material
// response maps, not colours. Red is the ink/height signal, green exposes
// the substrate and blue is retention on stone or polish on sealed stock.
// A fracture has one shape, from which all three channels are derived.
'use strict'
const fs=require('node:fs')
const zlib=require('node:zlib')
const side=384, stride=side*side*3
const wrap=(n,size)=>n-size*Math.floor(n/size)
const byte=x=>Math.max(0,Math.min(255,Math.round(x)))
const saturate=v=>Math.min(1,Math.max(0,v))
const fade=v=>v*v*(3-2*v)
const mix=(a,b,k)=>a+(b-a)*k
const modes={
  walls:{0:'tile',1:'cast',2:'steel',3:'pine',4:'brick',6:'steel',7:'aggregate'},
  highcross:{48:'cast',49:'tile',50:'steel',51:'paver',53:'terrazzo'},
  blackpine:{16:'soil',17:'bark',18:'steel',19:'brick',20:'cast',21:'steel',22:'steel',
             25:'pine',26:'slag',27:'steel',89:'rock'}
}

function finish(plate,mode,seed){
  if(plate.length!==stride) throw Error('Expected a 384 x 384 RGB plate')
  let state=seed>>>0
  const roll=()=>((state=(Math.imul(1664525,state)+1013904223)>>>0)/4294967296)
  const pixel=(x,y)=>3*(wrap(y,side)*side+wrap(x,side))
  // A periodic lattice at an integer number of cycles. Distort the
  // coordinates, never the texture boundary, so all mip levels tile.
  function wash(nx,ny){
    const values=Float32Array.from({length:nx*ny},roll)
    const v=(x,y)=>values[wrap(y,ny)*nx+wrap(x,nx)]
    return (x,y)=>{
      const u=x*nx/side,w=y*ny/side,i=Math.floor(u),j=Math.floor(w)
      const t=fade(u-i)
      return mix(mix(v(i,j),v(i+1,j),t),mix(v(i,j+1),v(i+1,j+1),t),fade(w-j))
    }
  }
  // Distances on either side of a chipped edge in texels. Each piece
  // has a stable value and facing. Keep a narrow cut on the dark side,
  // and a shorter, broken dry lip facing the light.
  function pieces(cols,rows){
    const sites=Array.from({length:cols*rows},()=>[.14+.72*roll(),.14+.72*roll(),roll()])
    const hit={}
    return (x,y)=>{
      const u=x*cols/side,v=y*rows/side,ix=Math.floor(u),iy=Math.floor(v)
      let first=9,second=9
      for(let j=iy-1;j<=iy+1;++j)for(let i=ix-1;i<=ix+1;++i){
        const point=sites[wrap(j,rows)*cols+wrap(i,cols)]
        const dx=u-i-point[0],dy=v-j-point[1],d=dx*dx+dy*dy
        if(d<first){
          second=first;first=d
          hit.value=point[2];hit.facing=dy-.64*dx
        }else if(d<second)second=d
      }
      hit.seam=(Math.sqrt(second)-Math.sqrt(first))*side/(cols+rows)
      hit.radial=first
      return hit
    }
  }
  const timber=mode==='bark'||mode==='pine'
  const granular=['aggregate','soil','slag','terrazzo'].includes(mode)
  const stain=wash(5,6),grain=wash(24,29),bend=wash(11,9)
  const warp=wash(52,43), flint=pieces(57,62), breaks=timber?pieces(27,5):pieces(6,5)
  for(let y=0,at=0;y<side;++y) for(let x=0;x<side;++x,at+=3){
    let r=plate[at],g=plate[at+1],b=plate[at+2]
    const patch=stain(x,y), grit=grain(x,y), tooth=warp(x,y)
    const u=x+12*(bend(x,y)-.5)+3.9*(tooth-.5)
    const v=y+11*(bend(y+23,x)-.5)+3.7*(grit-.5)
    const fault=breaks(u,v)
    const damage=.49*patch+.32*grit+.19*tooth
    const shaded=fault.facing<0
    if(granular){
      // Clustered stone in a softer binder. The little dark notches
      // carry moisture before a sheet can form over the higher facets.
      const p=flint(x+1.2*tooth,y+1.6*grit)
      const road=mode==='aggregate', fine=mode==='terrazzo'
      const chip=p.radial<.135 && p.value>.63 && damage>.375
      const hollow=p.value<.23 && p.radial<.23
      const nick=p.seam<.57 && damage>.5
      const edge=chip && p.facing>.13
      const pit=hollow || nick
      const depth=(pit?1:0)-(chip ? .74 : 0)
      const shine=edge?55:chip?19:pit?-28:0
      r+=shine*(fine ? .45 : 1)
      if(road) {
        const depression=Math.round(5*(.68*patch+.32*grit-.5))
        r+=depression*6+(p.value>.53?4:-5)
        b=Math.max(.63*b,88-22*depression+43*depth)
      }else if(!fine && pit)b=Math.max(b,117)
      if(!fine && fault.seam<1.75 && damage>.51 && fault.value>.31){
        if(fault.seam<.32+.46*tooth){
          r*=.59;g=Math.max(g,105);b=Math.max(b,184)
        }else if(!shaded && p.value>.4) {r+=43;b*=.44}
      }
    }else if(timber){
      if(fault.seam<1.35 && damage>.345){
        if(fault.seam<.52+.21*grit){r*=.46;b=Math.max(b,87)}
        else if(!shaded)r+=36
      }
    }else if(mode==='steel'){
      // Lifting paint leaves a bright rim, then a thin exposed bevel,
      // then rough oxidation. The centre of a rust spot cannot shine.
      const loss=damage+.15*g/255+.19*tooth
      if(loss>.805){
        if(loss>.857){
          r*=.69;g=Math.max(g,192);b=Math.min(b,22)
        }else if(loss>.831){
          r-=38;g=Math.max(g,143);b=Math.max(b,174)
        }else if(!shaded){r+=46;b=Math.max(b,194)}
      }
    }else{
      const distress=damage+.08*tooth+(r<103 ? .13 : 0)
      const scar=fault.seam<1.33 && grit>.43 && damage>.54
      if(distress>.78 || scar){
        const p=flint(x+tooth,y+tooth)
        const cut=distress>.833 || fault.seam<.48
        if(cut){
          r*=p.seam<.48 ? .66 : .79+.18*p.value
          g=Math.max(g,mode==='tile'?148:79)
          b=mode==='tile'?31:Math.max(114,b)
        }else if(!shaded && p.facing>.01){r+=48;b*=.61}
      }
    }
    plate[at]=byte(r);plate[at+1]=byte(g);plate[at+2]=byte(b)
  }
  if(mode==='soil'){
    // Needles fall in little fans, occasionally remaining attached to a
    // broken twig. The underside is a single ink stroke in the same tile.
    function line(x,y,a,l,light){
      const dx=Math.cos(a),dy=Math.sin(a)
      for(let k=0;k<l;++k){
        const px=Math.round(x+dx*k),py=Math.round(y+dy*k)
        const t=pixel(px,py),s=pixel(px,py-1)
        plate[s]=byte(plate[s]*.64)
        plate[t]=byte(light);plate[t+1]=92;plate[t+2]=19
      }
    }
    for(let n=0;n<460;++n){
      const x=roll()*side,y=roll()*side,a=roll()*2*Math.PI
      if(stain(x,y)<.39)continue
      const wood=n%11===0
      if(wood)line(x,y,a,19,108)
      for(let i=0;i<3;++i){
        const d=wood?i*5:0
        line(x+d*Math.cos(a),y+d*Math.sin(a),a+(i-1)*(.15+.44*roll()),3+roll()*8,129+i*29)
      }
    }
  }
}

function apply(kind,atlas){
  if(!Object.hasOwn(modes,kind) || atlas.length%stride ||
     Math.max(...Object.keys(modes[kind]))>=atlas.length/stride)
    throw Error('Unknown print run or damaged atlas')
  for(const [layer,mode] of Object.entries(modes[kind])){
    const start=Number(layer)*stride
    finish(atlas.subarray(start,start+stride),mode,0x600dc + 1789*layer + kind.length)
  }
  return atlas
}

if(require.main===module){
  const [,,kind,file]=process.argv
  const atlas=apply(kind,zlib.gunzipSync(fs.readFileSync(file)))
  fs.writeFileSync(file,zlib.gzipSync(atlas,{level:9}))
}
module.exports={apply,finish,modes}
