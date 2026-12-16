// Retired factory equipment. Graphic shapes are deliberately nonfunctional.
// All units use the same floor pivot, fronts toward +Z.
'use strict'
const limits={lathe:1800,'drill-press':1400,compressor:1450,motor:920,gearbox:1050,
  flywheel:1300,'rolling-cabinet':860,'pallet-jack':1030}
function build(name,kit){
  const {quad,bridge,block,cylinder,pad,disc,stroke,tube,meter,right,orient,up,tau}=kit
  const sides=[-1,1],{cos,sin}=Math,side=s=>(u,v,d)=>[s*d,v,-s*u]
  const deck=(x,y,z,w,d,h,c,k=.04)=>block(x,y,z,w,d,h,c,k,up)
  const loop=(x,y,z,r,n=12)=>Array.from({length:n},(_,i)=>[x+r*cos(i*tau/n),y+r*sin(i*tau/n),z])
  function wheel(x,y,z,r,n,paint){
    const a=loop(x,y,z,r),b=loop(x,y,z+.06,r)
    const i=loop(x,y,z,r*.794),j=loop(x,y,z+.06,r*.794)
    bridge(a,b,'rubber');bridge(b,j,paint);bridge(j,i,'ink');bridge(i,a,'slate')
    for(let k=0;k<n;k++){
      let angle=k*tau/n
      stroke([x,y,z+.029],[x+r*.853*cos(angle),y+r*.853*sin(angle),z+.029],r*.112,paint)
    }
    cylinder(x,y,z+.034,r*.23,.124,'slate',8,orient,'brass')
  }
  function badge(x,y,z,w,h){
    pad(x,y,z,w,h,'ink',.026)
    for(let j=-1;j<=1;j++){
      const a=x+j*w*.246,b=y-h*.283,t=y+h*.283,d=z+.01
      quad([a-w*.161,b,d],[a,b,d],[a+w*.16,t,d],[a,t,d],j>0?'berry':'bone')
    }
  }
  function slots(x,y,z,w,h,n=4){
    pad(x,y,z,w,h,'ink',.018)
    for(let i=0;i<n;i++)pad(x,y+h*((i+.5)/n-.5),z+.012,w*.876,h*.38/n,'blue')
  }
  if(name==='lathe'){
    for(const s of sides){
      const x=.903*s
      deck(x,.062,0,.633,.827,.124,'rubber')
      deck(x,.421,0,.572,.738,.639,'tide')
      pad(x,.417,.382,.446,.489,'slate',.034)
      if(s<0)slots(x,.419,.399,.345,.321)
      else badge(x,.508,.402,.303,.132)
    }
    block(0,.784,0,2.548,.157,.809,'rubber',.026)
    for(const z of [-.21,.115])block(0,.913,z,2.409,.116,.157,'brass',.035)
    block(-.986,1.178,0,.655,.673,.728,'tide',.111)
    block(-.986,1.421,-.005,.678,.185,.743,'bone',.047)
    pad(-.98,1.132,.376,.487,.289,'rubber',.054)
    meter(-1.065,1.141,.392,.121)
    disc(-.838,1.143,.394,.046,'berry',8)
    cylinder(-.562,1.225,0,.231,.268,'slate',12,right,'brass')
    cylinder(-.421,1.225,0,.157,.137,'rubber',12,right,'ink')
    // Empty bed between the two castings and a wrinkled service cover.
    block(.898,1.137,0,.525,.411,.397,'blue',.072)
    block(.898,.971,0,.613,.109,.586,'tide',.036)
    cylinder(.62,1.231,0,.113,.303,'brass',8,right)
    cylinder(1.174,1.171,0,.106,.221,'ink',8,right,'wine')
    block(.074,1.012,.081,.642,.153,.623,'tide',.053)
    block(.074,1.177,.058,.428,.212,.412,'slate',.047)
    block(.071,.885,.341,.559,.346,.094,'wine',.042)
    wheel(.067,.881,.406,.164,4,'bone')
    block(.051,1.186,-.294,.963,.613,.084,'slate',.071)
    pad(.056,1.386,-.242,.833,.095,'berry')
    return
  }
  if(name==='drill-press'){
    deck(0,.062,0,.68,.847,.124,'slate',.112)
    for(const s of sides)pad(.196*s,.136,.115,.082,.371,'rubber',.017,up)
    cylinder(0,.204,-.232,.15,.215,'tide',10,up)
    cylinder(0,.993,-.232,.088,1.521,'brass',10,up)
    cylinder(0,.818,-.23,.145,.188,'tide',10,up)
    deck(0,.936,.057,.615,.666,.082,'blue',.078)
    for(let j=-1;j<=1;j++)pad(.145*j,.987,.078,.054,.408,'rubber',.016,up)
    block(0,1.591,-.028,.442,.431,.719,'tide',.061)
    deck(0,1.827,-.006,.56,.83,.204,'rubber',.114)
    deck(0,1.935,-.006,.543,.799,.088,'bone',.107)
    pad(0,1.829,.422,.398,.074,'berry')
    badge(0,1.554,.345,.344,.166)
    cylinder(0,1.32,.219,.106,.161,'slate',9,up)
    cylinder(0,1.226,.219,.081,.142,'brass',9,up,'slate',.091)
    for(let s of sides){
      cylinder(s*.242,1.615,.047,.128,.137,'rubber',9,side(s),s>0?'berry':'brass')
      pad(.284*s,1.83,-.11,.311,.077,'blue',0,side(s))
    }
    return
  }
  if(name==='compressor'){
    for(let s of sides){
      cylinder(s*.513,.181,-.17,.181,.197,'ink',10,right)
      disc(s*.624,.181,-.17,.107,'blue',10,side(s))
      block(s*.492,.123,.174,.143,.246,.154,'rubber',.022)
    }
    cylinder(0,.487,0,.344,1.203,'wine',14,right)
    for(const s of sides){
      cylinder(s*.634,.487,0,.344,.166,'wine',14,side(s),'berry',.226)
      cylinder(s*.713,.487,0,.107,.098,'rubber',8,side(s),'brass')
      cylinder(s*.42,.487,0,.361,.071,'slate',14,right)
    }
    pad(0,.493,.359,.531,.149,'bone',.022)
    pad(-.032,.492,.371,.362,.038,'wine')
    deck(0,.817,0,1.104,.451,.095,'rubber')
    block(-.174,1.047,-.025,.581,.414,.412,'slate',.064)
    slots(-.172,1.045,.192,.473,.312)
    cylinder(.215,1.033,-.043,.157,.327,'brass',8,up)
    for(let j=0;j<3;j++)cylinder(.215,.96+j*.079,-.043,.177,.035,'rubber',8,up)
    block(.424,1.012,.152,.186,.251,.184,'blue',.025)
    meter(.426,1.089,.257,.114)
    tube([[.542,.629,-.031],[.635,.966,.034],[.632,1.184,.125],[.535,1.229,.254],[.427,1.098,.257]],
         [0,0,1],.027,5,'ink')
    return
  }
  if(name==='motor'){
    deck(0,.056,0,.812,.791,.112,'slate',.05)
    cylinder(0,.387,-.064,.299,.769,'tide',14)
    for(const s of sides)cylinder(0,.387,-.055+s*.342,.327,.098,'rubber',14)
    for(let j=0;j<12;j++){
      const t=tau*j/12
      block(.301*cos(t),.387+.301*sin(t),-.061,.061,.053,.571,'blue')
    }
    cylinder(0,.387,.356,.276,.167,'tide',12,orient,'brass',.202)
    cylinder(0,.387,.466,.096,.149,'slate',8,orient,'ink')
    block(0,.623,-.118,.271,.168,.295,'slate',.026)
    pad(0,.719,-.112,.152,.206,'berry',0,up)
    cylinder(0,.387,-.467,.314,.144,'rubber',14)
    return
  }
  if(name==='gearbox'){
    deck(0,.059,0,.68,.711,.118,'rubber')
    block(0,.404,-.022,.557,.614,.5,'tide',.071)
    block(0,.403,.236,.608,.611,.081,'slate',.098)
    for(const s of sides){
      cylinder(-.083*s,.398+.113*s,.293,.146,.056,'rubber',12)
      cylinder(-.083*s,.398+.113*s,.341,.088,.064,'brass',8,orient,'blue')
      for(let t of sides)disc(.248*s,.411+.201*t,.292,.031,'brass',6)
      cylinder(s*.282,.407,-.077,.167,.104,'blue',10,side(s),'rubber')
      disc(s*.345,.407,-.077,.072,'brass',8,side(s))
    }
    pad(0,.724,-.021,.187,.441,'berry',0,up)
    return
  }
  if(name==='flywheel'){
    block(0,.103,0,1.417,.206,.659,'slate',.052)
    block(0,.564,-.208,.381,.892,.215,'tide',.093)
    for(const s of sides){
      const path=[[s*.5,.159,-.157],[s*.282,.831,-.139],[s*.152,.925,-.139]]
      tube(path,[0,0,1],.081,5,'rubber')
    }
    cylinder(0,.893,-.014,.153,.581,'brass',12)
    const a=loop(0,.893,-.027,.687,20),b=loop(0,.893,.204,.687,20)
    const c=loop(0,.893,.213,.644,20),d=loop(0,.893,.227,.556,20),e=loop(0,.893,-.031,.556,20)
    bridge(a,b,'rubber');bridge(b,c,'blue');bridge(c,d,'wine');bridge(d,e,'ink');bridge(e,a,'brass')
    for(let i=0;i<8;i++){
      const t=tau*i/8
      tube([[.088*cos(t),.893+.088*sin(t),.087],[.581*cos(t),.893+.581*sin(t),.087]],
        [0,0,1],.045,5,'tide')
      disc(.608*cos(t),.893+.608*sin(t),.239,.022,'brass',6)
    }
    cylinder(0,.893,.281,.163,.095,'slate',10,orient,'brass')
    disc(0,.893,.342,.057,'rubber',6)
    return
  }
  if(name==='rolling-cabinet'){
    for(const s of sides)for(const t of sides){
      cylinder(s*.431,.093,t*.189,.093,.098,'rubber',8,side(s),'blue')
      block(s*.431,.178,t*.189,.125,.09,.144,'slate')
    }
    deck(0,.547,0,1.123,.563,.749,'wine',.061)
    deck(0,.931,0,1.175,.61,.083,'rubber')
    for(let j=0;j<4;j++){
      const y=.286+.174*j
      block(0,y,.287,.975,.151,.052,'rubber',.024)
      pad(0,y,.326,.919,.121,j===1?'blue':'wine',.014)
      block(0,y+.033,.345,.426,.039,.061,'brass')
    }
    for(const s of sides){
      pad(s*.569,.772,0,.416,.119,'berry',.017,side(s))
      pad(s*.579,.772,0,.303,.039,'bone',0,side(s))
    }
    return
  }
  if(name==='pallet-jack'){
    for(const s of sides){
      const x=.228*s
      deck(x,.127,.164,.187,1.463,.089,'brass',.039)
      cylinder(x,.061,.768,.061,.119,'ink',8,right)
      cylinder(.113*s,.104,-.656,.104,.116,'rubber',8,right)
      pad(x,.182,.688,.124,.277,'wine',0,up)
    }
    deck(0,.239,-.475,.684,.423,.175,'brass',.071)
    block(0,.422,-.558,.391,.328,.266,'tide',.056)
    cylinder(0,.46,-.715,.09,.438,'slate',8,up)
    tube([[0,.532,-.696],[0,.779,-.774],[0,.956,-.828]],[1,0,0],.052,6,'blue')
    tube([[0,.944,-.835],[-.228,1.109,-.835],[-.23,1.202,-.835],
          [-.167,1.252,-.835],[.173,1.252,-.835],[.23,1.192,-.835],
          [.228,1.111,-.835],[0,.944,-.835]],[0,0,1],.041,6,'rubber')
    badge(0,.446,-.409,.263,.121)
    return
  }
  throw Error('Unknown equipment '+name)
}
module.exports={limits,build}
