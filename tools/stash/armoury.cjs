// Print the colour plates from press.py at 2400 × 3000 using the game's type.
'use strict'
const fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url')
const {execFileSync}=require('node:child_process')
const {chromium}=require(require.resolve('@playwright/test',{paths:[path.resolve(__dirname,'../site')]}))
const data=require('../../art/icons/catalogue.json')
const root=path.resolve(__dirname,'../..')
const index=Object.fromEntries(data.map(v=>[v.key,v]))
const [src,...selection]=process.argv.slice(2)
if(!src)throw Error('Usage: node tools/stash/armoury.cjs PRESS_RENDER_DIR [Lumen ... Modules]')
const files=path.resolve(src),out=path.join(root,'art/armoury')
const frames={
  Lumen:['Pulse rifle','Shards',12,'5.0','#13cdc3','A 12 E magazine gives the standard coil twelve shots. Fit Dusk for eighteen quieter shots or Redline for eight heavier hits.',
    ['Prism','Reservoir','Surge','Glass','DuskCoil']],
  Vesper:['Ribbon carbine','Ribbons',18,'4.0','#ff7141','The 18 E magazine feeds fast bursts. Redline gives twelve heavier shots. Fit a Spine magazine mod for another 10 E.',
    ['Prism','Flux','Echo','SpineMag','RedlineCoil']],
  Kite:['Pulse pistol','Sparks',8,'1.1','#f5ab29','This free-issue sidearm takes two stash cells. Its magazine takes 8 E from a Spark pack, one more than the longer Morrow.',
    ['Pinpoint','Hush','Gyro','Laser','Spur']],
  Keel:['Precision rifle','Shards',6,'6.3','#53bfe6','A 6 E magazine feeds the precision coil. Fit Deep well for twice the energy, or try Dusk for nine shots on a standard magazine.',
    ['Horizon','WellMag','Gyro','Cradle','Lance']],
  Shrike:['Compact SMG','Ribbons',24,'3.2','#afcf22','The compact frame takes Ribbon packs. Its 24 E magazine gives 36 shots with Dusk or 16 with Redline.',
    ['Pinpoint','SpineMag','Cascade','Post','Stub']],
  Morrow:['Longslide pistol','Sparks',7,'1.7','#f36389','Each press fires one shot. The longslide carries 7 E and gives even the common Spark pack a heavier impact.',
    ['Pinpoint','Veil','HeelMag','Torch','Walnut']],
  Breaker:['Pump shotgun','Shells',5,'5.6','#23c4a4','A full load holds five shells. The Breaker cycles after each blast and takes fresh shells one at a time.',
    ['Prism','Choke','Torch','Rake','Cradle']],
  Toll:['Twin shotgun','Shells',2,'3.4','#fe8150','Two barrels, two shots. A short break between blasts gives the Toll a quick second shot before both chambers run dry.',
    ['Pinpoint','Surge','Laser','Spur','Strut']]
}
const loads={
  Shards:[['Dross','Reclaimed crystal'],['LumenShard','Standard pulse'],['LumenCinder','Heavy arc'],['Aurora','Storm crystal']],
  Ribbons:[['Fray','Spliced tape'],['VesperRibbon','Standard pulse'],['VesperLace','Flatter flight'],['Razor','Braided tape']],
  Sparks:[['Damp','Waterlogged cell'],['KiteSpark','Standard pulse'],['KiteWisp','Lighter pulse'],['Needle','Flat flight']],
  Shells:[['SaltShot','Wide scatter'],['Buck','Eight fragments'],['Slug','Single heavy shot'],['Furnace','Hot slug']]
}
const captions={
  Pinpoint:['1.25–2× optic','More sway'],Prism:['1.5–4× optic','+19 ms ADS'],
  Oracle:['2–6× optic','+36 ms ADS'],Horizon:['4–8× optic','+58 ms ADS'],
  Reservoir:['+8 E capacity','+0.65 s load'],Drum:['+14 E capacity','+0.94 s load'],
  Flux:['Faster cycle','No suppressor'],Flywheel:['−30% reload','−2 E capacity'],
  Hush:['−77% flash','−5 power'],Veil:['−92.5% flash','−8 power'],
  Surge:['+10 power','+17% kick'],Choke:['−44% scatter','+11 ms ADS'],
  Glass:['+2× zoom','+23 ms ADS'],Echo:['+5 with Flux','+16% kick'],
  Gyro:['−40% drop','+20 ms ADS'],Cascade:['Faster cycle','−18% power'],
  Torch:['Rail light','+10 ms ADS'],Laser:['−34% hip cone','Visible beam'],
  Spur:['−22% reload','+9% kick'],Walnut:['−12% kick','+14 ms ADS'],
  Rake:['−18 ms ADS','More sway'],Post:['−18% kick','+19 ms ADS'],
  Cradle:['−24% kick','+32 ms ADS'],Strut:['−14 ms ADS','+11% kick'],
  Lance:['+26% reach','More sway'],Stub:['−22 ms ADS','Less reach'],
  QuickMag:['−22% reload','−2 E capacity'],WellMag:['+6 E capacity','+0.24 s load'],
  SpineMag:['+10 E capacity','+0.29 s load'],HeelMag:['+4 E capacity','+0.16 s load'],
  DuskCoil:['3 shots / 2 E','−24% power'],RedlineCoil:['2 shots / 3 E','+58% kick']
}
const slots=['Sight','Core','Muzzle','Circuit','Rail','Grip','Foregrip','Stock','Barrel','Mag mod','Coil']
async function print({frames,loads,captions,slots,index,source,fonts}){
  const canvas=document.querySelector('canvas'),c=canvas.getContext('2d')
  canvas.width=2400;canvas.height=3000;c.scale(2,2)
  for(const [name,font] of [['Display','Inter-SemiBold'],['Code','OverpassMono-Bold']]){
    const face=new FontFace(name,'url("'+fonts+'/'+font+'.ttf")')
    document.fonts.add(await face.load())
  }
  const ink='#161c2b',cream='#f7eed4',red='#f74c42',blue='#0b95b2',frameset=Object.keys(frames)
  const modules=Object.keys(captions).sort((a,b)=>Number(!!index[b].bench)-Number(!!index[a].bench)),pictures={}
  if(modules.length!==32 || modules.filter(k=>index[k].bench).length!==20)throw Error('Check module groups before printing')
  await Promise.all([...frameset,...modules,...Object.values(loads).flat().map(v=>v[0])].map(async k=>{
    const img=new Image()
    img.src=source+'/'+k.toLowerCase()+'.png'
    await img.decode()
    pictures[k]=img
  }))
  const pad=n=>('0'+n).slice(-2)
  function box(x,y,w,h,fill){c.fillStyle=fill;c.fillRect(x,y,w,h)}
  function line(x,y,u,v,width=1,color=ink){
    c.beginPath();c.moveTo(x,y);c.lineTo(u,v);c.lineWidth=width;c.strokeStyle=color;c.stroke()
  }
  function path(points,fill){
    c.beginPath()
    for(const [x,y] of points)c.lineTo(x,y)
    c.closePath();c.fillStyle=fill;c.fill()
  }
  function circle(x,y,r,color){
    c.beginPath();c.arc(x,y,r,0,2*Math.PI);c.fillStyle=color;c.fill()
  }
  function label(text,x,y,size,w,colour=ink,font='Code',weight=0,align='left',slant=0){
    c.save();c.font=size+'px '+font;c.textAlign=align;c.fillStyle=c.strokeStyle=colour
    c.lineJoin='round';c.lineWidth=weight
    c.translate(x,y);c.transform(1,0,-slant,1,0,0)
    const ratio=w?Math.min(1,w/c.measureText(text).width):1
    if(ratio<.68)throw Error('Label too long: '+text)
    c.scale(ratio,1)
    if(weight)c.strokeText(text,0,0)
    c.fillText(text,0,0);c.restore()
  }
  function model(k,x,y,w,h,shadow=false){
    const img=pictures[k],factor=Math.min(w/img.width,h/img.height)
    w=img.width*factor;h=img.height*factor
    c.save();c.translate(x-w/2,y-h/2)
    if(shadow){
      const mask=document.createElement('canvas')
      mask.width=img.width;mask.height=img.height
      const m=mask.getContext('2d');m.drawImage(img,0,0);m.globalCompositeOperation='source-in'
      m.fillStyle=ink;m.fillRect(0,0,img.width,img.height)
      c.drawImage(mask,11,14,w,h)
      m.fillStyle=cream;m.fillRect(0,0,img.width,img.height)
      for(let i=0;i<8;i++)c.drawImage(mask,4*Math.cos(i*Math.PI/4),4*Math.sin(i*Math.PI/4),w,h)
    }
    c.drawImage(img,0,0,w,h);c.restore()
  }
  function registration(x,y){
    circle(x,y,7,ink);circle(x,y,6,cream)
    line(x-12,y,x+12,y);line(x,y-12,x,y+12)
  }
  function dots(x,y,w,h,colour,invert=false){
    for(let j=0;j<h/7;j++)for(let i=0;i<w/7;i++){
      let r=Math.min(1,(invert?i*7:w-i*7)/w)*2.92
      if(r>.24)circle(x+i*7,y+j*7+(i%2?3.5:0),r,colour)
    }
  }
  // Fixed, fine screen grain. All pages share the same paper stock.
  const paper=document.createElement('canvas')
  paper.width=paper.height=480
  const p=paper.getContext('2d'),grain=p.createImageData(480,480)
  let seed=1986
  for(let i=0;i<grain.data.length;i+=4){
    seed=(Math.imul(seed,1664525)+1013904223)>>>0
    const v=seed>>>24
    grain.data.set([v,v,v,v<3?43:16],i)
  }
  p.putImageData(grain,0,0)
  const noise=c.createPattern(paper,'repeat')
  window.press=function(key){
    const appendix=key==='Modules',n=appendix?9:frameset.indexOf(key)+1
    const [type,family,charge,mass,spot,blurb,selection]=frames[key]||['','',0,0,'#f5ae25']
    const item=index[key]
    box(0,0,1200,1500,cream)
    for(const x of [23,1177])for(const y of [23,1477])registration(x,y)
    box(46,40,1108,62,ink)
    for(let i=0;i<3;i++)path([[70+i*14,55],[79+i*14,55],[72+i*14,87],[63+i*14,87]],spot)
    label('DEAD CURRENT',126,81,27,223,cream,'Display',1.6)
    label('D 0 9   /   FIELD HARDWARE',405,79,20,415,cream)
    box(910,40,244,62,spot)
    label('PLATE   '+pad(n)+' / 09',1032,80,21,213,ink,'Code',.3,'center')
    const title=key.toUpperCase(),side=appendix?790:814
    for(const [dx,dy,col] of [[7,6,spot],[-2,0,red],[0,0,ink]])
      label(title,46+dx,227+dy,127,side-66,col,'Display',5.8,'left',.116)
    if(appendix){
      label('REFERENCE INDEX',1152,157,29,334,ink,'Display',1,'right')
      label('20 WORKBENCH MODS',1152,192,20,300,ink,'Code',0,'right')
      label('12 FIELD SWAPS',1152,219,20,310,ink,'Code',0,'right')
    } else {
      label(type.toUpperCase(),1152,153,30,343,ink,'Display',1.7,'right')
      line(side,167,1153,167,2)
      label(family==='Shells'?'BASE LOAD':'MAGAZINE',side,195,17,131)
      label(pad(charge)+(family==='Shells'?' SHELLS':' E'),1153,195,19,194,ink,'Code',.3,'right')
      label('MASS   '+mass+' KG',side,222,17,170)
      label('GRID   '+item.width+' × '+item.height,1153,222,17,167,ink,'Code',0,'right')
    }
    const number=k=>String(index[k].id).padStart(3,'0')
    const slot=k=>slots[index[k].slot].toUpperCase()
    const strip=(y,a,b)=>{
      box(46,y,1108,39,ink);box(46,y,14,39,spot)
      label(a,79,y+27,19,480,cream,'Code',.3)
      label(b,1135,y+27,17,490,cream,'Code',0,'right')
    }
    if(!appendix){
      c.save();c.beginPath();c.rect(46,262,1108,504);c.clip()
      box(46,262,1108,504,'#e7dec7')
      dots(46,262,1108,506,'#bbaf98')
      circle(790,518,326,spot)
      const accent=n%2?1:-1
      for(const [y,h,col] of [[418,127,spot],[558,26,spot],[595,10,ink],[615,5,ink]]){
        const d=accent*117
        path([[30,y+d],[1170,y-d],[1170,y+h-d],[30,y+h+d]],col)
      }
      c.save()
      c.beginPath();c.arc(790,518,326,0,Math.PI*2);c.clip()
      dots(481,252,603,529,'#161c2b66',true);c.restore()
      const big=key==='Kite'||key==='Morrow'
      if(big){
        label(pad(n),63,620,252,312,'#161c2b33','Display',11,'left',.12)
        model(key,665,508,900,454,true)
      }else model(key,592,510,1024,432,true)
      c.restore()
      line(46,262,1154,262,3);line(46,766,1154,766,3)
      box(46,262,159,37,ink);label('ID  /  '+number(key),63,287,18,136,cream)
      label('FIELD NOTE',46,810,20,149,ink,'Code',.55)
      box(46,821,140,7,spot)
      const words=blurb.split(' '),lines=['']
      c.font='23px Display'
      for(const word of words){
        const trial=(lines.at(-1)+' '+word).trim()
        if(c.measureText(trial).width>932)lines.push(word)
        else lines[lines.length-1]=trial
      }
      if(lines.length>2)throw Error('Caption too long: '+key)
      lines.forEach((text,i)=>label(text,217,803+i*29,23,932,ink,'Display'))
      strip(862,'01    SELECTED MODULES','FULL INDEX    /    09')
      selection.forEach((k,i)=>{
        const x=46+i*221.6
        if(i)line(x,912,x,1139)
        label(number(k)+'   '+slot(k),x+110.8,932,16,197,ink,'Code',0,'center')
        model(k,x+110.8,1007,159,121)
        label(index[k].name.toUpperCase(),x+110.8,1091,22,197,ink,'Display',.85,'center')
        label(captions[k][0],x+110.8,1114,17,200,ink,'Code',0,'center')
        label(captions[k][1],x+110.8,1136,16,200,ink,'Code',0,'center')
      })
      strip(1154,family==='Shells'?'02    SHELLS':'02    ENERGY PACKS',family==='Shells'?'FOUR LOADS':family.slice(0,-1).toUpperCase()+' FAMILY    /    FOUR LOADS')
      loads[family].forEach(([k,caption],i)=>{
        const x=46+i*277
        if(i)line(x,1206,x,1356)
        model(k,x+66,1280,111,105)
        label('ID '+number(k),x+133,1247,15,120)
        label(index[k].name.toUpperCase(),x+133,1283,20,137,ink,'Display',.8)
        const [first,...rest]=caption.split(' ')
        label(first,x+133,1311,17,134)
        label(rest.join(' '),x+133,1332,17,134)
      })
    }else{
      strip(264,'01    WORKBENCH ONLY','FIT OR REMOVE AT THE SAFEHOUSE')
      strip(948,'02    FIELD SWAPS','OPTICS WITH GLASS NEED A WORKBENCH')
      modules.forEach((k,i)=>{
        const col=i%4,row=Math.floor(i/4),x=46+277*col,y=303+129*row+(row>=5?39:0)
        if(col)line(x,y,x,y+129)
        if(!col&&row&&row!==5)line(46,y,1154,y,1.5)
        model(k,x+61,y+67,94,96)
        box(x+119,y+14,45,24,index[k].bench?spot:'#63d7c1')
        label(number(k),x+124,y+32,15,37,ink,'Code',.4)
        label(slot(k),x+171,y+32,15,99)
        label(index[k].name.toUpperCase(),x+119,y+67,22,149,ink,'Display',.9)
        label(captions[k][0],x+119,y+95,17,149)
        label(captions[k][1],x+119,y+116,17,149)
      })
    }
    line(46,1377,1154,1377,3)
    ;[...frameset,'Modules'].forEach((k,i)=>{
      const x=46+i*123.1
      if(k===key)box(x,1389,123,31,spot)
      label(pad(i+1)+' '+k.toUpperCase(),x+61,1411,16,116,ink,'Code',0,'center')
    })
    label('DEAD CURRENT   /   DISTRICT 09',46,1458,17,423)
    label('1991',600,1458,17,300,ink,'Code',0,'center')
    for(const [i,col] of [ink,spot,red,blue].entries())box(997+i*40,1440,36,20,col)
    c.save();c.setTransform(1,0,0,1,0,0);box(0,0,2400,3000,noise);c.restore()
  }
}
async function run(){
  fs.mkdirSync(out,{recursive:true})
  const keys=selection.length?selection:[...Object.keys(frames),'Modules']
  const file=path.join(files,'press.html')
  fs.writeFileSync(file,'<!doctype html><style>*{margin:0}canvas{display:block}</style><canvas></canvas>')
  const browser=await chromium.launch()
  try{
    const page=await browser.newPage({viewport:{width:2400,height:3000}})
    const url=p=>pathToFileURL(p).href
    await page.goto(url(file))
    await page.evaluate(print,{frames,loads,captions,slots,index,source:url(files),fonts:url(path.join(root,'assets/fonts'))})
    for(const key of keys){
      if(!(key in frames)&&key!=='Modules')throw Error('Unknown frame '+key)
      await page.evaluate(k=>window.press(k),key)
      const stem=key.toLowerCase(),png=path.join(files,stem+'-sheet.png')
      await page.screenshot({path:png})
      const compressed=execFileSync('cwebp',['-quiet','-q','90','-sharp_yuv','-m','6',png,'-o','-'],{maxBuffer:16*1024*1024})
      fs.writeFileSync(path.join(out,stem+'.webp'),compressed)
      console.log(key,'2400 × 3000')
    }
  }finally{await browser.close()}
}
run().catch(error=>{console.error(error);process.exitCode=1})
