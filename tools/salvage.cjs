// Kestrel municipal salvage. Local +Y is up, +Z is the front of each prop.
// Wall fixtures use the same floor-level pivot as the standalone library.
'use strict'
const limits={
  'fuse-box':560,'wire-bundle':800,'cable-reel':780,carton:200,crate:440,
  shelves:840,pallet:300,'fuel-can':460,bin:540,trash:680,conduit:670,toolbox:400
}
function build(name,kit){
  const {tri,quad,fill,bridge,extrude,block,cylinder,pad,disc,stroke,tube,
         right,up,offset,ellipse,polygon,tau}=kit
  const front=[0,0,1],pair=[-1,1]
  const {cos,sin}=Math
  const horizontal=(x,y,z,w,d,h,c,k=0)=>block(x,y,z,w,d,h,c,k,up)
  const rim=(width,depth,k,height)=>polygon(width,depth,k).map(([x,v])=>[x,height,-v])
  const plate=(x,y,z,w,h,c)=>pad(x,y,z,w,h,c,Math.min(w,h)<.057?0:.014)
  function carton(x,y,z,s=1,patched=true){
    // A folded lid and a wrap of discoloured tape. Keep edges above
    // one grid unit after packing the district at 256 steps per metre.
    const b=(u,v,d,w,h,l,c)=>block(x+s*u,y+s*v,z+s*d,s*w,s*h,s*l,c)
    const p=(u,v,d,w,h,c)=>pad(x+s*u,y+s*v,z+s*d,s*w,s*h,c)
    b(0,.215,0,.622,.43,.456,'brass')
    for(const i of pair)b(i*.163,.44,0,.312,.04,.48,'brass')
    b(0,.446,0,.026,.022,.449,'rubber')
    const tape=patched?'berry':'bone'
    pad(x+s*.084,y+s*.472,z,s*.107,s*.476,tape,0,up)
    for(const i of pair)p(.084,.266,i*.241,.107,.387,tape)
    if(!patched)return
    p(-.154,.228,.244,.19,.136,'bone')
    p(-.184,.25,.257,.094,.024,'rubber')
    p(-.159,.208,.257,.142,.019,'rubber')
    for(let j=0;j<2;j++){
      const f=offset(x+.323*s,y+s*.13,z+s*(.123-j*.106),right)
      stroke([0,-.046*s,0],[0,.065*s,0],.027*s,'rubber',f)
      tri(f(-.046*s,.035*s,0),f(.046*s,.035*s,0),f(0,.092*s,0),'rubber')
    }
  }
  switch(name){
    case 'fuse-box':{
      block(0,.52,-.055,.78,.948,.19,'slate',.066)
      block(0,.529,.057,.708,.831,.069,'brass',.042)
      pad(0,.533,.102,.664,.789,'rubber',.024)
      // Three ivory cartridge housings, with the centre switch tripped.
      for(let i=-1;i<=1;i++){
        const x=i*.196
        block(x,.549,.116,.147,.309,.054,'bone',.023)
        plate(x,.56,.154,.107,.171,'ink')
        plate(x,i?.592:.498,.166,.082,.056,i?'tide':'berry')
        plate(x,.754,.116,.107,.029,i?'mint':'wine')
      }
      plate(0,.83,.116,.526,.067,'blue')
      for(let i=0;i<3;i++)pad(-.194+i*.163,.833,.13,.071,.03,i===0?'bone':'ink')
      for(let i=0;i<3;i++)plate(.103,.212+i*.042,.116,.327,.023,'slate')
      disc(-.17,.255,.117,.066,'berry',10)
      stroke([-.19,.23,.128],[-.15,.28,.128],.024,'ink')
      for(let s of pair){
        const x=s*.219
        cylinder(x,.049,0,.074,.098,'rubber',8,up)
        cylinder(x,.988,0,.076,.104,'rubber',8,up,'brass')
      }
      pad(.401,.617,-.048,.171,.111,'berry',0,right)
      break
    }
    case 'wire-bundle':{
      // The same two wall anchors feed a fat insulated cable, a thin
      // slack line and a bright tracer with a compressed splice.
      const at=(t,sag,dy,z)=>[-1.701+3.402*t,.979+dy-sag*(4*t*(1-t)),z]
      for(let s of pair){
        block(1.70*s,.971,-.018,.2,.258,.164,'rubber',.037)
        plate(1.7*s,.985,.076,.134,.102,'brass')
        plate(1.7*s,.984,.087,.042,.064,'ink')
      }
      for(const [sag,dy,z,r,colour] of [[.743,.044,.028,.046,'ink'],[.898,-.054,-.02,.027,'slate'],[.566,-.017,-.062,.022,'berry']]){
        const path=Array.from({length:13},(_,i)=>at(i/12,sag,dy,z))
        tube(path,front,r,6,colour)
      }
      for(const t of [.179,.224,.67,.709])
        tube([at(t-.012,.743,.044,.028),at(t+.012,.743,.044,.028)],front,.057,6,'bone')
      break
    }
    case 'cable-reel':{
      cylinder(0,.58,0,.441,.619,'rubber',16)
      for(let i=-2;i<=2;i++)cylinder(0,.58,.118*i,.455,.087,i===-1?'wine':'ink',12)
      for(const s of pair){
        cylinder(0,.58,s*.334,.58,.09,'brass',16)
        // The reverse face needs the opposite winding in an external viewer.
        const face=(u,v,d)=>[u,v,s*d]
        disc(0,.58,s*.389,.472,'bone',16,s===1?undefined:(u,v,d)=>[-u,v,-d])
        for(let k=0;k<3;k++){
          const a=k*tau/3+.18
          disc(.347*cos(a),.58+.347*sin(a),s*.399,.053,'rubber',8,s===1?undefined:(u,v,d)=>[-u,v,-d])
        }
        const p=offset(0,.58,s*.401,face)
        stroke([-.456,-.131,0],[-.221,-.068,0],.093,'berry',p)
        cylinder(0,.58,s*.379,.206,.062,'slate',12)
        disc(0,.58,s*.421,.123,'ink',12,s===1?undefined:(u,v,d)=>[-u,v,-d])
      }
      break
    }
    case 'carton':
      carton(0,0,0)
      break
    case 'crate':{
      // Heavy corner blocks, inset slats, two faded transit stripes.
      block(0,.375,0,.989,.655,.614,'tide',.054)
      for(let y of [.071,.68])horizontal(0,y,0,1.05,.7,.142,'rubber',.044)
      for(let s of pair){
        block(s*.423,.374,0,.116,.679,.671,'slate',.016)
        const face=(x,y,z)=>[s*x,y,s*z]
        for(let j=0;j<3;j++)pad(0,.211+j*.162,s*.319,.684,.131,'blue',0,face)
        for(let j of pair){
          block(j*.426,.622,s*.341,.123,.17,.023,'brass')
          block(j*.425,.371,s*.344,.114,.109,.023,'berry')
        }
        pad(0,.526,s*.334,.272,.089,'rubber',.022)
        pad(0,.535,s*.344,.201,.037,'ink',.011)
        pad(0,.221,s*.335,.143,.038,'mint')
        stroke([-.315,.187,.335],[-.129,.549,.335],.04,'tide',face)
      }
      for(const s of pair){
        pad(s*.319,.761,0,.096,.639,'berry',0,up)
        pad(s*.537,.389,0,.334,.147,'rubber',.034,s>0?right:(u,v,d)=>[-d,v,u])
        pad(s*.548,.389,0,.265,.071,'ink',.026,s>0?right:(u,v,d)=>[-d,v,u])
      }
      break
    }
    case 'shelves':{
      for(let s of pair){
        for(let t of pair)block(s*.862,.999,t*.258,.089,1.998,.087,'slate')
        block(s*.862,1.004,.32,.081,.294,.016,'berry')
        for(let j=0;j<3;j++)plate(s*.862,1.63+j*.086,.314,.036,.041,'ink')
      }
      for(const y of [.108,.616,1.165,1.727,2.035]){
        block(0,y,0,1.85,.088,.622,'rubber')
        pad(0,y,.322,1.738,.043,'brass')
      }
      // Cross-tensioners on the back of the open frame.
      stroke([-.821,.168,-.292],[.82,1.994,-.292],.053,'blue')
      stroke([.821,.168,-.311],[-.82,1.994,-.311],.053,'blue')
      carton(-.49,1.21,0,.82)
      carton(.038,1.21,0,.753,false)
      carton(.43,.661,-.03,.91,false)
      for(let i=0;i<3;i++){
        const x=-.67+i*.207
        cylinder(x,.887,0,.093,.408,'tide',8,up)
        cylinder(x,1.083,0,.1,.054,'bone',8,up)
        plate(x,.889,.104,.108,.081,i!==0?'brass':'mint')
      }
      block(-.124,.336,.013,1.202,.369,.422,'blue',.044)
      block(-.124,.481,.013,1.223,.082,.453,'slate',.029)
      for(const s of pair)plate(-.124+s*.431,.425,.249,.063,.128,'bone')
      break
    }
    case 'pallet':{
      // Fork openings pass all the way through the timber.
      for(let i=-1;i<=1;i++){
        block(i*.506,.013,0,.171,.026,.9,'brass')
        for(let j=-1;j<=1;j++)block(i*.506,.08,j*.376,.147,.108,.123,'brass')
        block(i*.506,.127,0,.146,.027,.887,'brass')
      }
      for(let i=-2;i<=2;i++){
        const z=i*.186
        block(i===-1?.019:0,.148,z,i===-1?1.162:1.20,.024,.156,'brass')
        for(let j of pair)pad(j*.524,.17,z,.073,.025,'rubber',0,up)
      }
      for(let s of pair)pad(s*.51,.079,.45,.103,.067,'berry')
      break
    }
    case 'fuel-can':{
      // Sloping shoulders leave the top carrying slot open.
      const path=[[-.185,.011],[.185,.011],[.185,.302],[.099,.391],[-.139,.391],[-.185,.329]]
      const section=z=>path.map(([x,y])=>[x,y,z])
      extrude(section(-.096),section(.096),'tide')
      horizontal(0,.023,0,.39,.214,.046,'rubber',.028)
      tube([[-.138,.377,0],[-.138,.464,0],[-.102,.497,0],[.019,.497,0],[.051,.464,0],[.051,.377,0]],
        front,.027,6,'slate')
      const slant=(u,v,d)=>[u*.8+d*.6,d*.8-u*.6,-v]
      cylinder(.142,.364,0,.053,.053,'rubber',8,slant,'berry')
      for(let s of pair){
        const face=(u,v,d)=>[u*s,v,d*s]
        stroke([-.123,.091,.107],[.098,.297,.107],.026,'blue',face)
        stroke([.098,.091,.108],[-.123,.297,.108],.026,'blue',face)
        pad(s*.132,.191,s*.112,.039,.258,'berry',0,face)
      }
      pad(.196,.243,0,.153,.052,'bone',0,right)
      break
    }
    case 'bin':{
      // Tapered wheelie bin with an overhanging moulded lid and a grab bar.
      extrude(rim(.49,.443,.042,.056),rim(.638,.628,.066,.921),'tide')
      horizontal(0,.921,0,.676,.713,.085,'rubber',.047)
      horizontal(0,.987,0,.68,.73,.086,'slate',.054)
      horizontal(0,1.052,-.032,.438,.33,.055,'blue',.038)
      block(0,.968,.347,.318,.064,.046,'berry',.018)
      for(let s of pair){
        cylinder(.251*s,.104,-.217,.104,.104,'rubber',10,right)
        disc(s*.314,.104,-.217,.051,'brass',8,s>0?right:(u,v,d)=>[-d,v,u])
      }
      const face=(x,y,z)=>[x,y,.216+y*.107+z]
      pad(0,0,0,.332,.291,'bone',.013,(u,v,d)=>face(u,.623+v,.022+d))
      const points=[[0,.716,.036],[-.098,.55,.036],[.098,.55,.036]]
      for(let j=0;j<3;j++)stroke(points[j],points[(j+1)%3],.029,'slate',face)
      break
    }
    case 'trash':{
      // Two tied bags, a crushed cup and loose paper. Uneven pleats are
      // deterministic so a discarded bag reads differently from a rock.
      function sack(x,z,h,w,d,c,a){
        const section=(t,r,skew)=>ellipse(w*r,d*r,9).map(([u,v],i)=>{
          const f=1+.092*sin(i*5.1+t)
          return [x+u*f+h*skew,h*t,z-v*f]
        })
        const layers=[[0,.61,0],[.187,.97,-.017],[.52,.869,.033],[.84,.148,a],[.953,.279,a],[1,.212,a]]
        let prev
        layers.forEach(([t,r,k],j)=>{
          const band=section(t,r,k)
          if(prev)bridge(prev,band,j===4?'brass':i=>i%4===1?'ink':c)
          else fill(band,'rubber',true)
          prev=band
        })
        fill(prev,'ink')
      }
      sack(-.16,.027,.69,.54,.559,'rubber',-.073)
      sack(.218,-.08,.506,.461,.445,'slate',.056)
      const f=(u,v,d)=>[u*.868+d*.496,v,d*.868-u*.496]
      cylinder(.242,.079,.186,.077,.221,'brass',8,f,'bone')
      cylinder(.27,.079,.233,.079,.054,'berry',8,f)
      quad([-.202,.022,.311],[.023,.012,.306],[.074,.043,.167],[-.175,.019,.129],'bone')
      tri([-.15,.025,.303],[-.082,.062,.334],[.023,.018,.306],'brass')
      break
    }
    case 'conduit':{
      for(let i of pair){
        const x=-.586+i*.074, y=1.697-i*.071
        const points=[[x,.026,0],[x,y-.198,0],[x+.056,y-.056,0],[x+.18,y,0],
                      [.468,y,0],[.607+i*.059,y+.057,0],[.646+i*.064,y+.183,0],[.646+i*.064,2.173,0]]
        tube(points,front,.052,8,i===1?'slate':'tide')
        cylinder(x,.049,0,.067,.098,'rubber',8,up)
        cylinder(.646+i*.064,2.151,0,.065,.098,'rubber',8,up)
        cylinder(x,.566,0,.058,.162,'berry',8,up)
      }
      for(let y of [.292,1.292])block(-.586,y,-.015,.346,.078,.17,'brass',.018)
      block(.181,1.702,-.015,.086,.334,.17,'brass',.016)
      break
    }
    case 'toolbox':{
      horizontal(0,.101,0,.599,.304,.202,'wine',.021)
      horizontal(0,.203,0,.62,.322,.055,'rubber',.031)
      horizontal(0,.244,0,.607,.309,.059,'berry',.038)
      tube([[-.12,.262,0],[-.12,.315,0],[-.092,.341,0],[.092,.341,0],[.12,.315,0],[.12,.262,0]],
            front,.022,6,'rubber')
      for(let s of pair){
        block(s*.207,.178,.156,.06,.104,.03,'brass',.008)
        plate(s*.207,.19,.181,.033,.029,'ink')
        pad(.311*s,.117,0,.111,.041,'rubber',.01,s>0?right:(u,v,d)=>[-d,v,u])
      }
      plate(0,.115,.163,.171,.049,'bone')
      pad(.187,.284,0,.067,.258,'bone',0,up)
      break
    }
    default:throw Error('Unknown salvage mesh '+name)
  }
}
module.exports={limits,build}
