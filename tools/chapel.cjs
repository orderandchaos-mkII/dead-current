// Tide chapel. Repeated saw cuts and one painted tide mark connect the
// carved timber, hymn books and old organ without filling the shadows.
'use strict'
const limits={pew:570,altar:560,lectern:490,candles:690,hymnal:225,font:470,organ:1200}
function build(name,kit){
  const {tri,quad,fill,bridge,extrude,block,cylinder,pad,disc,stroke,tube,orient,right,up,
    offset,ellipse,polygon,tau}=kit
  const pair=[-1,1],back=(u,v,d)=>[-u,v,-d]
  function tide(f,r,c='mint'){
    const p=(u,v,w=0)=>f(u*r,v*r,w)
    disc(0,0,0,r*.24,c,8,(u,v,d)=>f(u,v+r*.53,d))
    const knots=[[-.86,.23],[-.42,-.097],[0,.073],[.42,-.097],[.86,.23]]
    for(let j=1;j<knots.length;j++)stroke(knots[j-1],knots[j],.115,c,
      (u,v)=>p(u,v))
    tri(p(-.464,-.321),p(0,-.79),p(.464,-.321),c)
  }
  function bevel(x,y,z,w,h,d,key){
    block(x,y,z,w,d,h,key,.04,up)
  }
  function section(width,depth,y){
    return polygon(width,depth,.049).map(([x,z])=>[x,y,-z])
  }
  switch(name){
    case 'pew':{
      block(0,.239,-.181,3.124,.224,.09,'rubber',.014)
      block(0,.43,.028,3.146,.088,.49,'brass',.029)
      const lean=(u,v,d)=>[u,v*.976+d*.217,d*.976-v*.217]
      block(0,.68,-.211,3.127,.608,.073,'brass',.023,lean)
      block(0,.973,-.28,3.21,.083,.104,'rubber',.021)
      pad(0,.973,-.223,3.113,.025,'brass')
      for(const s of pair){
        // Three cast profiles form each carved end board and scroll.
        const x=s*1.546
        block(x,.057,-.006,.178,.114,.608,'rubber')
        block(x,.405,-.021,.55,.693,.139,'brass',0,right)
        block(x,.805,-.221,.275,.439,.142,'brass',.079,right)
        cylinder(x,.926,-.22,.134,.166,'rubber',8,right)
        for(const t of pair){
          disc(x+.087*t,.926,-.22,.092,'bone',7,right)
          disc(x+.094*t,.926,-.22,.048,'brass',6,right)
        }
        block(x,.727,.071,.176,.098,.447,'rubber')
        // A slim pocket on the rear, filled with a single faded hymnal.
        const a=s*.812
        block(a,.582,-.305,.841,.159,.072,'rubber')
        block(a,.69,-.29,.779,.119,.068,'ink',.008)
        block(a+.138,.726,-.3,.179,.157,.066,'wine')
        pad(a+.138,.788,-.339,.153,.016,'bone',0,back)
        block(a,.674,-.341,.827,.082,.042,'brass')
        block(s*1.233,.125,.231,.064,.146,.092,'rubber')
      }
      block(0,.173,.278,2.731,.101,.166,'wine',.029)
      break
    }
    case 'altar':{
      for(const s of pair){
        const x=s*1.16
        bevel(x,.087,0,.513,.174,.812,'rubber')
        bevel(x,.502,0,.388,.718,.661,'brass')
        bevel(x,.781,0,.48,.146,.714,'rubber')
        for(const t of pair)
          pad(x+t*.105,.463,.339,.026,.447,'rubber')
      }
      block(0,.531,-.047,2.291,.413,.277,'brass',.018)
      bevel(0,.828,0,2.922,.12,.798,'rubber')
      bevel(0,.933,0,3.08,.134,.886,'brass')
      pad(0,.97,.449,2.971,.021,'bone')
      // A flush runner leaves the surface clear for the surviving receiver.
      pad(0,1.01,0,1.176,.893,'wine',0,up)
      const edge=[[-.588,.398],[-.578,1.01],[.578,1.01],[.588,.398],[0,.204]]
      fill(edge.map(([x,y])=>[x,y,.456]),'wine',true)
      for(const s of pair){
        pad(s*.507,.718,.463,.065,.582,'berry')
        stroke([0,.266,.467],[s*.549,.446,.467],.023,'bone')
      }
      tide(offset(0,.681,.475),.313)
      break
    }
    case 'lectern':{
      bevel(0,.057,0,.633,.114,.571,'rubber')
      bevel(0,.151,0,.551,.09,.497,'brass')
      extrude(section(.311,.316,.184),section(.44,.397,1.061),'brass')
      block(0,.586,.207,.244,.511,.092,'tide',.024)
      tide(offset(0,.597,.263),.104,'bone')
      const tilt=(u,v,d)=>[u,.327*v+.945*d,.327*d-.945*v]
      const desk=offset(0,1.111,0,tilt)
      block(0,1.111,0,.72,.618,.081,'rubber',.031,tilt,'brass')
      block(...desk(0,-.269,.052),.692,.043,.09,'brass',.012,tilt)
      for(const s of pair){
        const page=(u,v,d)=>desk(u+s*.136,v,d+s*.135*u)
        pad(0,0,0,.26,.371,'wine',.013,(u,v,d)=>page(u,v,d+.071))
        pad(0,0,0,.241,.344,'bone',.007,(u,v,d)=>page(u,v,d+.081))
        for(let j=0;j<5;j++)
          pad(0,0,0,j===4?.11:.181,.012,'brass',0,(u,v,d)=>page(u,v+.105-j*.041,.091+d))
      }
      pad(0,0,0,.025,.411,'berry',0,(u,v,d)=>desk(u,v-.034,d+.095))
      break
    }
    case 'candles':{
      bevel(0,.023,0,.47,.046,.26,'brass')
      pad(0,.051,0,.428,.224,'rubber',.035,up)
      const lights=[[-.146,-.051,.218],[-.067,.049,.148],[.01,-.03,.281],[.109,.042,.177],[.151,-.064,.236]]
      for(const [x,z,h] of lights){
        cylinder(x,.042+.5*h,z,.039,h+.008,'bone',8,up,'brass')
        cylinder(x,h+.052,z,.007,.029,'rubber',5,up)
        const flame=r=>ellipse(2*r,2*r,5).map(([a,b])=>[x+a,h+.076,z-b])
        const g=flame(.021)
        for(let j=0;j<5;j++)tri(g[j],g[(j+1)%5],[x+.009,h+.12,z-.004],'mint')
        fill(g,'berry',true)
        cylinder(x,.068,z,.046,.029,'brass',7,up)
      }
      break
    }
    case 'hymnal':{
      block(0,.023,0,.162,.246,.041,'bone',.007,up)
      for(const h of [.006,.044])block(0,h,0,.18,.262,.012,'wine',.008,up)
      block(-.081,.022,0,.025,.026,.251,'berry')
      tide(offset(0,.055,-.02,up),.066,'bone')
      pad(0,.055,.086,.099,.011,'brass',0,up)
      break
    }
    case 'font':{
      const profile=[[.368,0],[.402,.091],[.263,.19],[.178,.264],[.194,.602],
        [.294,.666],[.393,.755],[.478,.904],[.478,1.02],[.391,1.02],[.317,.918]]
      let prev
      for(const [i,[r,y]] of profile.entries()){
        const ring=ellipse(2*r,2*r,10).map(([x,z])=>[x,y,-z])
        if(prev)bridge(prev,ring,['','rubber','slate','blue','slate','rubber','slate','blue','slate','brass','slate'][i])
        else fill(ring,'rubber',true)
        prev=ring
      }
      fill(prev,'glass')
      cylinder(0,.937,0,.324,.016,'tide',10,up,'glass')
      cylinder(0,.389,0,.202,.054,'brass',10,up)
      break
    }
    case 'organ':{
      // Three coupled voices with individual mouths and a continuous cornice.
      bevel(0,.081,0,3.64,.162,1.097,'rubber')
      block(0,.631,-.166,3.524,1.062,.704,'brass',.067)
      block(0,1.17,-.164,3.614,.133,.717,'rubber',.035)
      for(let j=-1;j<=1;j++){
        const mid=j*1.164,H=j===0?4.25:3.63
        block(mid,1.151+(H-1.151)*.5,-.381,1.122,H-1.191,.229,'rubber',.055)
        for(const s of pair)
          block(mid+s*.528,1.15+(H-1.15)*.5,-.172,.074,H-1.19,.452,'brass',.021)
        block(mid,H-.067,-.196,1.17,.134,.612,'brass',.028)
        for(let i=-2;i<=2;i++){
          const top=H-.221-Math.abs(i)*.241,x=mid+i*.191
          const r=i===0?.099:.08
          cylinder(x,1.207+(top-1.207)*.5,-.107,r,top-1.207,i===0?'bone':'blue',7,up,'rubber')
          pad(x,1.462,-.107+r,.113,.077,'ink')
          pad(x,1.523,-.097+r,.128,.022,'brass')
        }
      }
      for(const s of pair){
        block(s*1.376,.642,.184,.512,.691,.117,'rubber',.029)
        tide(offset(s*1.376,.681,.252),.201,'brass')
      }
      block(0,.915,.318,2.038,.208,.457,'brass',.036)
      block(0,1.025,.293,1.781,.051,.392,'ink')
      for(let j=0;j<23;j++){
        const x=-.79+j*.0718
        pad(x,1.063,.29,.063,.333,'bone',0,up)
        if(j%7!==2&&j%7!==6&&j!==22)pad(x+.038,1.072,.246,.039,.201,'rubber',0,up)
      }
      break
    }
    default:throw Error('Unknown chapel prop '+name)
  }
}
module.exports={limits,build}
