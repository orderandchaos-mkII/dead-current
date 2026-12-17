// Interior fittings for the static district mesh.  Work in metres, on one
// of three surfaces: a cargo top, the inside wall or a suspended fitting.
// No new collision volumes, randomness, textures or light uniforms.
module.exports = function interiors({W,silt,batch,box,quad,tri,tint,prop,decal}) {
  const ink=[.035,.032,.059], casework=[.107,.113,.155], steel=[.29,.34,.37],
    silver=[.59,.63,.59], enamel=[.74,.673,.501], teal=[.12,.41,.378],
    cedar=[.355,.159,.083], hemp=[.637,.454,.248], rust=[.471,.162,.07],
    red=[.79,.089,.056], amber=[1,.491,.094], lime=[.63,1,.249],
    rose=[1,.094,.387], violet=[.631,.281,.875], ice=[.251,.758,1], mint=[.215,1,.676]
  const pi=Math.PI, tau=pi*2, sin=Math.sin, cos=Math.cos, up=[0,1,0]

  // A local drawing faces +Z. The same desk can face into either aisle
  // and a rack can occupy either long wall. Plane details cost two triangles.
  function surface(x,y,z,nx=0,nz=1) {
    const p=(u,v,d)=>[x+nz*u+nx*d,y+v,z-nx*u+nz*d]
    const n=[nx,0,nz]
    const block=(u,v,d,w,h,l,c,m=0)=>box(...p(u,v,d),nx?l:w,h,nx?w:l,c,m)
    function face(u,v,d,w,h,c,m=0) {
      const a=u-w*.5,b=u+w*.5,h0=v-h*.5,h1=v+h*.5
      quad(p(a,h0,d),p(b,h0,d),p(b,h1,d),p(a,h1,d),c,n,m)
    }
    function line(u,v,a,b,d,w,c,m=0) {
      const s=w*.5/Math.hypot(a-u,b-v),du=(b-v)*s,dv=(u-a)*s
      quad(p(u+du,v+dv,d),p(a+du,b+dv,d),p(a-du,b-dv,d),p(u-du,v-dv,d),c,n,m)
    }
    function arc(u,v,d,r,t,c,m=0,count=12,start=0,span=tau) {
      const pt=(j,k)=>p(u+k*cos(start+span*j/count),v+k*sin(start+span*j/count),d)
      for(let j=0;j<count;j++) {
        if(t>=r)tri(pt(j,r),pt(j+1,r),p(u,v,d),c,n,m)
        else quad(pt(j,r),pt(j+1,r),pt(j+1,r-t),pt(j,r-t),c,n,m)
      }
    }
    // Low-poly enamel castings with a lip that catches the existing room lights.
    function body(u,v,d,w,h,depth,colour) {
      const a=w*.5,b=h*.5,r=Math.min(a,b)*.19
      const edge=[[-a+r,-b],[a-r,-b],[a,-b+r],[a,b-r],[a-r,b],[-a+r,b],[-a,b-r],[-a,-b+r]]
      for(let i=0;i<8;i++) {
        const [U,V]=edge[i],[A,B]=edge[(i+1)%8]
        const l=Math.hypot(B-V,U-A),t=(B-V)/l,f=(U-A)/l
        const s=p(u+U,v+V,d),e=p(u+A,v+B,d)
        quad(s,e,p(u+A,v+B,d-depth),p(u+U,v+V,d-depth),tint(colour,.72+f*.25),[nz*t,f,-nx*t])
        tri(s,e,p(u,v,d),colour,n)
        tri(p(u+A,v+B,d-depth),p(u+U,v+V,d-depth),p(u,v,d-depth),tint(colour,.56),[-nx,0,-nz])
      }
    }
    return {p,n,block,face,line,arc,body}
  }

  // Faceted cylinders without any calls to the vegetation baker's RNG.
  function drum([x,y,z],r,t,h,c,m=0,sides=10,lid=true) {
    const pt=(j,rad,dy)=>[x+rad*cos(j*tau/sides),y+dy,z+rad*sin(j*tau/sides)]
    for(let j=0;j<sides;j++) {
      const angle=(j+.5)*tau/sides
      quad(pt(j,r,0),pt(j+1,r,0),pt(j+1,t,h),pt(j,t,h),tint(c,.83+.16*sin(angle)),[cos(angle),0,sin(angle)],m)
      if(lid)tri(pt(j,t,h),pt(j+1,t,h),[x,y+h,z],tint(c,1.14),up,m)
    }
  }
  function wire(a,b,width,c=ink,m=0) {
    let dx=b[0]-a[0],dy=b[1]-a[1],dz=b[2]-a[2],length=Math.hypot(dx,dy,dz)
    const scale=width*.5/length
    const d=Math.abs(dy)>.9*length?[scale*dy,-scale*dx,0]:[-dz*scale,0,dx*scale]
    const other=[d[1]*dz-d[2]*dy,d[2]*dx-d[0]*dz,d[0]*dy-d[1]*dx].map(v=>v/length)
    for(const v of [d,other]){
      const pt=(q,k)=>q.map((s,i)=>s+k*v[i])
      quad(pt(a,1),pt(a,-1),pt(b,-1),pt(b,1),c,up,m)
    }
  }
  function droop(S,a,b,sag,width=.028,c=ink) {
    const point=t=>S.p(...a.map((k,i)=>k+(b[i]-k)*t-(i===1?4*t*(1-t)*sag:0)))
    for(let i=0;i<7;i++)wire(point(i/7),point((i+1)/7),width,c)
  }
  function pendant(S,x,y,d,H,c,style=0) {
    const p=S.p
    wire(p(x,H,d),p(x,y+.17,d),.038)
    if(style===1) { // vitreous enamel factory shade
      drum(p(x,y,d),.41,.154,.26,teal)
      drum(p(x,y-.034,d),.42,.42,.045,c,1,10,false)
      drum(p(x,y-.182,d),.12,.189,.155,c,1,8)
    } else if(style===2) { // brass keeper around a glass chimney
      drum(p(x,y,d),.117,.116,.36,c,1,8,false)
      for(let h of [-.055,.158,.36])drum(p(x,y+h,d),.157,.16,.043,ink,0,8,false)
      for(let i of [-1,1])wire(p(x+.113*i,y,d+.109),p(x+.113*i,y+.38,d+.109),.022,steel)
      drum(p(x,y+.4,d),.165,.064,.135,brass)
    } else { // twin strip with one weak end
      const w=2.14
      S.block(x,y+.08,d,w+.13,.13,.42,casework)
      for(let i of [-1,1])S.block(x,y,d+i*.116,w,.073,.091,tint(c,i>0?.97:.47),1)
      for(let i of [-1,1])wire(p(x+i*.9,H,d),p(x+i*.9,y+.18,d),.018)
    }
  }

  // Rounded CRT shell, recessed dark gasket, bowed phosphor and a real
  // graphic on each face. Material 10 supplies the broken raster behind it.
  function crt(S,u,v,d,size,colour,phosphor,display=0,inset=false) {
    const glass=inset?size*.53:size
    const F=(x,y,f,w,h,c,m=0)=>S.face(u+x*size,v+y*size,d+f*glass,w*size,h*size,c,m)
    const at=(x,y,f)=>S.p(u+x*size,v+y*size,d+f*glass)
    const edge=[[-.426,.23],[-.37,.153],[.187,.153],[.246,.23],[.246,.617],[.187,.687],[-.37,.687],[-.426,.617]]
    const depth=inset?.32:.61*size
    S.block(u,v,d-.5*depth,.74*size,.106*size,.71*depth,ink)
    S.body(u,v+.423*size,d,size,.716*size,depth,colour)
    F(-.09,.42,.009,.737,.61,ink)
    const centre=at(-.09,.42,.06)
    for(let j=0;j<8;j++) {
      const [a,b]=edge[j],[e,f]=edge[(j+1)%8]
      tri(centre,at(a,b,.025),at(e,f,.025),tint(phosphor,display===3?.85:.382),S.n,10)
    }
    F(.357,.453,.012,.153,.463,casework)
    for(let j=0;j<3;j++)F(.357,.56-j*.093,.022,.097,.034,j===2?amber:silver,j===2?1:0)
    F(.357,.28,.023,.073,.052,rose,1)
    F(-.089,.104,.017,.192,.017,brass)
    F(-.105,.641,.065,.47,.012,tint(phosphor,.57),1)
    if(display===0) {
      for(let i=-12;i<=12;i+=2){
        const h=.03+Math.pow(.5+.5*cos(i*8.79),2)*(.29-.017*Math.abs(i))
        F(-.09+i*.023,.388,.065,.027,h,phosphor,1)
      }
    } else if(display===1) {
      for(let r of [.087,.174])S.arc(u-.09*size,v+.42*size,d+.064*glass,r*size,.011*size,phosphor,1,16)
      F(-.09,.42,.068,.012,.43,phosphor,1)
      F(-.09,.42,.068,.547,.012,phosphor,1)
      F(.028,.5,.069,.043,.031,phosphor,1)
    } else if(display===2) {
      for(let j=0;j<8;j++) {
        const span=.17+((j*79)%17)*.021
        F(-.365+span/2,.591-j*.049,.065,span,.016,phosphor,1)
      }
      F(-.115,.245,.068,.063,.035,phosphor,1)
    } else if(display===3) {
      for(let j=0;j<3;j++)F(-.091,.244+j*.089,.064,.584,.018,tint(phosphor,j?.52:.83),1)
    } else if(display===5){
      const y=x=>v+size*(.42+.066*Math.sin(32*x-.54)*(.93-2.51*Math.abs(x)))
      for(let j=0;j<12;++j){
        const t=(j-6)*.0442
        S.line(u+(t-.09)*size,y(t),u+(t-.0458)*size,y(t+.0442),d+.065*glass,.022*size,phosphor,1)
      }
    } else {
      F(-.09,.42,.066,.55,.017,phosphor,1)
      F(-.09,.42,.068,.124,.043,phosphor,1)
    }
  }
  function keyboard(S,x,z,w) {
    S.block(x,.041,z,w,.055,.244,enamel)
    const tile=(u,v,y,a,b,c)=>quad(S.p(u-a*.5,y,v-b*.5),S.p(u+a*.5,y,v-b*.5),
      S.p(u+a*.5,y,v+b*.5),S.p(u-a*.5,y,v+b*.5),c,up)
    tile(x,z,.099,w*.93,.206,ink)
    for(let j=0;j<3;j++)for(let i=-3;i<=3;i++)
      tile(x+w*.126*i,z+j*.059-.059,.107,w*.097,.043,i===3?rust:enamel)
  }
  function reels(S,x,v,d,w) {
    S.block(x,v,d-.21,w,.77*w,.42,casework)
    S.face(x,v+.395*w,d+.012,w*.93,w*.695,steel)
    for(let j of [-1,1]) {
      const a=x+j*.216*w,b=v+.476*w
      S.arc(a,b,d+.023,.188*w,.188*w,enamel)
      S.arc(a,b,d+.035,.087*w,.087*w,ink,0,8)
      for(let t=0;t<3;t++)S.line(a+.1*w*cos(t*tau/3),b+.1*w*sin(t*tau/3),
        a+.174*w*cos(t*tau/3),b+.174*w*sin(t*tau/3),d+.04,w*.064,ink)
    }
    for(let j=-2;j<=2;j++)S.face(x+j*.155*w,v+.151*w,d+.027,.111*w,.081*w,j===2?rose:ink,j===2?1:0)
  }
  function network(S,x,y,w,h) {
    S.block(x,y,.176,w,h,.174,casework)
    for(let i=0;i<4;i++){
      const b=y+(i+.52)*h/4
      S.face(x,b,.27,w*.93,h*.208,i%2?steel:ink)
      S.face(x-.25*w,b,.28,w*.319,h*.063,ink)
      S.face(x+.197*w,b,.29,i===1?.27:.083,.039,i%2?rose:mint,1)
    }
  }
  function dial(S,x,y,z,r) {
    const a=1.62+1.191*sin(x*2.37+y*3.96)
    S.arc(x,y,z,r,r,ink)
    S.arc(x,y,z+.011,r*.77,r,emissivePaper,1)
    S.line(x,y,x+.675*r*cos(a),y+.675*r*sin(a),z+.025,r*.127,red)
    S.arc(x,y,z+.031,r*.115,r,lead,0,6)
    S.face(x,y-r*.49,z+.019,r*.65,r*.088,ink)
  }
  function cabinet(S,x,y,w,h,glow) {
    S.block(x,y,.163,w,h,.147,teal)
    S.face(x,y+.47*h,.244,w*.88,h*.83,casework)
    S.face(x,y+.47*h,.253,w*.83,h*.79,steel)
    dial(S,x-w*.176,y+.66*h,.262,Math.min(h*.142,w*.154))
    for(let j=0;j<4;j++)S.face(x,y+.196*h+.048*j,.264,w*.62,.023,ink)
    S.face(x+w*.214,y+h*.65,.265,w*.094,.078,glow,1)
  }
  function exhaust(S,x,y,w,h) {
    S.block(x,y,.13,w,h,.16,steel)
    S.face(x,y+h*.49,.22,w*.94,h*.88,ink)
    for(let j=1;j<9;j++)S.face(x,y+h*.1*(j+.4),.235,w*.87,.048,silver)
  }
  function wheel(S,x,y,d,r,c,spokes=8,lit=false) {
    const m=lit?1:0
    S.arc(x,y,d,r,r*.166,ink,0,24)
    S.arc(x,y,d+.02,r*.97,r*.094,c,m,24)
    for(let i=0;i<spokes;i++) {
      const a=i*tau/spokes+.21
      S.line(x,y,x+cos(a)*r*.89,y+sin(a)*r*.89,d+.015,r*.071,c,m)
    }
    S.arc(x,y,d+.034,r*.215,r,c,m)
    S.arc(x,y,d+.045,r*.117,r,casework,0,8)
  }
  function pump(S,x,y,r,c) {
    S.arc(x,y,.155,r*1.08,r*1.1,ink,0,20)
    S.arc(x,y,.172,r,.168*r,teal,0,20)
    for(let i=0;i<12;i++){
      const a=i*tau/12
      S.line(x+.72*r*cos(a),y+.72*r*sin(a),x+.947*r*cos(a),y+.947*r*sin(a),.181,r*.051,silver)
    }
    wheel(S,x,y,.211,.7*r,c,6)
    S.arc(x,y,.274,r*.97,.022*r,mint,1,10,.21,2.43)
  }
  function generator(S,x,d,y,w,paint) {
    const h=w*.517
    S.block(x,y,d,w,.123,.874,ink)
    S.body(x,y+.49*h+.119,d+.402,w*.91,.90*h,.741,paint)
    S.face(x-w*.131,y+.52*h+.119,d+.415,w*.52,.62*h,ink)
    for(let i=0;i<7;i++)S.face(x+w*(i*.066-.325),y+.52*h+.119,d+.431,w*.034,h*.54,steel)
    S.block(x+w*.254,y+h,d,.315*w,.194,.397,casework)
    dial(S,x+w*.281,y+.64*h+.119,d+.425,.114*w)
    S.face(x+w*.281,y+.277*h+.119,d+.427,.159*w,.024,mint,1)
    for(let i of [-1,1])S.block(x+i*w*.428,y+.099,d,.078,h,.87,steel)
  }
  function barrel(S,x,y,d,r,c,salt=false) {
    const h=r*2.57
    drum(S.p(x,y,d),r,r,h,c)
    for(let t of [.04,.32,.68,.95])drum(S.p(x,y+h*t,d),r+.014,r+.014,.029,t===.32&&salt?enamel:lead,0,10,false)
    drum(S.p(x+r*.44,y+h,d),r*.14,r*.14,.026,ink,0,6)
  }
  const brass=[.697,.414,.176],lead=[.114,.093,.122],emissivePaper=[.485,.468,.342]

  function pipework(S,x,width,H,colour) {
    for(let j=0;j<3;j++) {
      const u=x+width*(j-1)*.35
      S.block(u,.085,.091,.221,H-.15,.172,j===1?colour:steel)
      S.face(u-.039,H/2,.181,.024,H-.235,silver)
      for(let v=.34;v<H-.22;v+=1.37)S.block(u,v,.09,.263,.092,.21,ink)
    }
  }
  function belt(S,x,y,r,X,Y,R) {
    const dx=X-x,dy=Y-y,d=Math.hypot(dx,dy),a=Math.atan2(dy,dx),bend=Math.acos((r-R)/d)
    for(const dir of [-1,1]){
      const u=cos(a+dir*bend),v=sin(a+dir*bend)
      S.line(x+u*r,y+v*r,X+u*R,Y+v*R,.189,.116,ink)
      S.line(x+u*(r-.036),y+v*(r-.036),X+u*(R-.036),Y+v*(R-.036),.205,.018,hemp)
    }
  }
  function cableReel(S,x,y,d,w,colour) {
    const Y=y+.52*w
    S.block(x,y,d-.202,w*.88,w*.15,.56,lead)
    S.body(x,Y,d,w*.827,w*.82,.465,colour)
    S.arc(x,Y,d+.019,w*.485,w*.111,brass,0,16)
    for(let i=0;i<2;i++)S.arc(x,Y,d+.025,.35*w-i*w*.105,w*.066,tint(colour,.556),0,12)
    S.arc(x,Y,d+.028,w*.114,w*.114,ink,0,8)
  }
  function palletRack(S,x,w,h,timber=false) {
    const bays=4,levels=timber?3:4
    const cell=(w-.12)/bays,dy=(h-.23)/levels
    S.block(x,.09,.055,w,h,.107,casework)
    for(let i=0;i<=bays;i++)S.block(x+(i-2)*cell,.09,.213,.11,h,.146,steel)
    for(let j=0;j<levels;j++) {
      S.block(x,.135+j*dy,.187,w,.098,.193,rust)
      for(let i=0;i<bays;i++) {
        const u=x+cell*(i-1.5),v=.268+dy*j
        if(timber){
          for(let p=-1;p<=1;p++){
            const a=u+p*cell*.295,b=v+cell*.137
            S.arc(a,b,.19,cell*.141,cell*.143,p%2?hemp:cedar,0,9)
            S.arc(a,b,.209,cell*.077,cell*.018,lead,0,8)
          }
        } else if(i!==j||!(i%2)){
          const colour=[cedar,teal,hemp,steel][(i*3+j)%4]
          S.block(u,v,.147,cell*.87,dy*.724,.158,colour,3)
          for(let k of [-1,1])S.face(u+k*cell*.239,v+dy*.364,.232,.048,dy*.724,lead)
          S.face(u,v+dy*.479,.238,.372,.161,enamel)
          S.face(u,v+dy*.472,.246,.177,.026,ink)
        }
      }
    }
    S.block(x,h+.076,.171,w,.143,.235,steel)
  }
  function chart(S,x) {
    S.body(x,.438,.117,.889,.736,.537,enamel)
    dial(S,x,.523,.142,.219)
    S.face(x,.247,.169,.436,.046,ink)
    const pt=(u,v,d)=>S.p(u,v,d)
    for(let i=0;i<4;i++) {
      const y=.235-.032*i,z=.172+.067*i
      quad(pt(x-.16,y,z),pt(x+.16,y,z),pt(x+.16,y-.032,z+.067),pt(x-.16,y-.032,z+.067),enamel,up)
      wire(pt(x-.091,y+.007,z),pt(x+.076,y-.019,z+.05),.01,red)
    }
  }
  function coilRack(S,x,y,d,w) {
    S.block(x,y,d-.152,w,.84,.292,teal)
    for(let i=-1;i<=1;i++){
      S.face(x+i*w*.293,y+.443,d+.012,w*.251,.694,ink)
      dial(S,x+i*w*.293,y+.555,d+.02,w*.098)
      S.face(x+i*w*.293,y+.217,d+.024,w*.077,.038,i?amber:rose,1)
    }
  }
  function bedding(S,x,c) {
    S.block(x,.007,0,2.37,.22,1.024,hemp)
    S.block(x-.913,.217,0,.49,.127,.84,enamel)
    S.block(x+.39,.219,0,1.43,.126,1.05,c)
    for(let i=0;i<6;i++){
      const a=x-.273+.25*i
      S.face(a,.278,.538,.055,.13,ink)
      quad(S.p(a-.03,.353,-.52),S.p(a+.03,.353,-.52),S.p(a+.03,.353,.52),S.p(a-.03,.353,.52),ink,up)
      const b=-.451+.177*i
      quad(S.p(x-.319,.361,b),S.p(x+1.1,.361,b),S.p(x+1.1,.361,b+.026),S.p(x-.319,.361,b+.026),hemp,up)
    }
  }
  function lifebelt(S,x,y,r) {
    S.arc(x,y,.202,r,.271*r,red,0,20)
    S.arc(x,y,.217,r*.947,.166*r,amber,1,20)
    for(let j=0;j<4;j++)S.arc(x,y,.23,r,.271*r,enamel,0,2,j*tau/4-.124,.25)
    droop(S,[x-.76*r,y+r*.77,.248],[x+.81*r,y+.72*r,.248],1.86*r,.034,hemp)
  }
  const rooms={
    'Relay 09'({A,B,E,T,H}) {
      for(const i of [-1,1])prop('terminal',...A.p(i*.626,.058,-.008),1.282,-i*.098)
      for(let i=-1;i<=1;i++){
        network(E,i*1.56,.26,1.47,2.793)
        droop(E,[i*1.56-.47,H-.4,.296],[i*1.56+.34,2.866,.26],.287)
      }
      reels(B,-.623,.068,.39,1.274)
      reels(B,.68,.068,.312,1.146)
      droop(B,[-.42,.211,.488],[.67,.191,.472],.18,.033,red)
      // Feed the rear rack behind the Choir. The old route crossed
      // the eye line of the three upper masks during the chord.
      for(let i=0;i<2;i++)
        droop(T,[-6,H-.168,-4.91+i*.16],[4,H-.18,-4.5+i*.152],.67+i*.142,.042,i===1?rust:lead)
    },
    'Spindle works'({A,B,E,L,T,H}) {
      E.block(0,1,.039,12,7.3,.071,casework)
      wheel(E,-1,4.57,.224,3.34,brass,12)
      E.arc(-1,4.57,.269,3.11,.061,amber,1,24)
      wheel(E,4.18,2.24,.221,1.07,teal)
      belt(E,-1,4.57,3.26,4.18,2.24,1.04)
      palletRack(L,1,12,6.5)
      prop('generator',...A.p(-.489,.057,-.046),1.416)
      cableReel(A,.941,.056,.34,.822,red)
      generator(B,0,0,.08,2.39,rust)
      for(let x of [-5.7,4.32]) {
        T.block(x,6.37,0,1.16,.181,17,casework)
        for(let i=-4;i<=4;i++)T.block(x+.47,6.5,i*2,.053,1.01,.057,rust)
        T.block(x+.47,7.49,0,.06,.082,16,rust)
        for(let i=0;i<2;i++)wire(T.p(x+i*.21,6.31,1.04),T.p(x+i*.21,3.36,1.04),.042,steel)
        T.block(x+.11,3.116,1.04,.439,.292,.34,amber)
        T.arc(x+.11,2.991,1.166,.199,.051,ink,0,9,1.565,4.62)
      }
      pendant(T,1.74,5.07,-1.74,H,rose,1)
    },
    'Bonded store'({A,B,E,L,T,H}) {
      palletRack(L,-.82,15,5.51)
      palletRack(E,.66,14.25,4.83)
      for(let i=-1;i<=1;i++)cableReel(A,i*.923,.059,.37,.882,i?cedar:teal)
      prop('parts-rack',...B.p(.446,.058,-.05),1.21,pi)
      prop('drum',...B.p(-.936,.058,-.046),1.20,pi)
      for(let j=0;j<8;j++)T.block(-4+j*1.26,H-.576,3,.57,.13,3.99,tint(ice,.28),1)
      droop(T,[-7,H-.33,-3],[8,H-.25,-3],2.146,.048)
      pendant(T,4.5,3.197,-5.3,H,rose,2)
    },
    'Cold bunker'({A,B,E,L,T,H}) {
      for(let i=-2;i<=2;i++) {
        const x=i*2.123
        E.block(x,.14,.11,2.017,3.51,.182,silver)
        E.face(x,1.905,.211,1.841,3.173,teal)
        E.face(x,2.116,.219,1.498,1.929,ink)
        E.face(x,2.116,.228,1.355,1.831,tint(mint,.383),1)
        for(let j=0;j<12;j++) {
          const u=x-.616+j*.109
          tri(E.p(u-.06,3,.241),E.p(u+.065,3,.241),E.p(u,2.9-.476*((i+j+3)*7%11)/11,.241),silver,E.n)
        }
        for(let p=0;p<4;p++)E.face(x,.57+p*.095,.221,1.434,.048,ink)
        E.face(x+.595,3.31,.237,.223,.073,i===1?rose:lime,1)
      }
      prop('vent-box',...L.p(-1.35,1.3,.132),1.299,pi*.5)
      chart(A,-.756)
      A.block(.528,.07,-.054,1.32,.264,.938,steel)
      for(let i=-2;i<=2;i++) {
        const x=.528+i*.21
        drum(A.p(x,.335,.078),.079,.079,.264,i?teal:mint,i?0:1,8)
        drum(A.p(x,.594,.078),.089,.089,.068,silver,0,8)
      }
      coilRack(B,0,.057,.36,2.377)
      for(let i of [-1,1]) {
        T.block(i*3.42,H-.723,0,.865,.436,14.67,steel,3)
        for(let k=-3;k<=3;k++)T.block(i*3.42,H-.773,k*2,.986,.547,.101,ink)
      }
    },
    'Kestrel barn'({A,B,E,L,T,H}) {
      for(let d of [-1,1]){
        T.block(d*6.58,3.732,0,4.187,.195,14.574,cedar)
        for(let j=-3;j<=3;j++)T.block(d*6.58,3.916,j*1.87,3.121,1.175,1.736,j%2?hemp:cedar,3)
      }
      wheel(E,.616,2.386,.199,1.866,rust)
      wheel(E,-3.056,1.496,.199,.673,hemp)
      belt(E,.616,2.386,1.823,-3.056,1.496,.658)
      for(let k=-2;k<=2;k++) {
        L.block(k*1.113,.139,.164,1,1.64,.19,cedar)
        for(let j=0;j<4;j++)L.face(k*1.113,.373+j*.369,.276,.214,.046,brass)
      }
      chart(A,-.568)
      keyboard(A,-.545,.512,.738)
      for(let j of [0,1]){
        const anchor=.39+j*.62
        drum(A.p(anchor,.067,0),.269,.297,.569,hemp,0,7)
        drum(A.p(anchor,.636,0),.295,.067,.143,hemp,0,7)
      }
      generator(B,0,-.113,.068,2.626,cedar)
      for(let j=0;j<3;j++){
        wire(T.p(j-.16,H-.2,2),T.p(j-.16,3.278+j*.345,2),.027)
        T.arc(j,3.278+j*.345,2,.179,.046,steel,0,8,pi,3.842)
      }
    },
    'Exchange'({A,B,E,L,T,H}) {
      E.face(0,1.934,.237,7.464,3.788,ink)
      for(let j=0;j<2;j++)for(let i=-1;i<=1;i++)
        crt(E,i*2.384,.329+j*1.752,.251,2.17,i%3?steel:hemp,
          i===0&&j===1?[.674,1,.709]:tint(ice,.105),i===0&&j===1?3:4,true)
      for(let i=0;i<3;i++) {
        crt(A,(i-1)*.923,.062,.229,.808,i?enamel:cedar,i?mint:rose,i+1)
        keyboard(A,(i-1)*.923,.47,.723)
        network(L,i*1.641-1.641,.241,1.571,2.516)
      }
      for(let i=-3;i<=3;i++)B.block(i*.425,.049,0,.041,1.31,.059,steel)
      for(let i=0;i<6;i++)B.block(0,.069+i*.274,0,2.58,.04,.06,steel)
      B.block(0,.223,.26,2.83,.073,.068,violet,1)
      T.arc(1.23,4.038,-3.277,.924,.081,rose,1,24)
      wire(T.p(1.23,4.98,-3.277),T.p(1.23,H,-3.277),.042)
    },
    'Pump house'({A,B,E,L,T,H}) {
      pipework(E,-2.057,3.75,H,teal)
      pump(E,1.853,1.966,1.53,red)
      wheel(E,-2.05,1.574,.222,.773,red)
      for(let j=0;j<4;j++)cabinet(L,j*1.274-1.911,.48,1.201,2.295,j===1?rose:mint)
      prop('generator',...A.p(-.639,.058,-.004),1.224)
      prop('pipe-elbow',...A.p(.799,.058,.169),.958)
      coilRack(B,0,.07,.296,2.462)
      droop(B,[-1,.61,.318],[1.12,.63,.318],.563,.046)
      pendant(T,1.731,3.272,1.15,H,amber,2)
    },
    'Drain works'({A,B,E,L,T,H}) {
      for(let i of [-1,1]){
        pump(E,i*2.817,3.149,2.331,i>0?rust:steel)
        pipework(L,i*3.635,2.414,H,teal)
        T.block(i*5.76,5.572,0,2.1,.368,16.36,casework)
        T.block(i*4.787,5.776,0,.084,.039,16.36,tint(mint,.46),1)
      }
      for(let i=-2;i<=2;i++)
        T.block(i*1.548,H-.604,-3.2,1.32,.18,3.551,tint(mint,i===1?.123:.289),1)
      wheel(L,0,1.61,.215,.899,red)
      coilRack(B,0,.079,.378,2.196)
      prop('pipe-elbow',...A.p(-.664,.058,.199),1.161)
      prop('pipe-elbow',...A.p(.664,.058,.199),1.161)
    },
    'Marsh barn'({A,B,E,T,H}) {
      for(let i of [-1,1])barrel(A,i*.906,.055,-.045,.419,rust,true)
      prop('drum',...A.p(0,.058,-.045),1.107,.156)
      cableReel(B,-.578,.054,.379,1.361,teal)
      B.block(.719,.056,.196,.749,.042,.486,enamel)
      B.block(.713,.096,.217,.032,.018,.432,ink)
      wheel(E,-1.75,2.915,.217,1.347,brass)
      wheel(E,1.421,1.274,.213,.571,rust)
      belt(E,-1.75,2.915,1.31,1.421,1.274,.551)
      // Reed mats of different length, bound to a rail above the aisle.
      for(let i=0;i<3;i++){
        const x=i*3.83-3.83,z=-1.91+i*.477
        T.block(x,H-.575,z,3.49,.106,.127,lead)
        for(let s of [-1,1])wire(T.p(x+s*1.375,H,z),T.p(x+s*1.375,H-.52,z),.052)
        for(let j=0;j<7;j++){
          const h=1.79+.586*sin(j*19.78+i)
          T.block(x+(j-3)*.437,H-.54-h,z,.409,h,.085,tint(hemp,.48+j*.046))
        }
        T.face(x,H-1.38,z+.064,3.137,.081,cedar)
      }
      droop(T,[5,H,2.73],[.9,H,3.18],1.06,.043)
      pendant(T,5,3.117,2.73,H,rose,2)
    },
    'Red sluice'({A,B,E,L,T,H}) {
      pipework(E,0,2.817,H,steel)
      wheel(E,0,1.92,.226,1.655,tint(red,.678),8,true)
      for(let s of [-1,1]){
        exhaust(E,s*3.757,1.63,1.939,1.122)
        cabinet(L,s*1.013,.68,1.717,2.393,s===1?rose:ice)
        T.block(s*3.94,H-.739,0,.907,.416,12.228,steel)
      }
      coilRack(A,.277,.067,.227,1.768)
      drum(A.p(-1,.057,0),.289,.289,.147,ink)
      drum(A.p(-1,.198,0),.181,.131,.357,red,1,8)
      drum(A.p(-1,.545,0),.138,.126,.045,ink,0,8)
      chart(B,-.644)
      B.body(.615,.574,.247,.956,1.014,.56,teal)
      B.arc(.615,.669,.271,.317,.321,ink)
      for(let i=-2;i<=2;i++)B.face(.615,.669+.105*i,.284,.618-.058*Math.abs(i),.054,steel)
      B.face(.615,.239,.283,.196,.062,ice,1)
    },
    'Pine lodge'({A,B,E,L,H}) {
      bedding(B,0,red)
      // Only this set receives a signal. Draw just above its inset CRT,
      // with the bottom of the screen at the GL framebuffer's zero row.
      const set=A.p(-.654,.058,-.012), scale=1.22, yaw=.208
      prop('television',...set,scale,yaw)
      const glass=surface(...set,sin(yaw),cos(yaw))
      const screen=([u,v])=>glass.p(scale*(-.067+(u-.5)*.452),scale*(.34+(v-.5)*.392),scale*.35)
      // Match the television's octagonal bezel with three strips. No
      // fragment discard on a shader shared by the whole district.
      for(const [a,b,c,d] of [[.15,0,0,.17],[0,.17,0,.83],[0,.83,.15,1]]){
        const uv=[[a,b],[1-a,b],[1-c,d],[c,d]]
        decal(uv.map(screen),[sin(yaw),0,cos(yaw)],44,uv)
      }
      A.body(.614,.375,.183,.927,.627,.411,hemp)
      A.face(.614,.52,.198,.802,.114,ink)
      A.face(.553,.52,.212,.041,.092,amber,1)
      for(let j=0;j<3;j++)A.face(.417,.168+j*.082,.21,.401,.035,ink)
      A.arc(.883,.271,.209,.112,.12,ink)
      wire(A.p(.908,.61,-.017),A.p(1.236,1.152,-.017),.027,silver)
      for(let j of [-1,1]){
        const x=.287+j*.215
        drum(A.p(x,.057,.442),.092,.121,.231,enamel,0,8)
        drum(A.p(x,.284,.442),.101,.101,.009,ink,0,8)
        A.arc(x+.11,.192,.457,.069,.021,enamel,0,6,-pi*.5,pi)
      }
      // Antlers and two lengths of coax above the bed.
      for(let s of [-1,1]){
        E.line(.07*s,1.745,1.869*s,2.731,.189,.205,hemp)
        for(let i=0;i<3;i++){
          const x=.573+.611*i,y=2.061+.325*i
          E.line(s*x,y,s*(x+.138+i*.164),y+.917-.164*i,.194,.138,enamel)
        }
      }
      E.arc(0,1.774,.223,.35,.35,cedar,0,7)
      droop(E,[-2.22,3,.24],[1.345,2.887,.24],1.042,.055,ink)
      droop(E,[-1.294,2.751,.25],[2.184,3.043,.25],1.269,.041,ink)
      L.block(0,.13,.103,1.612,1.973,.196,lead)
      L.block(0,2.088,.122,.453,H-2.09,.172,steel)
      L.face(0,1.137,.212,1.296,.947,ink)
      L.face(0,1.137,.222,1.017,.718,tint(amber,.663),1)
      for(let i=-1;i<=1;i++)L.face(i*.285,1.137,.237,.063,.794,lead)
    },
    'Saw mill'({A,B,E,L,T,H}) {
      palletRack(L,0,9,4.355,true)
      wheel(E,-1.58,2.498,.208,1.899,steel,7)
      wheel(E,2.65,1.745,.203,.818,teal,5)
      belt(E,-1.58,2.498,1.885,2.65,1.745,.786)
      exhaust(E,2.65,3.163,3.106,1.077)
      for(let i=-1;i<=1;i++) {
        const x=.888*i,r=i?.319:.424
        A.body(x,.056+r,.579,2*r,2*r,1.154,cedar)
        A.arc(x,.056+r,.593,.927*r,r,hemp)
        A.arc(x,.056+r,.604,.62*r,.11*r,cedar)
      }
      prop('generator',...B.p(0,.058,-.05),1.49,pi)
      T.block(3.947,H-.952,0,.971,.674,14.186,tint(steel,.67))
      for(let s of [-1,1]) {
        T.block(3.947,H-1.383,4*s,1.487,.594,1.797,casework)
        T.block(3.947,H-1.51,4*s,1.82,.179,2.141,lead)
      }
      T.block(-3.121,H-1.142,0,.087,.109,9.714,tint(lime,.463),1)
    },
    'Ferry shed'({A,B,E,L,T,H}) {
      prop('television',...A.p(-.752,.058,-.043),1.215)
      // The right side of A carries the working phone in dress-marsh.
      bedding(B,0,teal)
      for(let i=-1;i<=1;i++)lifebelt(E,i*2.484,2.134-i*.142,.933)
      droop(T,[-4.818,H-.1,-2.652],[4.612,H-.1,-2.735],1.323,.069,hemp)
      // A rack of forgotten oilskins.
      L.block(0,3.345,.115,5.746,.091,.189,steel)
      for(let j=-1;j<=1;j++){
        const x=1.667*j,c=[teal,hemp,cedar][j+1]
        L.arc(x,3.131,.214,.216,.037,silver,0,9,-pi*.5,pi*1.65)
        L.body(x,2.077,.199,.983,1.941,.144,c)
        for(let s of [-1,1])L.line(x+s*.433,2.91,x+s*.703,1.722,.212,.229,c)
        L.face(x,1.43,.222,.992,.092,enamel)
        L.face(x,2.079,.232,.035,1.893,lead)
      }
    }
  }

  // Leave the door walls and the opening between desks completely clear.
  // The only geometry at eye level sits on the two existing cargo volumes
  // or within a player's radius of a continuous side wall.
  const fixtures={
    'Relay 09':[mint,0], 'Spindle works':[amber,1], 'Bonded store':[ice,0],
    'Cold bunker':[lime,2], 'Kestrel barn':[amber,1], 'Exchange':[violet,0],
    'Pump house':[mint,0], 'Drain works':[ice,0],
    'Marsh barn':[mint,2], 'Red sluice':[amber,2], 'Pine lodge':[amber,1],
    'Saw mill':[tint(amber,.289),1], 'Ferry shed':[red,2]
  }
  for(const r of W.rooms) {
    const key=r.name==='Tithe barn'?(silt?'Marsh barn':'Kestrel barn'):r.name
    if(!rooms[key])continue
    const [a,b]=W.walls.filter(w=>w.kind==='cargo'&&W.inside(w,r)).sort((a,b)=>a.x-b.x)
    if(!a||!b)throw Error('Missing cargo tops in '+key)
    const A=surface(a.x,a.h,a.z),B=surface(b.x,b.h,b.z,0,-1)
    const E=surface(r.x+r.w/2-.228,0,r.z,-1,0),L=surface(r.x-r.w/2+.228,0,r.z,1,0)
    const T=surface(r.x,0,r.z),H=r.h-.074,R=Math.hypot(r.w,r.d)*.5
    const [light,style]=fixtures[key]
    batch(r.x,r.z,R,()=>{
      for(let S of [A,B]){
        S.block(0,.006,0,2.996,.051,1.382,casework)
        S.face(0,-.144,.708,2.946,.156,ink)
        S.face(-.944,-.144,.715,.716,.051,tint(light,.448),1)
      }
      const ceiling=key==='Spindle works'?5.23:3.17
      const lens=[ice,rose,[.52,.91,.674],amber][r.fixture]
      pendant(T,0,ceiling,0,H,lens,style)
      if(key==='Relay 09'||key==='Bonded store')
        pendant(T,a.x-r.x,Math.min(H-.841,3.255),a.z-r.z+.191,H,light,style)
    })
    batch(r.x,r.z,R,()=>rooms[key]({A,B,E,L,T,H}),1)
  }
}
