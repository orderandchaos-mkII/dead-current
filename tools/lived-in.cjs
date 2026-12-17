// Household, service and break-room fittings. Metres, +Y up, +Z forward.
'use strict'
const limits={
  cupboard:430,chair:480,sofa:580,till:610,bottle:185,'soda-can':175,
  desk:410,locker:510,payphone:800,radio:630,'vending-machine':850,'bottle-crate':1050
}
function build(name,kit){
  const {tri,quad,fill,bridge,extrude,block,cylinder,pad,disc,stroke,tube,
         orient,right,up,offset,ellipse,polygon,tau}=kit
  const pair=[-1,1]
  function handle(x,y,z,w,c='bone'){
    for(const s of pair)block(x+s*w*.36,y,z,.031,.033,.05,'rubber')
    block(x,y,z+.024,w,.044,.032,c,.009)
  }
  // Small vessels share one section at each colour break. Only two caps
  // are necessary, even across the shoulders and rings on the glass.
  function spin(x,y,z,n,profile){
    let prev
    for(const [v,r,c] of profile){
      const p=ellipse(r*2,r*2,n).map(([a,b])=>[x+a,y+v,z-b])
      if(prev)bridge(prev,p,c)
      else fill(p,c,true)
      prev=p
    }
    fill(prev,profile[profile.length-1][2])
  }
  function bottle(x,y,z,side=false,inside=false){
    const label=side?'tide':'berry',c=side?'blue':'glass'
    const body=inside?[[0,.041,c],[.173,.041,c]]:[
      [0,.035,'ink'],[.013,.042,c],[.062,.042,c],[.142,.042,'bone'],[.185,.042,c]]
    spin(x,y,z,inside?7:10,[...body,[.226,.019,c],[.284,.016,c],[.292,.021,'bone'],[.31,.021,label]])
    if(!inside){
      const at=(u,v,d)=>[x+Math.sin(u/.045)*(.045+d),y+v,z+Math.cos(u/.045)*(.045+d)]
      for(let i=-2;i<2;i++){
        const p=j=>at(j*.025,.092+j*.011,0)
        const q=j=>at(j*.025,.119+j*.011,0)
        quad(p(i),p(i+1),q(i+1),q(i),label)
      }
    }
  }
  switch(name){
    case 'cupboard': {
      // Laminate wall unit with a chipped upper lip and two smoked panels.
      block(0,.051,-.017,1.14,.102,.449,'rubber',.017)
      block(0,.752,-.019,1.234,1.343,.482,'brass',.028)
      block(0,1.433,-.01,1.29,.094,.53,'bone',.019)
      block(0,.769,.204,1.16,1.22,.07,'ink')
      for(const s of pair){
        const x=s*.289
        block(x,.457,.235,.559,.579,.036,'tide',.021)
        pad(x,.446,.262,.472,.49,'slate',.025)
        block(x,1.06,.228,.558,.58,.042,'bone',.014)
        pad(x,1.07,.255,.47,.449,'glass',.019)
        pad(x,1.07,.263,.47,.032,'rubber')
        stroke([x-.151,1.117,.266],[x-.049,1.266,.266],.042,'tide')
        block(s*.059,.634,.264,.041,.137,.036,'brass',.01)
      }
      pad(.4,1.433,.262,.22,.067,'berry')
      break
    }
    case 'chair': {
      // Stackable tubular chrome legs and a curved vinyl seat back.
      for(const s of pair){
        const a=s*.201
        tube([[a,0,.226],[a,.352,.188],[a,.391,.14],[a,.391,-.15],
          [a,.364,-.181],[a,0,-.231]],[1,0,0],.023,6,'brass')
        tube([[a,.35,-.181],[a,.452,-.177],[a,.78,-.223]],[1,0,0],.021,6,'rubber')
        for(const t of pair)cylinder(a,.027,t*.227,.029,.054,'rubber',6,up)
      }
      block(0,.437,.018,.51,.482,.094,'wine',.063,up,'berry')
      block(0,.744,-.216,.489,.252,.102,'wine',.053,orient,'berry')
      pad(0,.74,-.159,.412,.029,'wine')
      for(const s of pair)disc(s*.177,.795,-.158,.014,'brass',6)
      break
    }
    case 'sofa': {
      // Three broad cushions, seam shadows and a field repair on the arm.
      for(const s of pair)for(const t of pair)
        block(s*.837,.06,t*.332,.116,.12,.108,'rubber',.016)
      block(0,.216,0,2.023,.246,.858,'glass',.051)
      block(0,.577,-.318,1.935,.65,.245,'glass',.071)
      for(const s of pair){
        block(.901*s,.441,0,.278,.525,.899,'slate',.063,orient,'tide')
        block(.901*s,.68,-.002,.261,.863,.122,'tide',.038,up)
      }
      for(let i=-1;i<=1;i++){
        const x=.51*i
        block(x,.397,.113,.493,.178,.663,'tide',.035)
        const tilt=(u,v,d)=>[u,v*.977+d*.212,d*.977-v*.212]
        block(x,.663,-.175,.497,.459,.234,i?'tide':'blue',.059,tilt)
        pad(x,.377,.451,.446,.016,'glass')
        disc(x,.674,-.049,.023,'glass',8,tilt)
      }
      stroke([.816,.741,.457],[.905,.529,.457],.081,'bone')
      stroke([.883,.705,.46],[.924,.611,.46],.023,'berry')
      break
    }
    case 'till': {
      // Mechanical drawer, sloped keybed, curled receipt and customer display.
      block(0,.028,0,.486,.056,.458,'rubber',.018)
      block(0,.095,0,.52,.113,.5,'slate',.025)
      pad(0,.097,.256,.454,.075,'ink',.012)
      pad(0,.097,.262,.43,.052,'brass')
      disc(.165,.097,.268,.019,'rubber',8)
      block(0,.244,-.126,.47,.206,.228,'bone',.035)
      const side=s=>[[.181,.231],[.288,-.035],[.145,-.035],[.145,.231]].reverse().map(([y,z])=>[s*.235,y,z])
      extrude(side(-1),side(1),'bone')
      const f=(u,v,d)=>[u,.192+v*.391+d,.226-v]
      pad(0,0,0,.414,.222,'ink',.014,(u,v,d)=>f(u,v+.119,d))
      for(let j=0;j<4;j++)for(let i=-3;i<=3;i++){
        const c=i===3?'berry':i===-3?'blue':j===0&&i<0?'tide':'bone'
        pad(0,0,0,.047,.038,c,0,(u,v,d)=>f(u+i*.055,v+.044+j*.051,d+.009))
      }
      pad(-.121,.353,-.104,.16,.037,'ink',.005,up)
      quad([-.187,.351,-.099],[-.055,.351,-.099],[-.055,.424,-.076],[-.187,.424,-.076],'bone')
      quad([-.187,.424,-.076],[-.055,.424,-.076],[-.055,.431,-.047],[-.187,.431,-.047],'bone')
      for(let i=0;i<3;i++)pad(-.124,.368+i*.017,-.087+i*.006,.084,.006,'rubber')
      block(.11,.357,-.166,.069,.121,.07,'rubber')
      block(.11,.429,-.17,.278,.104,.101,'slate',.015)
      pad(.11,.429,-.114,.245,.078,'ink',.012)
      // Segments survive a distant silhouette better than a type texture.
      const segments=[[0,2,1,0],[1,2,1,1],[1,1,1,0],[0,0,1,0],[0,0,0,1],[0,1,0,2],[0,1,1,1]]
      for(const [i,mask] of ['012345','01643','056234','012345'].entries()){
        const point=(x,y)=>[.056+i*.04+.024*x+(i>=2?.015:0),.405+.024*y,-.106]
        for(const k of mask){const [a,b,c,d]=segments[k];stroke(point(a,b),point(c,d),.007,'phosphor')}
      }
      pad(.129,.406,-.105,.008,.008,'mint')
      for(const s of pair)pad(s*.241,.227,-.124,.113,.049,'berry',0,right)
      break
    }
    case 'bottle':bottle(0,0,0);break
    case 'soda-can': {
      spin(0,0,0,10,[[0,.032,'brass'],[.012,.037,'bone'],[.11,.037,'berry'],
        [.119,.031,'wine'],[.125,.032,'bone'],[.132,.032,'brass']])
      disc(0,.137,.011,.013,'ink',8,up)
      pad(0,.14,-.004,.014,.027,'bone',.004,up)
      const p=(u,y,r=.041)=>[r*Math.sin(u),y,r*Math.cos(u)]
      for(let j=-2;j<=1;j++){
        const a=.59*j,b=a+.59
        quad(p(a,.044+a*.018),p(b,.044+b*.018),p(b,.078+b*.018),p(a,.078+a*.018),'bone')
      }
      tri(p(.075,.053,.046),p(.194,.07,.046),p(-.185,.064,.046),'wine')
      break
    }
    case 'desk': {
      block(0,.738,0,1.61,.084,.75,'bone',.021)
      block(0,.675,-.014,1.503,.053,.637,'rubber')
      block(0,.478,-.296,1.377,.414,.06,'slate')
      for(const side of pair){
        block(side*.63,.348,0,.083,.69,.549,'tide',.022)
        block(side*.63,.034,0,.217,.068,.613,'rubber',.022)
      }
      block(-.494,.419,.016,.455,.524,.596,'rubber',.019)
      for(const h of [.304,.55]){
        block(-.494,h,.318,.429,.232,.022,'blue',.013)
        handle(-.494,h+.033,.338,.159)
      }
      pad(.559,.733,.381,.246,.049,'berry')
      break
    }
    case 'locker': {
      block(0,.057,0,.666,.114,.475,'rubber',.018)
      block(0,1,-.022,.764,1.85,.536,'slate',.028)
      pad(0,1,.253,.711,1.753,'ink',.023)
      for(const s of pair){
        const x=s*.176
        block(x,1,.258,.328,1.713,.037,s>0?'tide':'blue',.014)
        for(const h of [.297,1.556])for(let i=0;i<3;i++)pad(x,h+i*.052,.282,.21,.024,'rubber',.007)
        pad(x,1.768,.281,.13,.063,'bone',.009)
        pad(x,1.767,.288,.068,.023,s>0?'berry':'slate')
        pad(x+.104,1,.281,.075,.134,'ink')
        block(x+.098,.998,.292,.032,.091,.016,'brass')
      }
      pad(.389,1.32,-.022,.484,.1,'berry',0,right)
      break
    }
    case 'payphone': {
      block(0,.484,-.054,.516,.752,.243,'slate',.054)
      block(0,.701,-.013,.502,.174,.235,'tide',.031)
      pad(.064,.707,.112,.282,.089,'ink',.017)
      pad(.064,.707,.119,.223,.045,'mint')
      pad(.084,.463,.074,.224,.291,'rubber',.019)
      for(let j=0;j<4;j++)for(let i=-1;i<=1;i++)
        pad(.084+i*.057,.544-j*.055,.085,.041,.034,i===1&&j===3?'berry':'bone')
      block(.084,.218,.073,.201,.107,.069,'brass',.013)
      pad(.084,.222,.114,.151,.041,'ink')
      kit.receiver(()=>{
        const z=.114
        tube([[-.149,.257,z],[-.167,.386,.139],[-.167,.593,.139],[-.149,.719,z]],[1,0,0],.039,7,'berry')
        for(const h of [.262,.703])block(-.149,h,.115,.124,.144,.114,'wine',.034,orient,'berry')
        tube([[-.149,.223,.113],[-.171,.101,.076],[-.15,.031,.063],[-.081,.014,.036],
          [.034,.029,-.013],[.056,.119,-.036]],[0,0,1],.014,5,'rubber')
      })
      break
    }
    case 'radio': {
      block(0,.121,-.01,.42,.242,.14,'tide',.033)
      pad(0,.121,.067,.377,.193,'bone',.019)
      disc(-.082,.121,.073,.084,'rubber',12)
      for(let i=-2;i<=2;i++) pad(-.082,.121+i*.027,.081,.147-.019*Math.abs(i),.012,'slate')
      pad(.094,.165,.073,.134,.053,'ink')
      pad(.094,.165,.08,.118,.025,'mint')
      pad(.072,.165,.087,.01,.042,'wine')
      for(let s of pair)cylinder(.096+s*.037,.083,.082,.028,.027,'ink',8,orient,s<0?'berry':'slate')
      tube([[-.148,.235,-.013],[-.14,.282,-.013],[-.115,.293,-.013],[.115,.293,-.013],
        [.14,.282,-.013],[.148,.235,-.013]],[0,0,1],.013,6,'rubber')
      break
    }
    case 'vending-machine': {
      block(0,.071,0,.911,.142,.71,'rubber',.023)
      block(0,.989,-.024,.99,1.802,.752,'wine',.055)
      block(0,.969,.346,.969,1.541,.047,'bone',.045)
      pad(-.092,1.184,.376,.646,.876,'rubber',.02)
      for(let j=0;j<3;j++){
        const y=.823+j*.278
        for(let i=0;i<4;i++){
          const x=-.312+i*.147
          pad(x,y+.062,.383,.107,.177,(j+i)%3===0?'tide':'berry',.017)
          pad(x,y+.066,.391,.099,.05,'bone')
          pad(x,y-.059,.387,.086,.027,'mint',.008)
        }
      }
      block(.341,1.16,.374,.16,.706,.055,'slate',.022)
      pad(.341,1.354,.408,.1,.073,'ink')
      pad(.341,1.355,.414,.063,.036,'mint')
      pad(.341,1.078,.409,.097,.041,'rubber')
      block(.341,.925,.41,.089,.047,.024,'berry')
      pad(-.092,.478,.378,.627,.23,'ink',.031)
      pad(-.092,.517,.387,.561,.107,'rubber',.015)
      pad(0,1.81,.357,.692,.062,'mint')
      const side=(u,v,d)=>[.503+d,v,-.024-u]
      disc(0,0,0,.247,'bone',14,(u,v,d)=>side(u,.98+v,d))
      stroke([-.22,.743,.008],[.23,1.267,.008],.124,'berry',side)
      break
    }
    case 'bottle-crate': {
      for(const s of pair){
        block(s*.238,.107,0,.023,.197,.331,'berry')
        block(0,.079,s*.162,.51,.151,.026,'wine',.012)
        block(0,.207,s*.162,.51,.037,.027,'berry',.009)
        for(const t of pair)block(t*.169,.174,s*.162,.152,.052,.023,'wine')
      }
      block(0,.018,0,.473,.036,.306,'rubber')
      for(const x of [-.15,0,.15])for(const s of pair)bottle(x,.028,s*.077,s<0,true)
      pad(-.122,.078,.18,.121,.067,'bone')
      break
    }
    default:throw Error('No workshop prop '+name)
  }
}
module.exports={limits,build}
