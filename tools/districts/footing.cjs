// Sample half-metre cells on the finished V16 surface. A run in the lookup
// ends at its first excluded cell. Zero falls through to normal street,
// road, rail and works hall behaviour. The native and web builds share it.
'use strict'
const fs=require('node:fs')
const path=require('node:path')
function footing(directory,name,raw){
  const side=2048,half=side/2,grid=new Uint8Array(side*side)
  const start=8+raw.readFloatLE(0)*24
  const concrete=1,metal=2,earth=4,timber=5
  const kinds=new Uint8Array(32)
  for(const code of [1,2,3,4,7,10,17,22])kinds[code]=concrete
  for(const code of [5,6,16])kinds[code]=earth
  for(const code of [9,11,20,23])kinds[code]=metal
  kinds[21]=timber
  const x=[0,0,0],z=[0,0,0]
  for(let batch=8;batch<start;batch+=24){
    if(raw.readFloatLE(batch+20)!==0)continue
    const x0=raw.readFloatLE(batch+8)*2+half-.5,z0=raw.readFloatLE(batch+12)*2+half-.5
    const first=start+raw.readFloatLE(batch)*16,end=first+raw.readFloatLE(batch+4)*16
    for(let v=first;v<end;v+=48){
      const material=raw[v+12]
      if(material<161||material>215)continue
      const floor=kinds[material&31]
      if(!floor)continue // striping, grit, tyre tracks and other thin overpaint
      for(let j=0;j<3;j++){
        x[j]=x0+raw.readInt16LE(v+j*16)/256
        z[j]=z0+raw.readInt16LE(v+j*16+4)/256
      }
      const bottom=Math.max(0,Math.ceil(Math.min(...z))),top=Math.min(side,Math.ceil(Math.max(...z)))
      for(let row=bottom;row<top;row++){
        let left=side,right=0
        for(let i=0,j=2;i<3;j=i++){
          if((z[i]>row)===(z[j]>row))continue
          const edge=x[i]+(row-z[i])/(z[j]-z[i])*(x[j]-x[i])
          left=Math.min(left,edge);right=Math.max(right,edge)
        }
        const base=row*side
        grid.fill(floor,base+Math.max(0,Math.ceil(left)),base+Math.min(side,Math.ceil(right)))
      }
    }
  }
  const rows=[0],spans=[]
  for(let z=0;z<side;z++){
    const base=z*side
    for(let x=0;x<side;){
      const type=grid[base+x]
      while(++x<side&&grid[base+x]===type){}
      if(type||x<side)spans.push((type<<12)|x)
    }
    rows.push(spans.length)
  }
  if(!spans.length)throw Error('Missing property surfaces on '+name)
  const array=(type,id,values)=>{
    const lines=[]
    for(let i=0;i<values.length;i+=32)lines.push(values.slice(i,i+32).join(','))
    return 'constexpr '+type+' '+id+'[]={\n'+lines.join(',\n')+'\n};'
  }
  fs.writeFileSync(path.join(directory,name+'-footing.inc'),[
    'namespace '+name+'Footing {',array('uint32_t','rows',rows),array('uint16_t','spans',spans),'}',''
  ].join('\n'))
  console.log(name,spans.length,'surface spans')
}
module.exports=footing
