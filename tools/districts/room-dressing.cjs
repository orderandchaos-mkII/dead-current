// Small signs of a shift cut short. The rooms share suppliers and workwear.
// Keep their dimensions consistent across the quay, workshops and cellars.
'use strict'
const {C,PI,floor,pair,slate,brine,zinc,ochre,oxide,red,tint,flat,panel,dial,hoop,beam}=require('./room-kit.cjs')

function grille(g,x,y,z,w,h,colour=C.iron){
  const a=g.local(x,z,0,y)
  for(let i=0;i<=Math.floor(w/.217);i++)
    panel(a,i*w/Math.floor(w/.217)-w/2,0,0,.029,h,colour,13)
  for(let i=0;i<=Math.floor(h/.223);i++)
    panel(a,0,h*i/Math.floor(h/.223),.016,w,.033,colour,13)
  for(const s of pair)a.box(s*w*.5,0,0,.094,h,.101,slate,13)
  a.box(0,h,0,w,.107,.103,zinc,13)
}
// A dripping trail, with alternate heels and a broken tread. The clear
// gap in the middle of each sole still reads from standing height.
function footfalls(f,from,to,n,c=C.water,y=4/64){
  const [x,z]=from,[u,v]=to,angle=Math.atan2(x-u,v-z)
  for(let j=0;j<n;j++){
    const d=j/n,a=f.local(x+(u-x)*d,z+(v-z)*d,angle)
    const step=a.local((j%2?-.164:.164)+.064*Math.sin(j),0,(j%2?1:-1)*.127)
    const col=tint(c,.89+.091*j)
    flat(step,0,-.113,.124,.092,col,y,72)
    for(let i=0;i<3;i++)flat(step,0,.031+.061*i,i===2?.114:.157,.041,col,y,72)
  }
}
function boots(f,x,z,turn=0,c=C.moss){
  for(const s of pair){
    const a=f.local(x+.142*s,z,turn-.17*s)
    a.pipe([0,.078,0],[0,.551,0],.096,c,13,7,.119,true)
    a.pipe([0,.51,0],[0,.571,0],.127,C.ink,13,7,.126,true)
    a.box(0,floor,.083,.201,.049,.393,C.ink,13)
    a.box(0,.079,.117,.183,.087,.297,c,13)
    a.box(0,.334,0,.213,.057,.118,ochre,13)
  }
}
// Mount against the wall facing +Z. A heavy oilskin folds from a peg,
// with a hood and reflective bands sewn around the sleeves and hem.
function oilskin(f,x,y,z,c=ochre){
  const a=f.local(x,z,0,y)
  a.box(0,-.027,.087,.093,.069,.241,C.iron,13)
  const p=(i,t,k=0)=>[(i-3)*(.069+.031*t),
    -.109-Math.abs(i-3)*.043-t*(1.319-.044*Math.abs(i-3))+.058*t*Math.sin(i*2.471),
    .184+.032*t+(i%2?.057:0)+k]
  for(let i=0;i<6;i++){
    a.rect(p(i,0),p(i+1,0),p(i+1,1),p(i,1),tint(c,i%2?.86:1.139),13,[0,0,1])
    a.rect(p(i,.793,.017),p(i+1,.793,.017),p(i+1,.842,.017),p(i,.842,.017),C.chalk,13,[0,0,1])
  }
  for(const s of pair){
    a.pipe([.174*s,-.234,.191],[.353*s,-1.006,.288],.119,c,13,6,.085,true)
    a.pipe([.304*s,-.787,.263],[.316*s,-.849,.271],.102,C.chalk,13,6)
    panel(a,s*.166,-1.009,.297,.169,.173,tint(c,.725),13)
  }
  a.pipe([0,-.241,.196],[0,-.041,.121],.216,tint(c,.881),13,7,.084,true)
  panel(a,0,-1.353,.311,.032,1.127,C.ink)
}
// Drape over a near edge of a table or chair. Weaving follows the fold
// and the vertical drop so the corner reads as one continuous textile.
function towel(f,x,y,z,w,h,c=C.cream){
  const a=f.local(x,z,0,y)
  const at=(j,t,e=0)=>[(j-3)*w/6,.017-t*h+.026*t*Math.sin(j*4.2),.034+.029*Math.cos(j*2.3)+e]
  for(let j=0;j<6;j++){
    const dye=tint(c,.975+.121*Math.cos(j*2))
    a.rect([at(j,0)[0],.017,-.313],[at(j+1,0)[0],.017,-.313],at(j+1,0),at(j,0),dye,13,[0,1,0])
    a.rect(at(j,0),at(j+1,0),at(j+1,1),at(j,1),dye,13,[0,0,1])
    for(const t of [.211,.79])a.rect(at(j,t,.021),at(j+1,t,.021),at(j+1,t+.073,.021),at(j,t+.073,.021),
      c===C.cream?brine:C.clay,13,[0,0,1])
  }
}
function docket(g,x,y,z){
  const a=g.local(x,z,.159,y)
  flat(a,0,0,.319,.427,C.wood,.014,13)
  flat(a,0,0,.291,.398,C.cream,.032,13)
  flat(a,0,-.187,.111,.057,slate,.049)
  for(let j=0;j<7;j++)flat(a,-.016,-.113+.039*j,.194-.029*(j%3),.016,C.iron,.051)
}
// Flange sections chalked on a blackboard above the maintenance bench.
function serviceChart(f,x,y,z){
  const a=f.local(x,z,0,y)
  a.box(0,0,0,2.318,1.312,.093,slate,13,true)
  panel(a,0,.065,.061,2.182,1.173,C.water)
  for(const s of pair){
    const u=.464*s
    hoop(a,u,.68,.082,.352,.021,C.chalk,16)
    hoop(a,u,.68,.082,.236,.018,C.chalk,16)
    panel(a,u,.179,.107,.019,.971,C.chalk)
    for(let j=0;j<6;j++){
      const p=j*PI/3
      dial(a,u+.286*Math.cos(p),.68+.286*Math.sin(p),.093,.034,C.chalk,13,6)
    }
  }
  panel(a,0,.671,.129,1.951,.021,C.chalk)
  for(let i=0;i<2;i++)panel(a,.719,.128+i*.077,.081,.513,.043,i?red:C.cream)
  a.box(0,-.056,.037,2.312,.109,.194,C.iron,13)
}
// The prop pivot sits at the lowest point of the hook, 2.39 m below
// its eye. Join that eye to a rail even when the track is unusually high.
function hoist(g,x,z,y,rail,k=1){
  g.prop('chain-hoist',x,y,z,k)
  const h=y+k*2.39
  if(rail>h+.022)g.pipe([x,h-.076,z],[x,rail,z],.048,C.ink,13,6)
  g.box(x,rail-.139,z,.381,.202,.339,oxide,13)
}
function hookCoil(g,x,y,z,c=ochre){
  const a=g.local(x,z,0,y)
  a.box(0,.351,.173,.074,.074,.382,C.tar,13)
  for(let i=0;i<5;i++){
    const shift=.064*Math.sin(i*2.723)
    hoop(a,shift,.053*i-.071,.089+.042*i,.411-.041*i,.049,tint(c,1-.087*i))
  }
  beam(a,[.214,.027,.289],[.361,-.749,.255],.047,.047,c)
  beam(a,[-.324,.018,.238],[-.247,-.621,.193],.047,.047,c)
}
module.exports={grille,footfalls,boots,oilskin,towel,docket,serviceChart,hoist,hookCoil}
