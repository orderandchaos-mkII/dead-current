// Local details on measured interior walls and work footprints. Preserve
// the floor plans, usable loot height and the space to reach each stair.
'use strict'
const {C,tint}=require('./mesh.cjs')
const {beam,wire}=require('./spans.cjs')
const {fitting,brine,zinc,slate,oxide}=require('./elevations.cjs')
const {church,yard,store,farm,ring,pointArch,truss}=require('./landmarks.cjs')
const PI=Math.PI
function wallPanel(ctx,id,name,f,L,y,glow,number,innerOnly=false){
  const churchSide=church(id)&&name!=='S'
  const rear=f.local(0,-.181,PI)
  if(!innerOnly&&L>1.854){
    if(church(id)){
      if(churchSide){
        const n=Math.max(1,Math.floor(L/3.37))
        for(let i=0;i<n;i++){
          const u=(i+.5-n*.5)*L/n
          pointArch(f,u,1.187,.247,1.246,3.1,slate,C.rose)
          if(id==='S07'&&name==='N'&&Math.abs(u)<2.7)continue
          pointArch(rear,-u,1.187,.01,1.216,3.061,C.wood,number%3?C.rose:C.mint)
          if(i%2===0)ctx.lamp(rear,-u,.61,2.815,number%3?1:2)
        }
      }
      return
    }
    // Public front with real frames, a deep sill and shaded merchandise.
    if(store(id)&&L>2.2){
      const n=Math.max(1,Math.floor(L/1.83))
      const pitch=(L-.54)/n
      const lit=id==='K03'||id==='S10'||id==='K07'
      f.box(0,.751,.192,L-.17,2.306,.228,C.tar,13)
      f.box(0,.691,.328,L-.123,.107,.473,zinc,3)
      for(let j=0;j<n;j++){
        const x=(j+.5-n*.5)*pitch
        const live=lit&&j%4!==3
        f.box(x,.851,.312,pitch-.097,2.04,.064,live?brine:C.glass,59)
        f.box(x,2.357,.391,pitch-.087,.062,.098,C.iron,3)
        f.box(x,2.441,.372,pitch-.117,.38,.062,live?tint(glow,.717):slate,live?1:59)
        if(id==='K03'){
          const r=Math.min(.45,pitch*.36)
          f.box(x,.884,.375,r*2.49,1.114,.038,zinc,3)
          f.pipe([x,1.39,.409],[x,1.39,.434],r,C.ink,3,14,r,true)
          ring(f,x,1.39,.463,r*.83,.044,brine,13,16)
          f.box(x-.233,1.882,.416,.259,.07,.052,C.mint,1)
          f.box(x+.271,1.882,.416,.073,.067,.051,C.rose,1)
        }else if(j===1||j===n-1&&number%2)f.poster(x,1.133,.365,Math.min(.88,pitch*.849),1.12,number%24)
        if(j===Math.floor(n/2)&&live)ctx.lamp(f,x,1.213,2.52,id==='S10'?1:2)
      }
      if(id==='K03'&&n>3)fitting(ctx,f,'condenser',L*.332,3.548,.161)
    }else if(farm(id)){
      const n=Math.max(1,Math.floor(L/2.96))
      for(let j=0;j<n;j++){
        const x=(j+.5-n*.5)*L/n
        f.box(x,1.692,.161,1.46,1.31,.109,C.tar,3)
        f.box(x,1.836,.227,1.186,1.012,.042,id==='S04'?C.mint:C.glass,id==='S04'?1:59)
        f.box(x,1.743,.26,.087,1.17,.057,C.iron)
        f.box(x,2.314,.261,1.31,.079,.067,C.iron)
        f.box(x,1.671,.239,1.55,.124,.311,C.wood,13)
      }
    }else{
      // Saw and press buildings have a band of high panes. A service
      // strip below leaves room for a conduit or delivery instruction.
      const n=Math.max(1,Math.floor(L/2.004)),x=(L-.51)/n,Y=y-1.592
      f.box(0,Y,.187,L-.441,1.023,.141,C.tar,13)
      for(let j=0;j<n;j++){
        const u=(j+.5-n*.5)*x,live=(j+number)%9===1||id==='K06'&&name==='W'
        f.box(u,Y+.1,.261,x-.085,.784,.046,live?tint(glow,.841):C.glass,live?1:59)
        f.box(u,Y+.091,.283,.067,.853,.091,C.iron)
      }
      f.box(0,Y-.038,.212,L-.32,.095,.267,C.iron,13)
      if(L>3.14){
        f.poster(-L*.173,1.421,.209,1.001,1.317,number%24)
        if(L>5.74)fitting(ctx,f,'knife-box',L*.252,1.297,.249)
      }
    }
    for(const s of [-1,1]){
      const x=s*(L*.5-.211)
      f.box(x,.017,.136,.236,y-.042,.247,slate,13)
      if(yard(id)&&L>3.4){
        f.box(x,.149,.212,.293,1.17,.222,oxide,13)
        for(let i=0;i<3;i++)f.box(x,.38+i*.318,.334,.292,.107,.062,C.cream,13)
      }
    }
  }
  if(L<2.136)return
  if(church(id)){
    if(name==='N'&&L>6.42&&id!=='S07'){
      const centre=-(L-4.22)*.194
      for(let i=0;i<11;i++){
        const x=.308*(i-5),h=3.664-Math.abs(i-5)*.336
        rear.pipe([x+centre,1.084,.136],[x+centre,h+.717,.136],.139,zinc,13,7,.132,true)
        rear.pipe([x+centre,h+.442,.136],[x+centre,h+.524,.136],.146,C.gold,13,7)
      }
      rear.box(centre,1.221,.059,3.651,.421,.368,C.wood,13)
      ctx.lamp(rear,centre,.844,3.994,2)
    }
    return
  }
  if(name==='N'||id==='K07'||id==='K03'&&name==='E'||id==='S10'&&name==='W')return
  const power=['K04','K08','S05','S06','S09','K06','K12','S12'].includes(id)
  if(L>3.92){
    if(power){
      rear.prop('conduit',-L*.214,.481,.145,.963)
      rear.prop('fuse-box',-L*.214,1.212,.314,.906)
    }else rear.poster(-L*.215,1.397,0,.955,1.251,(number*3+3)%24)
    if(L>7.4){
      rear.box(L*.265,1.762,.022,1.554,.911,.11,C.tar,3)
      for(let j=0;j<4;j++)rear.box(L*.265,1.866+j*.185,.093,1.351,.084,.15,slate,3)
    }
  }
  rear.box(0,1.936,0,.231,.61,.134,C.ink,13)
  rear.box(0,2.397,.041,.215,.076,.096,glow,1)
  if(power&&y>=4){
    for(const s of [0,1])rear.pipe([.15-L/2,y-.97+s*.27,.187],[L/2-.15,y-.97+s*.27,.187],.101,s?slate:C.rust,13,6)
    for(let u=.451-L/2;u<L/2;u+=2.62)rear.box(u,y-1.179,.107,.083,.633,.512,C.iron,3)
  }
}
function press(ctx,f){
  // The flywheel faces the approach. A toothed rim turns the former
  // full-height solid cylinder into a low foundation and a raised drive.
  const a=f.local(5.46,18.919,-.727),z=.37,r=2.647,H=3.494
  a.box(0,.031,0,6.81,.729,5.58,C.iron,55)
  a.box(0,.747,0,6.963,.229,5.674,C.tar,13)
  a.box(0,.836,-1.412,4.983,3.001,2.173,brine,56)
  a.box(0,3.827,-1.412,4.247,.219,2.199,C.iron,3)
  a.pipe([0,H,-.687],[0,H,1.953],.679,C.rust,13,14,.489,true)
  a.pipe([0,H,1.955],[0,H,2.067],.391,zinc,13,10,.391,true)
  for(let j=0;j<32;j++){
    const at=(n,d,v)=>[Math.cos(n*PI/16)*d,H+Math.sin(n*PI/16)*d,v]
    a.rect(at(j,r,z),at(j+1,r,z),at(j+1,r,z+.74),at(j,r,z+.74),slate,13)
    a.rect(at(j,r-.37,z),at(j,r-.37,z+.74),at(j+1,r-.37,z+.74),at(j+1,r-.37,z),C.tar,13)
    for(const v of [z,z+.74])a.rect(at(j,r,v),at(j,r-.37,v),at(j+1,r-.37,v),at(j+1,r,v),j%2?C.rust:oxide,13)
    beam(a,at(j+.131,r+.036,z+.346),at(j+.691,r+.036,z+.346),.712,.18,slate)
    if(!(j%4))beam(a,[0,H,z+.429],at(j,r-.248,z+.429),.318,.384,C.iron)
  }
  for(let i=0;i<5;i++){
    const x=(i-2)*1.46
    beam(a,[x,1.017,2.583],[x,1.892,2.583],.092,.098,C.gold)
  }
  for(let y of [1.404,1.898])a.box(0,y,2.583,5.961,.082,.075,C.gold)
  a.prop('pressure-gauge',2.811,.977,-.977)
  ctx.hull(a,0,0,6.963,5.676,1.0)
  ctx.hull(a,0,-1.391,4.924,2.165,3.1,.98)
  ctx.hull(a,0,.733,5.056,.721,4.941,1.032)
  ctx.lamp(a,1.27,2.228,3.417,2)
}
function fittings(ctx,id,f,p,peak,upper){
  const {w,h:d}=p
  const inWorks=['K06','S05','K12','S12','S08'].includes(id)
  if(!upper&&(inWorks||church(id)||farm(id)||id==='K01')){
    const n=Math.ceil(d/(church(id)?3.9:5.934))
    for(let i=0;i<n;i++){
      const z=(i+.406)*d/n
      if(inWorks||id==='K01'){
        const y=peak-1.275
        truss(f.local(w/2,z),w-.24,y,0,slate)
        if(id==='K06')for(let k=0;k<4;k++){
          const x=w*(k+.5)/4
          f.box(x,y-.133,z,.158,.093,2.249,C.rose,1)
        }
      }else{
        f.box(w/2,peak-.573,z,w-.216,.422,.358,C.wood,13)
        for(const s of [-1,1]){
          const x=(w/2-.32)*s+w/2
          beam(f,[x,peak-2.117,z],[x-1.647*s,peak-.376,z],.165,.199,C.wood)
        }
      }
    }
  }
  if(!upper&&id==='K06'){
    for(const s of [0,1]){
      const x=19.84+1.373*s,y=4.564
      f.pipe([x,y,.13],[x,y,d-.14],.529,s?brine:C.rust,13,12)
      for(let z=1;z<=d-1;z+=3.219){
        f.pipe([x,y,z],[x,y,z+.212],.605,zinc,13,10)
        f.box(x,y+.398,z,.158,peak-y-.422,.14,C.iron,13)
      }
    }
    for(let i=0;i<10;i++){
      f.box(.232,3.484,1.65+i*2.417,.089,1.396,2.283,i===9?brine:C.mint,1)
    }
    for(const z of [4.61,12.21,20.519])ctx.lamp(f,.558,z,4.386,2)
  }
  if(!upper&&church(id)){
    for(const u of [-1,1]){
      if(id==='S03')for(let j=0;j<4;j++){
        const x=w/2+u*1.192,z=d-2.005-j*2.479
        f.box(x,.035,z,.053,.008,2.023,C.gold,13)
      }
      f.prop('candles',w/2+u*2.215,.036,2.684)
      ctx.lamp(f,w/2+u*2.215,2.714,.629,3)
    }
    if(id==='S03')f.box(w/2,.034,d*.593,1.956,.011,d*.651,C.rust,13)
  }
  if(upper&&id==='S07'){
    // Fit within the plan's rear bench. Keep both staircase landings free.
    f.prop('organ',w/2,.031,d-1.329,.892,PI)
  }
  if(!upper&&['K04','K10','K08','K11','S09','S12'].includes(id)){
    for(let u of [w*.242,w*.694]){
      const n=Math.max(1,Math.floor((d-1)/4.59))
      for(let j=0;j<n;j++){
        const z=.462+(d-.93)*j/n,end=.462+(d-.93)*(j+1)/n
        wire(f,[u,peak-.206,z],[u,peak-.206,end],j%3===0?.583:.3,.033,C.ink,5)
        f.box(u,peak-.276,z,.113,.272,.092,C.iron,3)
      }
    }
  }
}
module.exports={wallPanel,press,fittings}
