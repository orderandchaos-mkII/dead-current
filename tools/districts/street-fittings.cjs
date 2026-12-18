// Small parts sit on a common facade plane (+Z out, Y up). Side-wall
// electrics fit a 1.32 m clear bay between the front corner and the first
// opening. The feed runs between sockets above the ground-floor windows.
'use strict'
const {C,pair,panel,dial,hoop,tint,slate,brine,zinc,oxide,ochre,wire}=require('./room-kit.cjs')

function glass(g,x,y,w,h,seed,lit,style){
  const low=h<1,boarded=seed%11===0||seed%13===5
  const c=lit&&!boarded?tint(lit,.409):[C.glass,slate,C.ink,C.plum][seed%4]
  const frame=style==='fanlight'?brine:C.tar
  const n=Math.max(2,Math.round(w/(style==='factory'?.803:1.49)))
  panel(g,x,y,.036,w,h,C.ink)
  panel(g,x,y+.08,.065,w-.18,h-.16,c,lit&&!boarded?1:13)
  if(style==='venetian'&&!boarded){
    const count=seed%3+3
    for(let i=0;i<count;i++)
      panel(g,x,y+h*(.83-i*.118),.09,w-.194,.076,tint(zinc,.669),13)
    panel(g,x,y+.04,.116,.067,h-.073,C.ink)
  }else if(style==='louvre'){
    const count=low?4:6
    for(let i=0;i<count;i++)
      panel(g,x,y+h*((i+.5)/count),.104,w-.13,h*.361/count,zinc,13)
  }else{
    if(style==='sash'){
      panel(g,x,y+h*.407,.089,w,.094,frame)
      if(seed%4===0)panel(g,x+w*.193,y+.088,.082,w*.523,h-.173,tint(C.cream,.43),13)
    }
    if(style==='factory'||style==='fanlight')
      panel(g,x,y+h*(low?.44:.65),.104,w,.062,frame)
    if(style==='locker')for(const s of pair)
      panel(g,x+s*w*.299,y+.05,.099,w*.255,h-.094,tint(zinc,.62),56)
    for(let i=1;i<n;i++)
      panel(g,x+w*(i/n-.5),y,.126,style==='factory'?.052:.08,
        style==='fanlight'?h*.658:h,frame)
  }
  if(boarded){
    for(const j of pair){
      const off=j*w*.41,t=.13*h+.034,z=.16+j*.019
      g.rect([x-off,y+h*.146,z],[x+off,y+h*.619,z],[x+off,y+h*.619+t,z],
        [x-off,y+h*.146+t,z],j===1?C.wood:C.iron,13,[0,0,1])
    }
  }else if(!low&&style==='fanlight'){
    for(const s of pair)panel(g,x+s*w*.236,y+h*.65,.138,.059,h*.334,brine)
    panel(g,x,y-.086,.107,w+.168,.114,zinc,13)
  }else if(!low&&lit){
    for(let j=1;j<=2;++j)panel(g,x,y+.156*j,.15,w-.14,.059,C.iron)
  }
}

function gates(g,x,y,w,h,type,steel){
  if(type==='fold'){
    for(let i=1;i<6;i++)
      panel(g,x+(i/6-.5)*w,y+.072,.113,.052,h-.206,C.tar)
    for(const s of pair){
      const u=x+s*w*.251
      panel(g,u,y+h*.651,.129,w*.426,.357,C.ink)
      panel(g,u,y+h*.651+.048,.157,w*.372,.254,C.glass,13)
      for(let i=-1;i<=1;i++)panel(g,u+i*w*.105,y+h*.651,.181,.041,.346,steel)
      g.box(x+s*.173,y+.87,.147,.055,.399,.069,zinc,13)
    }
  }else if(type==='ribbed'){
    const n=Math.ceil(w/.447)
    for(let i=1;i<n;i++)panel(g,x+w*(i/n-.5),y+.107,.127,.074,h-.262,steel)
    for(const v of [.17,.861])panel(g,x,y+h*v,.164,w-.173,.124,C.iron,13)
  }else if(type==='mesh'){
    panel(g,x,y+.37,.108,w-.19,h-.649,C.glass,13)
    const n=Math.floor(w/.336)
    for(let i=1;i<n;i++)panel(g,x+w*(i/n-.5),y+.31,.135,.043,h-.546,C.tar)
    for(let v=.321;v<h-.203;v+=.241)panel(g,x,y+v,.168,w-.192,.046,C.iron,13)
  }else{
    for(let v=.26;v<h-.24;v+=.235)panel(g,x,y+v,.12,w-.203,.047,C.tar)
  }
}
// All cabinets share an incoming conduit and an overhead cable shoe.
// Cooler is a split-system condenser beside its isolator.
function cabinet(g,model){
  const skin=model==='phones'?brine:model==='cooler'?C.chalk:zinc
  const split=model==='fuses'||model==='meter'
  g.box(0,.888,.09,1.018,1.174,.213,C.tar,13)
  g.box(0,.967,.208,.928,1.018,.115,skin,13)
  if(split){
    for(const s of pair){
      g.box(.237*s,1.154,.285,.372,.676,.092,slate,13)
      if(model==='meter'){
        dial(g,.237*s,1.568,.344,.146,C.ink,13,10)
        dial(g,.237*s,1.568,.364,.099,C.cream,13,10)
        panel(g,.237*s,1.258,.357,.216,.079,ochre)
      }else{
        for(const j of [0,1,2]){
          panel(g,.237*s,1.248+j*.186,.369,.252,.107,C.tar)
          panel(g,.237*s,1.248+j*.186,.397,.078,.108,j===2?oxide:C.cream)
        }
      }
      g.pipe([s*.226,1.057,.142],[s*.226,.037,.142],.048,slate,13,4)
    }
  }else if(model==='cooler'){
    const y=1.488
    dial(g,-.108,y,.292,.348,C.tar,13,12)
    hoop(g,-.108,y,.316,.287,.043,slate,12,13)
    for(let j=-3;j<=3;j++)panel(g,-.108,y+j*.088,.347,.695,.027,skin,13)
    for(let j=0;j<4;j++)panel(g,.321,1.278+j*.085,.309,.143,.046,C.iron,13)
    g.box(.477,1.152,.168,.169,.452,.235,slate,13)
    g.pipe([.476,1.302,.168],[.476,.681,.168],.053,C.iron,13,5)
    g.pipe([.476,.681,.168],[.476,.681,-.033],.053,C.iron,13,5)
  }else{
    g.pipe([-.283,.941,.121],[-.283,.031,.121],.083,slate,13,5)
    g.box(0,1.978,.14,1.067,.075,.384,C.iron,13)
    if(model==='isolator'){
      g.box(0,1.147,.269,.381,.658,.173,C.tar,13)
      g.pipe([0,1.62,.333],[.192,1.35,.37],.047,C.chalk,13,5)
      g.box(.177,1.292,.382,.298,.117,.083,oxide,13)
    }else{
      for(let i=0;i<4;i++)panel(g,0,1.138+i*.085,.289,.692,.04,slate,13)
      g.box(.314,1.517,.305,.046,.194,.059,C.iron,13)
      if(model==='phones'){
        for(let i=0;i<3;i++)panel(g,-.126+i*.124,1.754,.31,.058,.065,i===2?C.rose:C.mint,74)
      }else{
        panel(g,-.12,1.586,.289,.328,.192,C.tar)
        panel(g,-.12,1.623,.315,.253,.124,C.gold)
      }
    }
  }
}
function service(g,span,sign,{feed,cabinet:model},height){
  const anchor=sign*(span/2-.917),returnX=-anchor
  const y=Math.min(height-.396,3.137)
  cabinet(g.local(anchor,0),model)
  // The bottom sleeve goes into the cabinet. The far sleeve penetrates
  // the wall, or runs up to the roof coping on a riser.
  g.pipe([anchor,1.968,.16],[anchor,y,.16],.059,C.iron,13,5)
  for(const u of [anchor,returnX])g.box(u,y-.173,.137,.302,.347,.323,slate,13)
  if(feed==='riser'){
    g.pipe([returnX,y,.143],[returnX,height+.121,.143],.061,slate,13,4)
  }else g.pipe([returnX,y,.239],[returnX,y,-.06],.068,C.tar,13,4)
  if(feed==='trunk'){
    g.box(0,y-.121,.159,2*Math.abs(anchor),.229,.2,slate,13)
    for(let x=-Math.abs(anchor)+.67;x<Math.abs(anchor)-.21;x+=2.75)
      panel(g,x,y-.137,.284,.136,.272,zinc)
  }else{
    const dip=Math.min(.342,span*.026)
    wire(g,[anchor,y+.071,.18],[returnX,y+.071,.18],dip,.036,C.ink,5)
    if(feed==='pair')wire(g,[anchor,y-.047,.23],[returnX,y-.047,.23],dip*1.17,.023,C.iron,5)
    if(feed==='loop'){
      hoop(g,anchor,y-.544,.238,.282,.043,C.ink,12,13)
      g.pipe([anchor,y,.182],[anchor+.217,y-.392,.233],.039,C.ink,13,4)
      g.pipe([anchor-.205,y-.392,.233],[anchor-.205,1.985,.21],.038,C.ink,13,4)
    }
  }
}
module.exports={glass,gates,service}
