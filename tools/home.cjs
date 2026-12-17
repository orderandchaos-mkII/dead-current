// Break-room and domestic relics. The low relief is picked out by the
// same directional ink pass as the rest of the equipment.
'use strict'
const limits={
  kettle:600,'rotary-phone':800,'cassette-deck':570,vhs:215,
  'desk-fan':1050,ashtray:350,'laundry-rack':720,suitcase:520
}
function build(name,kit) {
  const {tri,quad,fill,bridge,block,disc,cylinder,pad,stroke,tube,orient,up,right,offset,ellipse,tau}=kit
  const {cos,sin}=Math
  const pair=[-1,1]
  function ring(x,y,z,r,t,c,n=12,f=orient){
    const at=offset(x,y,z,f)
    const loop=R=>ellipse(2*R,2*R,n).map(([u,v])=>at(u,v,0))
    bridge(loop(r),loop(r-t),c)
  }
  switch(name){
    case 'kettle': {
      // Enamel hotplate kettle with overhead bakelite grip, whistle and lid.
      const profile=[[0,.072,'rubber'],[.023,.09,'rubber'],[.046,.099,'bone'],
        [.062,.099,'berry'],[.116,.095,'bone'],[.167,.064,'bone'],
        [.179,.072,'tide'],[.196,.031,'blue']]
      let prev
      for(const [h,r,key] of profile){
        const loop=ellipse(2*r,2*r,12).map(([a,b])=>[a-.023,h,-b])
        if(prev)bridge(prev,loop,key)
        else fill(loop,'rubber',true)
        prev=loop
      }
      fill(prev,'slate')
      cylinder(-.023,.208,0,.018,.038,'rubber',8,up)
      cylinder(-.023,.224,0,.028,.014,'ink',8,up,'slate')
      tube([[-.098,.143,0],[-.106,.187,0],[-.077,.29,0],[-.046,.302,0],
        [.003,.302,0],[.047,.28,0],[.061,.243,0],[.056,.15,0]],[0,0,1],.014,7,i=>i<2||i>6?'brass':'rubber')
      const stem=(u,v,d)=>[.076+u*.661+d*.75,.113-u*.75+d*.661,-v]
      const at=(r,d)=>ellipse(2*r,2*r,9).map(([a,b])=>stem(a,b,d))
      // The local -Z axis is the cross-section Y axis for this forward bend.
      bridge(at(.04,-.05),at(.021,.077),'tide')
      bridge(at(.021,.077),at(.027,.081),'rubber')
      fill(at(.027,.081),'ink')
      break
    }
    case 'rotary-phone': {
      // High asymmetric handset on a sloping cream telephone.
      block(0,.022,0,.277,.044,.256,'rubber',.018)
      block(0,.059,0,.274,.083,.25,'bone',.019)
      const incline=(u,v,d)=>[u,v*.37+d*.929,-v*.929+d*.37]
      block(0,.101,.018,.247,.191,.027,'bone',.018,incline)
      cylinder(0,.119,.038,.091,.017,'slate',14,incline,'rubber')
      const dial=offset(0,.119,.038,incline)
      ring(0,0,0,.08,.036,'brass',14,(u,v,d)=>dial(u,v,.014+d))
      for(let i=0;i<10;i++){
        const a=.174+i*.557
        disc(...dial(.061*cos(a),.061*sin(a),.02),.011,'ink',6,incline)
      }
      disc(...dial(0,0,.018),.031,'bone',9,incline)
      pad(...dial(0,0,.024),.036,.012,'wine',0,incline)
      for(const s of pair){
        block(s*.096,.12,-.081,.048,.09,.056,'brass',.009)
      }
      kit.receiver(()=>{
        for(const s of pair)block(s*.122,.147,-.081,.073,.057,.097,'wine',.012,orient,'berry')
        tube([[-.13,.148,-.08],[-.104,.169,-.08],[-.075,.173,-.08],
          [.075,.173,-.08],[.104,.169,-.08],[.13,.148,-.08]],[0,0,1],.019,6,'berry')
        tube([[-.127,.131,-.084],[-.147,.092,-.05],[-.15,.036,.024],
          [-.135,.021,.072],[-.112,.041,.085]],[1,0,0],.008,5,'ink')
      })
      break
    }
    case 'cassette-deck': {
      // Front-loading deck, twin VU windows and a broad row of piano keys.
      for(const s of pair)block(s*.186,.015,-.009,.083,.03,.227,'ink',.008)
      block(0,.094,-.014,.51,.152,.281,'slate',.018)
      pad(0,.094,.133,.48,.127,'brass',.009)
      pad(-.108,.105,.14,.218,.087,'rubber',.012)
      pad(-.108,.109,.146,.183,.059,'glass')
      for(const s of pair){
        disc(-.108+.05*s,.112,.151,.019,'bone',8)
        disc(-.108+.05*s,.112,.157,.009,'ink',6)
        const x=.091+s*.042
        pad(x,.121,.14,.076,.053,'ink')
        pad(x,.121,.147,.061,.035,'mint')
        stroke([x,.106,.153],[x+.015*s,.133,.153],.007,'wine')
      }
      for(let i=0;i<5;i++)block(-.191+i*.041,.049,.146,.034,.024,.033,i===0?'berry':'bone')
      for(const s of pair)cylinder(.127+s*.062,.058,.146,.022,.021,'ink',8,orient,s<0?'slate':'bone')
      pad(.201,.124,.143,.025,.039,'wine')
      for(let j=0;j<4;j++)pad(.107,.176,-.072+j*.034,.186,.014,'ink',0,up)
      break
    }
    case 'vhs': {
      // A single cassette lying label-up. The reels are large at hand scale.
      block(0,.013,0,.19,.113,.026,'rubber',.006,up)
      pad(0,.033,-.009,.069,.067,'bone',0,up)
      pad(0,.038,-.036,.07,.015,'berry',0,up)
      for(const s of pair){
        const x=s*.061
        disc(x,.033,0,.024,'ink',10,up)
        disc(x,.039,0,.014,'brass',8,up)
        disc(x,.044,0,.007,'ink',5,up)
      }
      pad(0,.014,.061,.129,.013,'brass')
      break
    }
    case 'desk-fan': {
      // Broad spiral paddles and concentric guard hoops stay distinct at range.
      block(0,.029,.019,.25,.196,.058,'tide',.037,up,'blue')
      block(0,.119,-.057,.072,.18,.053,'rubber',.009)
      pad(.058,.064,.079,.069,.031,'berry',0,up)
      const y=.283
      cylinder(0,y,-.051,.086,.141,'slate',10)
      cylinder(0,y,.013,.175,.046,'tide',16,orient,'ink')
      for(let j=0;j<4;j++){
        const p=(a,r,z)=>[cos(a+j*tau/4)*r,y+sin(a+j*tau/4)*r,z]
        const a=p(-.13,.031,.043),b=p(-.232,.145,.044),c=p(.277,.159,.049),
          d=p(.778,.131,.053),e=p(.529,.031,.056)
        tri(a,b,c,'blue');quad(a,c,d,e,'tide')
      }
      const hoop=(r,z)=>Array.from({length:17},(_,j)=>[r*cos(j*tau/16),y+r*sin(j*tau/16),z])
      tube(hoop(.173,.058),[0,0,1],.009,5,'brass',false)
      ring(0,y,.073,.113,.008,'slate',16)
      for(let i=0;i<6;i++)stroke([0,y,.093],[.173*cos(i*tau/6),y+.173*sin(i*tau/6),.058],.009,'brass')
      cylinder(0,y,.071,.047,.082,'rubber',10,orient,'berry')
      break
    }
    case 'ashtray': {
      const ring=(r,h)=>ellipse(r*2,r*2,10).map(([x,z])=>[x,h,-z])
      const A=ring(.057,0),B=ring(.073,.034),C=ring(.055,.034),D=ring(.043,.012)
      fill(A,'rubber',true);bridge(A,B,'tide');bridge(B,C,'blue')
      bridge(C,D,'slate');fill(D,'ink')
      for(const a of [-.38,.74]){
        const point=(v,h)=>[cos(a)*v,h,sin(a)*v]
        const side=[-sin(a),0,cos(a)]
        tube([point(-.008,.018),point(.042,.036),point(.065,.045)],side,.006,5,i=>i===1?'bone':'brass')
      }
      break
    }
    case 'laundry-rack': {
      // Freestanding clothes horse. Cloth bends around each rail and hangs
      // to different lengths so the folded edge catches the key light.
      for(const s of pair){
        const x=.639*s
        for(const t of pair){
          tube([[x+t*.024,.019,t*.287],[x+t*.024,.811,.011],[x+t*.024,1.384,-t*.255]],
            [1,0,0],.018,5,'blue')
          block(x+t*.024,.029,t*.279,.061,.058,.064,'rubber',.014)
        }
        cylinder(x,.797,0,.053,.104,'rubber',8,right,'brass')
      }
      for(let i=-1;i<=1;i++)cylinder(0,1.386,i*.187,.021,1.46,'slate',6,right)
      for(const [x,w,d,h,c] of [[-.38,.335,-.187,.51,'tide'],[.226,.527,-.187,.294,'slate'],
                                [-.216,.446,.187,.39,'brass'],[.228,.295,.187,.722,'wine']]){
        const at=(i,y,z)=>[x+w*(i/5-.5),y+.018*cos(i*1.29),d+z+.036*sin(i*3.43)]
        for(let j=0;j<5;j++){
          const p=i=>at(i,h,.087),r=i=>at(i,1.41,.034),q=i=>at(i,1.41,-.05)
          quad(p(j),p(j+1),r(j+1),r(j),c)
          quad(r(j),r(j+1),q(j+1),q(j),c)
          quad(q(j),q(j+1),at(j+1,h+.095,-.077),at(j,h+.095,-.077),c)
          const edge=i=>at(i,h+.055,.095)
          quad(edge(j),edge(j+1),at(j+1,h+.098,.093),at(j,h+.098,.093),c==='wine'?'berry':'bone')
        }
        block(x,1.387,d+.048,.027,.082,.053,'brass',.006)
      }
      break
    }
    case 'suitcase': {
      block(0,.229,.005,.648,.423,.189,'brass',.056)
      block(0,.229,-.008,.656,.431,.04,'rubber',.056)
      pad(0,.229,.106,.571,.362,'tide',.043)
      for(const s of pair){
        block(s*.202,.226,0,.049,.456,.218,'wine',.014)
        block(s*.202,.303,.11,.069,.078,.027,'brass',.014)
        pad(s*.202,.303,.129,.042,.025,'ink')
        block(s*.22,.018,.003,.069,.036,.135,'rubber')
      }
      tube([[-.086,.427,.009],[-.079,.482,.009],[-.06,.493,.009],
        [.06,.493,.009],[.079,.482,.009],[.086,.427,.009]],[0,0,1],.012,5,'rubber')
      stroke([-.105,.192,.115],[.064,.267,.115],.114,'bone')
      disc(-.022,.232,.123,.035,'berry',8)
      break
    }
    default:throw Error('Unknown domestic prop '+name)
  }
}
module.exports={limits,build}
