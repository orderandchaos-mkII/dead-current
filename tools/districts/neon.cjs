// Street sign workshop. Raised letters face across the road. The sign on
// the projecting bracket has two independently readable faces. Use flat
// strips on the opaque backing, and reserve real tubes for exposed edges.
'use strict'
const {C,PI,pair,panel,dial,hoop,gels,brine,slate,zinc,wire}=require('./room-kit.cjs')
const {paths}=require('./shop-signs.cjs')
const {mix}=require('./mesh.cjs')

// An 8 by 8 jig. Each coordinate pair describes a bend, spaces are breaks
// in the glass. The second circuit is a highlight, followed by round lenses
// and rings [x,y,r]. Coordinates begin at the upper left of the face.
const signs={
  fish:   ['04224264828664462604','223152',[[2,4,.55]]],
  frost:  ['4048 0286 0682','204260 284668'],
  basket: ['0282761602','3335 5355 224062',[[2,8,.52],[6,8,.52]]],
  camera: ['021221516282870702','6373',[[4,4.5,2.08]]],
  flash:  ['60245428744460'],
  checker:['060414226274848606 1474 4244','0515 7585',[[2,7,.68],[6,7,.68]]],
  flower: ['4448 164776','',[[4,1,1.1],[2,3,1.1],[6,3,1.1],[4,5,1.05]]],
  bowl:   ['0484672704 2868','0112 4152 7182'],
  glass:  ['01814547 2767','2363 4370'],
  tape:   ['017182870701 17256577','',[[2,4,1.18],[6,4,1.18]]],
  ferry:  ['0484662604 14226274 4240','08182748586788'],
  moon:   ['5020020628688757343250','7173 6282'],
  key:    ['3388 5573 6684','',[[2,2,1.93]]],
  stick:  ['05157585880805 4552','1575',[[6,1,1],[2,4,.65]]],
  wheat:  ['4840 114371 144674','204260'],
  pulse:  ['042430587484'],
  wave:   ['0305 2127 4048 6266 8385','1416 3336 5157 7375'],
  star:   ['4053836578461825033340'],
  eye:    ['04226284662604','',[[4,4,1.62],[4,4,.55]]],
  cross:  ['30505383855558383505033330'],
  bolt:   ['206082866828060220','',[[4,4,2]]],
  cup:    ['13636657271613 63838566 0868','1021 4051'],
  book:   ['0121436181876748270701 4348','1334 5473 1536 5675'],
  steam:  ['0484672704 2868','102112 405142 706172'],
  disc:   ['5172','1627',[[4,4,3.7],[4,4,1.45],[4,4,.39]]]
}

function stroke(g,x,y,u,v,z,r,c){
  const l=Math.hypot(u-x,v-y)
  if(l<.01)return
  const a=(u-x)*r/l,b=(v-y)*r/l
  const point=(X,Y,i,j)=>[X+i*a-j*b,Y+i*b+j*a,z]
  g.rect(point(x,y,-.65,-1),point(u,v,.65,-1),point(u,v,.65,1),point(x,y,-.65,1),c,74,[0,0,1])
}
function path(g,pattern,x,y,z,sx,sy,r,c){
  if(!pattern)return
  for(const seg of pattern.split(' ')){
    for(let i=2;i<seg.length;i+=2)
      stroke(g,x+seg[i-2]*sx,y-seg[i-1]*sy,x+seg[i]*sx,y-seg[i+1]*sy,z,r,c)
  }
}
function label(g,text,x,y,z,h,ink){
  const step=h*.963
  for(let i=0;i<text.length;i++){
    if(text[i]===' ')continue
    const X=x+step*(i-(text.length-1)/2)
    path(g,paths[text[i]],X-h*.344,y+h*.5,z,h*.172,h/6,Math.max(.026,h*.073),ink)
  }
}
function emblem(g,mark,y,size,z,ink,accent){
  const [main,second,rings=[]]=signs[mark],q=size/8,r=.043*size
  path(g,main,-size*.5,y+size*.5,z,q,q,r,ink)
  path(g,second,-size*.5,y+size*.5,z+.025,q,q,r*.94,accent)
  for(const [x,v,R] of rings){
    const X=(x-4)*q,Y=y+(4-v)*q
    if(R<1)dial(g,X,Y,z+.033,q*R,accent,74,8)
    else hoop(g,X,Y,z+.033,q*R,1.85*r,accent,16,74)
  }
}

function marquee(g,w,kit){
  const ink=C[kit.tube],stripe=C[kit.trim],c=mix(ink,C.tar,.79)
  const n=Math.ceil(w/1.13),dx=w/n
  if(kit.canopy==='scallop'){
    for(let i=0;i<n;i++){
      const x=i*dx-w/2,paint=i%2?c:brine
      g.rect([x,3.49,.04],[x+dx,3.49,.04],[x+dx,2.96,1.293],[x,2.96,1.293],paint,13)
      panel(g,x+dx/2,2.79,1.29,dx,.172,paint,13)
      g.rect([x,2.8,1.29],[x+.22*dx,2.67,1.29],[x+.78*dx,2.67,1.29],[x+dx,2.8,1.29],paint,13)
    }
    for(const s of pair)g.pipe([s*w/2,3.49,.04],[s*w/2,2.96,1.293],.056,slate,13,4)
    g.box(0,2.881,.973,w,.082,.095,ink,74)
  }else if(kit.canopy==='step'){
    for(let i=0;i<3;i++){
      const d=1.465-.249*i
      g.box(0,2.84+i*.164,d/2,w+.134,.164,d,C.tar,13)
      g.box(0,2.852+i*.164,d,w+.134,.066,.055,i===2?stripe:ink,74)
    }
  }else{
    g.box(0,2.891,.623,w+.22,.191,1.42,C.tar,13)
    g.box(0,2.86,1.324,w+.22,.248,.12,c,13)
    for(let i=0;i<n;i+=4)
      g.box(-w*.5+Math.min(n-i,4)*dx*.5+i*dx,2.886,1.41,Math.min(n-i,4)*dx-.139,.079,.069,ink,74)
  }
}
function fascia(g,w,name,kit,ink,accent){
  const width=Math.min(7.78,w-3.44),h=Math.min(.66,(width-1.09)/name.length)
  const y=kit.canopy==='scallop'?3.52:kit.canopy==='step'?3.362:3.15
  g.box(0,y,.222,width,.93,.55,C.tar,13)
  panel(g,0,y+.052,.515,width-.109,.824,mix(ink,C.ink,.91),13)
  label(g,name,0,y+.466,.564,h,ink)
  for(const s of pair){
    const X=s*width*.5
    if(kit.mount==='wing'||kit.mount==='box'){
      for(let i=0;i<3;i++)panel(g,X-s*.22,y+.192+i*.197,.586,.381-i*.072,.076,accent,74)
    }else g.box(X-s*.112,y+.093,.521,.077,.753,.084,accent,74)
  }
  // Both ends of the run terminate in the backs of the two sign cases.
  const hand=kit.hand
  wire(g,[hand*(width/2-.061),y+.24,.225],[hand*(w/2-.65),3.51,.23],.178,.034,C.ink,4)
}

function bracket(g,H,kit,name,ink,accent){
  const {mount,mark}=kit,bg=mix(ink,C.ink,.945)
  // The two struts and the supply loop end inside the projecting case.
  // Keep all projections above heads, including the point of the diamond.
  const drum=mount==='drum',kite=mount==='kite',tall=mount==='blade',wing=mount==='wing'
  const z=drum||kite?1.237:wing?1.42:tall?.958:1.251
  const width=drum?1.878:kite?2.08:wing?2.177:tall?1.264:1.85
  const height=drum?width:kite?width:wing?1.493:tall?1.49+.631*name.length:2.38
  const mid=3.19+height/2,hi=Math.min(H-.181,mid+height*.27)
  for(const y of [3.54,hi]){
    g.box(0,y-.123,.068,.287,.296,.154,slate,13)
    g.box(0,y-.068,z/2,.122,.136,z,C.ink,13)
  }
  wire(g,[0,hi,.091],[0,hi-.086,z],.283,.035,C.tar,4)
  if(tall&&H<mid+height*.36){
    g.pipe([0,H-.41,.089],[0,mid+height*.318,z],.053,zinc,13,4)
    g.box(0,H-.476,.078,.217,.22,.154,C.tar,13)
  }

  const depth=.275
  if(drum)g.pipe([-depth/2,mid,z],[depth/2,mid,z],width/2,C.tar,13,24,width/2,true)
  else if(kite){
    const loop=[[z,mid-height/2],[z+width/2,mid],[z,mid+height/2],[z-width/2,mid]]
    for(let i=0;i<4;i++){
      const [u,y]=loop[i],[v,t]=loop[(i+1)%4],d=depth/2
      g.rect([-d,y,u],[d,y,u],[d,t,v],[-d,t,v],slate,13)
    }
  }else{
    g.box(0,3.19,z,depth,height,width,C.ink,13)
    g.box(0,3.271,z+width/2,.129,height-.162,.064,accent,74)
  }
  for(const side of pair){
    const out=g.local(side*(depth/2+.026),z,-side*PI/2,mid)
    if(drum){
      dial(out,0,0,0,.902,bg,13,24)
      hoop(out,0,0,.031,.858,.073,ink,24,74)
      hoop(out,0,0,.031,.721,.039,accent,24,74)
      emblem(out,mark,0,.959,.061,ink,accent)
    }else if(kite){
      const r=.5*width
      out.rect([0,-r,0],[r,0,0],[0,r,0],[-r,0,0],bg,13,[0,0,1])
      for(const s of pair)for(const j of pair)
        stroke(out,0,j*.93,s*.93,0,.033,.043,j===s?ink:accent)
      emblem(out,mark,0,.802,.061,ink,accent)
    }else if(tall){
      panel(out,0,-height/2+.074,0,width-.145,height-.148,bg)
      emblem(out,mark,height/2-.683,.815,.044,accent,ink)
      for(let i=0;i<name.length;i++)
        label(out,name[i],0,height/2-1.651-i*.631,.057,.527,ink)
      for(const s of pair)panel(out,s*.546,-height/2+.128,.044,.062,height-1.47,accent,74)
    }else{
      const t=height/2,b=width/2
      panel(out,0,-t+.067,0,width-.139,height-.134,bg)
      if(wing){
        // Fins pointing towards the shop from either side of the street.
        for(const s of pair)for(let i=0;i<3;i++){
          const y=s*(.213+.147*i)
          stroke(out,-side*(b-.127-.2*i),y,-side*.512,y,.052,.044,i===1?ink:accent)
        }
        emblem(out,mark,.027,.923,.065,ink,accent)
      }else{
        emblem(out,mark,.288,1.18,.049,ink,accent)
        label(out,name,0,-.696,.062,Math.min(.33,(width-.22)/name.length),accent)
        for(const s of pair)panel(out,0,s*(t-.112)-.028,.042,width-.15,.061,ink,74)
      }
    }
  }
}
function frontage(ctx,g,p,H){
  const {w,sign,kit}=p,ink=C[kit.tube],accent=C[kit.trim]
  marquee(g,w,kit)
  fascia(g,w,sign,kit,ink,accent)
  const x=kit.hand*(w/2-.65)
  bracket(g.local(x,0),H,kit,sign,ink,accent)
  ctx.lamp(g,0,1.14,3.385,gels.indexOf(ink))
}
module.exports={signs,frontage}
