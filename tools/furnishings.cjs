// Loot furniture. Metres, Y up, +Z is the front. Each surface points at the
// centre of a clear deck. Keep these numbers shared with the mesh recipes.
'use strict'
const surfaces={
  workbench:[[0,.92,.06]],
  'park-bench':[[0,.456,.063]],
  'changing-bench':[[0,.46,.064]],
  'office-chair':[[0,.48,.04]],
  'canteen-chair':[[0,.46,.04]],
  'folding-chair':[[0,.45,.04]],
  'shop-shelves':[[0,.74,.025],[0,1.25,.025],[0,.23,.025]],
  'warehouse-rack':[[0,.95,0],[0,1.67,0],[0,.23,0]],
  'wall-shelf':[[0,.445,0]],
  'locker-bank':[[0,1.92,0]],
  'open-locker':[[0,.75,.02],[0,1.32,.02],[0,.16,.02]],
  'medical-cart':[[0,.91,0],[0,.27,0]]
}
// Conservative free size [width, height, depth] of a centred object that
// fits on any listed tier. Zero height means there is no overhead obstruction.
const clearance={
  workbench:[1.81,.646,.47],'park-bench':[1.58,0,.29],'changing-bench':[1.76,.84,.398],
  'office-chair':[.41,0,.342],'canteen-chair':[.401,0,.36],'folding-chair':[.383,0,.358],
  'shop-shelves':[1.28,.4,.414],'warehouse-rack':[2.14,.398,.751],'wall-shelf':[1.19,0,.39],
  'locker-bank':[1.37,0,.551],'open-locker':[.586,.467,.49],'medical-cart':[.746,.451,.436]
}
const limits={
  workbench:760,'park-bench':560,'changing-bench':550,'office-chair':690,
  'canteen-chair':410,'folding-chair':395,'shop-shelves':650,'warehouse-rack':650,
  'wall-shelf':180,'locker-bank':570,'open-locker':490,'medical-cart':710
}
function build(name,kit){
  const {block,extrude,disc,pad,cylinder,stroke,tube,orient,right,up,tau}=kit
  const pair=[-1,1],tiers=surfaces[name],top=tiers[0][1]
  const deck=(y,w,d,h,c,k=0,z=0,paint=c)=>block(0,y-h*.5,z,w,d,h,c,k,up,paint)
  function rail(a,b,r,c,n=4){
    const horizontal=Math.abs(a[0]-b[0])>Math.abs(a[1]-b[1])
    tube([a,b],horizontal?[0,1,0]:[1,0,0],r,n,c)
  }
  function wheel(x,z,r){
    cylinder(x,r,z,r,.041,'rubber',8,right)
    for(const s of pair)disc(x+s*.027,r,z,r*.48,'blue',7,right)
  }
  switch(name){
    case 'workbench':{
      // The angled hood throws a narrow line of green light onto a
      // perforated tool board. Leave the entire main slab accessible.
      deck(top,2.2,.86,.103,'brass',.043,0,'bone')
      block(0,.173,-.324,1.922,.113,.066,'slate')
      for(const s of pair){
        const x=s*.955
        block(x,.856,-.365,.096,1.654,.082,'slate')
        block(x,.437,.328,.096,.834,.084,'slate')
        block(x,.141,0,.088,.116,.765,'rubber')
        for(const t of pair)
          block(x,.036,t*.344,.144,.072,.132,'ink',.013)
      }
      block(-.596,.512,-.002,.576,.625,.681,'rubber',.02)
      for(const h of [.312,.514,.716]){
        block(-.596,h,.352,.553,.177,.051,'wine',.019,orient,'berry')
        block(-.596,h+.027,.39,.357,.034,.043,'ink')
      }
      block(0,1.275,-.367,1.93,.721,.069,'tide',.024)
      for(let j=0;j<4;j++)for(let i=-6;i<=6;i++)
        pad(i*.13,1.058+j*.149,-.319,.04,.038,'glass')
      for(let i=0;i<3;i++){
        const x=-.72+i*.119
        block(x,1.34+i*.036,-.286,.025,.299,.028,'bone')
        block(x,1.206+i*.036,-.263,.066,.178,.061,'rubber',.015)
      }
      block(.462,1.229,-.276,.473,.251,.128,'blue',.022)
      pad(.492,1.237,-.195,.264,.118,'ink',.018)
      for(const s of pair)disc(.492+s*.068,1.237,-.187,.042,'brass',7)
      block(0,1.686,-.198,2.082,.119,.456,'rubber',.02,orient,'slate')
      block(0,1.615,-.083,1.685,.042,.105,'mint')
      pad(-.632,.868,.438,.44,.039,'wine')
      break
    }
    case 'park-bench':{
      // Three split slats, cast arches and curved arm rests.
      for(const s of pair){
        const x=s*.847
        for(const t of pair)block(x,.04,t*.237,.169,.08,.18,'rubber',.018)
        tube([[x,.041,-.22],[x,.373,-.149],[x,.38,.215],[x,.034,.25]],
          [1,0,0],.067,6,'slate')
        tube([[x,.312,-.146],[x,.628,-.213],[x,.926,-.283]],
          [1,0,0],.042,5,'tide')
        tube([[x,.643,-.213],[x,.652,.159],[x,.605,.22],[x,.354,.219]],
          [1,0,0],.035,6,'rubber')
        disc(x+s*.054,.544,-.195,.048,'brass',8,right)
      }
      for(let i=-1;i<=1;i++)
        deck(top,1.98,.159,.058,i?'brass':'rubber',.013,.063+i*.169,i?'brass':'bone')
      const lean=(u,v,d)=>[u,.977*v+.214*d,.977*d-.214*v]
      for(let i=-1;i<=1;i++)
        block(0,.727+i*.159,-.18-i*.035,1.96,.142,.06,i===1?'tide':'brass',.019,lean)
      pad(.429,.735,-.139,.259,.072,'bone',.009,lean)
      break
    }
    case 'changing-bench':{
      // Changing-room bench with a free-standing hat rail and numbered pegs.
      for(const s of pair){
        const x=s*.789
        block(x,.042,0,.133,.084,.596,'rubber',.018)
        block(x,.856,-.205,.079,1.661,.077,'tide')
        block(x,.206,.195,.066,.363,.073,'tide')
        block(x,.362,.024,.044,.088,.519,'slate')
      }
      block(0,1.552,-.199,2.001,.233,.064,'tide',.026)
      deck(1.764,2.06,.341,.067,'brass',.014,-.121,'bone')
      for(let j=-2;j<=2;j++){
        const x=j*.384
        pad(x,1.606,-.159,.143,.054,'bone')
        for(let k=0;k<j+3;k++)pad(x-.048+.021*k,1.605,-.152,.01,.036,'rubber')
        tube([[x,1.53,-.165],[x,1.438,-.097],[x,1.438,-.04],[x,1.494,-.021]],
          [1,0,0],.018,4,'brass')
      }
      for(let i=-1;i<=1;i++)
        deck(top,2.051,.143,.062,i?'brass':'blue',.016,.064+i*.153,i?'brass':'tide')
      break
    }
    case 'office-chair':{
      for(let i=0;i<5;i++){
        const a=i*tau/5,x=.299*Math.sin(a),z=.299*Math.cos(a)
        wheel(x,z,.039)
        rail([0,.141,0],[x,.073,z],.031,'slate')
      }
      cylinder(0,.172,0,.054,.18,'rubber',8,up)
      cylinder(0,.321,0,.034,.188,'brass',8,up)
      deck(top,.549,.489,.119,'tide',.087,.04,'blue')
      block(0,.665,-.233,.193,.58,.074,'ink',.014)
      block(0,.851,-.221,.54,.479,.156,'tide',.109,orient,'blue')
      pad(0,.857,-.135,.431,.039,'tide')
      for(const s of pair){
        block(s*.265,.537,.012,.043,.297,.079,'slate')
        block(s*.27,.671,.025,.078,.047,.341,'rubber',.018)
      }
      rail([.073,.36,.016],[.27,.322,.016],.016,'brass')
      block(.286,.321,.016,.07,.043,.084,'berry',.012)
      break
    }
    case 'canteen-chair':{
      // Moulded plastic stacker with a broad grip cut through the back.
      for(const s of pair)for(const t of pair){
        rail([s*.176,.421,t*.137],[s*.226,.018,t*.212],.022,'blue',5)
        cylinder(s*.226,.021,t*.212,.028,.042,'rubber',5,up)
      }
      deck(top,.498,.442,.073,'brass',.079,.04,'bone')
      block(0,.566,-.194,.479,.305,.068,'bone',.049)
      for(const s of pair)block(s*.181,.737,-.207,.117,.19,.062,'bone',.024)
      block(0,.817,-.21,.471,.086,.071,'bone',.024)
      pad(0,.565,-.154,.362,.08,'brass',.03)
      break
    }
    case 'folding-chair':{
      // Flat folded-steel seat, two crossed frames and bright hinge caps.
      for(const s of pair){
        const x=s*.21
        rail([x,.03,-.206],[x,.422,.213],.025,'blue',5)
        tube([[x+s*.041,.03,.214],[x+s*.041,.42,-.132],[x+s*.041,.808,-.217]],
          [1,0,0],.025,5,'slate')
        cylinder(x+s*.024,.249,.03,.042,.095,'rubber',8,right,'brass')
      }
      for(const s of pair)block(0,.032,s*.213,.532,.064,.074,'rubber',.013)
      deck(top,.453,.413,.049,'wine',.033,.04,'berry')
      block(0,.731,-.194,.535,.204,.059,'wine',.036,orient,'berry')
      for(let j=-1;j<=1;j++)pad(j*.092,.726,-.157,.026,.088,'wine')
      break
    }
    case 'shop-shelves':{
      // Lightweight gondola, two-tone fascia and shelf-edge price strips.
      block(0,.079,0,1.433,.158,.543,'rubber',.026)
      block(0,.892,-.226,1.396,1.662,.073,'slate')
      for(const s of pair)
        block(s*.696,.923,-.19,.054,1.686,.122,'bone',.014)
      for(const [,y,z] of tiers){
        deck(y,1.44,.472,.055,'brass',.023,z,'bone')
        block(0,y-.037,.268,1.436,.066,.036,'tide')
        for(let i=-2;i<=2;i++){
          pad(i*.251,y-.038,.293,.173,.042,i===1?'berry':'bone')
          pad(i*.251+.035,y-.038,.301,.056,.021,'rubber')
        }
      }
      block(0,1.743,-.079,1.482,.141,.376,'wine',.034)
      for(let i=-3;i<=3;i++)
        stroke([i*.191-.047,1.689,.115],[i*.191+.041,1.795,.115],.068,'bone')
      break
    }
    case 'warehouse-rack':{
      // The crossed braces live on the back and sides, clear of every deck.
      for(const s of pair){
        for(const t of pair){
          const x=s*1.152,z=t*.408
          block(x,.049,z,.139,.098,.131,'rubber')
          block(x,1.117,z,.087,2.146,.085,'slate')
          if(t===1)for(let j=0;j<8;j++)
            pad(x,.358+j*.222,.459,.029,.071,'ink')
        }
        for(let j=0;j<3;j++){
          const z=j%2?.403:-.403
          rail([s*1.158,.188+j*.648,z],[s*1.158,.836+j*.648,-z],.029,'blue')
        }
        rail([-1.137,1.106-s*.931,-.413],[1.137,1.106+s*.931,-.413],.025,'slate')
      }
      for(const [,y] of tiers){
        // Flush rail and deck. A recessed lip revealed an 8.5 mm dark
        // strip that broke into dashes as the player moved past a rack.
        deck(y,2.253,.768,.061,'slate',0,0,'brass')
        for(const s of pair){
          block(0,y-.066,s*.416,2.311,.132,.064,'wine')
          for(const t of pair)
            block(s*1.104,y-.112,t*.414,.134,.167,.076,'berry')
        }
        pad(-.715,y-.074,.453,.376,.073,'bone')
        for(let j=0;j<5;j++)pad(-.839+j*.034,y-.074,.462,.017,.05,'rubber')
      }
      block(0,2.13,-.407,2.297,.101,.069,'tide')
      break
    }
    case 'wall-shelf':{
      // Triangular pressed-steel brackets with a folded return against the wall.
      for(const s of pair){
        const x=s*.451
        const side=u=>[[u,.031,-.174],[u,.388,-.174],[u,.388,.131]]
        extrude(side(x+.023),side(x-.023),'tide')
        block(x,.204,-.185,.099,.408,.066,'slate')
        block(x,.376,-.011,.113,.046,.366,'rubber')
      }
      deck(top,1.28,.448,.061,'brass',.024,0,'bone')
      pad(.429,.413,.231,.219,.029,'berry')
      break
    }
    case 'locker-bank':{
      // Short half lockers with folded vents and surviving name plates.
      block(0,.083,0,1.442,.166,.52,'rubber')
      block(0,1.013,-.024,1.512,1.783,.541,'rubber',.029)
      deck(top,1.55,.611,.056,'slate',.019)
      for(let i=-1;i<=1;i++)for(const row of [0,1]){
        const x=i*.489,y=.571+row*.844
        const c=i===1&&row===0?'wine':i===0?'blue':'tide'
        block(x,y,.252,.469,.821,.079,c,.029)
        for(let j=-1;j<=1;j++)
          pad(x,y+.244+j*.043,.299,.256,.019,'rubber')
        pad(x-.097,y-.259,.301,.188,.076,'bone',.011)
        pad(x-.107,y-.266,.309,.088,.021,'slate')
        block(x+.151,y-.018,.314,.066,.166,.072,'ink',.012)
        pad(x+.151,y+.015,.356,.034,.039,'brass')
      }
      break
    }
    case 'open-locker':{
      // Missing door. The orphaned hinges and slotted rear wall expose
      // three usable shelves, each with a thick enamel lip.
      block(0,.074,0,.795,.148,.574,'rubber',.021)
      block(0,1.018,-.271,.758,1.782,.055,'glass')
      for(const s of pair){
        block(s*.374,.995,0,.071,1.789,.615,'tide')
        block(s*.373,1.001,.298,.062,1.804,.035,'blue')
        for(let j=0;j<12;j++)pad(s*.374,.291+j*.129,.327,.025,.035,'ink')
      }
      for(const h of [.427,1.638])
        cylinder(-.387,h,.325,.024,.171,'brass',6,up)
      for(const [,y,z] of tiers){
        deck(y,.709,.546,.048,'slate',0,z,'blue')
        block(0,y-.04,.281,.693,.067,.056,'tide')
        for(let i=-1;i<=1;i++)pad(0,y+.334+i*.051,-.236,.297,.023,'ink')
      }
      deck(1.922,.828,.638,.072,'slate',.016)
      pad(.191,1.882,.327,.267,.051,'bone')
      break
    }
    case 'medical-cart':{
      // Two enamel trays framed by steel rails. Keep the side handles
      // outside the central loot footprint for a clear silhouette.
      for(const s of pair){
        const x=s*.406
        for(const t of pair){
          const z=t*.213
          wheel(x,z,.049)
          cylinder(x,.473,z,.027,.818,'blue',6,up)
        }
        tube([[x,.87,-.217],[x,1.022,-.217],[x,1.048,-.171],[x,1.048,.171],
          [x,1.022,.217],[x,.87,.217]],[1,0,0],.018,5,'slate')
        block(x,1.045,0,.051,.05,.219,'tide',.012)
      }
      for(const [,y] of tiers){
        deck(y,.91,.55,.077,'tide',.038,0,'bone')
        block(0,y+.019,-.245,.833,.072,.036,'blue')
      }
      block(0,.825,.241,.387,.158,.095,'wine',.019,orient,'berry')
      // A small mint pulse trace identifies the clinic cart from the aisle.
      const pulse=[[-.141,.822],[-.061,.822],[-.023,.873],[.012,.776],[.064,.825],[.141,.825]]
      for(let j=1;j<pulse.length;j++)
        stroke([...pulse[j-1],.296],[...pulse[j],.296],.019,'mint')
      break
    }
    default:throw Error('Unknown furniture prop '+name)
  }
}
module.exports={limits,build,surfaces,clearance}
