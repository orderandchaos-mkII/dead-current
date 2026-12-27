// The material film displays a horizontal strip from each 384px plate.
// These are the actual three 8-bit signals bound to the wallInk sampler.
'use strict'
const zlib=require('node:zlib')
const fs=require('node:fs')
const path=require('node:path')
const stock=[
  ['Worn plate', 'blackpine-art',22,'Oxide','Polish'],
  ['Pine boards','walls',3,'Stain','Retention'],
  ['Brickwork','blackpine-art',19,'Stain','Retention'],
  ['Cast concrete','walls',1,'Weathering','Retention'],
  ['Rock','blackpine-art',89,'Moss','Surface sheen'],
  ['Wired glass','blackpine-art',23,'Stain','Glaze'],
  ['Ribbed steel','blackpine-art',18,'Oxide','Polish']
]
const side=384
const style=`
  .plate{height:932px;width:444px;padding:32px 30px 23px;position:relative;background:#060e13ec;color:#f8f6e4;
     border-left:1px solid #a6f8ef5c;border-top:5px solid #ff2055}
  .plate h1{font:400 63px/1 Headline;letter-spacing:.002em;padding-left:5px;transform:skewX(-5deg);margin-bottom:16px}
  .plate aside{font-size:19px;letter-spacing:.09em;margin-bottom:21px;gap:10px}
  .plate aside i{width:35px;height:17px}
  .plate p{font-size:22px;letter-spacing:.085em;height:47px;display:flex;align-items:center;gap:12px;text-transform:uppercase}
  .plate b{background:#f1355f;color:#08141a;padding:0 5px}
  .plate b.c1{background:#7ef8d8}
  .plate b.c2{background:#7dceff}
  .plate canvas{display:block;width:384px;height:164px;margin:2px 0 13px;background:#0f1b26}
  .plate footer{display:flex;justify-content:space-between;border-top:1px solid #dae6dd49;
    font-size:20px;letter-spacing:.085em;margin-top:31px;padding-top:19px;color:#b9d2ce}
`
module.exports=async (draw,root)=>{
  const assets=path.join(process.env.DC_BUILD||path.join(root,'build/raids'),'assets')
  const loaded={}
  for(const [index,[name,atlas,layer,green,blue]] of stock.entries()){
    loaded[atlas]??=zlib.gunzipSync(fs.readFileSync(path.join(assets,atlas+'.bin.gz')))
    const start=3*side*(layer*side+110)
    const bytes=loaded[atlas].subarray(start,start+3*side*164)
    if(bytes.length!==3*side*164)throw new Error('Short atlas '+atlas)
    const channels=['Relief',green,blue].map((text,i)=>`<p><b class="c${i}">${'RGB'[i]}</b>${text}</p><canvas width="384" height="164"></canvas>`).join('')
    const pixels=bytes.toString('base64')
    const html=`<style>${style}</style>
      <div class="plate"><aside><i></i>MATERIALS / 0${index+1}</aside>
      <h1>${name}</h1>${channels}
      <footer><span>384 × 384</span><span>RGB / 8 BIT</span></footer></div>
      <script>
        (()=>{const a=atob('${pixels}')
        document.querySelectorAll('canvas').forEach((c,i)=>{
          const context=c.getContext('2d'), img=context.createImageData(c.width,c.height)
          for(let j=0;j<c.width*c.height;j++){
            const v=a.charCodeAt(j*3+i)
            img.data.set([v,v,v,255],j*4)
          }
          context.putImageData(img,0,0)
        })})()
      </script>`
    await draw('layer-'+index,html,446,934)
  }
}
