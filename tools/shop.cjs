// Kiosk and market fittings. Chunky, anonymous housings with a few painted
// indicators. Metres, +Y up, +Z forward.
'use strict'
const limits={'cigarette-machine':770,'chest-freezer':610,'market-scale':660,
  'receipt-roll':190,'milk-crate':540,'shopping-basket':610,'shutter-chain':1010}
function build(name,kit){
  const {tri,quad,fill,bridge,extrude,block,cylinder,pad,disc,stroke,tube,
         orient,right,up,offset,ellipse,polygon,tau}=kit
  const pair=[-1,1]
  switch(name){
    case 'cigarette-machine':{
      // Dormant pull-tab machine. Empty price windows and one missing knob.
      block(0,.094,-.02,.754,.188,.43,'rubber',.023)
      block(0,.786,-.044,.882,1.314,.462,'tide',.054)
      block(0,1.421,-.028,.89,.178,.483,'bone',.057)
      block(0,.861,.185,.833,1.01,.078,'slate',.031)
      pad(0,1.406,.227,.736,.077,'wine',.017)
      pad(0,1.094,.231,.738,.413,'ink',.012)
      for(let i=-3;i<=3;i++){
        const x=i*.102
        pad(x,1.147,.239,.081,.263,'glass')
        pad(x,.949,.24,.078,.058,i===-2?'rubber':'brass')
        pad(x,.775,.231,.059,.157,'ink',.018)
        if(i!==-2)cylinder(x,.747,.249,.039,.063,'rubber',7,orient,i===2?'wine':'brass')
      }
      pad(-.102,.503,.231,.483,.146,'ink',.019)
      pad(-.102,.539,.24,.432,.047,'rubber')
      block(.28,.512,.239,.139,.19,.048,'brass',.022)
      pad(.28,.545,.27,.079,.018,'rubber')
      pad(.28,.477,.27,.079,.059,'wine')
      for(let j=0;j<4;j++)pad(-.165,.185+.031*j,.194,.414,.015,'rubber')
      pad(.448,1.079,-.016,.381,.168,'wine',0,right)
      break
    }
    case 'chest-freezer':{
      block(0,.055,0,1.35,.11,.594,'rubber',.021)
      block(0,.442,0,1.466,.71,.681,'bone',.053)
      block(0,.791,0,1.49,.077,.719,'slate',.028)
      block(0,.832,0,1.438,.053,.676,'tide',.024)
      for(const s of pair){
        const x=s*.349
        pad(x,.864,0,.644,.598,'glass',.022,up)
        pad(x,.872,0,.601,.558,'blue',.025,up)
        stroke([x+.017,-.246,.88],[x+.214,.249,.88],.094,'tide',up)
        block(s*.66,.863,-.017,.027,.046,.196,'bone')
      }
      pad(-.214,.467,.347,.934,.372,'tide',.034)
      pad(-.222,.454,.356,.812,.069,'berry')
      pad(.499,.369,.348,.326,.352,'brass',.012)
      for(let i=0;i<5;i++)pad(.498,.265+.053*i,.357,.252,.025,'ink')
      pad(.539,.656,.346,.177,.071,'slate',.016)
      disc(.576,.656,.353,.021,'mint',8)
      for(let j=0;j<4;j++)pad(.738,.226+j*.058,-.079,.337,.024,'rubber',0,right)
      break
    }
    case 'market-scale':{
      // Mechanical kitchen scale. An oversized round dial sits forward of
      // the tapered cast base, with an upturned weighing tray on top.
      block(0,.046,-.011,.379,.351,.092,'rubber',.032,up,'tide')
      const ring=(w,d,y)=>polygon(w,d,.031).map(([x,z])=>[x,y,-.018-z])
      const bottom=ring(.336,.291,.078),top=ring(.123,.174,.436)
      extrude(bottom,top,'tide')
      cylinder(0,.258,.098,.174,.128,'slate',16,orient,'ink')
      disc(0,.258,.17,.152,'bone',16)
      for(let j=-5;j<=5;j++){
        const a=j*.422
        const mark=(r)=>[Math.sin(a)*r,.258+Math.cos(a)*r,.178]
        stroke(mark(j%2?.115:.103),mark(.138),.009,j===5?'wine':'rubber')
      }
      stroke([0,.258,.183],[-.077,.344,.183],.012,'berry')
      disc(0,.258,.189,.021,'ink',9)
      pad(0,.182,.177,.076,.024,'brass')
      block(0,.442,-.014,.192,.047,.174,'rubber',.015)
      const A=ring(.281,.202,.455),B=ring(.458,.341,.562),
        C=ring(.415,.304,.562),D=ring(.262,.169,.484)
      fill(A,'brass',true)
      bridge(A,B,'brass');bridge(B,C,'bone');bridge(C,D,'blue');fill(D,'slate')
      break
    }
    case 'receipt-roll':{
      // Hollow axle and a curling tail, with a few broad printed marks.
      const section=(x,r)=>ellipse(2*r,2*r,12).map(([a,b])=>[x,.045+b,-.022-a])
      const A=section(-.046,.045),B=section(.046,.045)
      const C=section(.046,.014),D=section(-.046,.014)
      bridge(A,B,'bone');bridge(B,C,'brass');bridge(C,D,'rubber');bridge(D,A,'brass')
      const path=[[-.011,.088],[.026,.068],[.043,.019],[.056,.006],[.074,.008]]
      const tip=(s,i)=>[s*.045,path[i][1],path[i][0]]
      for(let i=1;i<path.length;i++)quad(tip(-1,i-1),tip(-1,i),tip(1,i),tip(1,i-1),'bone')
      for(let i=0;i<2;i++)pad(0,.036+i*.016,.045-i*.005,.052,.006,'brass')
      break
    }
    case 'milk-crate':{
      // Reusable open-sided crate. True gaps in the web and carry slots.
      block(0,.018,0,.414,.036,.344,'rubber',.009)
      for(const s of pair){
        for(const t of pair)block(s*.18,.167,t*.15,.037,.299,.035,'slate')
        for(let i=-1.5;i<=1.5;i++){
          block(i*.082,.117,s*.155,.021,.191,.022,'tide')
          block(s*.186,.117,i*.071,.021,.191,.021,'tide')
        }
        for(const h of [.097,.202,.303]){
          block(0,h,s*.157,.43,.036,.037,'blue')
          block(s*.197,h,0,.031,.036,.307,'blue')
        }
        for(const t of pair){
          block(t*.137,.251,s*.155,.112,.079,.022,'tide')
          block(s*.186,.251,t*.118,.02,.079,.084,'tide')
        }
      }
      pad(-.135,.25,.176,.084,.042,'bone')
      break
    }
    case 'shopping-basket':{
      // Splayed ribbing and two folding handles laid over the lip.
      block(0,.021,0,.411,.294,.042,'wine',.024,up)
      for(const s of pair){
        for(let j=-3;j<=3;j++){
          const x=.064*j
          const a=[x,.027,s*.134],b=[x*1.183,.206,s*.157]
          tube([a,b],[1,0,0],.013,4,'berry')
        }
        for(let j=-2;j<=2;j++){
          const z=.047*j
          tube([[.193*s,.027,z],[.224*s,.206,z*1.167]],[0,0,1],.013,4,'berry')
        }
        block(0,.202,.157*s,.495,.043,.032,'berry',.01)
        block(s*.23,.202,0,.034,.043,.31,'berry')
        tube([[-.213,.198,s*.007],[-.211,.25,s*.081],[-.184,.255,s*.136],
          [.184,.255,s*.136],[.211,.25,s*.081],[.213,.198,s*.007]],[0,1,0],.015,5,'slate')
        cylinder(s*.232,.205,0,.024,.046,'rubber',7,right,'brass')
      }
      block(0,.16,.153,.164,.064,.047,'wine',.014)
      pad(0,.161,.18,.135,.031,'bone')
      break
    }
    case 'shutter-chain':{
      // Interlocked steel links, alternate planes, enamel pull handle.
      block(0,1.857,-.029,.146,.146,.082,'slate',.022)
      cylinder(0,1.852,.013,.048,.043,'rubber',8,orient,'brass')
      for(let j=0;j<16;j++){
        const loop=[]
        for(let i=0;i<=8;i++){
          const a=i*tau/8,b=.031*Math.cos(a),y=1.784-j*.104+.071*Math.sin(a)
          loop.push(j%2?[0,y,b+.008]:[b,y,.008])
        }
        tube(loop,j%2?[1,0,0]:[0,0,1],.009,3,j%3?'brass':'blue',false)
      }
      block(0,.091,.008,.078,.182,.068,'rubber',.019)
      block(0,.069,.008,.112,.091,.089,'berry',.019)
      break
    }
    default:throw Error('Unknown market prop '+name)
  }
}
module.exports={limits,build}
