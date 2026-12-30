layout(location=0)in vec3 pos;
  layout(location=1)in vec3 rgb;
  layout(location=2)in vec3 normal;
  layout(location=3)in float mat;
  layout(location=4)in vec3 rest;
  layout(location=5)in vec4 placement;
  layout(location=6)in vec4 turn;
  uniform vec3 eye;
  uniform vec4 ruptureRoots,riftRoots;
  void flatten(inout vec3 p,vec4 cut){
    vec3 d=p-cut.xyz;
    if(cut.w<=0. || abs(d.y)>1.42 || dot(d.xz,d.xz)>cut.w*cut.w)return;
    float crush=1.-smoothstep(.68,1.,length(d.xz)/cut.w);
    p.y-=crush*max(0.,d.y+.14);
    p.xz+=crush*.13*d.xz;
  }
  uniform vec4 rot;
  uniform vec4 windFront,strikeGlow,squall;
  uniform float fogClock;
  uniform vec2 cant;
  uniform vec2 lens,res;
  uniform int mode;
  uniform vec3 coordOrigin;
  uniform float time,coordScale;
  out vec3 P,inkRGB,N,Fibre;
  out float aboveGround;
  flat out int material;
  flat out int finishCode;
  void main(){
    finishCode=0;
    if(mode==1){
      // The sky is submitted after the packed streets. Never interpret
      // whatever material bytes are still bound as a decal or a flag.
      material=0;P=vec3(0.);inkRGB=vec3(0.);N=vec3(0.,1.,0.);
      Fibre=vec3(0.);aboveGround=0.;
      gl_Position=vec4(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.,1.,1.);
      return;
    }
    vec3 v=pos*coordScale+coordOrigin;
    material=int(mat+.1);
    int M=material&255;
    N=normal;inkRGB=rgb;
    // Zero scale selects the per-copy transform. Disabled attributes
    // on the other VAOs need no implicit value from the driver.
    bool prop=coordScale==0.;
    if(prop){
      vec3 a=pos*placement.w;
      v=placement.xyz+vec3(a.x*turn.y,a.y,-a.x*turn.x)+vec3(a.z*turn.x,0.,a.z*turn.y);
      v=round(v*512.)/512.;
      N.xz=mat2(turn.y,-turn.x,turn.x,turn.y)*normal.xz;
      N=round(N*127.)/127.;
    }
    if(M==92){
      // One camera-facing ribbon per wire. Keep its centre fixed at all
      // resolutions and only widen spans thinner than a screen pixel.
      float offset=(rest.x-128.)/2048.;
      v.y-=offset;
      vec3 axis=vec3(normal.z,(rest.y-128.)/127.,-normal.x);
      vec3 side=cross(axis,eye-v);
      float forward=dot(v-eye,vec3(rot.x*rot.w,rot.z,-rot.y*rot.w));
      float radius=max(abs(offset),1.34*forward/(res.y*lens.y));
      v+=side*inversesqrt(max(.00001,dot(side,side)))*sign(offset)*radius;
    }
    if(M==148){
      float gust=sin(v.x*.27+v.z*.18+time*1.91)+.48*sin(v.z*.65+time*3.52);
      v.xz+=windFront.xy*((.063+.17*strikeGlow.w)*gust+.23*strikeGlow.w)*rest.y/255.;
      if(ruptureRoots.w>0.)flatten(v,ruptureRoots);
      if(riftRoots.w>0.)flatten(v,riftRoots);
    }
    if(M==4){
      float gust=sin(v.x*.43+v.z*.28+time*2.4)+.5*sin(v.z*.9+time*4.1);
      float bend=(.023+.132*strikeGlow.w)*gust+.19*strikeGlow.w;
      v.xz+=windFront.xy*(bend*normal.y*min(1.,rest.x/232.));
      inkRGB*=.7+.36*min(1.,rest.x/255.);
      if(ruptureRoots.w>0.)flatten(v,ruptureRoots);
      if(riftRoots.w>0.)flatten(v,riftRoots);
    }
    P=v;
    // Positions in the undeformed costume keep pigment on the cloth even
    // as a skinned character crosses the scene or rotates on the lightbox.
    bool wall=mode==0 && (M==12 || (M>=54 && M<=59) || M==89);
    Fibre=wall ? rest*.125 : rest;
    aboveGround=v.y;
    if(prop && M>=154 && M<=158){
      // Keep pigment in the resting plant. The last transform component
      // varies the colony from grey-green shade to yellow sunlit growth.
      Fibre=v;
      aboveGround=M==154?clamp(pos.y,0.,1.):rest.y/255.;
      if(M==154 && rest.y>.5){
        // On individual shrub leaves the spare height byte holds a pair
        // of local coordinates for a vein. Keep them glued to the blade.
        finishCode=16;
        Fibre=vec3(floor(rest.y/16.)/15.,(mod(rest.y,16.)-8.)/7.,
                   dot(placement.xz,vec2(.41,.73)));
      }
      inkRGB*=mix(vec3(.734,.906,1.03),vec3(1.19,1.05,.79),turn.z);
      if(M!=158){
        // The wave passes a root at the same raid tick for both observers.
        // Do not use the menu clock or the gust at the viewer's location.
        float across=dot(windFront.xy,placement.xz);
        float weather=mix(squall.x,squall.y,smoothstep(0.,max(.1,windFront.w),windFront.z-across));
        float wave=.5+.5*sin(fogClock*2.15-across*.287+sin(placement.x*.62+placement.z*.39));
        float bend=(.045+.165*weather)*wave+.036*sin(fogClock*3.86-v.x*.83-v.z*.67);
        P.xz+=windFront.xy*bend*(rest.x/255.);
        if(M==154 && turn.w>0.){
          // Push only the stems the moving body touches. The front and
          // back of the shrub stay opaque, including on the near prepass.
          vec2 local=(mod(floor(turn.w/vec2(1.,256.)),256.)-128.)/64.;
          vec2 offset=v.xz-placement.xz-local;
          float touch=1.-smoothstep(.06,.72,dot(offset,offset));
          float flex=touch*(floor(turn.w/65536.)/255.)*smoothstep(.04,.94,aboveGround);
          P.xz+=offset*(.34*flex);
          P.y-=.086*flex;
        }
        v=P;
      }
    }
    // See wall_bytes in game_export.rs. Decode before interpolation.
    if(wall && coordScale<1. && rest.y>=128.){
      ivec3 data=ivec3(rest);
      int grade=(data.x>>6)+((data.y>>5)&3)*4+(data.z>>6)*16;
      aboveGround-=float(grade)*.25-6.;
      Fibre=vec3(data&ivec3(63,31,63))*.125;
    }
    if(mode==0 && coordScale<1. && (M==0 || M==3 || M==13 || M==82)){
      // Opposite-edge mask from surface_edges.rs. A disabled coordinate
      // stays one, so it can't light up a triangulation diagonal.
      int folds=int(rest.x);
      int corner=gl_VertexID%3;
      Fibre=vec3(1.);
      if((folds&1)!=0)Fibre.x=corner==0?1.:0.;
      if((folds&2)!=0)Fibre.y=corner==1?1.:0.;
      if((folds&4)!=0)Fibre.z=corner==2?1.:0.;
      if(folds>=128){
        aboveGround-=(prop?turn.z:rest.y)*.125-6.;
        if(M==13)finishCode=int(prop?rest.y:rest.z);
      }
    }
    if(M>=20 && M<45)Fibre=rest/255.;
    // The colour pass erodes markings and cuts holes between diagonal
    // stripes. They must never hide the actual street in the opaque prepass.
    if(mode==6 && coordScale<1. && M>=161 && M<=215){
      int course=M&31;
      if(course==8 || (course>=12 && course<=15) || course==18 || course==19){
        gl_Position=vec4(2.,2.,2.,1.);
        return;
      }
    }
    // Plots carry local metre coordinates for the drains, bond and flags.
    // Recover both signed 19-bit components before interpolation.
    if(mode==0 && coordScale<1. && M>=161 && M<=215){
      int halves=int(rest.z);
      vec2 low=rest.xy+256.*vec2(halves&15,halves>>4);
      Fibre=vec3((round(normal.xz*127.)*4096.+low)/512.,0.);
      finishCode=(M&31)<<8;
      material=M<192?116:134;
      N=vec3(0.,1.,0.);
    }
    if(mode==4){
      gl_Position=vec4(v.x*lens.x,(v.y-1.04)*lens.y-.072,-v.z*.49,1.);
      return;
    }
    vec3 d=v-eye;
    float f=d.x*rot.x-d.z*rot.y;
    vec3 q=vec3(d.x*rot.y+d.z*rot.x,d.y*rot.w-f*rot.z,f*rot.w+d.y*rot.z);
    if(mode==2)q=v;
    else q.xy+=mat2(cant.x,cant.y,-cant.y,cant.x)*q.xy;
    gl_Position=vec4(q.xy*lens,q.z*1.00026-.07001,q.z);
    // Keep view-model depth for correct self-occlusion without clearing
    // the world. Contact shading ignores this interval (see tape.frag).
    if(mode==2)gl_Position.z=mix(-q.z,gl_Position.z,.03125);
  }
