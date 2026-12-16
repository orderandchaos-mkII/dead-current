// Modular district boundaries. A run advances exactly 2.5 m, corner caps stand alone.
// Both faces are dressed so the same panels can line either side of a route.
'use strict'
const limits={
  'mesh-fence':620,'sheet-fence':560,'timber-fence':540,gate:700,
  'brick-wall':480,'broken-wall':570,'concrete-wall':380,'corner-post':310,'short-wall':320
}
function build(name,kit){
  const {extrude,block,pad,disc,stroke,tri,up}=kit
  const sides=[-1,1]
  const face=s=>(x,y,z)=>[s*x,y,s*z]
  const strip=(ax,ay,bx,by,z,w,d,c)=>{
    const scale=w*.5/Math.hypot(bx-ax,by-ay),u=(by-ay)*scale,v=(ax-bx)*scale
    const section=t=>[[ax+u,ay+v,t],[bx+u,by+v,t],[bx-u,by-v,t],[ax-u,ay-v,t]]
    extrude(section(z-d/2),section(z+d/2),c)
  }
  function posts(h,d,col){
    for(const s of sides){
      const x=1.162*s
      block(x,h/2-.021,0,.126,h-.042,d-.087,col)
      block(x,.123,0,.176,.246,d,'rubber')
      block(x,h-.041,0,.162,.082,d-.024,'brass',.016)
      block(x,h-.202,0,.143,.075,d-.055,'berry')
    }
  }
  switch(name){
    case 'mesh-fence':{
      posts(2.20,.24,'slate')
      for(const y of [.151,1.959])block(0,y,0,2.25,.087,.109,'rubber')
      // Clip two planes of criss-cross wire into the frame. The separated
      // depths keep intersections stable when the mesh is packed at 1/256 m.
      for(let s of sides)for(let n=-7;n<=7;n++){
        const x=n*.251
        const a=Math.max(-.898,-1.116-x),b=Math.min(.898,1.116-x)
        strip(s*(x+a),1.055+a,s*(x+b),1.055+b,s*.016,.025,.024,s===1?'blue':'slate')
      }
      // A bent, slipping warning plate and a piece of snagged survey tape.
      const tilt=(u,v,d)=>[.489+u*.984+v*.178,1.41+v*.984-u*.178,.064+d]
      block(0,0,0,.617,.408,.045,'bone',.031,tilt)
      tri(tilt(-.227,-.116,.035),tilt(.084,-.116,.035),tilt(-.072,.145,.035),'wine')
      stroke([-.073,-.039,.047],[-.073,.053,.047],.036,'bone',tilt)
      for(const x of [.141,.214])stroke([x,-.102,.035],[x,.106,.035],.035,'rubber',tilt)
      strip(-.983,1.138,-.647,1.384,.051,.076,.025,'berry')
      strip(-.65,1.382,-.552,1.091,.079,.076,.023,'wine')
      break
    }
    case 'sheet-fence':{
      posts(2.177,.24,'rubber')
      for(const y of [.338,1.822])block(0,y,-.037,2.33,.108,.068,'slate')
      const colors=['tide','slate','blue']
      for(let i=0;i<3;i++){
        const x=(i-1)*.733,h=[2.207,2.112,2.28][i],z=.025+.019*(i%2)
        const profile=[[-.37,.082],[.37,.082],[.37,h-.075],[.283,h],[-.37,h-.033]]
        const shape=d=>profile.map(([u,v])=>[u+x,v,d])
        extrude(shape(z-.019),shape(z+.019),'rubber',colors[i],colors[i])
        for(let q=-1;q<=1;q++){
          const u=x+.234*q
          block(u,h/2+.023,z+.027,.077,h-.168,.057,colors[i])
          block(u,h/2+.023,z-.033,.093,h-.168,.041,'rubber')
          pad(u,1.431,z+.067,.077,.171,i===1?'bone':'berry')
          for(let y of [.339,1.824])pad(u,y,z+.067,.039,.035,'brass')
        }
        pad(x,1.431,z+.031,.72,.171,i===1?'brass':'wine')
      }
      break
    }
    case 'timber-fence':{
      for(const y of [.39,1.496])block(0,y,-.043,2.5,.153,.114,'rubber')
      const tops=[1.94,1.91,2.02,1.836,1.104,1.651,1.96,1.88,1.843]
      for(let i=0;i<tops.length;i++){
        const x=(i-4)*.278,h=tops[i],k=i%3===0?.14:.063
        const board=[[-.13,0],[.13,0],[.13,h-k],[.032,h],[-.13,h-.072]]
        const shape=d=>board.map(([u,v])=>[u+x+.017*v*(i%2===1?1:-1),v,d])
        // Keep end planks tucked into the nominal pitch.
        if(!i)for(const p of board)p[0]+=.029
        extrude(shape(-.017),shape(.055),'rubber',i%3===1?'brass':'slate',i%3?'slate':'brass')
        const a=x+(i===0?.029:0)
        stroke([a-.051,.15,.067],[a-.05,h-.25,.067],.027,i%3===1?'wine':'rubber')
        for(const y of [.396,1.494])if(y<h-.15)disc(a+.024,y,.067,.024,'ink',5)
        if(i!==4)pad(a,1.322,.068,.208,.08,i%2?'berry':'wine')
      }
      strip(-1.016,.231,1.026,1.317,.074,.149,.052,'brass')
      break
    }
    case 'gate':{
      posts(2.22,.30,'slate')
      for(let s of sides){
        const x=.552*s
        for(let y of [.181,.816,2.017])block(x,y,0,1.101,.092,.12,'slate')
        block(s*.066,1.108,0,.098,1.895,.146,'rubber')
        block(x,.494,0,.96,.616,.071,'tide')
        for(let i=1;i<=5;i++)block(s*(.077+i*.17),1.42,0,.041,1.179,.054,'blue')
        strip(s*.134,.861,s*1.079,1.961,-.057,.072,.046,'rubber')
        for(let y of [.274,1.863])
          block(1.068*s,y,0,.212,.141,.2,'brass',.02)
        for(let t of sides){
          const f=face(t)
          for(let q=-1;q<=1;q++){
            const a=x+.266*q
            stroke([a-.082,.327,.049],[a+.082,.66,.049],.111,'berry',f)
          }
          pad(x,2.016,t*.073,.849,.049,'bone',0,f)
        }
      }
      block(0,1.097,0,.419,.235,.222,'rubber',.032)
      pad(0,1.1,.123,.34,.157,'berry',.016)
      for(let x of [-.094,.094])pad(x,1.1,.136,.072,.096,'ink')
      break
    }
    case 'brick-wall':
    case 'broken-wall':{
      // The broken panel steps down in whole courses, exposing the bonded
      // headers. Use one backing prism per surviving row, no buried bricks.
      const broken=name==='broken-wall'
      const ragged=[1.25,1.25,1.25,1.25,1.04,.876,.34,-.015,-.197,-.492,-.898,-.805]
      if(!broken)block(0,.984,0,2.5,1.968,.238,'rubber')
      for(let i=0;i<12;i++){
        const end=broken?ragged[i]:1.25,y=i*.164+.082
        if(broken)block((end-1.25)/2,y,0,end+1.25,.164,.238,'rubber')
        for(let j=0;j<7;j++){
          const l=-1.25+.423*j-(i%2)*.206,r=Math.min(l+.423,end)
          const a=Math.max(l,-1.25),w=r-a-.026
          if(w<.045)continue
          const color=(i*7+j*3)%19===1?'brass':(i+j*5)%8===2?'tide':(i*2+j)%7===1?'blue':'slate'
          for(let s of sides)pad((a+r)/2,y,s*.132,w,.137,color,0,face(s))
        }
      }
      const end=broken?-.828:1.25
      block((end-1.25)/2,2.042,0,end+1.25,.156,.30,'brass',.026)
      if(broken){
        for(const [x,y,w] of [[.525,1.004,.245],[-.304,1.493,.193],[.038,1.175,.223]])
          strip(x-w/2,y,x+w/2,y+.064,0,.093,.25,'brass')
      }else{
        for(let s of sides){
          pad(.243*s,.9,s*.144,2.014,.119,'wine',0,face(s))
          pad(-.989*s,.9,s*.144,.387,.119,'berry',0,face(s))
        }
      }
      break
    }
    case 'concrete-wall':{
      block(0,1.147,0,2.5,2.294,.21,'rubber')
      for(let s of sides)block(1.153*s,1.134,0,.179,2.268,.312,'slate')
      for(let i=0;i<4;i++)block(0,.323+i*.534,0,2.14,.499,.265,i===0?'slate':'blue',.032)
      block(0,2.258,0,2.5,.124,.34,'rubber')
      for(let s of sides){
        const f=face(s)
        for(let u of [-.879,.879])for(let j=0;j<4;j++)disc(u,.324+.534*j,s*.144,.038,'rubber',7,f)
        pad(0,1.427,s*.145,1.584,.266,'slate',0,f)
        for(let j=-2;j<=2;j++){
          const x=j*.264
          stroke([x-.091,1.338,.157],[x+.091,1.517,.157],.091,j===0?'berry':'brass',f)
        }
        for(let x of [-1.154,1.154])pad(x,1.431,s*.168,.174,.277,'wine',0,f)
      }
      break
    }
    case 'corner-post':{
      block(0,1.103,0,.272,.272,2.206,'slate',.03,up)
      block(0,.189,0,.36,.36,.378,'rubber',.035,up)
      block(0,2.108,0,.31,.31,.153,'berry',.034,up)
      block(0,2.265,0,.36,.36,.19,'rubber',.034,up)
      for(let s of sides){
        pad(0,1.734,s*.151,.154,.393,'rubber',.024,face(s))
        pad(0,1.811,s*.164,.086,.121,'mint',.018,face(s))
        pad(0,1.637,s*.164,.085,.043,'brass',0,face(s))
      }
      break
    }
    case 'short-wall':{
      const section=(w,d,h)=>[[-w,h,d],[w,h,d],[w,h,-d],[-w,h,-d]]
      const a=section(1.25,.16,0),b=section(1.25,.16,.179)
      const c=section(1.25,.095,.411),d=section(1.25,.095,.806),e=section(1.211,.073,.88)
      kit.fill(a,'rubber',true)
      kit.bridge(a,b,'rubber');kit.bridge(b,c,'slate');kit.bridge(c,d,'blue')
      kit.bridge(d,e,'brass');kit.fill(e,'brass')
      for(let s of sides){
        const f=face(s)
        pad(0,.606,s*.107,2.329,.313,'rubber',.039,f)
        for(let i=-3;i<=3;i++){
          const x=i*.286
          stroke([x-.094,.503,.119],[x+.094,.709,.119],.12,i===-2?'berry':'brass',f)
        }
        for(let x of [-1.056,1.056])disc(x,.606,s*.12,.05,'ink',8,f)
      }
      break
    }
    default:throw Error('Unknown boundary '+name)
  }
}
module.exports={limits,build}
