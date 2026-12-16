// Bake one repeatable field of brush marks. RGB and A store independent
// scalar masks, not colour. This file is only used by the art tools.
const fs = require('node:fs')
const zlib = require('node:zlib')
const path = require('node:path')
const n = 512
const output = new Uint8Array(n*n*4)
let seed = 0x19910823
function random() {
  seed = (Math.imul(seed,1664525)+1013904223)>>>0
  return seed / 4294967296
}
function span(a,b) { return a + random()*(b-a) }
const limit = v=>Math.min(1,Math.max(v,0))
for(let k=0;k<output.length;k+=4) {
  output[k]=128
  output[k+1]=Math.round(span(74,182))
}
function drag(channel, x,y, len,width, angle, bend,taper,value,pressure) {
  const dx=Math.cos(angle), dy=Math.sin(angle)
  const W=Math.ceil(Math.abs(dx)*len+Math.abs(dy)*(width+Math.abs(bend))+3)
  const H=Math.ceil(Math.abs(dy)*len+Math.abs(dx)*(width+Math.abs(bend))+3)
  const phase=span(0,6.28), fibres=[]
  for(let j=0;j<2*width+6;j++) fibres.push(span(.67,1.15))
  for(let b=Math.floor(y-H);b<=y+H;b++) for(let a=Math.floor(x-W);a<=x+W;a++){
    let t=((a-x)*dx+(b-y)*dy)/len
    if(Math.abs(t)>1.1)continue
    let c=(b-y)*dx-(a-x)*dy-bend*(t*t-.4)
    let bristle=fibres[Math.floor(c+width+2)]||.75
    const end=1-Math.abs(t)+.26*(bristle-.88)
    if(end<=0) continue
    let thick=width*(1-taper*t*t)*(.96+.083*Math.sin(t*8+phase))
    let alpha=limit(end*len*.52)*limit(thick+.58-Math.abs(c))*pressure
    if(alpha<=0)continue
    let k=4*((b&(n-1))*n+(a&(n-1)))+channel
    if(channel<=1){
      let paint=value+(bristle-.9)*(channel?87:43)
      output[k]=Math.min(255,Math.max(0,Math.round(output[k]+(paint-output[k])*limit(alpha))))
    }else{
      output[k]=Math.max(output[k], Math.round(alpha*value*limit(bristle)))
    }
  }
}
// Broad underpainting and dry knife cuts across that first layer.
for(let [count,ch,l,w,pressure] of [[430,0,54,17,.87],[940,0,22,5.5,.61],
                                   [1870,1,24,4.3,.78],[3200,1,10,1.3,.7]]) {
  for(let j=0;j<count;j++){
    const angle=(random()<.23?1.41:.25)+span(-.53,.53)
    drag(ch,span(0,n),span(0,n),l*span(.42,1.6),w*span(.42,1.48),angle,
         w*span(-.45,.45),span(.18,.98),span(14,241),pressure)
  }
}
// Irregular families of tapered, curved hatch marks.
for(let j=0;j<194;j++){
  const a=(random()<.22?-1.06:.83)+span(-.29,.29)
  const x=span(0,n),y=span(0,n),pitch=span(3.1,6.5),bend=span(-1.9,1.9)
  const count=Math.floor(span(3,10)),length=span(7,30)
  for(let i=0;i<count;i++) {
    drag(2,x+i*Math.sin(a)*pitch+span(-2,2), y-i*Math.cos(a)*pitch+span(-2,2),
         length*span(.33,1.),span(.43,1.03),a+span(-.071,.071),bend,.9,span(131,255),.97)
  }
}
// Split stitches, worn-through flecks and short paint chips.
for(let i=0;i<2150;i++){
  let x=span(0,n),y=span(0,n),a=span(-1,1),len=i<160?span(6,23):span(.56,3.2)
  for(let j=0;j<3;j++)
    drag(3,x+span(-5,5),y+span(-3,3),len*span(.28,1.2),span(.36,1.54),
       a+span(-.27,.27),.5,.67,span(120,255),.94)
}
const file=path.join(__dirname,'..','assets','brush.bin.gz')
const data=zlib.gzipSync(output,{level:9})
if(process.argv.includes('--check')){
  if(!zlib.gunzipSync(fs.readFileSync(file)).equals(output))throw Error('Brush masks are out of date')
}else fs.writeFileSync(file,data)
console.log('Paint, dry brush, hatching and wear packed in '+data.length+' bytes')
