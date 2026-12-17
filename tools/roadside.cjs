// Station furniture on the wet side of the kerb. Front openings face +Z.
// Opaque triangles only. Missing windowpanes are real gaps.
'use strict'
const limits={'phone-booth':1400,'parking-meter':590,'bus-shelter':1300,umbrella:640,
  newsstand:1850,'drain-grate':420,'road-lantern':560,'neon-sign':900}

function build(name,kit) {
  const {tri,block,cylinder,pad,disc,stroke,tube,orient,up,offset,tau}=kit
  const {cos,sin,PI}=Math,sides=[-1,1]
  const side=s=>(u,v,d)=>[s*d,v,-s*u],reverse=(u,v,d)=>[-u,v,-d]
  const deck=(y,w,d,h,c,k=.064,z=0)=>block(0,y,z,w,d,h,c,k,up)
  function trim(x,y,z,w,h,col,frame='ink'){
    pad(x,y,z,w,h,frame,.042)
    pad(x,y,z+.014,w-.065,h-.065,col,.026)
  }
  function tubeArc(x,y,z,r,a,b,w,n,c,f=orient){
    let points=[]
    const p=offset(x,y,z,f)
    for(let i=0;i<=n;i++){
      const u=a+(b-a)*i/n
      points.push(p(r*cos(u),r*sin(u),0))
    }
    tube(points,f(0,0,1),w,5,c)
  }
  function splitWindow(x,y,z,w,h,s) {
    const p=offset(x,y,z,side(s))
    const a=w*.5,b=h*.5
    // Only broken runs of tinted glass remain at the top and bottom.
    tri(p(-a,b,0),p(-a,b*.117,0),p(-a*.542,b,0),'glass')
    tri(p(-a*.542,b,0),p(.456*a,.62*b,0),p(a,b,0),'glass')
    tri(p(a,b,0),p(.574*a,.729*b,0),p(a,.367*b,0),'slate')
    tri(p(-a,-b,0),p(.17*a,-b,0),p(-.22*a,-b*.716,0),'glass')
    tri(p(.074*a,-b,0),p(a,-b,0),p(a,-.165*b,0),'glass')
    stroke([a,.359*b,.014],[.569*a,.724*b,.014],.027,'blue',p)
    stroke([.128*a,-b,.014],[a,-.183*b,.014],.026,'blue',p)
  }
  // An abstract eclipse and a fractured city silhouette, reused on paper
  // and in enamel. Its damaged twin survives on the other side of town.
  function print(x,y,z,w,h,c='brass',discColour='berry',f=orient){
    const at=offset(x,y,z,f)
    pad(x,y,z,w,h,c,0,f)
    const r=Math.min(w,h)*.31
    disc(...at(.083*w,.13*h,.011),r,discColour,12,f)
    for(let i=0;i<5;i++){
      const H=h*[.238,.327,.175,.452,.306][i]
      pad(...at((i-2)*w*.168,-.427*h+H*.5,.022),w*.168,H,'ink',0,f)
    }
    pad(...at(0,-.336*h,.035),w*.849,.04*h,'bone',0,f)
    stroke([-.37*w,-.218*h,.033],[-.085*w,.356*h,.033],w*.048,'rubber',at)
  }
  if(name==='phone-booth'){
    deck(.052,1.174,1.163,.104,'rubber')
    deck(.122,1.096,1.1,.043,'slate')
    block(0,1.124,-.489,1.068,2.193,.073,'tide')
    for(const s of sides) {
      for(const k of sides)
        block(s*.497,1.154,k*.493,.093,2.256,.094,'slate',.018)
      block(s*.493,.484,0,.077,.734,.94,'tide')
      block(s*.49,.841,0,.123,.089,1.046,'bone')
      block(s*.5,1.485,0,.061,1.265,.052,'slate')
      splitWindow(s*.485,1.474,0,.943,1.229,s)
      pad(s*.544,.718,0,.901,.109,'berry',0,side(s))
      pad(s*.542,.399,-.179,.267,.275,'brass',0,side(s))
    }
    deck(2.226,1.2,1.192,.292,'wine')
    deck(2.372,1.192,1.181,.056,'slate')
    trim(0,2.218,.602,.936,.232,'rubber')
    // The bent receiver pictogram is visible even while the phone is unlit.
    for(const s of sides){
      pad(s*.318,2.192,.627,.127,.081,'mint',.018)
      stroke([s*.32,2.226,.627],[s*.195,2.259,.627],.052,'mint')
    }
    pad(0,2.257,.627,.404,.055,'mint')
    pad(0,2.225,-.604,.761,.09,'berry',0,reverse)
    block(0,.976,-.291,.936,.067,.341,'rubber')
    block(.026,1.446,-.345,.544,.802,.246,'rubber',.048)
    trim(.067,1.702,-.204,.364,.151,'mint')
    pad(.085,1.496,-.202,.291,.114,'brass')
    for(let i=0;i<3;i++)for(let j=-1;j<=1;j++)
      pad(.083+.071*j,1.205+.07*i,-.195,.046,.046,i||j?'bone':'berry')
    kit.receiver(()=>{
      tube([[-.191,1.712,-.125],[-.217,1.712,-.19],[-.235,1.619,-.185],
            [-.236,1.267,-.178],[-.218,1.206,-.178],[-.179,1.18,-.121]],[1,0,0],.041,6,'ink')
      for(const y of [1.706,1.185])cylinder(-.173,y,-.121,.076,.074,'slate',8)
      tube([[-.183,1.122,-.111],[-.268,.856,-.113],[-.243,.599,-.122],
            [-.176,.559,-.122],[-.061,.604,-.119],[-.036,1.102,-.11]],[0,0,1],.015,4,'ink')
    })
    return
  }
  if(name==='parking-meter'){
    cylinder(0,.038,0,.149,.076,'rubber',8,up)
    cylinder(0,.472,0,.056,.889,'slate',8,up)
    for(const y of [.226,.733])cylinder(0,y,0,.073,.072,'wine',8,up)
    block(0,1.033,0,.269,.361,.19,'blue',.045)
    cylinder(0,1.202,0,.159,.218,'tide',12)
    disc(0,1.202,.123,.137,'ink')
    disc(0,1.202,.137,.114,'brass',10)
    tubeArc(0,1.202,.151,.092,.18,2.9,.013,6,'mint')
    stroke([-.009,1.179,.157],[.066,1.262,.157],.018,'wine')
    pad(0,1.161,.158,.197,.051,'rubber')
    pad(0,.992,.104,.194,.061,'ink')
    pad(0,.993,.115,.117,.024,'berry')
    block(0,.925,.106,.069,.061,.049,'brass',.013)
    return
  }
  if(name==='bus-shelter'){
    // The front is open along the entire kerb. A clear strip remains
    // in front of the bench. Keep the rear panel and both feet grounded.
    for(const s of sides){
      const x=1.927*s
      for(const t of sides) {
        block(x,1.214,t*.699,.083,2.428,.094,'slate')
        block(x,.088,t*.699,.179,.176,.192,'rubber')
      }
      block(x,.395,0,.072,.688,1.419,'tide')
      block(x,.744,0,.094,.092,1.438,'bone')
      splitWindow(x,1.564,0,1.304,1.696,s)
      block(x,1.567,-.142,.091,1.671,.068,'slate')
    }
    block(0,1.229,-.723,3.793,2.458,.094,'slate')
    for(let i=-1;i<=1;i++) {
      block(1.239*i,1.537,-.652,1.137,1.408,.072,'rubber')
      pad(1.239*i,1.543,-.607,1.033,1.318,i===1?'brass':'glass')
    }
    print(1.239,1.542,-.59,.956,1.239,'bone','wine')
    // A straight run of concrete and old yellow bench slats.
    for(let x of [-1.39,.732])block(x,.25,-.345,.121,.473,.436,'rubber')
    for(let i=0;i<2;i++)block(-.33,.481,-.459+i*.231,2.911,.083,.21,'brass',.022)
    block(-.33,.84,-.526,2.915,.374,.113,'brass',.042)
    for(let x of [-1.39,.732])block(x,.756,-.613,.079,.668,.088,'rubber')
    deck(2.425,4.121,1.72,.177,'rubber')
    deck(2.543,4.194,1.8,.074,'slate')
    pad(0,2.415,.872,3.955,.096,'berry')
    pad(0,2.412,-.874,3.938,.104,'wine',0,reverse)
    block(-.736,2.322,.443,1.983,.082,.147,'rubber')
    block(-.736,2.281,.446,1.726,.057,.093,'mint')
    block(1.348,2.227,.644,.841,.352,.109,'wine',.037)
    pad(1.287,2.227,.707,.431,.033,'bone')
    for(let j=0;j<3;j++)disc(1.085+j*.194,2.227,.718,.048,'bone',8)
    disc(1.658,2.227,.716,.067,'mint',8)
    return
  }
  if(name==='umbrella'){
    // An inverted parasol lying on the ground. One rib has folded in and
    // one full panel has ripped away, leaving the steel skeleton visible.
    const pole=[.021,.027,-.067]
    const p=(i,f)=>{
      const a=tau*i/9+.164
      const bent=i===2||i===2.5
      return [.592*cos(a)*f,.021+f*f*(bent?.10:.285)+.078*f*sin(a-.32),.562*sin(a)*f-.067*(1-f)]
    }
    for(let j=0;j<9;j++) {
      const mid=p(j,.58),edge=p(j,1),other=p(j+1,1),next=p(j+1,.58),centre=p(j+.5,.891)
      const panel=j%3===1?'wine':j%3===0?'blue':'rubber'
      if(j!==3){
        tri(pole,next,mid,panel)
        tri(mid,next,centre,panel)
        tri(mid,centre,edge,panel)
        tri(next,other,centre,j===1?'berry':panel)
      }
      const raise=([x,y,z])=>[x,y+.016,z]
      tube([pole,raise(mid),raise(edge)],[0,1,0],.011,4,'brass')
    }
    tube([pole,[-.023,.671,-.033],[-.019,.764,-.033]],[0,0,1],.024,6,'rubber')
    tubeArc(.062,.727,-.033,.089,-.47,PI,.031,8,'bone')
    return
  }
  if(name==='newsstand'){
    deck(.093,2.451,1.658,.186,'rubber')
    deck(.587,2.343,1.529,.915,'tide')
    deck(1.056,2.556,1.747,.123,'brass')
    block(0,1.65,-.71,2.327,1.174,.094,'rubber')
    for(const s of sides){
      block(s*1.123,1.656,0,.085,1.104,1.487,'slate')
      block(s*1.101,1.642,.708,.154,1.154,.103,'bone')
      pad(s*1.174,1.566,.02,1.071,.622,'brass',0,side(s))
      for(const j of [-1,0,1])pad(s*1.184,1.52+j*.117,.02,.811,.051,'ink',0,side(s))
    }
    for(let j=0;j<4;j++) {
      const y=1.924+j*.083
      block(0,y,.679,2.066,.085,.076,j%2?'slate':'blue')
      pad(0,y-.021,.727,2.034,.019,'rubber')
    }
    block(0,1.581,-.528,2.146,.066,.307,'brass')
    for(let i=0;i<7;i++){
      const x=-.84+i*.273
      block(x,1.369,-.458,.235,.334,.161,i%3?'wine':'brass')
      pad(x,1.396,-.366,.197,.066,'bone')
    }
    for(const s of sides){
      const n=s>0?4:2
      for(let i=0;i<n;i++){
        block(s*.586,1.16+.082*i,.392,.742,.078,.57,'bone')
        pad(s*.586,1.144+.082*i,.689,.714,.022,'brass')
      }
      block(s*.564,1.191+.082*(n-1),.392,.101,.028,.59,'wine')
    }
    for(const j of [-1,0,1]){
      const x=j*.701
      print(x,.618,.788,.62,.633,j<0?'blue':j>0?'bone':'brass',j?'berry':'tide')
    }
    block(0,.287,.799,2.214,.12,.089,'rubber')
    deck(2.301,2.584,1.76,.209,'wine')
    deck(2.44,2.549,1.706,.145,'slate')
    pad(-.771,2.301,.892,.701,.091,'berry')
    pad(.194,2.301,.892,1.006,.091,'mint')
    pad(.904,2.301,.892,.351,.091,'bone')
    print(0,1.596,-.777,.86,1.042,'slate','berry',reverse)
    return
  }
  if(name==='drain-grate'){
    // Non-blocking trim. The negative space between bars remains dark.
    deck(.008,1.121,.641,.016,'ink',.061)
    for(const s of sides){
      block(s*.519,.024,0,.073,.027,.616,'slate')
      block(0,.024,s*.277,1.03,.027,.068,'slate')
    }
    for(let i=-5;i<=5;i++){
      const x=i*.086
      block(x,.022,0,.044,.026,.49,i===3?'brass':'rubber')
    }
    for(const s of sides)for(const t of sides)disc(.515*s,.043,.246*t,.028,'brass',6,up)
    return
  }
  if(name==='road-lantern'){
    cylinder(0,.064,0,.18,.128,'rubber',10,up,'brass',.155)
    cylinder(0,.153,0,.144,.086,'wine',10,up)
    cylinder(0,.297,0,.119,.216,'mint',10,up)
    for(let j=0;j<4;j++){
      const a=j*tau/4+.437
      block(.124*cos(a),.292,.124*sin(a),.022,.252,.022,'ink')
    }
    cylinder(0,.401,0,.158,.069,'slate',10,up,'rubber',.103)
    cylinder(0,.458,0,.088,.091,'rubber',10,up)
    tubeArc(0,.409,0,.166,0,PI,.017,8,'brass')
    return
  }
  if(name==='neon-sign'){
    block(0,.632,-.036,2.438,1.234,.121,'rubber',.18)
    pad(0,.63,.036,2.327,1.119,'slate',.178)
    pad(0,.63,.05,2.214,1.012,'ink',.133)
    const glass=(path,c,w=.029)=>{
      tube(path.map(([x,y])=>[x,y,.094]),[0,0,1],w,6,c)
    }
    // Broken ring and a disrupted waveform. Incomplete outer segments
    // are bare backing, so the silhouette reads even in night fog.
    tubeArc(-.536,.617,.089,.377,-.177,2.066,.032,10,'mint')
    tubeArc(-.536,.617,.089,.377,2.384,4.273,.032,8,'berry')
    tubeArc(-.536,.617,.089,.377,4.593,5.917,.036,7,'wine')
    glass([[-.914,.593],[-.704,.587],[-.584,.718],[-.48,.5],[-.385,.606],[-.03,.606],
           [.065,.714],[.223,.398],[.393,.831],[.501,.634],[.618,.631]],'mint')
    glass([[.706,.483],[.736,.559],[.929,.505]],'wine')
    glass([[-.965,1.069],[-1.103,.956],[-1.103,.74]],'berry',.022)
    glass([[.02,.253],[.402,.253]],'berry',.022)
    glass([[.512,.222],[.886,.174],[1.039,.272]],'wine',.023)
    // Two torn tabs and exposed contact caps.
    for(const x of [.618,.926])cylinder(x,.631,.087,.047,.094,'brass',6)
    tri([.582,1.132,.063],[1.023,1.051,.063],[.939,.842,.063],'rubber')
    tri([.661,1.121,.077],[.784,1.079,.077],[.933,.895,.077],'brass')
    for(const s of sides){
      block(s*.932,.06,-.027,.136,.119,.154,'slate')
      pad(s*.932,.059,.059,.056,.046,'brass')
    }
    return
  }
  throw Error('Unknown roadside asset '+name)
}
module.exports={limits,build}
