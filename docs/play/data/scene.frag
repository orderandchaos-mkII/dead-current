#ifndef GROUND_SPAN
#define GROUND_SPAN 192.0
#endif
in vec3 P,inkRGB,N;
  in float aboveGround;
  flat in int material;
  flat in int finishCode;
  // tools/studio-rs/src/mesh_builder/finishes.rs. Zero keeps the original
  // untagged meshes, dynamic actors and inventory previews on their own path.
  const int PAINT=1,TIMBER=2,STONE=3,CLOTH=4,RUBBER=5,LEAF=6,GLASS=7,METAL=8,BOARDS=9,CANOPY=10;
  uniform vec3 eye;
  uniform vec4 rot;
  uniform vec2 cant;
  uniform vec2 lens,res;
  uniform sampler2D tex,shade,lodgeSignal,basins;
  uniform bool industrial;
  uniform float fogClock;
  uniform vec4 windFront; // direction, cloud edge and transition width
  uniform vec4 squall; // outgoing and incoming cloud cover, glass tint, aurora
  uniform vec4 strikeGlow; // source bearing, flash envelope, wind strength
  uniform vec2 rainfall; // shared waterline, nearby rain strength (zero on Eco)
  uniform vec4 lodgeLive, floorScar, showroom;
  uniform float coordScale;
  uniform vec4 blackoutField;
#ifdef GL_ES
  precision highp sampler2DArray;
#endif
  uniform sampler2DArray prints,lootPaint,spatter,wallInk,floorFinish,scraps;
  uniform bool floorDetail;
  uniform highp int detailTier;
  uniform float time,flash,torch,flare;
  uniform vec4 muzzleLight;
  uniform vec3 muzzleAxis,muzzleDye;
  uniform vec3 muzzleBounds[32];
  uniform int muzzleCount;
  // Slab intersections on the segment from the bore to this receiver.
  // The endpoint sits just above the face so a lit wall cannot shadow itself.
  bool muzzleVisible(vec3 reach){
    vec3 inv=mix(vec3(-1.),vec3(1.),step(vec3(0.),reach))/max(abs(reach),vec3(.00001));
    for(int i=0;i<16;i++){
      if(i>=muzzleCount)break;
      vec3 a=muzzleBounds[2*i]*inv,b=muzzleBounds[2*i+1]*inv;
      vec3 lo=min(a,b),hi=max(a,b);
      if(max(max(lo.x,lo.y),max(lo.z,0.))<min(min(hi.x,hi.y),min(hi.z,1.)))return false;
    }
    return true;
  }
  uniform vec4 lights[4],portable[2],cones[2];
#ifdef GL_ES
  uniform highp sampler2DShadow casterDepth;
#else
  uniform sampler2DShadow casterDepth;
#endif
  uniform vec4 skyTile,castLamp;
  uniform float castMix;
  uniform vec3 liveTile;
  uniform vec2 castSlope;

  // Pair neighbouring taps into hardware bilinear comparisons. Slide the
  // weights with the projected texel fraction so the penumbra stays still
  // when the camera moves. Medium and High cover 3x3 texels in four
  // samples, Ultra and Cinematic cover a 5x5 tent in nine.
  float occlusion(vec2 ndc,float depth,vec2 tile){
    float rim=max(abs(ndc.x),abs(ndc.y));
    if(rim>=.985)return 0.;
    float side=float(textureSize(casterDepth,0).x);
    vec2 at=(ndc*.25+tile)*side-.5;
    vec2 f=fract(at),origin=floor(at)+.5;
    float wide=detailTier>=2?1.:0.;
    vec2 a=2.+wide-(1.+wide)*f,b=1.+(1.+wide)*f;
    vec2 lo=(origin-wide-(1.-f)/a)/side;
    vec2 hi=(origin+1.+wide+f/b)/side;
    float visible=a.x*a.y*texture(casterDepth,vec3(lo,depth))
                 +b.x*a.y*texture(casterDepth,vec3(hi.x,lo.y,depth))
                 +a.x*b.y*texture(casterDepth,vec3(lo.x,hi.y,depth))
                 +b.x*b.y*texture(casterDepth,vec3(hi,depth));
    if(detailTier>=2) {
      vec2 mid=(origin+.4+.2*f)/side;
      float crossTaps=a.x*texture(casterDepth,vec3(lo.x,mid.y,depth))
                     +b.x*texture(casterDepth,vec3(hi.x,mid.y,depth))
                     +a.y*texture(casterDepth,vec3(mid.x,lo.y,depth))
                     +b.y*texture(casterDepth,vec3(mid.x,hi.y,depth));
      visible=(visible+5.*crossTaps+25.*texture(casterDepth,vec3(mid,depth)))/81.;
    }else visible/=9.;
    return (1.-visible)*(1.-smoothstep(.80,.985,rim));
  }
  float skyShade(vec3 p,vec3 n){
    p+=n*.022;
    vec2 at=p.xz-p.y*castSlope;
    float depth=.5-p.y/128.-.00008;
    float shade=occlusion((at-skyTile.xy)*skyTile.z,depth,vec2(.25));
    if(skyTile.w>0.)shade=max(shade,occlusion((at-liveTile.xy)*liveTile.z,depth,vec2(.75,.25)));
    return shade;
  }
  // Approximate the opening of a local fixture with mirrored points on
  // a disc. Both patterns keep their centre of mass on the light axis.
  float lampVisibility(vec3 at,vec3 u,vec3 v){
    const vec2 taps[8]=vec2[8](
      vec2(.061,-.544),vec2(-.399,.703),vec2(-.544,-.061),vec2(-.703,-.399),
      vec2(-.336,.371),vec2(-.254,-.458),vec2(.829,-.189),vec2(-.245,-.824));
    float seen=texture(casterDepth,at);
    int pairs=detailTier>=2?8:4;
    for(int i=0;i<pairs;i++){
      vec3 d=taps[i].x*u+taps[i].y*v;
      seen+=texture(casterDepth,at-d)+texture(casterDepth,at+d);
    }
    return seen/float(1+2*pairs);
  }
  float lampShade(vec3 p,vec3 n){
    vec3 d=p+.019*n-castLamp.xyz;
    float height=-d.y;
    if(height<.26 || height>=16.)return 0.;
    vec2 at=.21875*d.xz/height;
    float rim=max(abs(at.x),abs(at.y));
    if(rim>=.985)return 0.;
    float depth=(64.-16./height)/63.-.00008;
    // Match the depth of the receiving plane at each tap. Otherwise a
    // larger filter mistakes a sloping wall for an intervening object.
    float facing=dot(n,d);
    vec2 slope=-(16./(63.*.21875))*n.xz*sign(facing)/max(abs(facing),.08);
    float radius=.21875*min(.072+.009/height,.19/height);
    radius=min(radius,.996-rim);
    vec3 u=vec3(.25,0.,slope.x)*radius,v=vec3(0.,.25,slope.y)*radius;
    vec3 sampleAt=vec3(at*.25+vec2(.25,.75),depth);
    float visible=lampVisibility(sampleAt,u,v);
    if(skyTile.w>0.)visible=min(visible,lampVisibility(sampleAt+vec3(.5,0.,0.),u,v));
    return (1.-visible)*(1.-smoothstep(.80,.985,rim));
  }
#ifdef DISTRICT_TRIAL
  uniform vec4 tubeLevels[32],cableArc,mirrorLights[16],garden[4];
#endif
  // Fixed depth projections for up to twelve nearby standards. Each
  // projection uses twice the focal length of the live lamp, letting a
  // small tile resolve a car wheel or the corner of a loading bay.
  uniform int poleCount;
  uniform vec4 poleBulbs[12],poleAim[12],poleOverlap;
#ifdef GL_ES
  uniform highp sampler2DShadow poleDepth;
#else
  uniform sampler2DShadow poleDepth;
#endif
  float poleVisibility(vec3 delta,vec3 n,float tile) {
    vec3 d=delta+n*.036;
    float h=-d.y;
    if(h<=.25 || h>=15.9)return 0.;
    vec2 at=.4375*d.xz/h;
    if(max(abs(at.x),abs(at.y))>.951)return 0.;
    vec2 base=vec2(mod(tile,4.),floor(tile*.25));
    vec3 lookup=vec3((base+.5+.5*at)*.25,(64.-16./h)/63.-.00011);
    float open=textureLod(poleDepth,lookup,0.);
    if(detailTier<2)return open;
    float facing=dot(n,d);
    vec2 slope=-(16./(63.*.4375))*n.xz*sign(facing)/max(abs(facing),.18);
    float r=.0096;
    vec3 dx=vec3(.125,0.,slope.x)*r,dy=vec3(0.,.125,slope.y)*r;
    float more=textureLod(poleDepth,lookup+dx,0.)+textureLod(poleDepth,lookup-dx,0.)
              +textureLod(poleDepth,lookup+dy,0.)+textureLod(poleDepth,lookup-dy,0.);
    return (2.*open+more)/6.;
  }
  // The swan-neck throws along the street with a shorter heel behind
  // the kerb. A work lamp aims out over the apron, down from its visor.
  float poleFootprint(vec3 d,vec3 aim){
    vec2 slope=d.xz/max(.25,-d.y);
    float forward=dot(slope,aim.xy);
    float along=dot(slope,vec2(-aim.y,aim.x));
    vec2 shape=vec2(along,forward-mix(.38,.78,aim.z));
    shape/=mix(vec2(2.09,1.34),vec2(1.52,1.25),aim.z);
    float cut=mix(dot(shape,shape),dot(shape*shape,shape*shape),.56*aim.z);
    return 1.-smoothstep(.09,1.,cut);
  }
  uniform vec4 aperture,fall;
  uniform vec3 shaftHue;
  uniform float night,vision,interior,thermal;
  uniform int fogCount;
  uniform vec4 fogVolumes[12];
  uniform int mode;
  out vec4 color;
  float noise(vec2 p){return texture(tex,p/128.).r;}
  // A surface gradient from the existing filtered relief. Millimetres stay
  // consistent across rotated faces, and the height mips suppress distant
  // sparkle. Keep the geometric normal for shadow bias and water coverage.
  vec3 reliefNormal(vec3 p,vec3 normal,float heightMM,float reach){
    vec3 dx=dFdx(p),dy=dFdy(p);
    vec3 across=cross(dy,normal),along=cross(normal,dx);
    float area=dot(dx,across);
    vec3 slope=(dFdx(heightMM)*across+dFdy(heightMM)*along)*.001;
    float scale=sign(area)*inversesqrt(max(1.e-20,area*area+6.25*dot(slope,slope)));
    return normalize(normal-(scale*reach)*slope);
  }
  // A second, finer print on hard surfaces. Project in metres in the
  // closed-door frame. Use explicit mips since the work stops at a range
  // and pixel-footprint boundary. The last mip fades out with the relief.
  float closePrint(vec2 p,bool steel,bool upright,float pixel,float reach,
                   float wash,float grain,float rain,inout vec3 base,inout float mm){
    // Long scores across rolled steel. Skew the crushed stone against the
    // underlying slab so the joints keep their scale and alignment.
    vec2 uv=steel?vec2(.294*p.x,.61*p.y+.037*p.x):
                  mat2(.45,.32,-.32,.45)*p;
    uv+=vec2(.038,-.025)*wash;
    vec3 stock=vec3(uv,steel?6.:7.);
    float mip=log2(max(1.,pixel*202.));
    vec3 print=textureLod(wallInk,stock,mip).rgb;
    float tooth=print.r-(steel?.631:.579);
    float cut=smoothstep(.075,.252,-tooth+.13*print.g);
    float tip=smoothstep(.057,.186,tooth);
    float loss=steel?smoothstep(.24,.61,print.g)*(1.-print.b):0.;
    float ink=reach*(.37+.63*smoothstep(.29,.69,wash+.26*(grain-.5)));
    base*=1.+ink*(.92*tooth-cut*vec3(.31,.26,.18));
    base=mix(base,vec3(.249,.102,.074),.69*loss*ink);
    base+=ink*tip*(steel?vec3(.102,.136,.156):vec3(.063,.054,.039));
    mm+=ink*((steel?2.4:3.7)*tooth-.46*cut);
    // Signed change to film breakup. This never moves the flood line.
    float retention=ink*(steel?.56-print.b:print.b-.38);
    if(detailTier>=2){
      // Mineral tracks down a wall, dragged grit on a horizontal face.
      // The offset lip catches the old chalk before the centre gets wet.
      vec2 rake=upright?vec2(16.1,.81):vec2(1.94,11.3);
      float track=textureLod(tex,(p*rake+.51*grain)/128.,0.).r;
      float tide=.54*track+.31*wash+.15*grain-.12*tooth;
      float core=smoothstep(.59,.721,tide);
      float lip=1.-smoothstep(.0,.038+.36*pixel,abs(tide-.571));
      base*=1.-reach*core*(vec3(.214,.193,.158)+rain*vec3(.117,.071,.014));
      base+=reach*lip*(1.-.86*rain)*vec3(.036,.029,.019);
      mm+=reach*(.24*lip-.77*core);
      retention+=reach*(.36*core-.085*lip);
    }
    if(detailTier>=3 && pixel<.036){
      // Ink on the lower bank of a chip, a broken warm line above. Read
      // the same cut a few millimetres away, never a screen-space neighbour.
      float relief=print.r-textureLod(wallInk,stock+vec3(.0036,-.0051,0.),mip).r;
      float edge=ink*(1.-smoothstep(.006,.036,pixel));
      float bite=smoothstep(.044,.211,-relief);
      float fleck=smoothstep(.065,.24,relief);
      float cavity=smoothstep(.16,1.73,-mm);
      base*=1.-edge*(bite+.64*cavity)*vec3(.41,.35,.21);
      base+=edge*fleck*mix(vec3(.092,.073,.055),vec3(.056,.081,.106),rain);
      mm+=edge*relief*1.4;
    }
    return retention;
  }
  // One impact per skewed cell. Both crests die inside the cell, so there
  // is no neighbour search, ripple buffer, or need to simulate the surface.
  float rainRings(vec2 p,float footprint) {
    vec2 q=vec2(.80*p.x+.60*p.y,.80*p.y-.60*p.x)*1.68;
    float seed=textureLod(tex,(floor(q)+.5)/128.,0.).r;
    float age=time*(.95+.84*seed)+seed*11.;
    float t=fract(age);
    // Drift the next impact within the cell once its predecessor dies.
    vec2 d=fract(q)-.5+.28*(fract(seed*vec2(13.,31.)+floor(age)*vec2(.381,.719))-.5);
    float r=length(d);
    float wave=r-(.209+.108*seed)*t;
    float span=.016+min(.043,footprint);
    float crest=1.-smoothstep(.003,span,abs(wave));
    float trough=1.-smoothstep(.0,span*1.17,abs(wave+.028));
    float spark=(1.-smoothstep(.01,.034,r))*(1.-smoothstep(.03,.15,t));
    float side=.58+.42*dot(d/(r+.01),vec2(-.6,.8));
    return (2.1*spark+side*(crest-.32*trough))*(1.-t*t)*rainfall.y*
           (.29+.71*seed)*(.019/span);
  }
  vec3 amber=vec3(1.,.38,.105);
  vec3 cold=vec3(.21,.655,.92);
  vec3 rose=vec3(1.,.135,.57);
  vec3 lime=vec3(.404,.848,.594);
  vec3 violet=vec3(.585,.071,1.);
  vec3 lampTint(float gel){
    return gel<0.?cold:gel<1.5?rose:gel<3.5?lime:gel<5.5?amber:violet;
  }
  float lampPower(float gel){
    return gel<1.5?abs(gel):gel<3.5?gel-2.:gel<5.5?gel-4.:gel-6.;
  }
  // Clip a camera ray to the visible portion of each smoke volume. The
  // chord also works from inside the cloud and stops at nearer geometry.
  // No depth copy or ray march. Only intersected volumes sample the noise.
  float capsuleSmoke(vec3 ray,float reach,out vec3 dye){
    float extinction=0.,curl=0.;
    for(int i=0;i<fogCount;++i){
      vec4 cloud=fogVolumes[i];
      vec3 scale=vec3(1.,min(abs(cloud.w)*.60,1.54),1.);
      vec3 axis=ray*scale,off=(cloud.xyz-eye)*scale;
      float inv=1./max(.00001,dot(axis,axis));
      float mid=dot(axis,off)*inv;
      vec3 miss=off-axis*mid;
      float span=cloud.w*cloud.w-dot(miss,miss);
      if(span<=0.)continue;
      float halfLen=sqrt(span*inv);
      float start=max(0.,mid-halfLen),end=min(reach,mid+halfLen);
      // A negative radius denotes a room. Leave outdoor smoke free to rise.
      if(cloud.w<0. && abs(ray.y)<.0001){
        if(abs(cloud.y-eye.y)>1.245)continue;
      }else if(cloud.w<0.){
        vec2 limits=(vec2(cloud.y-eye.y)+vec2(-1.245,1.245))/ray.y;
        start=max(start,min(limits.x,limits.y));
        end=min(end,max(limits.x,limits.y));
      }
      if(end<=start)continue;
      // Anchor texture to the cloud itself. Sampling against the depth of
      // a hidden actor would imprint its silhouette onto opaque smoke.
      vec3 point=eye+ray*(start+min(1.65,halfLen*.61));
      vec2 uv=vec2(point.x+.37*point.z,point.y-.38*point.z);
      float sheet=textureLod(tex,(uv*1.42-vec2(.29,.43)*time)/128.,0.).r;
      vec2 roll=vec2(point.z+.46*point.y,point.x+.66*point.y);
      float fold=textureLod(tex,(roll*2.24+sheet*1.34+vec2(-.25,.16)*time)/128.,0.).r;
      float detail=textureLod(tex,(uv*6.64+fold*2.31+vec2(.21,-.65)*time)/128.,0.).r;
      float billow=sheet*.43+fold*.39+detail*.18;
      float edge=smoothstep(.053,.56,span/(cloud.w*cloud.w)+(billow-.5)*.716);
      float amount=(end-start)*edge*(1.26+billow*.93);
      curl+=amount*billow;
      extinction+=amount;
      if(extinction>8.)break;
    }
    float f=curl/max(.0001,extinction);
    dye=mix(vec3(.12,.155,.222),vec3(.479,.605,.617),f);
    dye+=vec3(.036,.063,.05)*smoothstep(.57,.72,f);
    dye*=1.-.78*night*(1.-vision)+.35*flash+.083*torch;
    return 1.-exp(-extinction);
  }
  // Venn's off-air demonstration loop. Each receiver drifts on its own
  // timebase. Only the tube faces pay for the interference and scan lines.
  vec3 shopCRT(vec3 address, vec3 phosphor) {
    vec2 p=address.xy*(2./255.)-1.;
    vec2 q=p*(1.+.066*p.yx*p.yx);
    float glass=1.-smoothstep(.96,1.005,max(abs(q.x),abs(q.y)));
    float setID=floor(address.z+.5), channel=mod(setID,5.);
    float drift=fract(setID*.62171);
    float field=floor(time*19.+drift);
    float snow=textureLod(tex,(floor(q*vec2(108.,81.))+vec2(19.,41.)*field+setID)/128.,0.).r-.5;
    float bar=abs(fract(.5*q.y+time*(.09+.045*drift)+drift)-.5);
    float bend=1.-smoothstep(.003,.078,bar);
    q.x+=bend*(.085+.06*snow)+.007*snow;
    float raster=1.-smoothstep(.006,.026,fwidth(q.y));
    float scan=1.+.124*raster*cos(q.y*293.);
    float image=.43+.34*snow;
    vec3 light=phosphor;
    if(channel<1.) {
      // The shore camera still has sync, but the horizon is wrong.
      float horizon=.21+q.x*.067;
      image+=.36*smoothstep(horizon-.03,horizon,q.y)+.079*sin(q.y*55.+snow);
      vec2 post=q-vec2(.24+.17*sin(time*.43),.055);
      float shadow=1.-smoothstep(.04,.061,abs(post.x)+.039*abs(post.y));
      image*=1.-.844*shadow*(1.-smoothstep(.26,.31,abs(post.y)));
    } else if(channel<2.) {
      float k=floor((q.x+1.)*3.5);
      light=mix(light,vec3(.53)+.47*cos(k*1.64+vec3(.4,2.6,4.1)),.63);
      image+=.27-.51*step(.4,q.y);
    } else if(channel<3.) {
      vec2 ring=q*vec2(1.333,1.);
      float t=abs(length(ring)-.61);
      image=.136+.12*snow+.66*(1.-smoothstep(.018,.055,t));
      image+=.34*(1.-smoothstep(.009,.026,min(abs(q.x),abs(q.y))));
    } else if(channel<4.) {
      image+=.32*snow+.11;
    } else {
      image=.085+.07*snow+.29*(1.-smoothstep(.035,.054,abs(q.y+.56)));
    }
    vec3 signal=light*image*scan+vec3(.72,.205,.37)*bend*(.75+snow*.44);
    // A dull reflected highlight remains on the curved face of the glass.
    return vec3(.012,.019,.04)+glass*(signal*(1.-.19*dot(p,p))+
      vec3(.07,.092,.11)*(1.-smoothstep(.001,.13,abs(q.y+.76+.09*q.x))));
  }
  vec3 lodgeCRT(vec2 uv) {
    vec2 glass=uv*2.-1.;
    float edge=abs(glass.x)+abs(glass.y);
    float mask=1.-smoothstep(1.66,1.72,edge);
    float field=floor(20.*time);
    float grain=noise(uv*vec2(192.,144.)+vec2(15.,21.)*field)-.5;
    // On the monitor inside the camera's own view only a single trace
    // remains. Never sample another frame through the same monitor.
    if(lodgeLive.w==0.)
      return mask*(vec3(.027,.052,.078)+lime*(.62*(1.-smoothstep(.015,.036,abs(glass.y)))+.065*grain));
    vec2 p=uv+.019*glass*dot(glass,glass);
    float roll=1.-smoothstep(.015,.088,abs(fract(p.y-.145*time)-.5));
    p.x+=.006*roll*sin(p.y*197.+field);
    float luma=valueOf(texture(lodgeSignal,p).rgb);
    float echo=valueOf(texture(lodgeSignal,p-vec2(.021,0.)).rgb);
    float scan=p.y*72.;
    float lines=1.-.22*cos(scan*6.283185)*(1.-smoothstep(.27,.62,fwidth(scan)));
    vec3 phosphor=vec3(.038,.084,.119)+vec3(.4,.94,.72)*smoothstep(.027,.50,luma);
    phosphor+=vec3(.365,.034,.138)*clamp(6.*(echo-luma),0.,1.);
    float fade=1.-.155*dot(glass,glass);
    return mask*fade*((phosphor+.11*grain)*lines+.072*roll);
  }
  // Clip a ray against a sheared rectangular prism in the window's
  // local space. One evaluation gives both the air column and its pool
  // of light. No ray marching, depth copy, history or extra render target.
  vec3 shaft(vec3 ray,float lengthToSurface,float day,float dust) {
    vec3 halfBox=vec3(aperture.w,aperture.y*.5,fall.z);
    vec3 from=eye-vec3(aperture.x,halfBox.y,aperture.z);
    from.xz-=fall.xy*(halfBox.y-from.y);
    vec3 dir=ray;
    dir.xz+=fall.xy*ray.y;
    vec3 inv=1./mix(min(dir,vec3(-.00001)),max(dir,vec3(.00001)),greaterThanEqual(dir,vec3(0.)));
    vec3 start=(-halfBox-from)*inv,end=(halfBox-from)*inv;
    vec3 nearPlane=min(start,end),farPlane=max(start,end);
    float t0=max(0.,max(max(nearPlane.x,nearPlane.y),nearPlane.z));
    float t1=min(lengthToSurface,min(min(farPlane.x,farPlane.y),farPlane.z));
    vec3 centre=from+dir*(.5*(t0+t1));
    vec3 point=from+dir*lengthToSurface;
    float veil=max(0.,t1-t0);
    float soft=1.-smoothstep(.571,1.012,max(abs(centre.x)/halfBox.x,abs(centre.z)/halfBox.z));
    float border=max(abs(point.x)/halfBox.x,abs(point.z)/halfBox.z);
    float footprint=1.-smoothstep(.76,1.02,border);
    if(fall.w>.0) {
      // The optical footprint of a row of panes is wider when seen side on.
      float blur=clamp(abs(dir.x)*veil/3.,0.,1.);
      float u=abs(fract(centre.x/fall.w+.5)-.5);
      soft*=mix(1.-smoothstep(.21,.484,u),.60,blur);
      float x=abs(fract(point.x/fall.w+.5)-.5);
      footprint*=smoothstep(.009,.047,x)*(1.-smoothstep(.27,.355,x));
    }
    float depth=clamp(.53+.96*centre.y/aperture.y,.1,1.);
    float glow=clamp(veil*.092,0.,.48)*soft*(.62+.38*dust)*depth;
    float sheen=footprint*max(N.y,0.)*(.113+.109*dust);
    return shaftHue*day*(glow+sheen);
  }
  // The underside of the moving front, in metres along its path. Trace the
  // same layer towards the eclipse from the ground and towards the camera
  // from the visible sky. A roof and the street can straddle the boundary.
  const vec3 eclipse=vec3(.37,.29,-1.);
  const vec3 rubine=vec3(1.,.055,.303);
  vec2 deckPoint(vec3 ray){
      return eye.xz+ray.xz*(118./(max(.0,ray.y)+.117));
  }
  float coverAt(vec2 metres){
      float u=dot(metres,windFront.xy);
      return mix(squall.x,squall.y,smoothstep(0.,windFront.w,windFront.z-u));
  }
  float cloudShade(vec2 at){
      vec2 sun=normalize(eclipse).xz*(118./(normalize(eclipse).y+.117));
      vec2 uv=at+sun;
      vec2 curl=(uv-windFront.xy*(fogClock*9.))*.013;
      float lip=textureLod(tex,curl/128.,0.).r-.5;
      return coverAt(uv+windFront.xy*lip*87.);
  }
  vec3 overcastLight(){
      return mix(vec3(.49,.595,.79),vec3(.438,.741,.795),squall.z);
  }
  // Distant discharges light the bank behind the channel most strongly.
  float litSky(vec3 ray){
      float face=max(0.,dot(ray.xz,strikeGlow.xy)+.23*ray.y);
      return strikeGlow.z*(.091+.909*face*face*face*face);
  }
  // Puddles can cover just one lane of a fragment quad. Implicit mip
  // gradients there depend on neighbouring fragments outside the water.
  float deckNoise(vec2 p,bool reflected){
      return reflected?textureLod(tex,p/128.,0.).r:noise(p);
  }
  vec3 curtains(vec2 dir,float altitude,bool reflected) {
      // Anchor the arc to the sky. Varying the second sample with height
      // breaks up the vertical stripes as the player turns.
      vec2 p=vec2(dot(dir,vec2(-windFront.y,windFront.x)),dot(dir,windFront.xy));
      float t=fogClock*.012;
      float fold=deckNoise(p*2.75+vec2(t,-.39*t),reflected)-.5;
      float arc=.352+.038*p.x-.083*p.y+.118*p.x*p.y+.128*fold;
      float h=altitude-arc;
      vec2 curl=p*9.1+vec2(.85*t+fold*.88+1.7*h,.37*t-2.8*h);
      float wisp=deckNoise(curl,reflected)-.5;
      float y=h+.03*wisp;
      float veil=smoothstep(-.075,.021,y)*exp(-max(y,0.)*4.96);
      float colour=smoothstep(-.018,.154,y-.084*fold+.055*wisp);
      vec3 hue=mix(vec3(.111,.752,.679),vec3(.535,.254,.842),colour);
      float glow=smoothstep(-.32,.32,fold+.27*wisp);
      return hue*veil*(.43+.26*wisp)*(.27+.73*glow);
  }
  // Two broken cloud edges in world bearings. The lower edge of the rain
  // shelf is lit from below. The upper bank catches the last warm light.
  // Use the same continuous coordinates for the sky and wet surfaces.
  float wash(vec2 p) {
      return textureLod(tex,p/128.,0.).r-.5;
  }
  vec3 cloudDeck(vec3 ray,float blackout,bool reflected){
      vec2 at=deckPoint(ray);
      vec2 drift=at-windFront.xy*(fogClock*9.);
      float ripple=wash(drift*.013);
      float bank=coverAt(at+windFront.xy*ripple*87.);
      float y=max(ray.y,0.);
      float crown=1.-smoothstep(.64,.96,y);
      vec2 dir=ray.xz/max(.18,length(ray.xz));
      vec2 high=dir*3.4-windFront.xy*(fogClock*.008)+eye.xz*.00058;
      vec2 low=dir*5.3-windFront.xy*(fogClock*.024)+eye.xz*.002;
      float broad=wash(high+2.7);
      float middle=wash(high*2.97+8.8);
      float scallop=abs(wash(low*3.54));
      float tuft=wash(low*9.3);
      float curl=.025*tuft+.011*wash(low*17.4);
      float slope=.074*dot(dir,vec2(-.8,.6));
      float top=.229+.185*broad+.082*middle-.065*scallop+curl;
      float shelf=.462-.101*bank+slope+.138*wash(low)+.06*scallop+curl*.62;
      vec2 across=vec2(dot(dir,vec2(-.7,.714)),dot(dir,vec2(.714,.7)));
      vec2 stroke=vec2(3.3*across.x-1.9*across.y+.018*fogClock,
                       y*36.+1.7*across.y+2.94*broad+.58*middle);
      float lines=wash(stroke);
      float scrub=wash(stroke*vec2(3.3,1.65)+4.);
      float fleck=wash(stroke*vec2(6.72,3.94)+.74);
      float gouache=(.64*lines+.24*scrub+.12*fleck)*crown;
      float breakUp=gouache*.043;
      float peak=top-y+breakUp;
      float base=y-shelf+breakUp*.8;
      float farBank=smoothstep(-.006,.004,peak);
      float ceiling=mix(smoothstep(-.064,.083,base),smoothstep(-.006,.009,base),.79);
      float second=smoothstep(.04,.056,base-.091*gouache+.029*middle);
      float thin=smoothstep(.22,.34,gouache+.068*scrub);
      float streak=thin*(1.-smoothstep(.013,.15,abs(base+.041)));
      float under=1.-smoothstep(.16,.66,y);
      float arc=length(ray-normalize(eclipse));
      float face=1./(1.+arc*arc*2.75);
      float clear=(1.-bank)*(1.-squall.w);
      float soft=exp(-abs(y-.252)*4.58);
      float fringe=exp(-abs(peak)*114.);
      float lip=exp(-abs(base-.002)*128.);
      float light=litSky(ray);
      float edgeMask=(.24+.74*smoothstep(-.13,.19,gouache+broad*.43));

      float dim=1.-.48*squall.w;
      vec3 glow;
      vec3 col;
      vec3 zenith=mix(vec3(.101,.125,.269),vec3(.045,.082,.179),bank);
      vec3 horizon=mix(vec3(.495,.386,.529),vec3(.275,.34,.487),bank);
      col=mix(zenith,horizon,under);
      vec3 ember=mix(vec3(.263,.096,.032),vec3(.069,.028,.021),bank);
      col+=ember*(.45+.96*face)*soft;
      col+=vec3(.072,.062,.076)*gouache;
      col+=vec3(.328,.101,.032)*face*face*clear;
      // The rim is behind the far ridge, never painted through the clouds.
      col=mix(col,vec3(.116,.077,.134),clear*(1.-smoothstep(.095,.099,arc))*.96);
      col+=vec3(.63,.237,.093)*exp(-abs(arc-.099)*230.)*clear;
      float strand=smoothstep(.131,.179,lines+.30*scrub)*exp(-abs(y-.331)*9.);
      col=mix(col,vec3(.169,.156,.303)+.077*scrub,.26*strand);
      vec3 farColour=mix(vec3(.297,.284,.444),vec3(.173,.242,.388),bank);
      float edge=1.-smoothstep(.002,.066,peak+.031*gouache);
      farColour+=vec3(.073,.062,.093)*smoothstep(-.064,.017,peak+.092*gouache);
      farColour+=mix(vec3(.197,.087,.056),vec3(.088,.041,.046),bank)*edge*(.42+.83*face);
      col=mix(col,farColour,farBank);
      col+=vec3(.282,.154,.055)*fringe*edgeMask*(.38+.84*face)*(1.-.67*bank);
      vec3 steel=mix(vec3(.227,.199,.356),vec3(.09,.135,.249),bank);
      steel+=vec3(.059,.063,.094)*(1.-second)+vec3(.045,.039,.064)*gouache;
      steel+=vec3(.13,.056,.051)*exp(-max(base,0.)*14.)*under;
      steel=mix(steel,zenith,smoothstep(.36,.88,y));
      float lid=mix(.86,.985,bank)*max(ceiling,.63*streak);
      col=mix(col,steel,lid);
      col+=vec3(.233,.136,.079)*lip*edgeMask*under*(.5+.7*face);
      col+=vec3(.104,.058,.048)*streak*edgeMask;
      col=mix(col,col*vec3(.46,1.08,1.01)+vec3(.009,.048,.011),squall.z);
      col*=dim;
      glow=vec3(.318,.117,.151)*(.18+.28*under+.62*exp(-abs(base)*9.));
      glow+=vec3(.191,.093,.08)*lip+.012*edgeMask;

      col=mix(col,col*vec3(.047,.074,.143)+vec3(.004,.007,.014),blackout);
      if(squall.w>0.){
          // Keep the same night intensity through goggles and in puddles.
          float intensity=mix(.65,.338,night)*squall.w*(1.-.68*lid);
          col+=curtains(dir,ray.y,reflected)*intensity;
      }
      col+=glow*light;
      return col;
  }
#ifdef FOG_REACH
  uniform vec2 fogProfile;
  // Three samples along the ray, using the tiny existing noise texture.
  // Level zero matches the linear CPU sample for a bot's sight test.
  float fogDensity(vec3 p,vec2 profile){
    if(profile.x>0.){
      // One byte shared with rainfall::roomRoof. Bus shelters keep out
      // rain and let in fog. Ceiling height includes upper floors.
      ivec2 size=textureSize(basins,0);
      ivec2 at=clamp(ivec2((p.xz/GROUND_SPAN+.5)*vec2(size)),ivec2(0),size-1);
      float roof=floor(texelFetch(basins,at,0).g*255.+.5);
      if(roof>64. && p.y<=(roof-96.)*.25)profile=vec2(0.);
    }
    vec2 uv=mat2(.039,-.027,.027,.039)*p.xz+fogClock*vec2(-.063,.018);
    float n=textureLod(tex,uv/128.,0.).r;
    float bank=smoothstep(.25,.75,n);
    float low=1.-smoothstep(0.,3.56,p.y+.37-2.1*bank);
    float haze=.011+.006*bank+min(1.,profile.x)*(.007+.010*bank);
    return haze+profile.x*low*(.005+.025*bank)+profile.y*(.086+.025*bank);
  }
  float fogRange(float d){
    return 1.-smoothstep(FOG_SHOULDER,FOG_REACH,d);
  }
  float transmission(vec3 delta,float d){
    vec2 profile=fogProfile;
    float density=fogDensity(eye+delta*(1./6.),profile)+fogDensity(eye+delta*.5,profile)
                 +fogDensity(eye+delta*(5./6.),profile);
    return exp(-max(0.,d-3.)*density*(1./3.))*fogRange(d);
  }
  // Air between the eye and a surface carries diffuse light. The high
  // haze thins above the cut, leaving a clean silhouette against the sky.
  vec3 fogBank(vec3 ray,float blackout){
    vec3 p=eye+ray*64.;
    vec2 drift=fogClock*vec2(-.083,.022);
    vec2 cut=vec2(.066*p.x+.042*p.z,.58*p.y+.027*p.z-.023*p.x);
    float wisps=textureLod(tex,(cut+drift)/128.,0.).r;
    float broad=textureLod(tex,(p.xz*.044+drift+vec2(16.3,7.2))/128.,0.).r;
    float rise=smoothstep(-.052,.19,ray.y+.031*(wisps-.5)+.044*(broad-.5));
    vec3 air=mix(vec3(.227,.333,.563),vec3(.508,.45,.72),rise);
    air+=vec3(.136,.093,.084)*(broad-.5);
    air+=vec3(.057,.064,.077)*(wisps-.5)*(1.-rise);
    air*=1.-.39*smoothstep(.046,.35,ray.y);
    float shade=coverAt(eye.xz+ray.xz*125.);
    air*=mix(vec3(1.),overcastLight()*.81,shade);
    // Low street haze picks up the grey-green of the concrete and pines.
    // Keep the original optical depth, weather, lightning and high sky.
    if(industrial){
      float mist=dot(air,vec3(.2,.6,.2));
      vec3 neutral=mist*mix(vec3(.58,.779,.846),vec3(.931,.95,1.13),rise);
      air=mix(air,neutral,.746-.44*squall.z);
    }
    air*=1.-.41*squall.w;
    air=air*(1.-.974*blackout)+vec3(.326,.233,.347)*flash;
    vec3 skyMist=vec3(.73*air.r+.14*air.b,.92*air.g+.14*air.b,.968*air.b);
    air=mix(air,skyMist,.81*(1.-blackout));
    air+=vec3(.192,.085,.081)*litSky(ray);
    return air;
  }
  float effectFog(){
    float d=length(P-eye);
    return transmission(P-eye,d);
  }
#else
  float effectFog(){return 1.;}
#endif
  // Return Array. Local coordinates are in aperture radii. One world
  // plane serves both directions of travel, including an oblique approach.
  float filament(float d,float radius,float pixel) {
    return (1.-smoothstep(radius,radius+pixel,abs(d)))*min(1.,(2.*radius+.001)/pixel);
  }
#ifdef DC_APERTURE
  vec4 portalLight(vec2 q,float state,vec3 centre){
    float t=time;
    bool opened=state>.999, dying=state<0.;
    float charge=abs(state);
    float scale=dying?smoothstep(0.,1.,charge):1.;
    float energy=smoothstep(0.,.168,charge);
    float px=max(.0018,.82*length(fwidth(q)));
    float x=q.x,y=q.y;
    vec3 hue=opened?vec3(.037,.969,.841):vec3(1.,.094,.034);
    float apertureWidth=opened?1.:.012+.817*smoothstep(.22,1.,charge);
    float height=opened?1.:.29+.681*smoothstep(.0,.85,charge);
    vec2 p=q/vec2(apertureWidth,height);
    float r=length(p);
    // Closed and opening fields have ragged, diverging edges. The gap
    // closes from both ends when the runner steps off the pressure plate.
    float angle=atan(q.y,q.x+.00001);
    float grain=noise(q*24.+vec2(t*7.,-t*16.))-.5;
    float curl=noise(q*9.+vec2(-t*3.8,t*5.7))-.5;
    float wave=.011*sin(angle*19.+t*9.)+.026*curl+.012*grain;
    float arc=abs(r-1.)*min(apertureWidth,height);
    float falloff=1.-smoothstep(.986,1.112,abs(y));
    float fire=0.,a=0.;
    vec3 body=vec3(0.);
    if(opened){
      // Perspective contour lines sink into a dark horizon. The horizon
      // shifts with the eye, never when the player merely turns their head.
      vec2 v=clamp((eye.xy-centre.xy)/(abs(eye.z-centre.z)+.79),vec2(-1.),vec2(1.));
      vec2 horizon=vec2(-.16*v.x,-.365-.205*v.y);
      vec2 d=q-horizon;
      float reach=max(.0002,length(d));
      vec2 unit=d/reach;
      float b=dot(horizon,unit);
      float tmax=sqrt(max(.001,1.-dot(horizon,horizon)+b*b))-b;
      float k=clamp(reach/tmax,.0001,1.);
      float phase=log(k)*4.73-t*1.384;
      float line=abs(fract(phase+.5)-.5)*k;
      float ring=filament(line,.004+.002*k,px*2.2);
      float surface=1.-smoothstep(.957,1.003,r);
      float dl=abs(d.y);
      float hf=exp(-dl*37.)+.52*exp(-dl*5.);
      vec3 sea=mix(vec3(.024,.058,.207),vec3(.003,.407,.58),1.-k);
      sea+=vec3(.02,.43,.51)*pow(k,5.);
      sea+=vec3(.16,.667,.69)*(ring*smoothstep(.011,.161,k)+hf);
      sea+=vec3(.48,1.,1.)*exp(-reach*15.);
      if(d.y<0.){
        float chop=noise(vec2(d.x*9.,d.y*88.+t*6.));
        float path=exp(-abs(d.x)*6.)*(.39+chop*.72);
        sea=sea*(.64+.36*chop)+vec3(.045,.452,.407)*path;
      }
      body=sea*surface;
      a=.986*surface;
      fire+=pow(max(0.,1.-abs(r-1.)*3.5),3.)*.78;
      for(int i=0;i<3;i++){
        float j=float(i);
        float delta=(r-1.)+wave*(1.+.51*j)+.033*sin(t*4.+angle*(3.+j)+j*8.3);
        fire+=filament(delta,.005+j*.001,px)*(.99-.135*j);
      }
      // Radio sweep with fine radial calibration marks outside the rim.
      float orbit=length(q*vec2(.722,.989));
      float k2=abs(fract(angle*19.0986+.5)-.5);
      float tickMark=(1.-smoothstep(.039,.085+px*12.,k2))*filament(orbit-1.,.026,px);
      fire+=.43*filament(orbit-.964,.0019,px)+.61*tickMark;
      float trace=abs(y)-(.077+.068*sin(34.*x+t*8.))*exp(-abs(abs(x)-1.496)*10.);
      fire+=smoothstep(1.07,1.33,abs(x))*(1.-smoothstep(1.61,1.985,abs(x)))*
            (.39*filament(y,.002,px)+.83*filament(trace,.004,px));
    }else{
      float edge=min(arc,abs(abs(x)-apertureWidth*sqrt(max(0.,1.-p.y*p.y))));
      float band=1.-smoothstep(.91,1.11,abs(p.y));
      for(int i=0;i<3;i++){
        float j=float(i);
        float split=.056*curl+(.062+j*.051)*grain+.026*sin(y*32.+t*8.+j);
        fire+=band*filament(edge-abs(split),.005+j*.0015,px)*(.83-.194*j);
      }
      fire+=.73*band*exp(-edge*14.);
      fire+=1.36*band*filament(x+curl*.12+grain*.081,.008,px)*(1.-smoothstep(.21,.93,charge));
      body=vec3(.237,.021,.031)*smoothstep(.28,.78,charge);
      a=.526*(1.-smoothstep(.92,1.,r))*charge;
      float dial=length(q*vec2(.76,1.044));
      float sweep=abs(atan(q.x,q.y+.0001))/3.141593;
      float lit=1.-smoothstep(charge,charge+.008,sweep);
      float marks=1.-smoothstep(.066,.106+px*9.,abs(fract(sweep*47.)-.5));
      fire+=(.18+.82*lit)*(.69*filament(dial-1.,.005,px)+marks*filament(dial-1.,.049,px));
      fire+=.41*exp(-abs(dial-1.)*13.)*lit;
      if(dying)fire*=.65+.35*sin(51.*angle+t*17.);
    }
    float outer=energy*falloff*(1.-smoothstep(1.88,2.073,abs(x)));
    float glow=fire*outer;
    vec3 colour=mix(body,hue,clamp(glow*1.61,0.,1.))+vec3(.966,.985,.911)*max(0.,glow-.612);
    return vec4(colour,clamp(a+glow*1.75,0.,1.)*(dying?(.31+.69*scale):1.));
  }
  vec4 portalApron(vec2 q,float state,vec3 hue){
    float r=length(q);
    float pixel=max(.004,length(fwidth(q)));
    float angle=atan(q.x,q.y+.0001);
    float fill=abs(state);
    float wave=fract(r*2.3+time*1.738);
    float inner=1.-smoothstep(.0,1.,r);
    float glare=exp(-abs(q.x)*3.3-abs(q.y)*.94);
    float edge=filament(r-1.,.049,pixel);
    float dash=smoothstep(.17,.259,fract(angle*3.82));
    float glow=(.36*inner+.742*glare+.24*exp(-abs(r-1.)*13.)+.22*inner*wave);
    float level=(.235+.764*fill);
    float lip=state>.999?edge*(.5+.47*dash):edge*dash;
    return vec4(hue+vec3(.86,.92,.918)*glare*fill,
        min(1.,lip+glow*level)*(state<0.?fill:1.)*(1.-smoothstep(2.,2.23,r)));
  }
  // These three surfaces are the only translucent draws which must
  // also cover the ink mask. Keep that blend variant small on Metal.
  void main(){
    int M=material;
    float smoke=0.;
    if(fogCount>0){
      vec3 d=P-eye,dye=vec3(0.);
      float reach=max(.001,length(d));
      smoke=capsuleSmoke(d/reach,reach,dye);
    }
    if(M==106){
      // A black, tapering split with an irregular hot rim. The shape is
      // locked to the impact seed. The edge current moves along the cut.
      float span=length(P-eye);
      float v=N.y/(.35+.65*N.z);
      vec2 q=vec2(v*4.7,Fibre.y);
      float crease=noise(q)-.5+.34*(noise(q*3.5)-.5)+.18*(noise(q*10.)-.5);
      float x=N.x-.24*v-.31*crease;
      float halfWidth=.76*N.z*max(0.,1.-abs(v)*.94);
      float cut=max(abs(x)-halfWidth,abs(v)-.99);
      float px=clamp(fwidth(cut),.004,.13);
      float rim=abs(cut);
      float edge=1.-smoothstep(.012,.034+px,rim);
      float outer=exp(-10.*rim);
      float grain=noise(vec2(v*19.-Fibre.x*3.4,abs(x)*8.));
      float film=1.-smoothstep(.0,px,cut);
      vec3 dark=vec3(.024,.005,.067)+violet*.23*grain*grain;
      vec3 ink=dark+violet*(outer*1.51+edge*.9)+vec3(1.,.78,1.)*edge*(.6+grain);
      float alpha=max(film,smoothstep(.001,.57,outer)+edge);
      alpha*=smoothstep(0.,.21,N.z)*(1.-smoothstep(69.,111.,span))*smoothstep(.5,2.,span);
      color=vec4(ink,min(1.,alpha)*(1.-smoke));
    }else{
      float span=length(P-eye);
      color=M==103?portalLight(N.xy,N.z,Fibre):portalApron(N.xy,N.z,inkRGB);
      color.a*=(1.-smoke)*(1.-smoothstep(36.,57.,span));
      if(vision>.5)color.rgb=vec3(.26,1.,.62)*dot(color.rgb,vec3(.46,.66,.29));
    }
  }
#else
  // The water stays attached to one face. Separate lanes feed brief
  // rivulets. A bead accelerates down its trace, then the trail drains.
  float runlets(vec2 metres,float width){
    vec2 cell=metres*vec2(9.,1.36);
    float lane=floor(cell.x);
    float seed=textureLod(tex,vec2(lane+.5,12.5)/128.,0.).r;
    float age=fract(time*(.108+.118*seed)+seed*12.);
    float head=fract(cell.y+seed*8.+age*(.16+age*.84));
    float turn=textureLod(tex,vec2(lane+.5,metres.y*8.)/128.,0.).r;
    float x=fract(cell.x)-.25-.48*seed+.095*(turn-.5);
    float drop=1.-smoothstep(.041,.092+width*8.,length(vec2(x,(head-.067)*4.7)));
    float trail=filament(x,.011,width*9.)*smoothstep(.062,.09,head)
                *(1.-smoothstep(.13,.6,head))*(.5+.5*turn);
    return (.85*drop+.49*trail)*smoothstep(.06,.27,age)*(1.-smoothstep(.65,.97,age))
         *smoothstep(.19,.48,seed)*(1.-smoothstep(.013,.036,width));
  }

  // A shallow reveal and an implied room behind sealed windows only.
  // The pane supplies both jamb coordinates and the lintel, in metres.
  // Projecting through them keeps movement continuous across the quad
  // without a room atlas or another pass over the city.
  vec3 behindPane(vec3 tint, vec3 ray, vec3 n, float pixel, bool lit) {
    vec2 lateral=vec2(n.z,-n.x);
    vec2 slope=vec2(dot(ray.xz,lateral),-ray.y)/max(.13,abs(dot(n,ray)));
    float span=Fibre.x+Fibre.z;
    vec2 pane=vec2(.5*(Fibre.x-Fibre.z),Fibre.y);
    // Sample a continuous field at the midpoint. Quantising the world
    // coordinates here gives cracks along rotated, compressed triangles.
    vec2 anchor=P.xz-pane.x*lateral+(P.y+pane.y)*vec2(.81,.43);
    float variety=textureLod(tex,(anchor*.56+17.)/128.,0.).r;
    float furnishing=textureLod(tex,(anchor.yx*.41-9.)/128.,0.).r;
    float slide=(variety-.5)*2.18;
    vec2 room=vec2(.5*span+.56,1.55);
    vec2 edge=(room-sign(slope)*(pane-vec2(0.,1.28)))/max(abs(slope),vec2(.001));
    float back=2.36+.88*variety;
    float depth=min(back,min(edge.x,edge.y));
    vec2 wall=pane+slope*depth;
    float aa=.012+pixel*1.28;
    float face=smoothstep(-aa,aa,min(edge.x,edge.y)-back);
    float roof=smoothstep(-aa,aa,edge.x-edge.y)*(1.-face)*step(wall.y,0.);
    float bleed=smoothstep(-.32,1.9,wall.y);
    // Back wall, cornice, painted dado and light caught on the reveal.
    float shade=mix(.42,1.05,face)*(1.15-.30*bleed);
    shade*=1.-.33*smoothstep(1.32-aa,1.32+aa,wall.y);
    shade+=roof*(.17+.85*filament(depth-1.62,.097,aa)*smoothstep(.08,.24,room.x-abs(wall.x)));
    float seam=filament(wall.y-1.275,.017,aa)+filament(wall.y-.09,.026,aa);
    shade*=1.-face*(.35*seam+.21*filament(wall.x-slide,.034,aa));
    // A set-back cabinet, with the shutter and its cord on a nearer plane.
    vec2 q=pane+slope*1.02;
    // Filing drawers or a monitor above a desk. Keep an empty bay
    // between busy ones and avoid outlining figures behind a solid wall.
    float x=q.x-slide;
    float h=.92+.43*variety;
    float screen=smoothstep(.46,.59,furnishing);
    float front=max(abs(x)-.39,q.y-h-.37);
    float crt=1.-smoothstep(-aa,aa,max(front,h-.22-q.y));
    float stand=filament(x,.15,aa)*smoothstep(h+.29,h+.34,q.y);
    float desk=smoothstep(h+.48-aa,h+.48+aa,q.y);
    float cabinet=1.-smoothstep(-aa,aa,max(abs(x)-.52,h-q.y));
    float line=fract((q.y-h)*3.1)-.5;
    float drawer=filament(line+.45,.044,aa*3.1)
                +filament(line,.083,aa*3.1)*filament(x,.089,aa);
    float furniture=mix(cabinet*(.55-.18*drawer),max(.61*crt,max(.53*stand,.63*desk)),screen);
    shade*=1.-furniture*smoothstep(.96,1.09,depth)*smoothstep(.26,.41,furnishing);
    q=pane+slope*.195;
    float blind=1.-smoothstep(-aa,aa,q.y-(variety*2.13-.34+slide*q.x*.038));
    float slat=filament(fract(q.y*9.5)-.5,.15,9.5*aa)*(1.-smoothstep(.018,.055,pixel));
    shade=mix(shade,.47-.205*slat,blind);
    shade*=1.-.57*filament(q.x-.5*span+.17,.009,aa)*blind;
    vec2 reveal=pane+slope*.12;
    float frame=smoothstep(-aa,aa,min(.5*span-abs(reveal.x),reveal.y));
    return tint*mix(.12,(lit?.97:.69)*shade,frame);
  }
  void main(){
#ifndef DC_SOLID
    if(mode==8){
      // A captured pressure echo. Dither once per screen pixel so the
      // number of overlapping triangles cannot brighten a silhouette.
      vec2 xy=floor(gl_FragCoord.xy);
      float left=inkRGB.r;
      float bars=mod(xy.y,4.);
      if(bars==3. || fract(dot(xy,vec2(.754878,.56984)))>.74*left)discard;
      color=vec4(mix(vec3(.128,.584,.83),vec3(.71,.992,.93),.57*bars),.9);
      return;
    }
#endif
#if defined(BLACKPINE) && defined(HIGHCROSS) && !defined(DC_SOLID)
    // The depth pass, colour pass and distant silhouettes need identical
    // holes. Otherwise a discarded tip can still obscure the sky.
    vec3 spray=vec3(0.);
    if((material&255)==148){
      spray=texture(wallInk,vec3(.008+.984*Fibre.xy/255.,WORKS_FIRST+88.)).rgb;
      float edge=abs(Fibre.x-127.)/127.;
      // Let the opaque core support distant silhouettes. Across the outer
      // spray the printed edge breaks into groups rather than fine needles.
      float feather=smoothstep(.29,.79,edge);
      float level=mix(.13,.551,feather)-.055*smoothstep(.2,.71,length(P-eye)/80.);
      if(spray.r<level)discard;
    }
#endif
    if(mode==6){color=vec4(0.);return;} // Nearby opaque depth only.
    // The district exporter tags the top faces of workshop and arcade
    // floors. Keep their original lighting and ink response at every tier.
    int M=mode==7 ? 0 : material==85 ? 55 : material==86 ? 13 : (material&255);
    // Vertex::slide stores the closed position in the existing paint
    // channel. Only the surface pattern uses it. Light, rain, reflections,
    // shadows and the doorway mist still sample the current position P.
    bool anchored=(material&256)!=0;
    bool plant=M>=154 && M<=158;
    vec3 paintP=anchored||plant?Fibre:P;
    bool leafBlade=M==154 && finishCode==16;
    if(leafBlade)paintP=Fibre*vec3(.286,.106,1.);
    // Faces keep the same cel shadows as the clothing. Reserve the
    // coarse crosshatching and hard lacquer highlights for fabric / gear.
    bool faceInk=M==110;
    // Only the five reconstructed shells use a UV atlas. Keep their
    // paint under the same ink, fog, local lights and night exposure.
    bool printedCase=M>=45 && M<50;
    vec3 C=inkRGB;
    bool scrap=M==153;
    if(scrap){
      // A separate set of UVs for the printed area keeps pulp and torn
      // edges fixed while the crop varies from one fragment to another.
      int code=int(Fibre.z+.5),page=code>>6;
      vec4 stock=texture(scraps,vec3(Fibre.xy,float(code&63)));
      vec3 paper=stock.rgb;
      if(page>0) {
        vec3 crop=page<=24?texture(prints,vec3(C.xy,float(page-1))).rgb:
                             texture(scraps,vec3(C.xy,float(page-25))).rgb;
        float bleach=.067+.31*smoothstep(.811,.986,stock.g)+.27*(1.-stock.a);
        vec3 offset=mix(crop,vec3(dot(crop,vec3(.27,.59,.14))),.18);
        paper=stock.rgb*mix(offset*1.17+.034,vec3(.93,.87,.71),bleach);
      }
      // Dry fibres catch the light around dark soaked creases.
      C=mix(paper*vec3(.34,.26,.24),paper,stock.a)*C.z;
    }
#ifdef HIGHCROSS
#if defined(BLACKPINE) && !defined(DC_SOLID)
    if(M==148){
      // Use broad steps of value on new growth. Keep the turn under
      // the branch cool and cast a warmer rim towards the skyline.
      float turn=smoothstep(.16,.91,Fibre.y/255.);
      float tip=smoothstep(.71,.91,spray.g);
      float clump=.57+.40*smoothstep(.49,.75,spray.g)+.25*tip+.18*turn;
      vec3 leaf=C*clump;
      float back=smoothstep(-.4,.86,dot(normalize(P-eye),normalize(vec3(.37,.29,-1.))));
      leaf+=vec3(.029,.041,.019)*tip+vec3(.039,.032,.017)*back*tip*turn;
      leaf+=vec3(.009,.024,.031);
      C=mix(leaf,vec3(.139,.092,.068),smoothstep(.34,.8,spray.b)*.44);
      if(!gl_FrontFacing)C=C*.771+vec3(.006,.012,.019);
      M=4;
    }
#endif
    if(M==151 || M==152){
      C=hcStencil(P,Fibre,C,wallInk);
      M=M==151?113:123;
    }
    if(M==111 || M==112) {
      vec2 uv=.006+.988*vec2(Fibre.x/255.,1.-Fibre.y/255.);
      C*=texture(wallInk,vec3(uv,20.+floor(Fibre.z+.5))).rgb;
      if(M==112)M=74;
    }
#endif
    if(printedCase)C*=texture(lootPaint,vec3(Fibre.xy,float(M-45))).rgb;
    if(M==49)C*=vec3(.645,.686,.846);
    if(M==109){
      // Four separate print runs per 384px sheet. Sample away from the
      // cut line and flip V so a top-to-bottom sheet reads upright.
      float id=floor(Fibre.z+.5);
      vec2 offset=vec2(mod(id,2.),mod(floor(id*.5),2.));
      vec2 uv=(offset+.011+.978*vec2(Fibre.x/255.,1.-Fibre.y/255.))*.5;
      C*=texture(wallInk,vec3(uv,8.+floor(id*.25))).rgb;
    }
    bool daub=M==19 || M==50;
    float thickness=1.;
    if(daub){
      thickness=texture(spatter,Fibre).r;
      // Impact decals draw with depth writes off. Alpha coverage here
      // keeps the main world shader eligible for early depth rejection.
      if(thickness<.236){color=vec4(0.);return;}
    }
    bool fitted=mode==0 && coordScale<1. && (M==0 || M==3 || M==13 || M==82);
    vec3 pigmentPos=printedCase || fitted ? P : Fibre;
    float smoke=0.;
    vec3 dye=vec3(0.);
    if(fogCount>0 && mode!=2 && mode!=4){
      vec3 d=P-eye;
      if(mode==1){
        vec2 s=(gl_FragCoord.xy/res*2.-1.)/lens;
        s+=mat2(cant.x,-cant.y,cant.y,cant.x)*s;
        float f=rot.w-s.y*rot.z;
        d=vec3(f*rot.x+s.x*rot.y,s.y*rot.w+rot.z,-f*rot.y+s.x*rot.x)*200.;
      }
      float reach=max(.001,length(d));
      smoke=capsuleSmoke(d/reach,reach,dye);
    }
    // Clear sash. A faint reflected sky, two inked highlights and the
    // water hanging off the top edge leave the centre easy to aim through.
    if(M==107){
      vec2 uv=N.xy;
      vec3 ray=normalize(P-eye);
      float grazing=pow(clamp(1.-abs(dot(ray.xz,Fibre.xy)),0.,1.),3.);
      float border=min(1.-abs(uv.x),1.-abs(uv.y));
      float rim=1.-smoothstep(.005,.039,border);
      float sweep=uv.x-.57*uv.y+.44*dot(ray.xz,vec2(Fibre.y,-Fibre.x))+.27*Fibre.z;
      float reflection=(1.-smoothstep(.133,.157,abs(sweep+.65)))*.069
                      +(1.-smoothstep(.008,.03,abs(sweep+.894)))*.18;
      float drops=0.;
      if(rainfall.y>.02 && distance(P,eye)<16.){
        vec2 cell=uv*vec2(51.,35.);
        float seed=noise(vec2(floor(cell.x)*1.19,Fibre.z*31.));
        cell.y+=time*(.47+seed*1.3)*step(.74,seed);
        vec2 d=fract(cell)-.5;
        float dotting=smoothstep(.77,.89,noise(floor(cell)*1.18+Fibre.z));
        drops=rainfall.y*dotting*(1.-smoothstep(.1,.31,length(d*vec2(1.74,.77))));
        if(detailTier>0){
          vec2 face=vec2(dot(P.xz,vec2(Fibre.y,-Fibre.x)),P.y);
          float width=max(.001,length(fwidth(face)));
          drops=drops*(1.-smoothstep(.006,.026,width))*.74+
                rainfall.y*runlets(face,width)*smoothstep(.015,.1,border);
          drops*=1.-smoothstep(12.,16.,distance(P,eye));
        }
      }
      vec3 sky=C*(.71+.089*uv.y-.38*night+strikeGlow.z*.42);
      vec3 sheen=sky+vec3(.36,.38,.33)*(rim+drops+reflection*2.);
      float veil=.071+grazing*.285+rim*.38+drops*.5+reflection;
      color=vec4(sheen,min(.745,veil)*effectFog()*(1.-smoke));
      return;
    }
    if(M==108){
      float edge=1.-smoothstep(.0,.12,min(N.x,min(N.y,N.z)));
      color=vec4(C*(.82-.245*night+.41*edge+strikeGlow.z*.32),(.62+.33*edge)*effectFog()*(1.-smoke));
      return;
    }
    if(M==105){
      // The thin centre survives at distance. A turbulent violet sheath
      // broadens behind the descending head of the particle.
      float curl=noise(vec2(N.x*3.8,N.y*28.+time*2.7))-.5;
      float r=abs(N.x+curl*.32*N.y);
      float aa=min(.24,fwidth(N.x));
      float core=1.-smoothstep(.032,.082+aa*.66,r);
      float glow=exp(-3.9*r)*(1.-smoothstep(.72,1.,r));
      color=vec4(C*(glow*1.32+core)+vec3(.78,.64,1.)*core*N.z,1.-smoke);
      return;
    }
    if(M==101 || M==102){
      // Exhaust, plasma filaments and dust share the regular depth test
      // and the same obscuration as the scenery behind them.
      float span=length(P-eye);
#ifdef FOG_REACH
      float vis=transmission(P-eye,span);
#else
      float vis=exp(-max(0.,span-2.)*.034);
#endif
      if(M==101){
        vis*=smoothstep(.075,.28,span);
        float r=abs(N.x);
        if(Fibre.x>0.){
          // Noise is fixed to the jet. Advect it away from the port
          // through the lifetime of the gas, including under slow motion.
          vec2 uv=vec2(N.x*3.+Fibre.x,N.y*8.-Fibre.y*5.);
          float shear=noise(uv)+.53*noise(uv*2.31);
          r=abs(N.x+.39*(shear-.765)*smoothstep(.04,.8,N.y));
          r*=.88+.38*(shear-.59);
        }
        float edge=1.-smoothstep(.03,1.,r);
        float hot=1.-smoothstep(.0,.52,r);
        float body=1.-smoothstep(.31,1.,N.y);
        vec3 core=inkRGB+vec3(.92,.951,1.)*(N.z*hot*max(inkRGB.r,max(inkRGB.g,inkRGB.b)));
        color=vec4(core,(edge+hot*.21)*(.46+.54*body)*vis*(1.-smoke));
      }else{
        vec2 q=N.xy;
        vec2 uv=q*4.5+vec2(Fibre.x,-3.*Fibre.y);
        float curl=noise(uv)+.43*noise(uv*2.13+1.73)+.19*noise(uv*6.11);
        float mass=1.-smoothstep(.07,1.04,length(q)+.49*(curl-.81));
        float hatch=step(.74,fract((q.x+q.y*1.4)*10.+curl));
        vec3 dust=inkRGB*(.64+.24*curl-.078*hatch)*(1.-.64*night*(1.-vision));
        color=vec4(dust,N.z*mass*(.56+.44*curl)*vis*(1.-smoke));
      }
      return;
    }
    if(M==79 || M==80){
      float d=length(N.xy);
      float corona=max(0.,1.-d);
      float hot=M==80?1.13*exp(-14.*d):.45*exp(-9.*d);
      float halo=(.34+hot)*corona*corona+hot;
      color=vec4(C,halo*(1.-smoke));
      return;
    }
    if(M==81){
      float u=abs(N.x);
      float pixel=max(.002,fwidth(N.x));
      float core=1.-smoothstep(.032,.056+.48*pixel,u);
      float bloom=.96*exp(-7.2*u)+.3*exp(-2.7*u);
      color=vec4(C*mix(.265,.89,smoothstep(.21,.94,C.r))*(vec3(.33,.089,.157)*bloom+vec3(.79,.556,.567)*core*min(1.,.204/pixel)),(1.-smoke));
      return;
    }
    if(M==66){
      // Project a shaft behind the broken lip. The inset walls shift under
      // the raider's feet. No reflection pass or change of depth buffer.
      vec2 uv=N.xy;
      vec3 ray=P-eye;
      vec2 dir=ray.xz/max(.0001,length(ray.xz));
      float r=length(uv);
      float offset=dot(uv,dir);
      float into=sqrt(max(.00001,1.-r*r+offset*offset))-offset;
      vec2 wall=uv+dir*into;
      float down=min(5.,into*abs(ray.y)/max(length(ray.xz),.001));
      vec3 col=vec3(.007,.005,.016);
      float stratum=noise(vec2((wall.x+wall.y)*3.,down*14.));
      float chalk=noise(wall*35.+down*15.);
      float tone=exp(-4.6*down)*(.236+.46*stratum+.32*chalk);
      col+=vec3(.238,.181,.21)*tone*(.68+.6*smoothstep(.814,.933,r));
      // The black throat closes like a zip. Light follows only the lip
      // while the edges approach. The mark below is part of the floor.
      if(N.z>0.){
        float seal=N.z;
        float zip=abs(length(uv*vec2(1.,1./(1.-.69*seal)))-.819-(chalk-.5)*.077);
        float catchLight=4.*seal*(1.-seal);
        col+=vec3(.553,.914,.28)*catchLight*(.36+chalk)*exp(-zip*20.);
      }
#ifdef FOG_REACH
      vec3 toCut=P-eye;
      float span=max(.001,length(toCut));
      col=mix(fogBank(toCut/span,night*(1.-vision)),col,transmission(toCut,span));
#endif
      color=vec4(mix(col,dye,smoke),1.);
      return;
    }
    if(M==53){
      // A vortex beneath the surface. A logarithmic depth coordinate
      // compresses the broken echoes around the throat of the breach.
      vec2 uv=N.xy;
      float t=N.z;
      float radius=max(length(uv),.0001);
      vec2 dir=uv/radius;
      float twist=(radius-1.)*6.8+1.53*t;
      vec2 swirl=vec2(dir.x*cos(twist)-dir.y*sin(twist),dir.y*cos(twist)+dir.x*sin(twist));
      float wet=noise(swirl*radius*11.+vec2(t*2.36,t*1.8));
      float grit=noise(uv*51.+vec2(t*3.,t*4.));
      float r=radius+.097*(wet-.5)+.023*(grit-.5);
      float abyss=log(max(.047,r))*2.98+1.38*t;
      float ripple=abs(fract(abyss+.063*swirl.x)-.5);
      float seam=(1.-smoothstep(.006,.063,ripple))*(.38+.62*wet);
      float soft=(1.-smoothstep(.03,.38,ripple))*.35*wet;
      float tendril=pow(max(0.,1.-abs(swirl.y+.38*swirl.x+.27*wet)*3.),3.);
      vec3 stripe=mix(vec3(.98,.04,.37),vec3(.133,1.,.906),smoothstep(-.43,.81,swirl.x+wet-.48));
      vec3 col=vec3(.009,.002,.026)+(.04+seam+soft+.45*tendril)*stripe*pow(radius,1.72);
      col+=vec3(.115,.46,.53)*pow(radius,9.)*(.62+.38*grit);
#ifdef FOG_REACH
      vec3 toCut=P-eye;
      float span=max(.001,length(toCut));
      col=mix(fogBank(toCut/span,night*(1.-vision)),col,transmission(toCut,span));
#endif
      color=vec4(mix(col,dye,smoke),1.);
      return;
    }
    // The close-up has its own enamel and throat lighting. Preserve the
    // black centre even with night vision or a bright outdoor sky.
    if(M==52 && mode==2){
      vec3 n=normalize(N);
      float grazing=pow(1.-abs(dot(n,normalize(P))),3.);
      float ridges=noise(P.xy*49.+P.z*29.);
      float grain=noise(P.xy*239.+P.z*84.);
      float gloss=pow(max(0.,dot(n,normalize(vec3(-.39,.24,-1.)))),26.);
      float wet=(.115+.885*grain)*gloss*min(1.,C.r*2.);
      vec3 stain=mix(vec3(.67,.32,.39),vec3(1.),smoothstep(.13,.54,ridges+.22*grain));
      vec3 shade=C*stain*(.73+.117*n.y+.108*grazing+.277*grain);
      shade+=vec3(.26,.616,.581)*wet;
      color=vec4(shade,pigmentID(C,n,false));
      return;
    }
    if(M==44){
      color=vec4(mix(lodgeCRT(Fibre.xy),dye,smoke),1.);
      return;
    }
    if(M==69) {
      // Depth-tested soot, ground dust and condensing steam.
      vec2 p=N.xy*1.877+Fibre.xy;
      float density=noise(p)*.691+noise(p*3.34)*.309;
      float edge=1.-dot(N.xy,N.xy)+.876*(density-.658);
      float alpha=smoothstep(.018,.92,edge)*N.z;
      color=vec4(C*(.717+.458*density),alpha*(1.-smoke)*effectFog());
      return;
    }
    if(M==61 || M==62 || M==63) {
      // Existing additive batch. Signed distance across a ribbon, the
      // square around a mote, or the body of an eddy in the hot plume.
      // Neither the strength nor the colour depends on the camera angle.
      float fade=clamp(N.z,0.,1.)*(1.-smoke)*effectFog();
      float range2=dot(P-eye,P-eye);
      fade*=1.-smoothstep(841.,2304.,range2);
      float gain=0.;
      vec3 hue=C;
      if(M==61) {
        vec2 k=vec2(N.x*3.16+Fibre.x,Fibre.y);
        float p=noise(k),grain=noise(k*4.17+N.y*2.75);
        float bend=(.74*p+.26*grain-.5)*Fibre.z;
        float r=abs(N.y+bend);
        float wash=max(0.,1.-r);
        float core=1.-smoothstep(.012,.153,r);
        gain=(.64*wash*wash+.71*core)*(.58+.51*grain+.32*p);
        hue=mix(C,sqrt(max(C,vec3(0.))),.49*core);
      } else if(M==62) {
        float a=1.-dot(N.xy,N.xy);
        float fleck=1.-abs(N.y)*1.18-.83*abs(N.x);
        gain=max(0.,a)*.28+smoothstep(.18,.73,fleck);
        hue=mix(C,sqrt(max(C,vec3(0.))),smoothstep(.36,.89,fleck));
      } else {
        vec2 p=N.xy*2.32+Fibre.xy;
        float wisps=noise(p)+.49*noise(p*3.94)+.26*noise(p*8.12);
        float shape=1.-dot(N.xy,N.xy);
        gain=max(0.,shape)*smoothstep(.42,1.294,wisps+.081*shape);
        hue+=vec3(.281,.145,.085)*smoothstep(1.,1.74,wisps);
      }
      color=vec4(hue,min(.98,gain*fade));
      return;
    }
    if(M==65){
      // Dappled orchid pigments and translucent-looking raised veins.
      // Both vary with the folds of the individual petals.
      vec2 uv=Fibre.xy;
      float x=abs(uv.x),h=uv.y;
      float blot=noise(uv*vec2(5.8,13.2)+Fibre.z*4.);
      float fleck=noise(uv*vec2(22.,61.)+Fibre.z);
      float vein=abs(fract(x*2.12-h*6.7+.118*blot)-.5);
      float spot=smoothstep(.674,.821,blot+.072*fleck);
      float border=smoothstep(.79,.96,x+.123*(fleck-.5));
      C*=.911+.236*fleck-.67*spot-.211*(1.-smoothstep(.01,.078,vein));
      C=mix(C,vec3(.99,.671,.372),.68*border);
      pigmentPos=vec3(uv*.64,Fibre.z);
    }
    bool radiant=M==1 || M==70 || M==73 || M==74 || M==75 || M==83;
#ifdef DISTRICT_TRIAL
    if(M==77){
      // Both strips on one failing ballast carry its high-bit seed.
      // Read the same 60 Hz value as the projected pool and the mixer.
      int seed=int(Fibre.x+.5)&127;
      C*=tubeLevels[seed>>2][seed&3];
      radiant=true;
    }
#endif
    if(M==74||M==77||M==83){
      // Preserve the coloured tubes' hot cores and readable keylines
      // in the eight-bit scene buffer before the emulsion pass.
      float peak=max(max(C.r,C.g),C.b);
      C*=1.29/(1.+.32*smoothstep(.46,.97,peak));
    }
    if(M==75){
      // Backlit acrylic. A slightly darker rolled channel sits behind the metal frame.
      vec2 uv=Fibre.xy/255.;
      vec2 rim=min(uv,1.-uv);
      float opal=smoothstep(.001,.092,min(rim.x,rim.y));
      float dirt=noise(uv*vec2(34.,61.)+floor(P.y));
      C*=(.57+.36*opal)*(.94+.12*dirt);
    }
    if(M==73)C=shopCRT(Fibre,C);
    if(M==70) {
      // Thin incandescent seams break through a cooled layer of slag.
      // A fibril moves with the grate. Heat travels up through it.
      vec2 p=Fibre.xy*vec2(14.7,17.);
      float crust=noise(p)+.312*noise(p*3.475);
      float flame=noise(p*.835-vec2(.043,2.41)*time);
      float seam=1.-smoothstep(.019,.123,abs(crust-.659));
      float light=seam*(.379+.621*flame);
      float bed=1.-smoothstep(.052,.247,dot(Fibre.xy,Fibre.xy));
      C*=.527+.73*flame+.424*bed;
      C+=Fibre.z*light*mix(vec3(1.,.097,.322),vec3(1.27,.549,.135),smoothstep(.31,.794,flame));
      C*=.691+.309*smoothstep(.23,.49,crust);
    }
    if(M==67) {
      // Fired enamel and verdigris, sampled at the bind pose. A narrow
      // stain along the flecks of ash breaks up the broad bone plates.
      vec2 uv=Fibre.xy+Fibre.z*vec2(.537,.756);
      float fleck=noise(uv*66.);
      float soot=noise(uv*12.+fleck*.19);
      float cracks=1.-smoothstep(.009,.04+fwidth(soot)*.32,abs(soot-.394));
      float oxide=smoothstep(.677,.796,soot*.43+fleck*.57);
      C*=.927+.183*fleck-.316*cracks*smoothstep(.21,.71,fleck);
      C=mix(C,C*vec3(.522,.301,.289),oxide);
    }
    if(M==68) {
      // Cut muscle bundles run from insertion to insertion. The bone
      // frame transports the grain even when the elbow bends back.
      vec2 uv=vec2(Fibre.x+.697*Fibre.z,Fibre.y);
      float scar=noise(uv*18.);
      float strand=noise(uv*vec2(116.,8.)+vec2(1.76*scar,.38));
      float slit=smoothstep(.627,.819,strand);
      C*=.713+.368*scar+.261*(1.-strand)-.541*slit;
      C+=vec3(.19,.071,.043)*smoothstep(.714,.904,1.-strand)*scar;
    }
    if(M==64){
      // Cast bronze. Mottled green carbonate clings to the fluting and
      // recedes across the polished rim. Rest coordinates follow the bell.
      vec2 uv=Fibre.xz+Fibre.y*vec2(.614,1.527);
      float stain=noise(uv*8.2)*.68+noise(uv*31.)*.32;
      float pits=noise(uv*132.);
      float copper=smoothstep(.47,.69,stain+.09*pits);
      float crust=(1.-smoothstep(.16,.37,stain))*.51;
      C=mix(C,vec3(.216,.412,.364),copper*.87);
      C=mix(C,vec3(.117,.034,.043),crust);
      C*=.82+.34*pits;
    }
    if(M==60){
      // Local radiating venation and scales. The texture moves with the
      // wing even at stroke reversal. Use the same two samplers on Eco.
      vec2 wing=Fibre.xy;
      vec2 q=wing*vec2(2.51,1.);
      float fleck=noise(q*83.),rag=noise(q*27.);
      float along=wing.x+Fibre.z*.113*wing.y-.071*wing.y*wing.y;
      float edge=along+.028*(rag-.5)+.012*(fleck-.5);
      float dust=step(.735,edge)*step(.53,fract((edge-.674)*8.67));
      float margin=smoothstep(.669,.713,edge);
      float hem=1.-smoothstep(-.736,-.55,wing.y+.147*rag);
      float scour=rag*.31+fleck*.16;
      vec3 gold=vec3(.986,.718,.548)*(.56+scour);
      vec3 membrane=mix(vec3(.093,.047,.143),vec3(.326,.167,.393),
                            smoothstep(.13,.485,wing.x))*(.74+scour*1.42);
      membrane=mix(membrane,gold,hem*.81);
      membrane=mix(membrane,mix(vec3(.067,.041,.107),gold,dust),margin);
      float strand=abs(fract((wing.y+1.4)/(wing.x+.44)*5.+.034*rag)-.5);
      float vein=(1.-smoothstep(.019,.062,strand))*(1.-smoothstep(.55,.93,wing.x));
      C=mix(C,membrane,.884)*(1.-.6*vein);
      C+=vec3(.19,.106,.096)*step(.718,fleck)*step(.46,rag);
      pigmentPos=vec3(q,Fibre.z);
    }
    vec3 n=N*inversesqrt(max(.00001,dot(N,N)));
    if((material&255)==148 && !gl_FrontFacing)n=-n;
    if(mode==4){
      color=lightbox(C,n,pigmentPos,M,printedCase,radiant);
      return;
    }
    vec2 uv=gl_FragCoord.xy/res*2.-1.;
    vec2 xy=uv/lens;
    float grain=(noise(gl_FragCoord.xy)-.5)*.006;
    float vignette=1.-.16*dot(uv,uv);
    float blackout=night*(1.-vision);
    // Differentiate the green interior pools from the violet fog beyond a doorway.
    float insideRoom=step(.5,interior);
    vec3 fog=mix(vec3(.31,.39,.72),vec3(.055,.19,.23),insideRoom);
    fog=fog*(1.-.964*blackout)+vec3(.5,.64,.79)*flash;
    grain*=1.-.57*blackout;
    vec3 col;
    float plate=1.;
    if(mode==1){
      xy+=mat2(cant.x,-cant.y,cant.y,cant.x)*xy;
      float f=rot.w-xy.y*rot.z;
      vec3 ray=normalize(vec3(f*rot.x+xy.x*rot.y,xy.y*rot.w+rot.z,-f*rot.y+xy.x*rot.x));
      // Only the background sees the eclipse, cloud shapes and aurora.
      // Even fully fogged geometry must occlude them in the depth test.
      col=cloudDeck(ray,blackout,false);
#ifdef FOG_REACH
      col=mix(fogBank(ray,blackout),col,smoothstep(.046,.262,ray.y));
    }else if(mode==7){
      // At the street cutoff transmission is already zero. Use exactly
      // that colour, including weather and smoke, until the trees thin out.
      col=fogBank(normalize(P-eye),blackout);
#ifdef HIGHCROSS
    }else if(M>=120 && M<=127){
      vec3 delta=P-eye;
      float span=max(length(delta),.001);
      vec3 ray=delta/span;
      float sun=max(0.,dot(n,vec3(-.49,.79,.365)));
      float skyLight=(.465+.49*sun)*(1.-.885*blackout+flash);
      vec3 pigment=hcUpper(M,P,n,ray,C,skyLight,blackout,wallInk);
      if(M!=127)pigment*=mix(vec3(1.),overcastLight(),.57*cloudShade(P.xz));
      // Give each successive ridge a little less contrast. Avoid a blue
      // line between a nearby podium and the first overhanging storey.
      float lift=smoothstep(.015,.31,ray.y);
      float range=mix(.015,.0083,lift)*max(0.,span-19.);
      float crest=smoothstep(4.,29.,P.y);
      float view=max(transmission(delta,span),exp(-range)*(.56+.32*lift)*crest);
      col=mix(fogBank(ray,blackout),pigment,view*(1.-smoothstep(196.,265.,span)));
#endif
    }else if(M==87 || M==88){
      // Only unreachable scenery uses this layer. The tops of the
      // buildings break through the low bank and occlude the eclipse.
      // No local light, character or street material passes are needed.
      vec3 delta=P-eye;
      float span=max(length(delta),.001);
      vec3 ray=delta/span;
      float rise=smoothstep(-.026,.16,ray.y);
      float band=(.13+.54*rise)*exp(-.011*max(span-33.,0.));
      float visible=max(transmission(delta,span),band*(1.-smoothstep(146.,203.,span)));
      vec3 air=fogBank(ray,blackout);
      float sun=max(0.,dot(n,vec3(-.49,.79,.365)));
      vec3 pigment=C*(.36+.55*sun+.17*max(0.,n.y))*(1.-.94*blackout+flash);
      pigment*=mix(vec3(1.),overcastLight(),cloudShade(P.xz));
      if(M==88)pigment=C*(1.66-.84*blackout);
      col=mix(air,pigment,visible);
#endif
    }else if(mode==2){
      vec3 v=normalize(-P);
      vec4 mask=fibres(Fibre,2.51);
      mask.xy=mix(mask.xy,vec2(.5),.73*smoothstep(.316,.69,valueOf(C)));
      float metal=smoothstep(-.164,-.018,Fibre.y);
      float light=1.-.841*blackout*(1.-.31*min(1.,torch));
      col=painted(C,n,v,vec3(-.594,.702,-.394),n.x,mask,metal*.8,light+flash*.57);
      float shade=cloudShade(eye.xz)*(1.-.9*insideRoom);
      col*=mix(vec3(1.),mix(overcastLight(),vec3(1.),.33),shade);
      col+=rubine*strikeGlow.z*(.034+.125*max(n.y,0.))*(1.-.89*insideRoom);
      // The shell's bevel catches a long porcelain reflection. Its ends
      // and the split in the blade are drawn in millimetres on the prop.
      // This selects pale enamel, leaving the grip and diodes alone.
      vec3 mm=Fibre*1000.;
      float ivory=smoothstep(.438,.712,C.r)*smoothstep(.391,.62,C.g)
                 *(1.-smoothstep(.369,.541,C.r-C.b));
      float bevel=smoothstep(22.,49.,abs(mm.x))*smoothstep(14.,45.,mm.y);
      float major=mm.y+.21*mm.z-.107*mm.x;
      float boxSize=max(.57,fwidth(major));
      float blade=1.-smoothstep(2.7,3.1+boxSize,abs(major-56.));
      float blade2=1.-smoothstep(.26,.57+boxSize,abs(major-48.8));
      float scratch=1.-smoothstep(.18,.78+boxSize,abs(mm.y-.044*mm.z+7.));
      float coat=ivory*metal;
      float ridge=coat*bevel*(.59+.41*max(n.y,0.));
      col=mix(col,(col*vec3(.904,1.,1.073))*(.83+.20*smoothstep(.14,.28,n.y)),coat);
      col*=1.-.124*coat*scratch;
      col+=vec3(.62,.91,1.)*ridge*(.129+.309*blade+.148*blade2)*light*(1.-.82*mask.z);
      col+=vec3(.158,.103,.069)*strikeGlow.z*coat*smoothstep(.12,.24,n.y)*light;
      // Indigo shadow cut into the underside. The mask cannot light a blackout.
      col*=1.-vec3(.27,.19,.061)*(1.-smoothstep(-.16,.273,n.y))*(.82-.16*coat);
      col+=vec3(.006,.034,.071)*(.4+.6*coat)*light;

      // Roll highlights into ivory so pale enamel keeps its printed texture.
      vec3 enamelOver=max(vec3(0.),col-.624);
      col-=enamelOver-enamelOver/(1.+3.87*enamelOver);
      // The light rakes backwards across the enamel and fingers.
      float catchLight=.19+.63*max(0.,n.z)+.21*abs(n.x)+.19*blackout;
      col+=flare*(muzzleDye*.67+vec3(.33,.316,.297))*catchLight;
      if(radiant)col=C*(1.-.35*blackout);
      plate=pigmentID(C,n,radiant);
    }else if(M==7){
      // Every mist sprite is additive. Return before any of the opaque
      // surface lighting, bristle lookups or local light volume tests.
      float alpha=max(0.,1.-dot(N.xy,N.xy));
      float star=exp(-abs(N.y)*64.)*alpha*.28+exp(-abs(N.x)*67.)*alpha*.11;
#ifdef FOG_REACH
      float visible=transmission(P-eye,length(P-eye));
#else
      float visible=exp(-max(0.,length(P-eye)-2.)*mix(.035,.029,insideRoom));
#endif
      color=vec4(C,(alpha*alpha+star)*visible*(1.-smoke));
      return;
    }else if(M==15){
      float cover=max(0.,1.-dot(N.xy,N.xy));
      // Keep a little diffuse contact under the feet without doubling
      // the darkness where a fully lit caster is already projected.
      float density=skyTile.w>0.?.71:.91;
      color=vec4(.012,.009,.027,cover*cover*density*N.z*(1.-smoke));
      return;
    }else if(M==17){
      // An impact is clipped to the surface on which it was heard.
      float r=length(N.xy);
      float side=texture(basins,P.xz/GROUND_SPAN+.5).r-rainfall.x;
      float water=Fibre.y;
      if(water>0.){
        vec4 lane=texture(shade,P.xz/GROUND_SPAN+.5);
        water=step(30.,P.x)*step(0.,P.z)*(1.-step(.5,max(lane.g,lane.a)));
      }
      float contact=max(water,smoothstep(-.013,.032,side));
      float wave=r-Fibre.x+.024*(noise(P.xz*12.)-.5);
      float crest=1.-smoothstep(.0,.046,abs(wave));
      crest+=.51*(1.-smoothstep(.0,.041,abs(wave+.125)));
      color=vec4(C*(1.-.88*blackout+.22*torch),crest*N.z*contact*(1.-smoke));
      return;
    }else if(M==16){
      // Wet membrane on a terrain-conforming patch. Thin cream foam marks
      // the actual edge of the slick, with ripples rupturing inside.
      float r=length(N.xy);
      float lump=noise(P.xz*3.26+time*vec2(.19,-.16));
      float grit=noise(P.xz*16.7+1.8*lump);
      float edge=r+.074*(lump-.57)+.016*(grit-.5);
      float foam=smoothstep(.84,.947,edge)+.36*step(.68,grit)*smoothstep(.44,.86,lump);
      float pulse=1.-smoothstep(.006,.061,abs(fract(edge*3.5-time*.61)-.53));
      vec3 wet=mix(vec3(.139,.122,.065),vec3(.557,.549,.214),lump);
      wet+=vec3(.684,.614,.362)*min(1.,foam+.43*pulse+.38*step(.8,grit));
      color=vec4(wet*(1.-.41*blackout),(.73+.22*lump)*N.z*(1.-smoothstep(.964,1.003,edge))*(1.-smoke));
      return;
    }else if(M==8){
      vec3 streak=C*(1.-.77*blackout+.24*torch);
      // Rain and the spray at its feet catch the same four lamps as the road.
      for(int i=0;i<4;i++){
        float gel=lights[i].w;
        if(gel==0.)continue;
        vec3 delta=lights[i].xyz-P;
        vec3 hue=lampTint(gel);
        float gain=lampPower(gel);
        if(detailTier>=2 && float(i)==castLamp.w && delta.y>.27 && delta.y<12.){
          // Resolve a single comparison for each narrow streak instead
          // of the broad penumbra used on masonry.
          vec2 ndc=-.21875*delta.xz/delta.y;
          if(max(abs(ndc.x),abs(ndc.y))<.98){
            vec3 tap=vec3(.25*ndc+vec2(.25,.75),(64.-16./delta.y)/63.-.00012);
            float open=textureLod(casterDepth,tap,0.);
            if(skyTile.w>0.)open=min(open,textureLod(casterDepth,tap+vec3(.5,0.,0.),0.));
            gain*=1.-castMix*.83*(1.-open);
          }
        }
        streak+=hue*(1.52*gain/(1.+dot(delta,delta)*.322));
      }
      vec3 litDrop=muzzleLight.xyz-P;
      if(muzzleLight.w>0. && dot(litDrop,litDrop)<10. && muzzleVisible(-litDrop))
        streak+=muzzleDye*muzzleLight.w*(1.-smoothstep(.3,10.,dot(litDrop,litDrop)));
#ifdef DISTRICT_TRIAL
      if(cableArc.w>0.){
        vec3 gap=cableArc.xyz-P;
        streak+=vec3(.31,.63,.9)*cableArc.w*(1.-smoothstep(.05,7.,dot(gap,gap)));
      }
#endif
      float opacity=.61;
      if(detailTier>0){
        // A short silver head runs ahead of a fading tail. The two
        // vertices carry the same phase through a rebound at the kerb.
        opacity=mix(.19,.91,smoothstep(.0,.84,Fibre.x));
        streak+=streak*.44*smoothstep(.79,1.,Fibre.x);
        if(torch>0.){
          float catchlight=(1.-smoothstep(.075,.37,length(xy)))*(1.-smoothstep(2.,10.,length(P-eye)));
          streak+=vec3(.49,.44,.38)*catchlight;
        }
      }
      color=vec4(streak,opacity*(1.-smoke)*smoothstep(.39,1.32,length(P-eye)));return;
    }
    else{
      vec3 d=P-eye;
      float l=max(.001,length(d));
      vec3 ray=d/l;
      vec2 coord=abs(N.y)>.55?paintP.xz:vec2(paintP.x+paintP.z,paintP.y);
      if(plant)coord=paintP.xz+vec2(.367,.841)*paintP.y;
      float coarse=noise(coord*.62);
      float grit=noise(coord*8.);
      // Pixel footprint on the actual face, in metres. A grazing
      // angle loses its fine strokes sooner than a wall at the same range.
      // Resolve the broad relief for longer than an individual grain.
      vec3 worldSpan=fwidth(P);
      float metre=max(worldSpan.x,max(worldSpan.y,worldSpan.z));
      float fleck=1.-smoothstep(.006,.047,metre);
      float reliefReach=1.-smoothstep(.027,.129,metre);
      float detail=mix(.5,noise(coord*36.),fleck);
      float dark=(coarse-.5)*.29+(grit-.5)*.068+(detail-.5)*.048;
      bool shopSlab=M==55 && n.y>.97;
      bool groundSurface=M==2||M==6||M==11||M==84||M==90||M==91||shopSlab;
#ifdef HIGHCROSS
      groundSurface=groundSurface||((M>=116 && M<=118) && N.y>.86);
#endif
#ifdef BLACKPINE
      groundSurface=groundSurface||((M==134||M==144) && N.y>.79);
#endif
#ifdef DISTRICT_TRIAL
      bool decking=(M==71||M==72)&&N.y>.7;
      groundSurface=groundSurface||decking;
#endif
      bool actor=mode==3||M==13||printedCase;
      int finish=finishCode&15;
      bool prop=finish>0;
      bool wall=!groundSurface&&!actor&&!plant&&M!=4&&M!=1&&M!=10;
      // Sample just outside the surface. On the two sides of a wall this
      // distinguishes a sunlit facade from the inside of the same room.
      vec2 weather=textureLod(basins,(P.xz+(groundSurface?vec2(0.):n.xz*.55))/GROUND_SPAN+.5,0.).rg;
      float roof=min(1.,weather.g*4.);
      float outside=1.-.91*roof;
      // Rain wets exposed surfaces ahead of the flood line. After the
      // shower, the same slowly draining reservoir as footsteps takes over.
      float moisture=(1.-roof)*max(.83*rainfall.y,1.-smoothstep(.31,.89,rainfall.x));
      float exposure=moisture*sat(.23+.77*n.y-.6*dot(n.xz,windFront.xy));
      float cloud=cloudShade(P.xz)*outside;
      float nearPaint=1.-smoothstep(12.,42.,l);
      vec3 base=C;
      vec4 marks=vec4(.5,.5,0.,0.);
      if(actor && !prop) {
        // Keep the chromatic key above the head and let street lamps
        // describe the side of the figure that faces each practical light.
        vec3 local=dot(pigmentPos,pigmentPos)>0.?pigmentPos:paintP;
        marks=fibres(local,1.04);
        if(faceInk)marks=mix(vec4(.5,.5,0.,0.),marks,.19);
        base*=1.+.26*(marks.x-.5)+.14*(marks.y-.5);
        plate=mix(pigmentID(C,n,radiant),1.,smoothstep(14.,36.,l));
      } else if(l<46.){
        vec2 brushUV=vec2(coord.x+.157*coord.y,coord.y-.23*coord.x);
        marks=texture(bristles,brushUV*(groundSurface?.225:.334));
        dark+=nearPaint*((marks.x-.5)*.239+(marks.y-.5)*.096-.438*marks.z);
      }
      if(prop)plate=mix(pigmentID(C,n,radiant),1.,smoothstep(14.,36.,l));
      if(scrap){
        plate=pigmentID(C,n,false);
        base*=1.-.26*moisture;
        dark*=.31;
      }
      if(M==4){
        vec3 leaves=mix(vec3(.043,.067,.102),vec3(.182,.375,.217),smoothstep(.03,.95,N.y));
        base=mix(base,leaves,(material&255)==148?.154:.47);
        base+=.13*vec3(.51,.889,.446)*step(.75,marks.x)*max(N.y,0.);
      }
      if(!groundSurface&&!actor){
        float lift=.62+.38*smoothstep(.14,1.3,coarse+aboveGround*.15);
        vec3 key=diffuseRamp(dot(n,vec3(-.49,.79,.365))+.11*(marks.x-.5));
        base=base*lift*mix(vec3(.776,.896,1.045),key,.43-.31*cloud)+vec3(.018,.03,.075)*max(N.y,0.);
        if(wall){
          base+=nearPaint*(.044*porcelain*marks.a+.024*step(.72,marks.x)*river);
          float plane=dot(n,vec3(.071,.024,-.037));
          plate=mix(1.,clamp(.701+plane+.166*valueOf(C),.631,.867),1.-smoothstep(16.,55.,l));
        }
      }
      float enamel=0.,heightMM=0.,drainage=0.;
      if(plant){
        // Every preset writes the same silhouette to depth. Only the ink
        // inside it and the response of the waxy tips to rain get finer.
        float sun=smoothstep(.24,.59,aboveGround*.62+.21*dot(n,vec3(-.53,.8,.28))+.17*coarse);
        base=mix(base*vec3(.72,.86,.85),base*vec3(1.31,1.24,1.08),sun);
        base+=vec3(.009,.029,.036)*(1.-sun);
        base*=1.+nearPaint*((marks.x-.5)*.47-.28*marks.z);
        if(detailTier>0 && l<26.){
          vec2 uv=paintP.xz+vec2(.68,-1.07)*paintP.y;
          if(M==155)uv=paintP.xz*2.42+vec2(.27,.15)*paintP.y;
          float leaf=noise(uv*vec2(8.,13.)+.42*(marks.xy-.5));
          float stroke=smoothstep(.538,.679,leaf+.17*(detail-.54));
          base*=1.+nearPaint*(.54*stroke-.17)*reliefReach;
          if(leafBlade && l<4.){
            // Hand-inked midrib and paired side veins. Fade as the strokes
            // get too small to resolve, preserving full opaque coverage.
            float u=Fibre.x;
            float v=Fibre.y+.038*sin(u*6.28);
            float a=abs(v);
            float aa=max(.005,fwidth(v));
            float rib=1.-smoothstep(.014,.042+aa,a);
            float sweep=u*5.3-a*(1.25-.38*u)-.1*step(0.,v);
            float branch=1.-smoothstep(.012,.058+aa,abs(fract(sweep+.5)-.5));
            float ink=(1.-smoothstep(1.7,4.,l))*(1.-smoothstep(.032,.122,aa));
            base*=1.+ink*(.36*rib-.21*branch*(1.-a)+.087*sign(v));
          }
        }
        base+=vec3(.065,.095,.054)*moisture*sun*smoothstep(.58,.92,marks.x);
        enamel=.021*exposure;
        plate=mix(.842,1.,smoothstep(5.,25.,l));
      }
      if(M==82){
        // Scuffed stove enamel on the recording desk. Keep the cream lip
        // glossy and use the existing paint grain for small chips.
        enamel=smoothstep(.11,.49,.37*grit+.58*detail);
        base*=.78+.24*enamel;
      }
      // Tile, cast slabs, folded steel, planks, brick and wired glass.
      // Sample in metres so corners, split walls and lintels stay in register.
      // Everything fine lives in the mip chain. The big two-tone silhouettes
      // and the ink under the roof have to read through the rain at a distance.
      bool glass=M==59||M==89;
      bool skin=((M>=54 && M<=58)||glass) && abs(n.y)<.2;
      float bounce=1.0, glazeWall=0.;
      float edgeWash=0.,wetWall=0.;
#ifdef HIGHCROSS
#ifdef BLACKPINE
      if(M==150){
        vec2 uv=abs(N.y)>.51?P.xz:vec2(P.x*.85-P.z*.63,P.y+.076*P.x+.16*P.z);
        vec3 split=texture(wallInk,vec3(uv*.336,WORKS_FIRST+89.)).rgb;
        base*=.24+split.r*.992;
        base=mix(base,vec3(.177,.239,.133)*(.63+split.r*.61),split.g*.77);
        glazeWall=split.b*(.11+.45*exposure);
        bounce=.45+.63*split.r;
        heightMM=(split.r-.66)*18.;
      }
      if(M>=134 && M<=145){
        // Physical scale across every bay. Keep matte slag, bark and brick
        // distinct from the crests of wet ribs, polished tools and wired glass.
        vec2 metres=abs(n.y)>.52?P.xz:vec2(abs(n.z)>abs(n.x)?P.x:P.z,P.y);
        float freq=M==134?.366:M==135?.72:M==136?.32:M==137?.867:
                   M==138?.238:M==139?.52:M==140?.431:M==141?.43:
                   M==142?1.36:M==143?.612:M==144?.448:.612;
        vec3 mask=texture(wallInk,vec3(metres*freq,WORKS_FIRST+float(M-118))).rgb;
        bool soft=M==134||M==135||M==137||M==143||M==144;
        bool showRust=M==136||M==139||M==140||M==142||M==145;
        float rain=exposure*(.42+.58*smoothstep(.26,.81,mask.r*.6+coarse*.46));
        float fade=soft?.29:.14;
        base*=max(.19,mask.r*1.47)*(1.-fade*rain);
        vec3 stain=showRust?vec3(.348,.156,.073):
            M==134?vec3(.126,.193,.132):M==135?vec3(.153,.201,.141):
            M==143?vec3(.261,.153,.094):vec3(.144,.155,.153);
        base=mix(base,stain*(.59+.63*mask.r),mask.g*(M==141?.23:.76));
        heightMM=(mask.r-.67)*(M==136?19.:soft?8.:M==142?2.1:5.);
        enamel=mask.b*(.13+.47*rain);
        wetWall=rain;
        if(groundSurface)drainage=(mask.b-.15)*.63+(.56-mask.r)*.39;
        glazeWall=mask.b*(M==141?.86:soft?.12:.49);
        bounce=.49+.71*mask.r;
        if(M==141)base+=vec3(.06,.14,.169)*mask.b*smoothstep(-.11,.21,reflect(ray,n).y);
      }
#endif
      if(M>=130 && M<=133){
        vec2 metres=abs(n.y)>.52?P.xz:vec2(dot(P.xz,vec2(n.z,-n.x)),P.y);
        float scale=M==130?.471:M==131?.688:M==132?.32:1.074;
        vec3 mask=texture(wallInk,vec3(metres*scale,float(M-27))).rgb;
        base*=1.33*mask.r+.024;
        base=mix(base,base*vec3(.36,.54,.49),mask.g);
        enamel=mask.b*.31;
        heightMM=(mask.r-.67)*(M==131?7.:1.86);
        bounce=.56+.57*mask.r;
      }
      if((M>=113 && M<=119)||M==128){
        vec2 metres=abs(n.y)>.52?P.xz:vec2(dot(P.xz,vec2(n.z,-n.x)),P.y);
        float k=M==113?.18:M==114?.495:M==115?.405:M==116?.347:
                M==117?1.284:M==118?.484:M==128?.42:.43;
        vec3 mask=texture(wallInk,vec3(metres*k,M==128?75.:float(M-45))).rgb;
        float runoff=exposure*(.35+.61*smoothstep(.24,.9,coarse+mask.g));
        base*=max(.22,1.395*mask.r-.25*mask.g)*(1.-runoff*(M==113?.4:.18));
        base=mix(base,vec3(.222,.096,.064),mask.g*.65);
        enamel=mask.b*(.41+.29*runoff);
        glazeWall=mask.b*.84;
        wetWall=runoff;
        if(groundSurface)drainage=(.56-mask.r)*.58+.42*mask.g;
        heightMM=(mask.r-.67)*(M==117?15.:7.);
        bounce=.39+.86*mask.r;
        if(M==119)base+=vec3(.045,.089,.127)*smoothstep(-.19,.23,reflect(ray,n).y);
      }
#endif
      if(skin){
        bool wood=M==57,slab=M==55;
        vec2 face=vec2(dot(P.xz,vec2(n.z,-n.x)),P.y);
        vec3 coat=texture(wallInk,vec3(face*.25,glass?5.:float(M-54))).rgb;
        float relief=coat.r*(M==58?1.58:1.51);
        float edge=Fibre.y;
        float water=smoothstep(.545,.79,noise(face*vec2(5.4,.29))+.15*coarse);
        float oxide=max(coat.g,.44*water*(1.-smoothstep(.06,1.36,edge)));
        // Painted dado. A broken cap line, apron and damp tide mark are
        // separate from the ink drawn directly over the moulding.
        float high=slab?.95:M==56?.72:M==58?1.64:1.25;
        float wear=.085*(grit-.5)+.055*(marks.x-.5)+.62*coat.g;
        float height=aboveGround-high+wear;
        float border=1.-smoothstep(.042,.065,abs(height-.106));
        float lower=(1.-smoothstep(-.016,.018,height));
        vec3 under=slab ? vec3(.39,.50,.62) : M==54?vec3(.28,.70,.68):
                   M==56?vec3(.4,.46,.64):vec3(.584,.523,.608);
        float mixPaint=(1.-smoothstep(.4,.79,oxide))*(wood?.20:M==58?.39:1.);
        vec3 rail=M==54||M==58 ? vec3(.76,.228,.283) : vec3(.745,.556,.317);
        base*=mix(vec3(1.),under,lower*mixPaint);
        base=mix(base,rail*(.72+.28*coarse),border*mixPaint*.72);
        vec3 rust=wood?vec3(.254,.153,.118):M==56||M==58?vec3(.333,.126,.081):vec3(.165,.148,.18);
        base=mix(base,rust,oxide*.87);
        float rising=1.-smoothstep(.12,.73+.67*coarse,aboveGround+.139*grit-.18*water);
        base*=1.-rising*vec3(.42,.31,.31);
        // The base of the wall wicks moisture. Above it, favour vertical
        // runs from the folded lip and the windward face. Brick, timber
        // and cast slabs absorb much more light than fired tile and steel.
        bool porous=wood||slab||M==58;
        float run=exposure*sat(.17+water*.84+coat.b*.33);
        float absorb=max(rising*moisture,run);
        wetWall=absorb;
        base*=relief*(1.-absorb*(porous?.34:.165));
        float seal=porous?.115:.51;
        glazeWall=(seal*coat.b+run*(porous?.21:.69))*(1.-.72*oxide);
        heightMM=(porous?12.:7.)*(coat.r-.65)-1.85*coat.g+1.6*(detail-.5);
        bounce=clamp((.18+relief*.87)*(1.-rising*.23),.09,1.2);
        dark*=.61;
        if(glass){
          // Planar environment colour on opaque safety glass. The etched
          // wire and the water stay fixed as the reflected horizon moves.
          float rim=min(min(Fibre.x,Fibre.z),edge);
          float seal=smoothstep(.0,.13,rim);
          float shine=sq(1.-sat(abs(dot(n,ray))));
          vec3 reflected=reflect(ray,n);
          float highSky=smoothstep(-.16,.36,reflected.y+.048*(coarse-.5));
          float wetFilm=moisture*smoothstep(.68,.94,coat.b);
          heightMM=wetFilm*1.7;
          float ripple=(2.*wetFilm+1.)*(grit-.5)*.026;
          float horizon=reflected.y+ripple;
          vec3 low=vec3(.042,.067,.104);
          vec3 sky=mix(low,vec3(.303,.356,.619),highSky);
          // Broken ribbon of reflected light across the panel and its bevel.
          float stripe=abs(horizon+.19*dot(reflected.xz,vec2(.563,-.726))-.11);
          float glint=1.-smoothstep(.006,.038+fwidth(stripe),stripe);
          sky+=vec3(.14,.168,.236)*glint;
          sky*=1.-.894*blackout;
          float panes=relief*(.84+.19*coarse)*(1.-.27*water)*(.42+.58*seal);
          if(M==89){
            // Light behind the glass, with a blind just beyond the wire.
            float along=face.y*8.2+.024*grit;
            float blind=(1.-smoothstep(.035,.17,abs(fract(along)-.5)))
                       *(1.-smoothstep(.14,.56,fwidth(along)));
            base=C*panes*(.79-.205*blind)*(.70+.30*smoothstep(.04,.43,edge));
          }else{
            base=C*panes*(.42-.093*blackout);
          }
          if(detailTier>0 && l<60. && Fibre.x+Fibre.z>.57){
            float nearPane=(1.-smoothstep(32.,60.,l))*(1.-smoothstep(.05,.127,metre));
            vec3 room=behindPane(C,ray,n,metre,M==89)*panes;
            if(M!=89)room*=1.-.22*blackout;
            base=mix(base,room,nearPane*.86);
            // A disturbed skyline in the specular layer. Its angle belongs
            // to the eye ray, while the old wire, scratches and rain do not.
            float horizonBand=textureLod(tex,(reflected.xz*9.6+8.)/128.,0.).r;
            float city=smoothstep(.023,.054,horizon+.23*horizonBand-.145);
            sky=mix(sky,sky*(.55+.91*city)+vec3(.033,.061,.095)*city*(1.-.86*blackout),nearPane);
            if(rainfall.y>.02 && metre<.036 && l<16.){
              float wet=runlets(face,metre)*rainfall.y*seal*(1.-smoothstep(12.,16.,l));
              base+=wet*vec3(.17,.24,.29)*(.81+shine)*(1.-.72*blackout);
              heightMM+=wet*2.2;
            }
          }
          base+=sky*(.26+.82*shine)*seal;
          base+=vec3(.093,.135,.179)*wetFilm*(.31+.69*shine);
          plate=.66;
          dark*=.4;
          glazeWall=(.46+.26*seal)*(1.-.43*water);
          bounce=.36+.22*panes;
        }
      }
      if((M==12 || (skin&&!glass)) && abs(N.y)<.2) {
        // Distance to each edge was baked into the padding of the mesh.
        // Large wedges of violet shadow, broken with short, dry pen marks.
        float left=Fibre.x,right=Fibre.z,top=Fibre.y;
        float shadeWidth=.136+.083*coarse;
        float shadow=min(min(left-.093,right*.52-.087),top*.57-.057);
        shadow=min(shadow,left*.71+top*.47-.633);
        shadow=min(shadow,.809*right+.754*aboveGround-1.52);
        shadow=min(shadow,.68*aboveGround+.39*left-.71);
        float pen=shadow-.104*(marks.x-.54)-.083*(grit-.5);
        float fill=1.-smoothstep(-.068,.138+shadeWidth*.5,pen);
        float envelope=1.-smoothstep(.018,shadeWidth+.467,pen);
        float line=(coord.x-.51*coord.y)*17.17+(grit-.5)*.23;
        float reach=1.-smoothstep(.13,.503,fwidth(line));
        edgeWash=envelope*reach;
        // Lower settings keep the single original mark. At higher settings
        // the mean density of that pen becomes a wash under one line family.
        float hatch=skyTile.z>0.?.414:1.-smoothstep(.13,.284,abs(fract(line)-.5));
        hatch*=edgeWash;
        vec3 dusk=mix(vec3(.316,.286,.399),vec3(1.25,1.07,1.),smoothstep(-.32,.34,dot(n,vec3(-.78,.23,.46))));
        dusk=mix(dusk,vec3(.735,.776,.851),cloud*.61);
        base*=dusk*(1.-(.48-.265*cloud)*fill)*(1.-(.45-.283*cloud)*hatch);
        bounce*=1.-.51*fill;
        base*=1.-.182*(1.-smoothstep(.04,1.23,top));
        dark*=.748;
      }
      if(M>=20 && M<44) {
        vec3 pigment=texture(prints,vec3(Fibre.xy,float(M-20))).rgb;
        base=pigment*(.856-.183*insideRoom)*(.889+.111*smoothstep(.1,.9,P.y));
        base+=vec3(.014,.024,.059);
        dark*=.22;
        plate=.72;
      }
      // Single RGBA lookup for soft occlusion, tarmac, footpath and pavement.
      // The same surveyed centre lines drive footfalls and the paper map.
      // The chip pattern can wander a little across a road. Kerbs,
      // structural joints and the flood map stay in their own coordinates.
      vec2 chipping=P.xz+vec2(.29,-.22)*(coarse-.5);
      float recess=drainage,tooth=0.;
      vec3 shopStone=vec3(0.);
      if(shopSlab){
        shopStone=texture(wallInk,vec3(P.xz*.25,1.)).rgb;
        heightMM+=5.6*(shopStone.r-.61)-2.1*shopStone.g;
      }
      vec4 surface=vec4(1.,0.,0.,0.);
      if(M==2||M==6||M==90||M==91) surface=texture(shade,P.xz/GROUND_SPAN+.5);
      // Wide dressed stone around the buildings and pavement ribbons.
      // They use world metres like the tarmac, independently of the map UVs.
      if(M==90 || M==91){
        vec3 chips=texture(wallInk,vec3(chipping*.251,7.)).rgb;
        float granite=chips.r-.604;
        float wear=smoothstep(.26,.77,.63*coarse+.25*grit+.12*detail);
        tooth=granite;
        recess=chips.b-.32+.47*chips.g;
        if(M==90){
          vec2 tile=P.xz*vec2(.873,1.52)+.014*(chips.g-.247);
          float span=min(.13,.62*length(fwidth(tile)));
          tile.x+=.5*mod(floor(tile.y),2.);
          vec2 distanceToJoint=.5-abs(fract(tile)-.5);
          float mortar=min(distanceToJoint.x,distanceToJoint.y*.56);
          float joint=(1.-smoothstep(.002,.011+span,mortar))*(.014/(.014+span));
          float silt=(1.-smoothstep(.003,.064+.054*grit,mortar));
          float lip=(1.-smoothstep(.0,.009+span,abs(mortar-.016)))*(.012/(.012+span));
          float slab=textureLod(tex,(floor(tile)+13.37)/128.,0.).r;
          base=C*(.424+.204*slab+.61*granite+.115*detail+.053*grit-.091*wear);
          base*=1.-.39*joint-.176*silt+.187*lip-(.55+.22*grit)*chips.g;
          recess+=.53*joint+.19*silt-.08*lip;
          heightMM=-6.2*joint+1.35*lip;
          bounce=.784;
        }else{
          vec2 uv=P.xz*.72;
          float weed=smoothstep(.19,.796,.51*noise(uv*.56)+.339*coarse+.281*marks.b);
          vec3 silt=vec3(.167,.147,.156)+vec3(.088,.037,.021)*grit;
          base=mix(C*vec3(.503,.649,.708),silt*.683,weed);
          base*=.532+.209*detail+.356*grit+.71*granite+.116*coarse;
          base*=1.-.372*chips.g;
          bounce=.542;
        }
      }
      if(M==2) {
        vec3 weight=smoothstep(vec3(.085),vec3(.93),surface.gba+(coarse-.5)*.14);
        float gravel=.77+.31*grit+.13*detail;
        vec3 dirt=vec3(.236,.195,.166)*gravel;
        base=mix(base,dirt,weight.y);
#ifdef DISTRICT_TRIAL
        // Saw cuts on the loading aprons. Fade the joints before the
        // projected groove becomes smaller than a pixel in the distance.
        vec3 aggregateInk=texture(wallInk,vec3(chipping*.227,7.)).rgb;
        vec2 tile=P.xz*.541;
        vec2 ft=abs(fract(tile+.0025*grit+.006*aggregateInk.g)-.5);
        float border=max(ft.x,ft.y);
        float grazing=smoothstep(.0,.082,abs(ray.y));
        float span=min(.065,.54*length(fwidth(tile)));
        float joint=smoothstep(.49-span,.499,border)*grazing*(.012/(.012+span));
        float shoulder=smoothstep(.443+.025*grit,.497,border);
        float lip=(1.-smoothstep(.0,.006+span,abs(border-.486)))*.008/(.008+span);
        float flint=aggregateInk.x-.603;
        tooth=flint;
        float aggregate=.852+.137*detail+.146*grit-.51*joint+.944*flint;
        aggregate+=.19*lip-.167*shoulder-.48*aggregateInk.g;
        heightMM=weight.z*(-7.*joint+.93*lip);
        vec3 slab=vec3(.224,.232,.256)*aggregate;
        base=mix(base,slab,weight.z);
        // Worn aggregate, darker sealed repairs and loose grit. Retain
        // the baked road boundaries shared with footsteps and the map.
        float wear=smoothstep(.54,.83,grit*.48+coarse*.38+detail*.31);
        float chip=wear*(.5+.5*grazing)*(1.-smoothstep(7.,27.,l));
        vec3 tar=mix(vec3(.078,.091,.134),vec3(.171,.175,.191),chip);
        tar*=.738+.221*coarse+.175*grit+.129*detail+.942*flint;
        tar*=1.-.57*aggregateInk.g;
        base=mix(base,tar,weight.x);
        recess=(aggregateInk.b-.32+.52*aggregateInk.g)*max(weight.x,weight.z)
               +(.59*joint+.119*shoulder)*weight.z;
#else
        base=mix(base,vec3(.086,.101,.156)*(.89+.23*coarse),weight.x);
#endif
        base+=.022*sin(P.x*1.8+coarse)*grit;
      }
#ifdef DISTRICT_TRIAL
      if(M==71) {
        // A 26 mm gap projects below one pixel very quickly. Fade the
        // ink into the average timber tone before it aliases on the walk.
        vec2 plank=Fibre.xy/255.;
        float edge=min(plank.x,1.-plank.x);
        float pin=min(plank.y,1.-plank.y)-.091;
        float span=min(.48,l*.0031/max(.08,abs(ray.y)));
        float visibility=1.-smoothstep(.042,.31,span);
        float joint=1.-smoothstep(.018,.031+span*.34,edge);
        vec2 boss=vec2((plank.x-.5)*.29,pin);
        float nail=1.-smoothstep(.011,.022+.22*span,length(boss));
        float grain=noise(plank*vec2(22.,1.6)+coarse*.43);
        vec3 board=texture(wallInk,vec3(plank*vec2(1./24.,.51)+vec2(.25,0.),3.)).rgb;
        base*=.86+visibility*((grain-.39)*.31-.51*joint-.39*nail+.25*(board.r-.6));
        heightMM=visibility*(4.1*board.r+2.6*grain-6.*joint-3.*nail);
      }
#endif
      if(M==3){
        // Rolled and painted steel. Project the roll along the actual face
        // so rotated buildings and equipment keep the same texture scale.
        vec2 face=abs(n.y)>.62?paintP.xz:vec2(dot(paintP.xz,vec2(n.z,-n.x)),paintP.y);
        vec3 steel=texture(wallInk,vec3(face*.29,6.)).rgb;
        float bare=smoothstep(.19,.72,steel.g);
        float corrosion=bare*(1.-smoothstep(.12,.51,steel.b));
        float stain=smoothstep(.59,.83,noise(face*vec2(4.1,.26))+.12*grit);
        float rim=sq(1.-sat(abs(dot(ray,n))));
        float drops=exposure*(.31+.46*stain+.26*steel.b);
        enamel=sat(.061+.32*steel.b+.37*bare-.24*stain+.64*drops);
        base*=(.27+1.124*steel.r)*(1.-.181*drops);
        base=mix(base,vec3(.245,.145,.112),stain*.28);
        base=mix(base,vec3(.424,.473,.514)*(.3+steel.r),bare*.76);
        enamel*=1.-.91*corrosion;
        base=mix(base,vec3(.281,.113,.064)*(.39+steel.r),.84*corrosion);
        base+=vec3(.07,.125,.20)*rim*enamel;
        bounce=.29+.74*sat(valueOf(C))+.14*bare;
        heightMM=5.6*(steel.r-.64)-2.7*bare+1.5*stain;
        dark*=.61;
      }
      if(prop){
        // Read one ink sheet per face. Each swatch keeps a distinct light
        // response, even where multiple finishes belong to the same model.
        bool grain=finish==TIMBER||finish==BOARDS;
        bool stone=finish==STONE;
        bool pane=finish==GLASS;
        bool coated=finish==PAINT||finish==METAL;
        vec2 face=abs(n.y)>.62?P.xz:vec2(abs(n.z)>abs(n.x)?P.x:P.z,P.y);
        if(finish==BOARDS){
          // The board axis is baked before the mesh is split into cells.
          // A rotated pallet must not inherit the direction of the street.
          float a=float(finishCode>>4)*.19634954;
          vec2 axis=vec2(cos(a),sin(a));
          face=vec2(abs(n.y)>.62?dot(P.xz,vec2(-axis.y,axis.x)):P.y,dot(P.xz,axis));
        }
        float layer=grain?3.:pane?5.:coated||finish==RUBBER?6.:7.;
        vec3 ink=texture(wallInk,vec3(face*(grain?.30:stone?.25:.43),layer)).rgb;
        float edge=sq(1.-sat(abs(dot(n,ray))));
        float water=exposure*(.36+.64*smoothstep(.26,.73,coarse+.26*ink.b));
        float fade=1.-smoothstep(9.,27.,l);
        float relief=ink.r-.63;
        float ridges=detail-.5;
        if(grain||stone){
          float depth=grain?.79:1.48;
          base*=1.+fade*(relief*depth-.41*ink.g+.14*ridges);
          base*=1.-water*vec3(.391,.365,.305);
          heightMM=relief*(grain?7.5:12.)-2.1*ink.g+1.43*ridges;
          enamel=.089*water;
        }else if(coated){
          float exposed=smoothstep(.18,.78,ink.g);
          float oxide=exposed*max(1.-smoothstep(.12,.51,ink.b),smoothstep(.35,.76,.67*coarse+.39*grit));
          float foil=finish==METAL?1.:exposed;
          base*=1.+fade*(1.02*relief+.087*ridges)-.126*water;
          base=mix(base,vec3(.32,.363,.418),.54*exposed*fade);
          base=mix(base,vec3(.273,.113,.073),.81*oxide*fade);
          enamel=sat(.081+.34*foil+.112*ink.b+.44*water)*(1.-.87*oxide);
          heightMM=4.9*relief-2.3*exposed+.52*ridges;
        }else if(pane){
          float drops=moisture*smoothstep(.69,.94,ink.b);
          vec3 sky=reflect(ray,n);
          float horizon=smoothstep(-.07,.28,sky.y+.064*drops);
          base=base*(.82+.28*relief)+vec3(.09,.127,.22)*horizon*(.42+.58*outside);
          base+=vec3(.117,.157,.21)*(edge+.69*drops);
          enamel=.619;
          heightMM=1.8*drops;
        }else{
          // Rubber and woven canvas take up road dirt. Leaves darken
          // under rain but keep a small directional glint on their tops.
          bool leaf=finish==LEAF||finish==CANOPY;
          float gritLine=1.-smoothstep(.04,.42,aboveGround+.08*grit);
          float rub=finish==RUBBER?1.:0.;
          base*=1.+fade*(.61*relief+.21*ridges)-water*mix(.29,.117,rub);
          base=mix(base,vec3(.203,.156,.139),rub*gritLine*grit*.27);
          enamel=water*(leaf?.234:rub*.093);
          heightMM=2.7*relief+1.18*ridges;
          if(!leaf && l<7.){
            // Raised threads in tightly woven cloth and fine mould lines
            // in the rubber. Fade both as the pitch falls below a pixel.
            vec2 weave=face*(rub>.5?vec2(13.,31.):vec2(76.,93.));
            float read=1.-smoothstep(.18,.61,length(fwidth(weave)));
            vec2 fibre=abs(fract(weave)-.5);
            float rib=rub>.5?(.56-smoothstep(.13,.29,fibre.y)):
                (.49-smoothstep(.27,.46,max(fibre.x,fibre.y)));
            base*=1.+read*mix(.187,.31,rub)*rib;
            heightMM+=read*(1.3+2.4*rub)*rib;
          }
        }
        bounce=clamp(.26+valueOf(base)*1.03,.32,.94);
      }
      // The paving joints use the bearing of the property or street they follow.
      // Only the fine overpaint has a backing layer. Each slab has a single top.
      if((M==116||M==134) && finishCode>=256){
        int course=finishCode>>8;
        vec2 f=Fibre.xy;
        float px=clamp(metre,.001,.11);
        float closeup=1.-smoothstep(.017,.065,px);
        float fine=1.-smoothstep(.045,.14,metre);
        float wear=noise(P.xz*1.63+vec2(17.,31.));
        float marbling=noise(P.xz*3.12+vec2(9.,24.));
        float scar=noise(f*vec2(.84,21.));
        float pulp=noise(f*vec2(9.,2.3));
        float spot=noise(f*vec2(1.26,1.52));
        float sampleTone=.42*detail+.24*grit+.19*marbling+.15*coarse;
        float pits=smoothstep(.7,.86,grit*.56+detail*.44);
        float salt=smoothstep(.7,.9,marks.r+.15*detail);
        base=inkRGB*(.59+.66*sampleTone+.15*coarse+.12*(marks.r-.48));
        enamel=.034;
        bounce=.83+.19*coarse;
        heightMM=3.7*(grit-.5)+1.3*(detail-.5);
        recess=.23*(.5-coarse)+.06*(.6-detail);
        tooth=.096*(marbling-.46);
        glazeWall=0.;
        wetWall=0.;
        if(course==2||course==3||course==4||course==10||course==17){
          // Concrete pours, square flags, stretcher bond and chamfered kerbs.
          vec2 size=course==2?vec2(4.2,3.12):course==3?vec2(1.22,.82):course==4?vec2(.345,.163):course==17?vec2(.52,.36):vec2(1.25,2.7);
          vec2 q=f/size;
          if(course==4||course==17)q.x+=.5*mod(floor(q.y),2.);
          float code=noise(floor(q)*vec2(1.71,13.01)+.5);
          vec2 edge=(.5-abs(fract(q)-.5))*size;
          float m=min(edge.x,edge.y);
          float joint=(course==2?.012:course==4?.004:course==10?.007:.008);
          float fracture=joint*(.32+1.42*sampleTone+1.88*pits);
          float visible=course==4?1.-smoothstep(.027,.092,metre):1.-smoothstep(.075,.31,metre);
          float cut=(1.-smoothstep(fracture-.48*px,fracture+.55*px,m))*visible;
          float cheek=(1.-smoothstep(fracture+.003,fracture+.017+px,m))*visible;
          float age=code-.47;
          base*=1.+age*(course==4?.54:course==3?.195:.16)*visible;
          base*=.97+.19*scar*closeup-.045*closeup;
          base+=vec3(.052,.038,.024)*cheek*(.6+.4*detail);
          base*=1.-.65*cut;
          if(course==2){
            float oilStain=smoothstep(.62,.77,.34*coarse+.4*spot+.26*wear);
            base=mix(base,base*vec3(.57,.53,.48),oilStain*.85);
            base*=1.+.17*(pulp-.52)-.11*salt;
          }
          heightMM+=age*2.4-9.*cut-2.*cheek;
          recess+=cut*.28+age*.11;
          tooth+=.12*(scar-.5)*closeup;
        }else if(course==1||course==6||course==7||course==16){
          float compact=course==7?.31:course==1?.5:.96;
          float bed=smoothstep(.29,.71,coarse*.53+.33*wear+.14*grit);
          base*=.82+.29*bed+.17*marbling+.135*(pulp-.5);
          base=mix(base,vec3(.11,.089,.072),compact*.59*smoothstep(.44,.81,wear*.72+grit*.28));
          base+=vec3(.28,.234,.15)*compact*(.68*pits+.38*salt);
          if(course==16){
            float sliver=smoothstep(.79,.93,scar*.70+.30*pulp);
            base+=vec3(.54,.362,.151)*sliver*closeup;
          }
          heightMM+=11.*compact*(detail+grit-1.)+5.2*compact*marbling;
          enamel=.018;
          recess+=compact*(.16-.25*bed);
        }else if(course==5){
          // Compressed verge and surviving tussocks use the forest floor response.
          float matting=smoothstep(.35,.68,.38*wear+.25*coarse+.22*pulp+.15*grit);
          base*=.73+.32*matting+.19*grit;
          base=mix(base,vec3(.177,.124,.083),.42*(1.-matting));
          base+=vec3(.087,.085,.041)*smoothstep(.68,.79,grit*.76+detail*.24)*matting;
          heightMM+=6.2*(matting+grit*.28-.63);
          tooth+=.16*(detail-.5);recess+=.18*(1.-matting);
        }else if(course==8||course==12||course==14||course==15||course==18){
          // The old paint breaks into the substrate, with fewer unbroken edges in the tyre line.
          float cover=.22*spot+.30*grit+.21*detail+.15*scar+.12*wear;
          float fault=smoothstep(.27,.67,coarse*.45+marbling*.55);
#ifndef DC_SOLID
          if(cover<.306+.108*fault && l<30.)discard;
#endif
          if(course==12||course==14){
            float i=fract((f.x+f.y*.86)/(course==12?.77:.91));
            float bar=1.-smoothstep(.42-.64*px,.42+.64*px,i);
#ifndef DC_SOLID
            if(course==14 && bar<.7)discard;
#endif
            base=mix(vec3(.106,.115,.137)*(.69+.57*grit),base,bar);
          }
          if(course==15){
            float d=length((fract(f/.092)-.5)*.092);
            float stud=1.-smoothstep(.014-.4*px,.018+.42*px,d);
            base*=1.-.47*stud*closeup;
            base+=vec3(.21,.15,.076)*smoothstep(.34,.91,stud)*closeup;
            heightMM+=5.7*stud*closeup;
          }
#ifndef DC_SOLID
          if(course==18 && fract(f.x/1.2)>.55)discard;
#endif
          base*=.75+.37*cover-.13*fault;
          heightMM+=.35;enamel=.153;
        }else if(course==9||course==11||course==20){
          // Inset slot drains, rust in the grate, locking screws on the cover plate.
          float slot=1.-smoothstep(.35-.45*px/.078,.39+.45*px/.078,abs(fract(f.x/.078)-.5));
          if(course==11)slot=smoothstep(.27,.48,abs(fract((f.x+.25*f.y)/.17)-.5));
          if(course==20)slot=smoothstep(.28,.40,abs(fract((f.x+f.y)/.081)-.5))*smoothstep(.22,.39,abs(fract((f.x-f.y)/.081)-.5));
          float rim=smoothstep(.089-.45*px,.095+.45*px,abs(f.y));
          float rib=smoothstep(.43,.47,abs(fract(f.x/.89)-.5));
          float openSlot=(1.-max(rim,rib))*mix(.54,slot,closeup);
          if(course==20)openSlot=.44*slot*closeup;
          base*=.73+grit*.43+.19*scar;
          base+=vec3(.144,.049,.021)*smoothstep(.42,.84,marbling)*(.51+.49*wear);
          base*=1.-openSlot*.92;
          heightMM-=8.*openSlot;
          enamel=.51*(1.-openSlot);bounce=.57;
        }else if(course==13||course==19){
          float rubber=noise(f*vec2(1.1,24.));
          float key=fract((f.x+abs(f.y)*.85)*9.6);
          float rib=smoothstep(.34,.54,key)*(1.-smoothstep(.85,1.,key));
#ifndef DC_SOLID
          if(.34*grit+.23*spot+.27*detail+.16*wear < .32+.295*smoothstep(.054,.16,abs(f.y))+.108*rib+.079*coarse)discard;
#endif
          base*=.91+.46*rubber-.16*closeup*rib;
          base+=mix(vec3(.056,.046,.028),vec3(.137,.114,.082),step(18.,float(course)))*(.54+.74*grit);
          heightMM-=1.5*rib;
        }
        if(course==21){
          float cut=abs(fract(f.y/.15)-.5);
          float stripe=smoothstep(.32,.42,cut)*closeup;
          float knot=noise(f*vec2(.7,11.3)+noise(f*vec2(.3,4.)));
          base*=.76+.25*scar+.41*knot-.18*stripe;
          heightMM+=4.*(knot-.52)-2.*stripe;
        }
        if(course==22){
          vec2 p=vec2(f.x+f.y,f.y-f.x)*(.70710678/.108);
          vec2 cell=floor(p);
          float k=mod(cell.x+cell.y,4.);
          vec2 place=k<2.?vec2(fract(p.x)+k,fract(p.y)):vec2(fract(p.y)+k-2.,fract(p.x));
          vec2 ring=vec2(1.,.5)-abs(place-vec2(1.,.5));
          float seam=.108*min(ring.x,ring.y);
          vec2 key=cell-(k<2.?vec2(k,0.):vec2(0.,k-2.));
          float fade=1.-smoothstep(.013,.058,px);
          float broken=smoothstep(.57,.91,wear*.47+grit*.36+marbling*.17);
          float cut=(1.-smoothstep(.001-px*.59,.006+broken*.009+px*.6,seam))*fade;
          float crumb=noise(key*vec2(1.73,2.05))-.46;
          base*=1.+.46*crumb*fade+.28*(spot-.49)-.08*wear;
          base=mix(base,vec3(.245,.218,.194),broken*.61);
          base*=1.-.57*cut;
          base+=vec3(.086,.076,.065)*fade*(1.-smoothstep(.003,.012,abs(seam-.007)));
          heightMM+=crumb*4.*fade-cut*6.6;
          recess+=.21*cut;
        }
        if(course==23){
          float pat=abs(fract(9.4*(f.x+f.y))-.5);
          float crossh=abs(fract(9.4*(f.x-f.y))-.5);
          float ridge=(1.-smoothstep(.14,.26,min(crossh,pat)))*closeup;
          base=base*(.47+.69*ridge+.19*spot);
          base+=vec3(.18,.089,.034)*smoothstep(.45,.83,marbling);
          heightMM+=ridge*3.8;
        }
        // Tame the highlight on deep earth. The gravel should read as aggregate at eye level.
        if(course==5 || course==6 || course==16){
          base=mix(base,inkRGB,.16);
          heightMM*=.54;
          base+=.027*vec3(.97,.96,.75)*smoothstep(.65,.79,detail)*fine;
        }
        base*=1.-.13*exposure-.085*salt;
      }
#ifdef HIGHCROSS
      // Damp seams carry soft moss. The drier faces above them get small,
      // pale lichen colonies with broken margins. No overlaid decal planes.
      bool mineral=M==150 || M==135 || M==137 || M==138 || M==113;
      bool soil=(M==134 || M==116) && (finishCode>>8)==5;
      if((mineral || soil) && outside>.52 && l<38.){
        vec2 bed=abs(n.y)>.6?P.xz:vec2(abs(n.z)>.62?P.x:P.z,P.y);
        float shade=sat(.53+.36*n.z-.32*n.x);
        float low=soil?1.:M==150?sat(.38+.53*n.y):
                  1.-smoothstep(.14,.94,abs(aboveGround)+.21*(grit-.5));
        float edge=1.-smoothstep(17.,38.,l);
        float cover=.49*coarse+.23*grit+.19*marks.x+.09*detail;
        float moss=smoothstep(.52,.71,cover+.21*shade+.25*low-.292)*edge;
        vec3 velvet=mix(vec3(.061,.117,.073),vec3(.32,.374,.167),
                        smoothstep(.39,.79,grit*.41+marks.x*.36+detail*.23));
        base=mix(base,velvet*(1.-moisture*.29),moss*.87);
        heightMM+=moss*(1.6+3.7*detail);
        glazeWall*=1.-moss*.94;
        enamel*=1.-moss*.93;
        if(mineral && metre<.06 && l<17. && (M==150 || M==135 || low>0.)){
          float colony=noise(bed*7.33+.34*marks.xz);
          float rim=colony*.61+grit*.17+detail*.14+marks.x*.08;
          float paint=smoothstep(.651,.723,rim)*reliefReach*(1.-smoothstep(9.,17.,l));
          float chalk=1.-smoothstep(.701,.778,rim);
          vec3 crust=mix(vec3(.336,.417,.325),vec3(.545,.55,.343),step(.56,coarse));
          base=mix(base,crust*(.76+.39*chalk-.37*marks.z),paint*.72);
          heightMM+=paint*(.82+chalk);
        }
      }
#endif
      if(groundSurface){
        heightMM+=8.3*tooth+1.47*(detail-.5)-1.82*recess;
      }
      float printReach=0.,retention=0.;
      if(detailTier>0 && mode==0 && l<28. && metre<.078){
        // Only solid stock. The plot number separates paving and gratings
        // from loam, grass, sleepers and the thin road markings over them.
        int course=finishCode>>8;
        bool metal=finish==PAINT || finish==METAL || M==3 || M==56 || M==115 ||
                   M==136 || M==139 || M==140 || M==142 || M==145 ||
                   course==9 || course==11 || course==20 || course==23;
        bool sealed=M==11 || M==54 || M==84 || M==114 || M==118;
        bool stone=finish==STONE || M==55 || M==58 || M==113 || M==137 || M==138 ||
                   M==90 || (M==116 && course==0) ||
                   (course>=2 && course<=4) || course==7 || course==10 || course==17 || course==22;
        float density=M==2?max(surface.g,surface.a):(metal || stone || sealed)?1.:0.;
        if(density>0.){
          printReach=density*(1.-smoothstep(12.,28.,l))*(1.-smoothstep(.022,.078,metre));
          bool upright=abs(n.y)<.55;
          vec2 face=course>0?Fibre.xy:upright?vec2(dot(paintP.xz,vec2(n.z,-n.x)),paintP.y):paintP.xz;
          float wear=printReach*(sealed?.32:metal?1.:.73);
          retention=closePrint(face,metal,upright,metre,wear,coarse,grit,exposure,base,heightMM);
          if(!groundSurface){
            float glaze=1.+clamp(retention,-.42,.42)*(exposure*1.65-.57);
            glazeWall*=glaze;
            enamel*=glaze;
          }
        }
      }
      vec3 geometric=n;
      bool districtSkin=(M>=113 && M<=119) || M==128 || (M>=134 && M<=145) || M==150;
      if(skyTile.z>0. && l<42. && (prop||groundSurface||skin||districtSkin||M==3)){
        n=reliefNormal(P,n,heightMM,nearPaint*reliefReach);
      }
      if(prop){
        // Props retain the ink and key of the character palette. Their
        // specular response comes from the surface and the actual lights.
        float fill=.98+flash*.8;
        vec3 light=diffuseRamp(dot(n,vec3(-.531,.804,.284))+.147*(marks.x-.5));
        float edge=sq(1.-sat(abs(dot(n,ray))));
        col=base*fill*light*(1.+.79*dark);
        col+=vec3(.031,.044,.087)*(.48+.45*n.y);
        col+=mix(berry,river,.5+.5*dot(n,vec3(rot.y,0.,rot.x)))*edge*(.057+.21*enamel);
        col=engraving(col,P,n,marks,mode==0);
        if(finish==CANOPY){
          // Keep masses of leaves readable from below. Break the boundary
          // of the light with the same painted shapes across nearby facets.
          float sunward=dot(geometric,vec3(-.52,.811,.34));
          float mass=.293+.18*geometric.y+.77*(C.g-.328)+.108*sunward;
          float wash=coarse-.48;
          if(l<38.){
            vec2 leafUV=paintP.xz+vec2(.53,-.87)*paintP.y;
            float flecks=noise(leafUV*5.)+.43*grit+.19*marks.x-.796;
            wash+=nearPaint*(smoothstep(-.045,.057,flecks)-.49)*.64;
          }
          float plane=smoothstep(.012,.517,mass+wash*.136);
          float tip=smoothstep(.49,.771,mass+wash*.192);
          vec3 canopy=mix(vec3(.055,.126,.142),vec3(.125,.295,.259),plane);
          canopy=mix(canopy,vec3(.26,.403,.297),tip);
          canopy+=vec3(.032,.041,.033)*wash+vec3(.022,.028,.034)*(marks.y-.44);
          float crest=smoothstep(.49,.89,dot(geometric,normalize(eclipse)))*
                      smoothstep(.44,.87,1.-abs(dot(ray,geometric)));
          canopy+=vec3(.124,.069,.042)*crest*(1.-cloud)*(1.-blackout);
          col=mix(col,canopy*fill,.864)+.024*cloud*plane*vec3(.36,.88,1.);
          enamel*=.082;
          bounce*=.68;
        }
      }else if(actor){
        float side=dot(n,vec3(rot.y,0.,rot.x));
        vec3 key=normalize(vec3(-.531,.804,.284)-ray*.197);
        float foil=.13+.49*smoothstep(1.36,1.62,anchored?0.:pigmentPos.y);
        if(M==14 || M==68)foil=.87;
        if(faceInk)foil=.105;
        col=painted(C,n,-ray,key,side,marks,foil,.982+flash*.79);
        // Light the already visible form from the storm bearing. A broken
        // edge of backlight gives the dark appendages a readable turn.
        float shoulder=dot(n,normalize(vec3(strikeGlow.x,.78,strikeGlow.y)));
        float rake=smoothstep(.06,.27,shoulder+.12*(marks.x-.5));
        float trim=smoothstep(.51,.65,1.-abs(dot(ray,n)));
        float glint=rake*(.064+.27*trim)*strikeGlow.z*outside*(1.-blackout);
        col+=vec3(1.,.469,.241)*glint;
        float glimmer=smoothstep(.77,.91,shoulder)*.16*outside*strikeGlow.z*(1.-blackout);
        col+=vec3(1.,.95,.831)*glimmer;

        if(M==14) {
          // A thin warm edge at grazing angles on exposed membranes.
          float rim=sq(1.-abs(dot(n,ray)));
          col+=C*vec3(.29,.072,.033)*rim*(.55+marks.g);
        }
        if(M==13||printedCase)col=engraving(col,paintP,n,marks,mode==0);
        col*=.78+.22*smoothstep(.04,.84,printedCase || fitted || anchored ? 1. : Fibre.y+step(dot(Fibre,Fibre),.000001));
      }else col=base*(1.+dark+flash*.82+.638*dot(n-geometric,vec3(-.52,.72,.46)));
      // Light catches the paint around a fold. Break the stripe at
      // brush marks, narrow it with distance and keep the bevel in the
      // same light as the face (including blackouts). The local datum
      // follows the road up a hill and through rotated workshops.
      if((fitted || skin) && l<32.){
        vec3 pixels=Fibre/max(fwidth(Fibre),vec3(.00001));
        float distancePx=min(min(pixels.x,pixels.y),pixels.z);
        float width=clamp(.009*res.y/max(1.,l),.73,2.18);
        float bevel=1.-smoothstep(.07,width+.58,distancePx);
        float reach=1.-smoothstep(10.,32.,l);
        float scrape=smoothstep(.55,.82,.57*marks.x+.43*grit+.18*marks.w);
        float bumper=1.-smoothstep(.04,.30,abs(aboveGround-.64+.086*(coarse-.5)));
        float exposed=outside*(1.-smoothstep(.05,.55,aboveGround+.158*(grit-.5)));
        float metal=M==3 || M==56 || finish==METAL || finish==PAINT ? 1. :
                    prop && finish!=GLASS ? .097 : .46;
        float chip=metal*scrape*max(bevel,.48*bumper)*(1.-abs(n.y));
        float facing=.57+.43*dot(n,vec3(-.45,.78,.42));
        vec3 lip=mix(vec3(.118,.203,.252),vec3(.44,.453,.41),scrape);
        col*=1.-reach*(.22+.26*rainfall.y)*exposed;
        col=mix(col,vec3(.28,.176,.143)*(.45+coarse),chip*reach*.83);
        col+=lip*bevel*facing*reach*metal*(.55+.65*grit);
        enamel=max(enamel,bevel*reach*.88*metal);
        glazeWall=max(glazeWall,bevel*reach*.54);
      }
      float wet=0.,ripple=0.,mirror=0.,streetFilm=0.;
      vec4 waterLight=vec4(0.);
      if(groundSurface){
        // Stationary grain breaks light on rough surfaces. Only free water
        // moves. In particular the slab texture never scrolls in the wind.
        float grain=.53*grit+.29*detail+.18*marks.x;
        ripple=grain-.5;
        float grazing=1.-abs(ray.y);
#ifdef DISTRICT_TRIAL
        if(decking){
          float iron=step(71.5,float(M));
          float scratch=.36*grit+.53*coarse+.11*detail;
          wet=(.07*iron+moisture*(.17+.35*iron))*smoothstep(.27,.68,scratch);
          col*=.96-moisture*(.27-.11*iron);
          col+=vec3(.086,.109,.19)*sq(grazing)*wet;
        }else
#endif
        if(shopSlab){
          // Sealed factory slabs. Aggregate catches the light between
          // recessed joints and straight bands of traffic wear.
          vec3 stone=shopStone;
          float seal=smoothstep(.24,.67,stone.r);
          col*=.51+.598*stone.r+.083*detail;
          col=mix(col,vec3(.206,.146,.096),stone.g*.38);
          wet=(.018+.078*seal)*(.25+.83*coarse);
          col+=vec3(.059,.118,.161)*wet*sq(grazing);
          bounce=.59+.21*seal;
        }else if(M==84){
          // Wax on the linoleum survives between scuffed traffic lanes.
          vec2 edge=abs(fract(P.xz*vec2(.5,.25))-.5);
          float wax=smoothstep(.001,.004+min(.018,fwidth(edge.x)+fwidth(edge.y)),.5-max(edge.x,edge.y));
          col*=.72+.25*wax+.11*noise(floor(P.xz*vec2(.5,.25)));
          wet=wax*(.145+.224*coarse)*(.59+.72*grain);
          col+=vec3(.079,.16,.143)*wet*sq(grazing);
        }else if(M==11){
          vec2 tile=abs(fract(P.xz*.94)-.5);
          col*=.82+.18*smoothstep(.01,.024,.50-max(tile.x,tile.y));
          wet=.062+.097*grain;
          col=mix(col,fog*(.38+ripple*.23),wet*sq(grazing)*grazing);
        }else{
          // A shared R8 height field makes the edge of the ink coincide
          // with where boots splash. Paved lanes can cross the floodplain.
          float fill=weather.r-rainfall.x;
          if(M==6&&max(surface.g,surface.a)<.5)fill=.37;
          // Relief can move the shoreline within a few centimetres.
          // Keep the larger waterline shared with the footfall simulation.
          float line=fill+clamp(.042*(grit-.5)+.018*(detail-.5)+.067*recess-.059*tooth,-.052,.052);
          float pool=smoothstep(-.013,.018,line);
          float damp=smoothstep(-.156,.0,line);
          float rim=(1.-smoothstep(.0,.024,abs(line-.013)))*smoothstep(.38,.67,grain);
          float paved=M==90 ? .73 : M==2 ? max(surface.g,.77*surface.a) : 0.;
          if(M==116||M==118)paved=.69;
          if(detailTier>0 && (M==116 || M==134) && finishCode>=256){
            // Identical plot codes on both maps. Wet lawns and loose
            // verge absorb the rain. Only hardstanding carries a film.
            int course=finishCode>>8;
            paved=course==1 || course==5 || course==6 || course==16 || course==21 ? 0. : .69;
          }
          float low=clamp(.59*recess-.47*tooth,-.36,.72)*(.47+.77*coarse);
          float bed=.51*coarse+.32*grit+.17*marks.x;
          float soak=max(moisture*(.59+.41*smoothstep(.14,.73,bed+.37*low)),damp);
          // A broken skin forms on compressed aggregate and in cracks.
          // Dry crowns interrupt the reflected stripe even in heavy rain.
          float pressure=bed+low+.33*damp+.21*moisture+.46*retention;
          float film=moisture*paved*smoothstep(.55,.922,pressure);
          streetFilm=film*(1.-pool);
          // Absorbed rain darkens the pigment. A thin, discontinuous skin
          // picks up the sky in the grooves, leaving raised grains rough.
          col*=1.-soak*vec3(.446,.393,.32)-.124*film-.126*pool;
          // A broken pale rim belongs to the exposed aggregate. A filled
          // depression smooths it away under the reflected sky.
          float cut=smoothstep(.076,.254,dot(n-geometric,vec3(-.59,.4,.61)));
          col+=vec3(.05,.054,.058)*cut*(1.-pool)*paved*fleck;
          float ring=0.,chop=0.;
          if(l<18. && (pool>0. || film>.12)){
            float reach=1.-smoothstep(8.,18.,l);
            float pixel=l/(res.y*lens.y*max(.17,abs(ray.y)));
            if(rainfall.y>0.)ring=rainRings(P.xz,pixel)*reach*max(pool,.31*film);
            if(detailTier>=3 && rainfall.y>0. && pool>0. && roof<1.){
              // Smaller impacts cross the larger rings in standing water.
              vec2 at=vec2(P.z,-P.x)*1.76+vec2(33.7,15.9);
              ring+=rainRings(at,1.76*pixel)*pool*reach*(1.-roof)*.57;
            }
            vec2 drift=P.xz-windFront.xy*(time*.139);
            float lod=log2(max(1.,pixel*17.2));
            chop=(textureLod(tex,drift*vec2(5.3,17.2)/128.,lod).r-.5)*reach*pool;
          }
          ripple=mix(ripple+tooth,chop,pool)+ring*.64;
          wet=mix((.016*soak+.43*film)*(.51+grain),.93,pool);
          n=mix(n,geometric,pool);
          mirror=sat(mix(.53*film,1.,pool)-.28*abs(chop)-.89*abs(ring));
          mirror+=.179*streetFilm*(1.-smoothstep(12.,22.,l));
          float wash=sq(grazing);
          vec3 upRay=reflect(ray,vec3(0.,1.,0.));
          vec3 sky=mix(vec3(.32,.34,.58),vec3(.52,.31,.52),smoothstep(-.67,.87,-ray.z));
          sky=mix(sky,mix(vec3(.251,.177,.361),vec3(.13,.331,.382),squall.z),cloud);
          sky+=rubine*litSky(upRay)*(.19+.44*wash)+vec3(.11,.26,.23)*squall.w;
          if(pool>.0 && skyTile.z>0. && l<31.){
            // Reflect the same scud, wind and discharge as the visible
            // sky. The film pass replaces this where a real object intervenes.
            vec3 bent=normalize(upRay+vec3(.018*chop,.052*chop+.073*ring,.021*ring));
            float reach=pool*(1.-smoothstep(19.,31.,l));
            sky=mix(sky,cloudDeck(bent,0.,true),.82*reach);
          }
          waterLight=vec4(sky*(.956+.56*ripple),mix(film*(.079+.294*wash),.28+.64*wash,pool));
          // A cold broken wash between the deeper, moving pools.
          waterLight.a+=streetFilm*wash*(.082+.155*grain);
          vec3 crest=vec3(.531,.741,.834)*(.217*rim+.72*ring);
          // Small warm slivers restricted to ruffled, lit free water.
          float sheetLight=smoothstep(.29,.64,valueOf(sky))*(1.-blackout);
          float skip=smoothstep(.194,.27,ripple+ring*.07);
          crest+=vec3(.97,.65,.51)*(.22*skip+.178*rim)*pool*sheetLight;

          col+=crest;
          waterLight.rgb+=crest;
          col*=mix(surface.r,1.,.224*cloud);
        }
        // A shallow, scalloped compression in the material itself. Keep
        // the original tile pattern, road paint, dirt and puddle response.
        if(floorScar.w>0. && l<32.){
          vec3 gap=P-floorScar.xyz;
          if(abs(gap.y)<.16 && dot(gap.xz,gap.xz)<.155){
            vec2 rel=gap.xz/float(max(.001,floorScar.w));
            rel.y*=1.17;
            float radius=length(rel);
            float rad=radius+(grit-.47)*.23+(detail-.5)*.12;
            float cup=1.-smoothstep(.39,.907,rad);
            float crease=1.-smoothstep(.019,.151,abs(rad-.672));
            float lip=1.-smoothstep(.024,.185,abs(rad-.858));
            vec2 axis=rel/max(.02,radius);
            float slope=dot(axis,vec2(.31,-.95));
            float falloff=1.-smoothstep(17.,32.,l);
            col*=1.+falloff*(-.264*cup-.336*crease+.179*lip+
                       slope*(.27*crease-.247*lip));
            n=normalize(n+vec3(axis.x,.0,axis.y)*falloff*(.44*lip-.735*crease));
          }
        }
      }

      // Only skylight loses its warm key. All practical lights, illuminated
      // signs and projectile effects are added after the weather pass.
      if(!radiant) {
        float sun=max(0.,dot(n,normalize(eclipse)));
        vec3 warm=vec3(1.)+vec3(.127,.047,-.019)*outside*(.29+.71*sun);
        vec3 shade=overcastLight()+vec3(.114,.087,.04)*(1.-sun);
        col*=mix(warm,shade,cloud);
        col*=1.-.39*squall.w*outside;
        col+=vec3(.025,.043,.07)*cloud*(1.-sun);
        vec3 source=vec3(strikeGlow.x,.47,strikeGlow.y);
        float facing=max(0.,dot(n,source));
        col+=rubine*strikeGlow.z*outside*(.067+.27*facing)*(.55+valueOf(col));
        col+=vec3(.022,.11,.10)*squall.w*outside*(.23+.54*max(n.y,0.));
        if(skyTile.z>0. && l<28. && outside>.12) {
          float blocked=skyShade(P,geometric)*outside*(1.-smoothstep(17.,28.,l));
          float weight=mix(.255,.141,cloud)+.303*strikeGlow.z;
          col*=1.-blocked*weight*vec3(1.01,1.,.81);
          if(printReach>0.){
            // Cool return on the shaded bank and a warm strip on the
            // light-facing side. Tint existing skylight before nightfall.
            float key=smoothstep(.08,.33,sun+.19*(grit-.5))*(1.-blocked);
            vec3 dye=mix(vec3(-.118,-.033,.125),vec3(.128,.047,-.039),key);
            col*=1.+dye*printReach*outside*(1.-.56*cloud)*(1.-blackout);
          }
        }
      }
      // Reduce the ambient fill ahead of local lights. A strip light
      // can define a doorway without adding a permanent halo to the signs.
      if(industrial && !radiant && !actor && !glass){
        float face=smoothstep(.128,.49,valueOf(col));
        float level=mix(.76,.95,face);
        col*=mix(level,1.,max(strikeGlow.z,blackout));
      }
      // The sky has already been lit. Attenuating it again by the diffuse
      // cloud shadow washes out the surface of a pool during a storm.
      col=mix(col,waterLight.rgb,waterLight.a);
      col*=1.-.876*blackout*(1.-flash);
      vec3 scatter=vec3(0.);
#ifdef DISTRICT_TRIAL
      // Recessed garden spots. The cutoff stays inside the planted bed.
      if(garden[0].w>0. && l<39.) {
        for(int i=0;i<4;i++) {
          vec4 source=garden[i];
          if(source.w==0.)break;
          vec3 d=P-source.xyz;
          float r2=dot(d.xz,d.xz);
          if(r2>10.2 || d.y>8. || d.y<-.28)continue;
          float shade=1.-smoothstep(.6,3.2,sqrt(r2));
          float falloff=shade*shade/(.8+.09*d.y*d.y+.36*r2);
          float diffuse=.43+.57*sat(dot(n,-d)*inversesqrt(max(.04,dot(d,d))));
          float strength=falloff*diffuse*(1.-smoothstep(24.,39.,l));
          col+=(.37+C)*vec3(.20,.97,1.34)*strength;
        }
      }
      // One short-range source per district. A gentle common light pulse
      // carries the separate pin sparks onto the pole and the wet ground.
      if(cableArc.w>0.){
        vec3 gap=cableArc.xyz-P;
        float r2=dot(gap,gap);
        float envelope=max(0.,1./(.84+r2)-.042)*cableArc.w;
        vec3 toward=gap*inversesqrt(max(.001,r2));
        float gloss=sq(sq(sat(dot(toward,reflect(ray,n)))));
        float light=.14+.62*max(0.,dot(n,toward))+.72*gloss*wet;
        col+=vec3(.36,.694,1.)*light*envelope;
      }
#endif
      vec3 reflectedRay=reflect(ray,n);
      vec3 albedo=mix(vec3(1.),clamp(.48+1.05*base,vec3(.37),vec3(1.08)),
                      (skin||M==3||groundSurface||prop)? .86:.35);
#ifdef HIGHCROSS
      // The two district print runs use matte ink. Let the dark strokes
      // absorb light from a nearby tube instead of bleaching to its hue.
      if(M==111)albedo=.045+.91*C;
#endif
      if(poleCount>0 && !radiant && l<78.){
        for(int i=0;i<12;i++){
          if(i>=poleCount)break;
          vec4 source=poleBulbs[i];
          vec3 delta=P-source.xyz;
          float r2=dot(delta,delta);
          if(r2>238. || delta.y>=-.24)continue;
          vec4 aim=poleAim[i];
          float pool=poleFootprint(delta,aim.xyz);
          if(pool<=0.)continue;
          vec3 toward=-delta*inversesqrt(r2);
          float diffuse=sat(dot(n,toward));
          // The live projection contains moving doors, actors and props.
          // Use the cached depth even when the eye can't see the lens.
          float open=poleVisibility(delta,geometric,aim.w);
          if(castLamp.w>=0. && all(equal(source.xyz,castLamp.xyz))){
            float local=1.-lampShade(P,geometric);
            open=mix(open,local,castMix*(1.-smoothstep(8.,12.,length(eye.xz-source.xz))));
          }
          float strength=pool*abs(source.w)*(1.-smoothstep(143.,238.,r2));
          strength*=mix(.43,1.,blackout)*(1.+.30*aim.z);
          vec3 tint=source.w>0. ? vec3(1.,.568,.206) : vec3(.35,.731,1.);
          tint=mix(tint,vec3(.607,.888,1.),.67*aim.z);
          float key=1.52/(1.+.052*r2);
          float under=.038+.962*open;
          float spill=key*strength*under;
          float shine=sat(dot(toward,reflectedRay));
          float lobe=sq(sq(sq(shine)));
          float edge=sq(1.-sat(abs(dot(ray,n))));
          if(actor && !prop){
            float paint=smoothstep(-.08,.13,dot(n,toward)+.12*(marks.x-.5));
            col+=tint*spill*(mix(base,vec3(1.),.31)*(.17+diffuse)+paint*(.13+.63*edge));
          }else{
            float enamelLight=max(enamel,glass?1.:wetWall);
            // Low return off the pavement, strongest on the lower wall.
            float sill=(1.-abs(geometric.y))*(1.-smoothstep(.2,2.6,aboveGround));
            float surface=.08+.15*sill+diffuse*(.81+.31*bounce);
            col+=tint*spill*(albedo*surface+enamelLight*(.38*lobe+.87*sq(lobe)));
            if(groundSurface && wet>.001 && diffuse>0.){
              float skim=sat(dot(ray*vec3(1.,-1.,1.),toward));
              vec3 a=source.xyz-eye;
              float side=a.x*ray.z-a.z*ray.x+ripple*mix(1.57,.51,mirror);
              float streak=1./(1.+side*side*(7.+31.*mirror));
              float line=streak*sq(sq(skim))*(1.42+.81*ripple);
              float lace=streetFilm*sq(skim)*(.17+.67*grit)/(1.+side*side*3.4);
              float gleam=(.096+.36*grit)*mix(.24*lobe,sq(lobe),max(mirror,fleck));
              col+=tint*wet*strength*open*(gleam+lace+1.32*line)/(1.+r2*.008);
            }
          }
        }
      }
      for(int i=0;i<4;i++){
        vec3 a=lights[i].xyz-eye;
        float gel=lights[i].w;
        vec3 tint=lampTint(gel);
        float gain=lampPower(gel)*mix(.91,.612,insideRoom);
        gain*=1.-poleOverlap[i];
        if(gain==0.) continue;
        vec3 b=a-d;
        float r2=dot(b,b);
        vec3 toward=b*inversesqrt(max(.0001,r2));
        float impact=dot(n,toward);
        float weight=max(0.,1./(1.+r2*.32)-.012);
        if(float(i)==castLamp.w && r2<210. && !radiant) {
          float blocked=lampShade(P,geometric)*(1.-smoothstep(110.,210.,r2));
          gain*=1.-.685*blocked*castMix;
          col*=1.-.103*blocked*castMix*smoothstep(-.15,.22,impact);
          if(detailTier>=2 && printReach>0.){
            // Stay inside the unfaded part of the lamp's projection. A
            // receiver needs a clear path to the powered bulb, even for
            // the low, broad return on the wall beside a lit floor.
            float pool=(1.-smoothstep(36.,105.,r2))*smoothstep(.29,.49,b.y)*
                       smoothstep(.28,.48,toward.y)*smoothstep(.0,.25,dot(geometric,toward));
            float bank=(1.-abs(geometric.y))*(1.-smoothstep(.28,2.24,aboveGround));
            float pigment=.12+.21*bank+.18*sat(impact);
            vec3 bounceDye=albedo*mix(tint,tint*tint,.53)*pigment;
            float facing=sat(dot(toward,reflectedRay));
            float seal=groundSurface?wet:max(wetWall,enamel*.55);
            float glint=.29*smoothstep(.64,.94,facing);
            if(detailTier>=3){
              // A broken inner highlight follows the lit chips. Polish
              // tightens it while soaked porous spots scatter the colour.
              float cut=smoothstep(.912,.988,facing-.13*retention);
              glint+=.56*cut*fleck;
              float skim=smoothstep(.34,.77,impact-.23*retention);
              bounceDye*=.72+.91*skim;
            }
            col+=(bounceDye+tint*glint*seal)*pool*(1.-blocked)*gain*printReach*castMix/(1.+.146*r2);
          }
        }
        if(actor && !prop) {
          float grazing=sq(1.-sat(abs(dot(n,ray))));
          float cut=smoothstep(-.22,.11,impact+(marks.x-.5)*.18);
          vec3 pigment=mix(base,vec3(1.),.36);
          col+=tint*gain*weight*(pigment*(.063+cut*(.21+.73*max(0.,impact)))+
                    grazing*cut*.96);
        }else{
          float wash=(.18+max(0.,impact))*bounce;
#ifdef DISTRICT_TRIAL
          // Dark enamel absorbs the direct light from the desk hood.
          if(M==82)wash*=.12+.54*valueOf(C);
#endif
          // A bright pool tints the paint. Its specular lobe keeps the
          // colour of the source. Both respond to live lamp state.
          float reflected=0.;
          if(skin||M==3||prop||(districtSkin&&!groundSurface)){
            float shine=sat(dot(reflectedRay,toward));
            float broad=sq(sq(shine)),fine=sq(sq(broad));
            // Unresolved facets spread a weak return across a wider lobe.
            // Keep a tight pen line on free water and smooth glass.
            fine=mix(.45*broad,fine,glass?1.:.32+.68*fleck);
            if(M==3||prop){
              reflected=enamel*(.087*broad+.42*fine+.89*sq(fine));
            }else{
              reflected=glazeWall*(.16*broad+.74*fine+1.13*sq(fine));
            }
            reflected*=smoothstep(-.075,.19,impact);
          }
          col+=tint*gain*weight*(albedo*wash*1.2+vec3(reflected));
        }
        if(groundSurface && wet>.001 && impact>0.){
          float shine=sat(dot(ray*vec3(1.,-1.,1.),toward));
          float fourth=sq(sq(shine));
          // A narrow core in still water, broken into flecks by shallow
          // relief. Do not add another full-strength lobe for paved roads.
          float side=a.x*ray.z-a.z*ray.x+ripple*mix(1.39,.37,mirror);
          float streak=1./(1.+side*side*(9.+34.*mirror));
          float line=streak*fourth*shine*(1.13+.89*ripple);
          float glaze=mix(.21*fourth,sq(sq(sq(fourth))),max(mirror,fleck))*(.069+.42*grit);
          // Scatter the light along the sightline, clipped across it by
          // the real lamp direction. Leave waxed floors and dry grit alone.
          line+=streetFilm*sq(shine)*(.41+grit)/(1.+side*side*4.26);
          col+=tint*gain*wet*(glaze+line)*93./(93.+r2);
        }
        // Soft, finite light volume. Clip the chord at visible geometry.
        float along=dot(ray,a);
        vec3 perp=a-ray*along;
        float rr=dot(perp,perp);
        float halfLen=sqrt(max(0.,17.-rr));
        float chord=max(0.,min(l,along+halfLen)-max(0.,along-halfLen));
        scatter+=gain*tint*chord*.041/(1.+rr*.84);
      }
#ifdef DISTRICT_TRIAL
      if(M==82 && l<24.){
        // Grazing light on the enamel faces. Only visible, powered fittings
        // contribute, leaving the joints dull and the shadowed returns dark.
        for(int i=0;i<16;i++){
          vec4 source=mirrorLights[i];
          if(source.w==0.)break;
          vec3 delta=source.xyz-P;
          float d2=dot(delta,delta);
          if(d2>49.)continue;
          vec3 toward=delta*inversesqrt(max(.05,d2));
          float incidence=max(0.,dot(n,toward));
          float shine=sat(dot(reflect(ray,n),toward));
          vec3 pigment=source.w>2.5 ? vec3(1.,.065,.258):vec3(1.,.536,.144);
          float strength=(.081+.27*incidence+.31*sq(sq(shine)))/(.85+.34*d2);
          col+=pigment*(.12+.88*enamel)*(.23+.69*valueOf(C))*strength*(1.-smoothstep(16.,24.,l));
        }
      }
      if(M==84 && n.y>.8 && ray.y<-.041) {
        // Trace the sightline to the 3.51 m hood above the recording desk.
        vec2 across=ray.xz/max(.041,-ray.y);
        float polish=clamp(wet*(.91+.21*detail),0.,1.);
        for(int i=0;i<16;i++){
          vec4 source=mirrorLights[i];
          if(source.w==0.)break;
          vec2 delta=P.xz+across*(source.y-P.y)-source.xz;
          delta+=vec2(grit-.5,detail-.5)*.093;
          float fade=1.-smoothstep(9.,22.,l);
          if(source.w>2.5){
            float side=abs(dot(delta,normalize(ray.xz+vec2(.0001))));
            float offset=length(delta);
            col+=rose*(.45*exp(-1.49*offset)+.53*exp(-5.*offset+2.2*side))*polish*fade;
          }else{
            vec2 p=source.w>1.5?delta.yx:delta;
            vec2 edge=abs(p)/vec2(1.755,.565);
            float panel=1.-smoothstep(.91,1.09,max(edge.x,edge.y));
            float glow=exp(-.82*dot(edge,edge));
            col+=vec3(1.,.553,.127)*(.31*glow+.87*panel)*polish*fade;
          }
        }
      }
#endif
      if(M==76) {
        // An entire bank of CRTs acts as one long soft source, reflected
        // by the Bakelite edges. Keep it off the actors and the outdoor walls.
        vec2 offset=P.xz-showroom.xy;
        float across=dot(offset,showroom.zw)+.32;
        float along=dot(offset,vec2(-showroom.w,showroom.z));
        float screen=max(.0,-dot(n.xz,showroom.zw))+.34*abs(n.y);
        float glowWeight=(.32+screen)*(.89+.11*sin(2.1*along+time*.82));
        float focus=1./(1.+.79*sq(across)+sq(max(0.,abs(along)-4.8)));
        float gloss=sq(1.-abs(dot(ray,n)));
        vec3 reception=mix(vec3(.082,.345,.78),vec3(.74,.072,.39),
                          .5+.5*sin(along*2.138+sin(along*1.2)));
        col=col*vec3(.54,.46,.63)+reception*glowWeight*focus*(.41+gloss*.56);
        scatter*=.64;
      }
      for(int j=0;j<2;j++){
        float strength=portable[j].w;
        if(strength==0.)break;
        vec3 b=portable[j].xyz-P;
        float r2=max(.02,dot(b,b));
        vec3 aim=b*inversesqrt(r2);
        bool remote=cones[j].w>0.,bulb=cones[j].w<0.;
        float facing=remote?smoothstep(.92,.995,dot(cones[j].xyz,-aim)):1.;
        vec3 tint=bulb?vec3(.85,.945,1.):remote?vec3(1.,.89,.65):(strength>0.?vec3(1.,.132,.048):vec3(.05,1.,.52));
        float spread=bulb?14.:remote?110.:strength>0.?38.:9.;
        float pool=abs(strength)*facing*spread/(spread+r2);
        float facingLight=max(0.,dot(aim,n));
        vec3 lit=actor?(.098+facingLight*.38+base*.68)*(1.-marks.z*.28):
                        .15+facingLight*.61+base*.32;
        col+=tint*pool*lit;
        vec3 delta=portable[j].xyz-eye;
        vec3 closest=delta-ray*clamp(dot(delta,ray),0.,l);
        scatter+=abs(strength)*tint*(remote?.09:.31)/(1.+dot(closest,closest)*1.34);
      }
      float beam=length(xy)/(torch>1.1?1.25:1.);
      float cone=1.-smoothstep(.095,.38,beam);
      float core=1.-smoothstep(.04,.17,beam);
      float lambert=max(0.,dot(N,-ray));
      if(muzzleLight.w>0.){
        vec3 delta=muzzleLight.xyz-P;
        float d2=dot(delta,delta);
        if(d2<64. && dot(N,delta)>0. && muzzleVisible(-delta+N*.036)){
          vec3 source=delta*inversesqrt(max(d2,.001));
          float front=smoothstep(-.23,.86,-dot(source,muzzleAxis));
          float side=.38*(1.-smoothstep(1.,19.,d2));
          float level=muzzleLight.w*mix(side,1.,front)*(1.-smoothstep(9.,64.,d2))/(1.+d2*.134);
          float rim=pow(max(0.,dot(reflect(ray,n),source)),18.);
          vec3 tint=.71*muzzleDye+vec3(.29,.266,.24);
          float gloss=clamp(max(wet,wetWall),0.,1.);
          col+=level*tint*((.29+.98*base)*max(0.,dot(n,source))+(.13+.56*gloss)*rim);
        }
      }
      if(torch>0.){
        float falloff=276./(276.+l*l);
        vec3 lightPigment=actor?(base*1.26+.166)*(1.-.46*marks.z):base*1.52+.32;
        // A torch at arm's length still needs to show the bag's seams
        // and painted straps, even when the beam hits it square on.
        if(printedCase||M==13)lightPigment*=mix(.316,1.,smoothstep(1.85,4.67,l));
        col+=vec3(1.,.908,.745)*(cone*.70+core*.62)*falloff*lightPigment*(lambert*.64+.36);
        scatter+=vec3(.13,.135,.12)*cone*(1.-falloff);
      }
      // Short throw from the glass, without taking a lamp or beacon slot.
      if(lodgeLive.w>0.){
        vec3 toScreen=lodgeLive.xyz-P;
        float r2=dot(toScreen,toScreen);
        float diffuse=max(0.,dot(n,toScreen)*inversesqrt(max(.001,r2)));
        col+=vec3(.185,.94,.75)*lodgeLive.w*sq(max(0.,1.-r2))*(.24+.76*diffuse);
      }
      if(radiant)col=C;
#ifdef HIGHCROSS
      if(M==111)col+=C*(.105-.086*blackout);
#endif
      if(glass)col+=base*(M==89?.34+.875*blackout:.22+.38*blackout);
      if(M==19 || M==51){
        float wet=smoothstep(.15,.82,C.r);
        // Dense crimson, black cherry rim and small wet enamel highlights.
        // Keep real darkness in an unlit room. Only ichor emits light.
        float skin=smoothstep(.28,.79,thickness+.21*(detail-.5));
        float body=.58+.16*grit+.19*detail+.12*coarse;
        col=(col*.662+C*(.239-.221*blackout))*(.32+.69*skin)*body;
        // Yellow-green stomach contents and red blood share the damp
        // spatter masks but have distinct wet highlights and edge tones.
        bool bile=(material&1024)!=0;
        if(bile){
          float grainMask=noise(P.xz*74.+detail*.18);
          float chips=smoothstep(.63,.8,grainMask*.78+grit*.22);
          vec3 pulp=mix(vec3(.43,.365,.11),vec3(.96,.843,.41),chips);
          float streak=.5+.5*sin(P.y*91.+P.x*82.+10.*detail);
          float shine=smoothstep(.83,.98,streak)*smoothstep(.55,.78,grainMask);
          vec3 wetColour=mix(C,pulp,M==19?.45:.26);
          col+=((.058+.127*skin)*wetColour+vec3(.88,.916,.64)*shine*.31)*(.96-.89*blackout);
        }
        col.g*=bile ? 1.03 : .76;
        col.b*=bile ? .65 : .81;
        float glint=smoothstep(.77,.91,detail*.72+grit*.28);
        col+=(bile ? vec3(.78,.84,.54) : vec3(.92,.39,.49))*wet*(1.-blackout)*glint*(.26+.35*skin);
        plate=mix(.69,.89,skin);
      }
      if(M==18 || M==50){
        // Suspended phosphor blooms unevenly in wet ichor. Use world
        // coordinates to keep its grain fixed while the camera moves.
        float cell=noise(coord*18.7+coarse);
        float shimmer=.5+.5*sin(2.3*time+cell*6.28+P.y*5.);
        float spec=smoothstep(.72,.89,cell)*(.56+.44*shimmer);
        col=(C*(.72+.34*cell+.19*shimmer)+sqrt(C)*(.47*spec))*(.25+.61*thickness+.11*detail);
      }
      if(M==10){
        vec2 grid=floor(vec2((P.x+P.z)*34.,P.y*48.));
        float glow=mix(.262,.806,smoothstep(.17,.88,noise(grid)));
        glow+=.174*step(.953,fract(P.y*.622-time*.178));
        float scan=.65+.35*smoothstep(.03,.18,fract(P.y*48.));
        col=C*glow*scan+vec3(.01,.024,.052);
      }
#ifdef FOG_REACH
      float visible=transmission(d,l);
      vec3 air=fogBank(ray,blackout);
      fog=mix(air,vec3(.108,.175,.228)*(1.-.964*blackout)+flash*.47,insideRoom*(1.-smoothstep(10.,30.,l)));
      if(aperture.w>0.)col+=shaft(ray,l,1.-blackout*.94,noise(P.xz*.155+vec2(time*.29,0.)));
      plate=mix(1.,plate,smoothstep(.145,.61,visible));
      scatter*=fogRange(l);
#else
      float low=clamp(1.-(P.y+eye.y)*.19,0.,1.);
      float mist=noise(P.xz*.155+vec2(time*.29,0.));
      // The ray portion below the moving mist ceiling, clipped by surface depth.
      float ceiling=.7+mist*1.35;
      if(aperture.w>.0)col+=shaft(ray,l,1.-blackout*.94,mist);
      float lower=min(eye.y,P.y),upper=max(eye.y,P.y);
      float immersed=clamp((ceiling-lower)/max(.001,upper-lower),0.,1.);
      float marsh=smoothstep(27.,38.,P.x)*smoothstep(-3.,6.,P.z);
      float density=.035+low*.009+immersed*(.026+.017*marsh)*mist;
      density*=mix(1.,.82,insideRoom);
      vec3 skyline=mix(vec3(.245,.321,.569),vec3(.487,.452,.702),
                       smoothstep(-.04,.25,ray.y+.035*mist));
      // Distant towers stay darker than the sky, including when looking
      // up. The lavender fog pools around their bases and thins aloft.
      skyline*=1.-.686*smoothstep(.068,.79,ray.y);
      skyline+=vec3(.064,.027,.04)*(mist-.5);
      vec3 horizon=mix(skyline,vec3(.208,.203,.317),insideRoom*(1.-smoothstep(12.,31.,l)));
      fog=horizon*(1.-.975*blackout)+vec3(.52,.64,.92)*flash;
      float visible=exp(-max(0.,l-2.)*density);
#endif
      // Codes immediately below neutral carry free water to the film
      // pass. Absorbed rain, dry floors and smoke do not request tracing.
      if(mirror>.08 && geometric.y>.86 && l<29. && smoke<.01 && vision<.5){
        plate=(241.-floor(mirror*6.+.5))/255.;
      }
      if(floorDetail && (material==85 || material==86)){
        bool shop=material==85;
        vec2 uv=shop ? (P.xz-vec2(0.,7.))/9. : (P.xz-vec2(.2,-.1))/3.6;
        vec3 pigment=texture(floorFinish,vec3(uv,shop?0.:1.)).rgb*(255./96.);
        col*=mix(vec3(1.),pigment,shop?1.:.85);
      }
      // Physical ink for painted solids. Use the face frame already used for
      // projecting the wall stock. A slow wobble comes from surface pigment.
      // The shadow tile scale is zero in Eco, Low and the inventory.
      if(skyTile.z>0.){
        vec2 wallUV=vec2(dot(paintP.xz,vec2(geometric.z,-geometric.x)),paintP.y);
        vec2 paperUV=scrap?Fibre.xy*.47:groundSurface?P.xz:wallUV;
        vec2 strokes=vec2(dot(paperUV,vec2(.725,.689)),dot(paperUV,vec2(-.438,.899)));
        strokes*=groundSurface ? vec2(7.2,9.11) : vec2(12.1,10.73);
        strokes+=vec2(.171,.103)*coarse+vec2(.033,.052)*marks.x;
        vec2 grad=max(fwidth(strokes),vec2(.001));
        float intensity=valueOf(col);
        float relief=fwidth(intensity);
        // A rolled steel surface already has its own scratches. Let it
        // carry that direction, as do sawn timber and glass.
        bool masonry=skin && (M==54 || M==55 || M==58);
        float waterResponse=groundSurface ? max(mirror,wet) : max(wetWall,glazeWall);
        if(!radiant && !actor && !prop && (masonry || groundSurface || scrap) && l<35.){
          float dry=smoothstep(.018,.098,intensity)*(1.-smoothstep(.23,.412,intensity));
          float shade=1.-smoothstep(.067,.294,intensity);
          float pen=crossStroke(strokes,grad,shade);
          float castInk=(.31+1.54*edgeWash)*(M==54?.51:1.);
          float weight=(1.-smoothstep(16.,35.,l))*(groundSurface?.65:castInk);
          // Let the same surface carry either ink or a wet highlight.
          // Strong chips, joints and other high-contrast marks claim space too.
          float rest=1.-smoothstep(.015,.072,relief);
          float absorb=1.-smoothstep(.048,.69,waterResponse);
          float island=smoothstep(.39,.71,.31*marks.x+.51*coarse+.18*grit);
          if(scrap)island=.82;
          else if(!groundSurface)island=max(.47*edgeWash,island*(1.-.71*marks.z));
          float budget=(.022+.281*island)*rest*absorb;
          col*=max(vec3(.10),1.-pen*dry*budget*weight*vec3(1.12,1.,.73));
        }
      }

      if(!radiant && !actor){
        // Soft shoulder so warm fittings retain paint detail and the blue
        // channel can roll off gradually in fluorescent pools.
        float peak=max(col.r,max(col.g,col.b));
        float over=max(0.,peak-.56);
        col*= (peak-over+over/(1.+2.59*over))/max(.0001,peak);
      }
      if(printedCase||M==13){
        vec3 shoulder=max(col-.496,vec3(0.));
        col=col-shoulder+shoulder/(1.+2.37*shoulder);
      }else if(actor)col-=.53*max(vec3(0.),col-.705);

      col=mix(fog,col,visible)+scatter*(visible*.75+.25)*(actor?.75:1.);
      if(radiant)col+=C*visible*.29;
      // Only baked strips, signs and room fittings lose mains power.
      // A flare, a Moth's bulb and luminous blood are separate sources.
      if(coordScale<.01 && blackoutField.w>0.){
        vec2 delta=P.xz-blackoutField.xy;
        float radius2=dot(delta,delta);
        float field=1.-smoothstep(blackoutField.z*.83,blackoutField.z,radius2);
        float lost=radiant || glass ? .934 : .35;
        #ifdef FOG_REACH
        lost*=smoothstep(.0,.17,visible);
#endif
        col*=1.-field*blackoutField.w*lost;
      }
    }
    // Reserve the top twelve values above the ink range for smoke and
    // translucent light. Fog can hide the geometry in the depth buffer.
    plate=min(plate,.949);
    if(smoke>0.){
      col=mix(col,dye,smoke);
      plate=mix(plate,1.,smoothstep(0.,.94,smoke));
    }
    if(thermal>0. && mode!=2 && mode!=4) {
      // Keep the ink edges, smoke and original depth test. Only live
      // bodies receive heat and an occluding surface still hides them.
      float luma=dot(col,vec3(.26,.59,.15));
      vec3 cold=mix(vec3(.026,.024,.096),vec3(.238,.375,.516),sqrt(clamp(luma*1.4,0.,1.)));
      vec3 image=mix(col,cold,.79);
      if(mode==3 && (material&512)!=0) {
        vec3 dir=P-eye;
        float hot=clamp(.09+dot(C,vec3(.51,.76,.24))+.41*abs(dot(normalize(dir),normalize(N))),0.,1.);
        vec3 body=mix(vec3(.71,.038,.221),vec3(1.,.394,.102),smoothstep(.15,.64,hot));
        body=mix(body,vec3(1.,.955,.664),smoothstep(.51,.96,hot));
        image=mix(image,body,(1.-smoothstep(19.,39.,length(dir)))*(1.-smoke));
      }
      col=mix(col,image,thermal);
    } else if(vision>.5){
      float v=dot(col,vec3(.22,.7,.08));
      float gain=1.-exp(-max(0.,v)*3.1);
      float staticGrain=noise(gl_FragCoord.xy+floor(time*18.)*vec2(47.,13.))-.5;
      float edge=1.-smoothstep(.76,1.1,length(uv*vec2(.91,.8)));
      col=(vec3(.42,1.,.65)*(.023+gain)+staticGrain*.075)*edge;
    }
#ifdef FOG_REACH
    if(mode==7)plate=1.-smoothstep(TREE_FADE,TREE_END,length(P.xz-eye.xz));
#endif
    color=vec4(max(vec3(0.),col*vignette+grain),mode==5 ? 1. : plate);
  }
#endif
