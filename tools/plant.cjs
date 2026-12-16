// Workshop equipment. The paint and bright controls use the same palette
// as the terminal, pumps and the signal hut.
'use strict'
const limits={'punch-clock':520,timecards:520,'welding-curtain':740,'oil-pan':320,
              'chain-hoist':960,'hand-truck':660,'pressure-gauge':520,floodlight:820,
              'gas-canister':340,'gas-bottle':420,welder:780,'welding-mask':430,'water-pump':1060}
function build(name,kit){
  const {tri,quad,fill,bridge,extrude,block,cylinder,pad,disc,stroke,tube,
    right,up,offset,ellipse,polygon,tau}=kit
  const {cos,sin}=Math, signs=[-1,1],front=[0,0,1],left=(u,v,d)=>[-d,v,u]
  const rim=(y,w,d,k)=>polygon(w,d,k).map(([x,v])=>[x,y,-v])
  const vertical=(x,y,z,r,h,c,n=8)=>cylinder(x,y,z,r,h,c,n,up)
  const tie=(x,y,z,w,h,d,c)=>block(x,y,z,w,d,h,c,.023,up)
  function dial(x,y,z,r,clock=false){
    cylinder(x,y,z,r,.092,'rubber',16)
    disc(x,y,z+.058,r*.829,clock?'bone':'brass',16)
    const pos=(a,k,h)=>[x+k*r*sin(a),y+k*r*cos(a),z+h]
    const count=clock?12:10
    for(let i=0;i<count;i++){
      const a=clock?tau*i/12:tau*(i-4.5)/12
      stroke(pos(a,.54,.069),pos(a,.747,.069),r*.099,!clock&&i>6?'wine':'ink')
    }
    if(clock)stroke([x,y,z+.078],pos(5.02,.46,.078),r*.141,'ink')
    stroke([x,y,z+.087],pos(clock?1.22:.84,.613,.087),r*.107,clock?'wine':'berry')
    disc(x,y,z+.096,r*.134,'ink',8)
  }
  switch(name){
    case 'punch-clock':{
      // A last card waits in the slot over a dusty mechanical clock.
      block(0,.282,-.046,.48,.564,.247,'slate',.057)
      block(0,.332,.07,.418,.415,.056,'bone',.048)
      dial(0,.341,.101,.162,true)
      block(0,.064,.106,.428,.097,.115,'rubber',.026)
      pad(.091,.065,.175,.141,.033,'mint')
      pad(-.104,.065,.175,.119,.033,'ink')
      block(0,.56,-.042,.294,.062,.143,'rubber',.016)
      block(.012,.615,-.048,.209,.128,.028,'bone')
      pad(.012,.65,-.021,.169,.029,'berry')
      pad(.251,.316,-.041,.223,.072,'berry',0,right)
      break
    }
    case 'timecards':{
      block(0,.44,-.034,.86,.88,.072,'slate',.048)
      pad(0,.804,.014,.698,.062,'rubber')
      pad(-.206,.803,.026,.226,.029,'mint')
      for(let i=-1;i<=1;i++){
        const x=i*.261
        for(let j=0;j<4;j++){
          const y=.11+j*.16
          pad(x,y,.014,.228,.134,'ink')
          if(i!==0||j!==1){
            const h=.112+(i*j%3)*.007
            block(x,y+.043,.031,.172,h,.024,'bone')
            pad(x,y+.064,.054,.129,.023,(i+j===2)?'berry':'brass')
          }
          block(x,y-.047,.041,.238,.076,.055,'blue')
          pad(x-.062,y-.038,.079,.067,.019,'rubber')
        }
      }
      break
    }
    case 'welding-curtain':{
      // A flexible, notched curtain. Two unfastened strips bend away
      // from the aisle and reduce the flatness of the silhouette.
      cylinder(0,2.295,0,.052,2.14,'rubber',8,right)
      for(let i=0;i<9;i++){
        const x=-.917+i*.229
        const edge=Math.abs(i-4)<1.1
        const low=edge?(i===4?.391:.127):.044*(i%3)
        const sway=i===4?-.145:i===5?.056:0
        const at=(u,t)=>[x+u*.115+sway*t,2.121*(1-t)+low*t,.045*cos(3.8*i+.3)+.048*(1-u*u)+.02*t]
        const c=(i===0||i===8)?'wine':i%3===0?'glass':'tide'
        for(let j of [-1,0]){
          const steps=[0,.136,.183,.731,1]
          for(let k=1;k<steps.length;k++){
            const colour=k===2?'berry':j===0?c:c==='tide'?'glass':'rubber'
            quad(at(j,steps[k]),at(j+1,steps[k]),at(j+1,steps[k-1]),at(j,steps[k-1]),colour)
          }
        }
        block(x,2.183,0,.084,.174,.113,'brass',.018)
        block(x,2.075,.034,.205,.104,.147,'slate')
        pad(x,2.07,.119,.076,.031,i===4?'mint':'bone')
      }
      break
    }
    case 'oil-pan':{
      const a=rim(.008,.56,.43,.094),b=rim(.139,.723,.588,.083)
      const c=rim(.172,.733,.592,.088),d=rim(.172,.638,.493,.071),e=rim(.058,.546,.412,.067)
      fill(a,'ink',true)
      bridge(a,b,'slate');bridge(b,c,'berry');bridge(c,d,'blue');bridge(d,e,'rubber')
      fill(e,'glass')
      stroke([-.146,-.094,.07],[.024,-.069,.07],.02,'tide',up)
      stroke([-.056,.097,.07],[.137,.115,.07],.025,'blue',up)
      for(let i of signs)block(.311*i,.099,0,.078,.048,.228,'rubber',.013)
      pad(.087,.11,.29,.136,.052,'brass')
      break
    }
    case 'chain-hoist':{
      // Chain is drawn as alternating, flattened links from a simple dark
      // core. Flat pairs carry the silhouette without a fully toroidal mesh.
      const chain=(x,y,z,h,count)=>{
        vertical(x,y+h*.5,z,.021,h,'rubber',5)
        const length=h/count
        for(let j=0;j<count;j++){
          const at=offset(x,y+(j+.5)*length,z,j%2?right:undefined)
          const ring=(r,s)=>polygon(r,s,.014).map(([u,v])=>at(u,v,.012))
          bridge(ring(.082,length+.022),ring(.038,length-.018),j%2?'brass':'blue')
        }
      }
      const hook=[[-.106,.324,0],[-.106,.141,0],[-.091,.077,0],[-.013,.036,0],[.083,.063,0],[.118,.117,0],[.12,.189,0]]
      tube(hook,front,.036,7,'brass')
      vertical(-.106,.319,0,.073,.117,'wine')
      chain(-.106,.374,0,1.169,12)
      chain(.144,.627,0,.978,10)
      vertical(.144,.583,0,.066,.139,'brass')
      cylinder(0,1.787,-.039,.304,.273,'slate',12)
      cylinder(0,1.787,.102,.243,.119,'wine',12,undefined,'berry')
      disc(0,1.787,.174,.141,'rubber',12)
      disc(0,1.787,.185,.072,'brass',6)
      block(0,2.069,-.029,.184,.153,.242,'rubber',.04)
      tube([[-.083,2.107,-.035],[-.083,2.314,-.035],[-.043,2.36,-.035],[.041,2.36,-.035],
        [.085,2.31,-.035],[.085,2.107,-.035]],front,.038,6,'brass')
      break
    }
    case 'hand-truck':{
      // Bent tube side rails, two solid wheels and an open back frame.
      const side=[1,0,0]
      for(let s of signs){
        const x=.181*s
        tube([[x,.091,-.025],[x,.984,-.117],[x,1.187,-.131],[x,1.233,-.17],[x,1.233,-.277]],
          side,.029,7,'berry')
        cylinder(x,1.233,-.227,.041,.149,'rubber',8)
        cylinder(.222*s,.124,-.12,.124,.1,'rubber',12,right)
        disc(.282*s,.124,-.12,.073,'brass',10,s>0?right:left)
        disc(.293*s,.124,-.12,.038,'ink',8,s>0?right:left)
        block(x,.126,-.071,.063,.085,.205,'slate')
      }
      cylinder(0,.124,-.12,.038,.492,'ink',7,right)
      for(let j=0;j<4;j++){
        const y=.31+.218*j
        block(0,y,-.014-y*.098,.383,.07,.062,'slate')
      }
      tie(0,.052,.127,.52,.058,.34,'blue')
      pad(0,.093,.172,.208,.047,'bone',0,up)
      break
    }
    case 'pressure-gauge':{
      vertical(0,.152,0,.088,.304,'tide',10)
      vertical(0,.06,0,.147,.12,'rubber',8)
      vertical(0,.185,0,.101,.061,'berry',8)
      cylinder(0,.536,-.068,.304,.201,'slate',16)
      dial(0,.536,.071,.281)
      pad(0,.415,.179,.136,.043,'mint')
      break
    }
    case 'floodlight':{
      // A single double-head mobile flood stand. The two lamps share
      // support steel but use different pigments for the live and dead side.
      for(let i=0;i<3;i++){
        const a=i*tau/3,x=.487*sin(a),z=.487*cos(a)-.093
        const side=[cos(a),0,-sin(a)]
        tube([[x,.049,z],[x*.236,.506,(z+.093)*.236-.093],[0,.549,-.093]],side,.031,6,'blue')
        vertical(x,.041,z,.053,.082,'rubber',6)
      }
      vertical(0,.97,-.093,.044,1.099,'slate',8)
      vertical(0,.663,-.093,.064,.267,'brass',8)
      vertical(0,.773,-.093,.066,.064,'berry',8)
      block(0,1.419,-.093,.878,.078,.104,'slate')
      for(let s of signs){
        const x=.268*s
        block(x,1.491,-.067,.173,.169,.168,'rubber',.023)
        block(x,1.691,-.068,.504,.383,.298,'brass',.061)
        pad(x,1.691,.095,.452,.339,'rubber',.048)
        pad(x,1.691,.109,.392,.286,s===1?'mint':'slate',.049)
        for(let j=-1;j<=1;j++)pad(x+j*.104,1.691,.12,.018,.254,'rubber')
        pad(x,1.534,.132,.225,.022,'berry')
      }
      break
    }
    case 'gas-canister':
    case 'gas-bottle':{
      // One enamel silhouette per bottle. Different bands and caps keep the
      // workshop cylinders distinct from the little camping tin at a glance.
      const tall=name==='gas-bottle',r=tall?.168:.18
      const stopper=tall?1.334:.329
      const layers=tall?
        [[0,.174],[.067,.177],[.084,.168],[.962,r],[1.061,r],[1.175,r],[1.25,.146],[1.301,.092],[stopper,.067]]:
        [[0,.151],[.039,.183],[.068,.18],[.128,r],[.231,r],[.261,r],[.299,.143],[.321,.088],[stopper,.073]]
      const c=tall?'blue':'wine'
      const bands=tall?['rubber','slate',c,'berry',c,c,'brass','bone']:['rubber','wine','berry','bone','berry','wine','wine','brass']
      let prev
      layers.forEach(([h,d],i)=>{
        const loop=ellipse(2*d,2*d,12).map(([x,z])=>[x,h,-z])
        if(prev)bridge(prev,loop,bands[i-1])
        else fill(loop,'ink',true)
        prev=loop
      })
      fill(prev,'brass')
      if(tall){
        vertical(0,1.362,0,.097,.065,'rubber',10)
        cylinder(0,1.459,0,.089,.138,'slate',10,up,'brass',.065)
        pad(0,.791,.181,.144,.233,'bone',.024)
        pad(0,.854,.194,.087,.026,'slate')
        stroke([-.033,.772,.195],[.03,.715,.195],.026,'wine')
        pad(0,1.012,.18,.109,.042,'ink')
      }else{
        vertical(0,.345,0,.073,.042,'rubber')
        vertical(0,.394,0,.06,.075,'slate')
        vertical(0,.42,0,.065,.027,'brass')
        for(let i=-1;i<=1;i++)pad(i*.04,.179,.193,.022,.054,'wine')
      }
      break
    }
    case 'welder':{
      // A wheeled cabinet with one thick looping lead and a carry bar.
      for(const s of signs){
        for(const j of signs){
          cylinder(s*.306,.091,j*.2,.091,.082,'rubber',10,right)
          disc(s*.358,.091,j*.2,.046,'brass',8,s>0?right:left)
        }
      }
      tie(0,.184,-.009,.724,.091,.622,'rubber')
      block(0,.453,-.031,.693,.507,.546,'wine',.054)
      block(0,.677,-.031,.708,.135,.559,'berry',.037)
      block(0,.462,.24,.573,.399,.068,'slate',.054)
      for(let j=0;j<4;j++)
        pad(-.119,.361+.059*j,.287,.231,.03,'ink')
      cylinder(.132,.514,.291,.096,.048,'ink',12,undefined,'brass')
      stroke([.113,.474,.327],[.168,.56,.327],.03,'berry')
      pad(.139,.377,.288,.148,.044,'mint')
      tube([[-.195,.731,-.096],[-.195,.821,-.096],[-.163,.85,-.096],[.163,.85,-.096],[.195,.821,-.096],[.195,.731,-.096]],
        front,.032,6,'rubber')
      tube([[-.204,.327,.238],[-.204,.261,.312],[-.178,.108,.345],[.046,.043,.357],[.237,.075,.35],[.371,.221,.292],[.391,.434,.183],[.387,.57,.038],[.331,.565,-.075]],
        front,.029,7,'ink')
      pad(.361,.667,-.033,.393,.067,'bone',0,right)
      break
    }
    case 'welding-mask':{
      // The tapered cheeks curve back around a hollow dark interior.
      const shell=(height,w,d,delta)=>{
        const outline=[[-1,-.92],[-1,.37],[-.625,.93],[-.356,1],[.356,1],[.625,.93],[1,.37],[1,-.92]]
        return outline.map(([x,z])=>[x*w,height,d*z+delta])
      }
      const strip=(a,b,c)=>{
        for(let i=0;i<7;i++)quad(a[i],a[i+1],b[i+1],b[i],c)
      }
      const layers=[[0,.092,.111,-.013],[.045,.124,.122,-.016],[.196,.151,.148,-.014],
                    [.313,.157,.15,-.012],[.359,.132,.113,-.019],[.381,.074,.072,-.03]]
      let prev
      for(let j=0;j<layers.length;j++){
        const shape=shell(...layers[j])
        if(prev)strip(prev,shape,['ink','brass','slate','blue','slate','rubber'][j])
        prev=shape
      }
      fill(prev,'rubber')
      block(0,.245,.124,.24,.142,.057,'rubber',.023)
      pad(0,.245,.164,.186,.093,'glass',.019)
      stroke([-.076,.257,.176],[-.052,.274,.176],.017,'mint')
      for(let s of signs)cylinder(.148*s,.265,-.024,.042,.045,'rubber',8,s>0?right:left,'berry')
      for(let i=0;i<2;i++)pad(0,.082+i*.039,.124+i*.006,.118,.019,'ink')
      tube([[-.122,.277,-.039],[-.102,.277,-.141],[0,.277,-.159],[.102,.277,-.141],[.122,.277,-.039]],
        [0,1,0],.019,6,'rubber')
      break
    }
    case 'water-pump':{
      tie(0,.067,0,1.412,.134,.637,'rubber')
      for(let i of signs){
        block(i*.404,.184,-.04,.238,.193,.472,'brass',.045)
        pad(i*.473,.074,.335,.198,.063,'berry')
      }
      // Motor on the left. Raised ribs and a painted junction cover.
      cylinder(-.296,.435,-.036,.242,.683,'tide',12,right)
      for(let j=-1;j<=1;j++)
        cylinder(-.341+.163*j,.435,-.036,.266,.046,'slate',12,right)
      cylinder(-.626,.435,-.036,.213,.137,'slate',12,left,'brass',.18)
      block(-.327,.708,-.041,.328,.141,.34,'slate',.044)
      pad(-.332,.713,.141,.187,.036,'mint')
      // Broad casting and a side-facing blank flange.
      cylinder(.338,.439,-.036,.304,.425,'blue',16)
      cylinder(.338,.439,.177,.277,.075,'slate',14,undefined,'tide')
      cylinder(.338,.439,.267,.129,.208,'slate',12)
      cylinder(.338,.439,.369,.19,.056,'brass',12,undefined,'bone')
      disc(.338,.439,.409,.098,'ink',12)
      cylinder(.067,.439,-.036,.133,.311,'brass',10,right)
      vertical(.418,.742,-.069,.113,.276,'tide',10)
      vertical(.418,.877,-.069,.162,.073,'brass',12)
      disc(.418,.925,-.069,.088,'ink',12,up)
      break
    }
    default:throw Error('Unknown plant mesh '+name)
  }
}
module.exports={limits,build}
