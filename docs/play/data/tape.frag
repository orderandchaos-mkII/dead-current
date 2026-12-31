// Keep bloom and the camera emulsion away from HUD type. The same pass
// composites the archive's isolated, depth-tested figure when requested.
in vec2 coord;
out vec4 color;
uniform sampler2D scene, dust;
uniform sampler2D canopy;
uniform vec2 canopyLight; // inverse district width, strength of warm light through the gaps
uniform vec4 settings;   // world dimensions, time, -1 clean / 0 Eco / positive film
uniform int detailTier;  // scene lighting remains independent of camera grain and bloom
uniform float sceneScale;
uniform vec4 printStyle; // line weight, lightbox, used fraction of colour buffer
uniform float blackout;
uniform bool smoothEdges;
#ifdef DC_FILM_TRACE
uniform int omitEffect;
#endif
uniform bool industrial;
uniform vec3 wound; // initial hit, continuing loss, stable stain pattern
float paper(vec2 px) { return textureLod(dust,px/128.,0.).r-.5; }

// Use the existing scene depth at the same resolution as the ink pass.
// WebGL's default lowp sampler cannot resolve the final metres of a street.
#ifdef GL_ES
uniform highp sampler2D sceneDepth;
uniform highp sampler2DShadow shaftDepth;
#else
uniform sampler2D sceneDepth;
uniform sampler2DShadow shaftDepth;
#endif
uniform float focalLength;
uniform float displayAspect;

float viewZ(float z) {
    // Projection pair in scene.vert. The nearest 1/32 is the device.
    return .035005/(1.00013-z);
}
float horizon(vec2 uv, vec2 stepUV, float centre, float span) {
    float dz=centre-viewZ(textureLod(sceneDepth,uv+stepUV,0.).r);
    float slope=dz*inversesqrt(span*span+dz*dz);
    return slope*(1.-smoothstep(.26,.82,abs(dz)));
}
float pairShadow(vec2 uv, vec2 stepUV, float centre, float span) {
    // Opposing slopes cancel on continuous planes. Exclude distant
    // surfaces so a silhouette cannot tint an unrelated road behind it.
    float a=horizon(uv,stepUV,centre,span);
    float b=horizon(uv,-stepUV,centre,span);
    return clamp(a+b-.092,0.,1.);
}
float contact(vec2 uv,float grain) {
    float z=textureLod(sceneDepth,uv,0.).r;
    float centre=viewZ(z);
    if(z<.03125 || centre>27.)return 1.;
    float scale=settings.y*.5*focalLength/centre;
    // Rotate and vary the paired samples with the static film grain.
    // Rounding to texel centres keeps opposite rays symmetric near edges.
    vec2 turn=normalize(vec2(.5+grain,.5-grain));
    vec2 axial=round(turn*clamp((.054+.039*grain)*scale,1.,12.));
    vec2 skew=round(vec2(turn.x-turn.y,turn.x+turn.y)*clamp((.121-.082*grain)*scale,1.,21.));
    float small=length(axial)/scale, large=length(skew)/scale;
    float corner=pairShadow(uv,axial/settings.xy,centre,small)
                 +pairShadow(uv,vec2(-axial.y,axial.x)/settings.xy,centre,small);
    float fall=pairShadow(uv,skew/settings.xy,centre,large)
               +pairShadow(uv,vec2(skew.y,-skew.x)/settings.xy,centre,large);
    float occlusion=.148*corner+.106*fall;
    if(detailTier>=2){
        // A wider pair anchors the feet of cabinets and vehicles. Keep
        // the weight on the near pairs so an ink edge stays crisp.
        vec2 direction=vec2(turn.x+.44*turn.y,turn.y-.44*turn.x);
        vec2 outer=round(direction*clamp((.204+.075*grain)*scale,2.,34.));
        float reach=length(outer)/scale;
        float broad=pairShadow(uv,outer/settings.xy,centre,reach)+
                    pairShadow(uv,vec2(-outer.y,outer.x)/settings.xy,centre,reach);
        occlusion=occlusion*.92+broad*.064;
    }
    return 1.-occlusion*(1.-smoothstep(15.,27.,centre));
}

uniform vec3 worldUp;

// Reflect the camera ray at the water film, and intersect it with the
// visible scene only. Work in camera metres and account for both lean
// and pitch. No sampling of previous frames, the held device or the HUD.
vec3 roadReflection(vec3 colour,vec2 uv,float wet,vec4 neighbours,bool detailed){
#ifdef DC_FILM_TRACE
    if(omitEffect==2)return colour;
#endif
    float z=textureLod(sceneDepth,uv,0.).r;
    float distanceZ=viewZ(z);
    float range=detailTier==3?43.:detailTier==2?35.:28.;
    if(z<.03125 || distanceZ>=range)return colour;
    vec2 lens=vec2(focalLength/displayAspect,focalLength);
    vec3 ray=vec3((coord*2.-1.)/lens,1.);
    vec3 mirror=reflect(ray,worldUp);
    float angle=-dot(worldUp,ray);
    if(angle<.035 || mirror.z<.055)return colour;
    vec2 slope=(mirror.xy/mirror.z-ray.xy)*(.5*lens)*printStyle.zw;
    // Reuse the water coverage already read for edge smoothing. Break
    // reflected edges at ripples and exposed grains, never with film noise.
    vec2 bend=clamp((neighbours.xz-neighbours.yw)*255.,vec2(-2.),vec2(2.));
    slope+=vec2(1.71,2.92)*bend/settings.xy;
    int steps=detailTier==3?18:detailTier==2?14:detailed?10:6;
    float reach=detailTier>=2?.033:detailed?.048:.083;
    float last=0.;
    for(int i=0;i<18;++i){
        if(i>=steps)break;
        vec2 tap=uv+slope*(reach/(1.+reach));
        vec2 margin=min(tap,printStyle.zw-tap)*settings.xy;
        if(min(margin.x,margin.y)<1.)break;
        float sceneZ=textureLod(sceneDepth,tap,0.).r;
        if(sceneZ<.03125)break;
        float hit=viewZ(sceneZ)/distanceZ-1.;
        if(hit < reach){
            if(detailTier>=2){
                // Narrow the first crossing instead of stretching a broad
                // depth step into the reflection of a pole or railing.
                for(int k=0;k<4;++k){
                    if(k==2 && detailTier==2)break;
                    float t=.5*(reach+last);
                    float v=textureLod(sceneDepth,uv+slope*(t/(1.+t)),0.).r;
                    if(v<.03125)return colour;
                    float dz=viewZ(v)/distanceZ-1.;
                    if(dz<t){reach=t;hit=dz;}else last=t;
                }
            }
            if(hit<last-.033)break;
            // Refine the crossing on the projected ray. Reject abrupt
            // depth jumps such as the foreground side of a bollard.
            tap=uv+slope*(hit/(1.+hit));
            float target=textureLod(sceneDepth,tap,0.).r;
            float delta=abs(viewZ(target)-distanceZ*(1.+hit));
            if(target<.03125 || delta>.694)break;
            float edge=smoothstep(2.,38.,min(margin.x,margin.y));
            float feather=smoothstep(.012,.124,hit)*(1.-smoothstep(.18,.694,delta));
            float grazing=1.-clamp(angle/length(ray),0.,1.);
            float fresnel=.426+.565*grazing*grazing;
            float blend=wet*fresnel*edge*feather*(1.-smoothstep(range-13.,range,distanceZ));
            float lod=settings.w<0.?0.:.62+(1.-wet)*2.14;
            vec3 light=textureLod(scene,tap,lod).rgb;
            if(detailTier>=2){
                // Broken asphalt spreads a reflected tube along the
                // projected ray. A filled puddle keeps its sharp core.
                float roughness=1.-wet;
                vec2 smear=slope*min(.005+.041*roughness,.038*max(.1,hit));
                vec3 blur=textureLod(scene,tap+smear,lod).rgb+textureLod(scene,tap-smear,lod).rgb;
                light=mix(light,.5*blur,.08+.61*roughness);
            }
            if(industrial){
                // Coloured ink stays visible under a lamp, with a softer
                // response at a grazing angle over rough street aggregate.
                float glow=smoothstep(.191,.739,max(max(light.r,light.g),light.b));
                blend+=blend*(1.-blend)*(.46+.52*glow);
                light*=vec3(.966,1.,.982)+.22*glow;
            }
            return mix(colour,light*vec3(.85,.924,1.01)+colour*.078,blend);
        }
        last=reach;
        reach=detailTier==3?reach*1.305+.012:detailTier==2?reach*1.411+.016:
            detailed?reach*1.627+.019:reach*2.053+.043;
    }
    return colour;
}

// Reconstruct coverage along a high-contrast edge before putting ink or
// grain on the image. No history to trail a moving sight or lightning bolt.
float lightness(vec3 c) { return dot(c,vec3(.27,.58,.15)); }
vec3 resolveEdge(vec2 uv,vec2 texel,vec3 original,vec4 east,vec4 west,vec4 north,vec4 south) {
    vec4 l=vec4(lightness(east.rgb),lightness(west.rgb),lightness(north.rgb),lightness(south.rgb));
    float c=lightness(original);
    float lo=min(c,min(min(l.x,l.y),min(l.z,l.w)));
    float hi=max(c,max(max(l.x,l.y),max(l.z,l.w)));
    float contrast=hi-lo;
    if(contrast<max(.067,.146*hi))return original;
    vec2 gradient=vec2(l.x-l.y,l.z-l.w);
    float span=max(abs(gradient.x),abs(gradient.y));
    vec2 tangent=vec2(gradient.y,-gradient.x)/max(.01,span);
    vec2 stepUV=.71*texel*tangent;
    vec3 along=.5*(textureLod(scene,uv+stepUV,0.).rgb+textureLod(scene,uv-stepUV,0.).rgb);
    float coverage=abs(dot(l,vec4(.25))-c)/contrast;
    vec3 average=.25*(east.rgb+west.rgb+north.rgb+south.rgb);
    // Preserve straight strokes. The extra cross-edge contribution is
    // strongest at stair steps and isolated subpixel highlights.
    return mix(mix(original,along,.65),average,smoothstep(.18,.88,coverage)*.43);
}

// Local ground mist and rain on a fitted face shield.
uniform sampler2D bank;
uniform vec3 bankEye,bankRight,bankUp,bankForward;
uniform vec4 bankOrigin;  // xz, reciprocal extent, seconds
uniform vec4 bankAir;     // accumulated drift, bank amount, industrial dusk
uniform vec4 bankLight;   // light xz, colour choice, strength
uniform float bankCover;
uniform vec4 shaftLamp;   // overhead fixture xyz and packed gel
uniform vec4 shaftSky;    // centre xz, sky projection slope
uniform vec3 shaftGain;   // fixture, daylight, live caster tile available
#ifdef GL_ES
uniform float bankDatum;
#endif
vec4 bankAt(vec2 uv){
    vec4 s=textureLod(bank,uv,0.);
#ifdef GL_ES
    s.r=s.r*16.+bankDatum;
    s.b=(s.b*255.-128.)/127.;
    s.a-=64./255.;
#endif
    return s;
}

// Both the ink and the mist use the same fixed depth tiles. Stop the
// camera ray at the first visible surface. A roof can hide the lamp
// itself while the far side of the opening remains lit.
#ifdef GL_ES
uniform highp sampler2DShadow poleDepth;
#else
uniform sampler2DShadow poleDepth;
#endif
uniform int poleCount;
uniform vec4 poleBulbs[12],poleAim[12];
uniform vec3 poleAir; // rain, ground bank, dense fog
vec3 roadMist(vec2 uv,vec2 radial,float fibre){
    float z=textureLod(sceneDepth,uv,0.).r;
    if(z<=.03125)return vec3(0.);
    vec3 v=bankForward+(bankRight*(radial.x*displayAspect)+bankUp*radial.y)/focalLength;
    float farT=min(69.,viewZ(z)*length(v));
    vec3 ray=normalize(v);
    vec3 light=vec3(0.);
    int steps=detailTier==3?11:detailTier==2?8:6;
    float medium=.14+.42*poleAir.x+.50*poleAir.y+.85*poleAir.z;
    float loss=.015+.006*poleAir.x+.017*poleAir.y+.102*poleAir.z;
    float phase=.5+.65*fibre;
    for(int i=0;i<12;i++){
        if(i>=poleCount)break;
        vec3 source=poleBulbs[i].xyz-bankEye;
        vec4 aim=poleAim[i];
        float slope=mix(.38,.78,aim.z);
        vec3 centre=source+vec3(aim.x*slope,-1.,aim.y*slope)*3.49;
        float t=dot(centre,ray);
        float len2=51.-dot(centre,centre)+t*t;
        if(len2<=0.)continue;
        float chord=sqrt(len2);
        float a=max(.15,t-chord),b=min(farT,t+chord);
        if(b<=a)continue;
        float dt=(b-a)/float(steps);
        float scatter=0.;
        vec2 origin=(vec2(mod(aim.w,4.),floor(aim.w*.25))+.5)*.25;
        for(int j=0;j<11;j++){
            if(j>=steps)break;
            vec3 d=ray*(a+dt*(float(j)+phase))-source;
            float h=-d.y;
            if(h<.25 || h>7.3)continue;
            vec2 coords=vec2(dot(d.xz,vec2(-aim.y,aim.x)),dot(d.xz,aim.xy)-slope*h);
            vec2 r=coords/(.44+h*mix(vec2(1.53,1.08),vec2(1.04,.83),aim.z));
            float edge=dot(r,r);
            if(edge>=1. || max(abs(d.x),abs(d.z))>=h*2.15)continue;
            vec3 tap=vec3(origin+.0546875*d.xz/h,(64.-16./h)/63.-.00016);
            float clearPath=textureLod(poleDepth,tap,0.);
            float falloff=(1.-edge)*(1.-edge)*(1.-smoothstep(3.7,7.3,h));
            float stock=paper(poleBulbs[i].xz+d.xz*1.23+d.y*vec2(.51,-.61)+settings.z*vec2(-.18,.089));
            float air=1.+.86*stock+poleAir.y*smoothstep(3.,5.,h)*.53;
            scatter+=falloff*clearPath*air/(.63+.244*h*h);
        }
        vec3 dye=poleBulbs[i].w>0.?vec3(1.,.53,.177):mix(vec3(.349,.704,1.),vec3(.565,.852,1.),aim.z);
        float gain=abs(poleBulbs[i].w)*exp(-max(0.,t-3.)*loss);
        light+=dye*(1.-exp(-.77*dt*scatter))*gain*(.244+.096*aim.z);
    }
    return light*medium*(.59+.41*blackout);
}

// Short, depth-limited paths through the two existing shadow projections.
// The eye stops at the first visible surface. The light stops at a roof,
// a passing figure or a shutter. Nothing accumulates across frames.
vec3 shaftLight(vec2 uv,vec2 radial,float fibre){
    if(shaftGain.x+shaftGain.y<=.001)return vec3(0.);
    float z=textureLod(sceneDepth,uv,0.).r;
    if(z<=.03125)return vec3(0.);
    vec3 ray=bankForward+(bankRight*(radial.x*displayAspect)+bankUp*radial.y)/focalLength;
    float norm=length(ray);
    float farT=min(viewZ(z)*norm,21.);
    if(farT<.4)return vec3(0.);
    ray/=norm;
    vec3 air=vec3(0.);
    float phase=.5+.67*fibre;
    if(shaftGain.x>.001){
        // Clip to a ball enclosing the lower diffuser and its widening
        // pool. Rays outside that volume never touch the lamp tiles.
        vec3 source=shaftLamp.xyz-bankEye;
        vec3 axis=source-vec3(0.,3.3,0.);
        float middle=dot(axis,ray);
        float halfChord=sqrt(max(0.,4.5*4.5-dot(axis,axis)+middle*middle));
        float enter=max(.14,middle-halfChord), leave=min(farT,middle+halfChord);
        if(leave>enter){
            int count=detailTier==3?16:9;
            float dt=(leave-enter)/float(count);
            float weight=0.;
            for(int i=0;i<16;i++){
                if(i>=count)break;
                vec3 d=ray*(enter+(float(i)+phase)*dt)-source;
                float h=-d.y;
                if(h<=.252 || h>=6.5)continue;
                float radius=.19+.452*h;
                vec2 ellipse=d.xz/vec2(1.14,.92);
                float edge2=dot(ellipse,ellipse)/(radius*radius);
                if(edge2>=1.)continue;
                vec3 tap=vec3(.25+.0546875*d.x/h,.75+.0546875*d.z/h,(64.-16./h)/63.-.00012);
                float open=textureLod(shaftDepth,tap,0.);
                if(shaftGain.z>.5)open=min(open,textureLod(shaftDepth,tap+vec3(.5,0.,0.),0.));
                float rim=(1.-smoothstep(.014,1.,edge2))*(1.-smoothstep(4.4,6.5,h));
                float motes=paper(shaftLamp.xz+d.xz*1.41+d.y*vec2(.41,.78)+settings.z*vec2(-.21,.12));
                weight+=open*rim*(.91+.45*motes)/(1.+.167*h*h);
            }
            float g=shaftLamp.w;
            vec3 dye=g<0.?vec3(.32,.71,1.):g<1.5?vec3(1.,.33,.54):g<3.5?vec3(.47,.96,.78):
                     g<5.5?vec3(1.,.58,.232):vec3(.68,.34,1.);
            float gain=g<1.5?abs(g):g<3.5?g-2.:g<5.5?g-4.:g-6.;
            air+=dye*(.17*shaftGain.x*gain*min(1.4,weight*dt));
        }
    }
    if(shaftGain.y>.001){
#ifdef DC_FILM_TRACE
        if(omitEffect==3)return air;
#endif
        // Spend daylight samples where airborne dust is backlit. Keep
        // shafts within the stable core of the cached district tile.
        vec3 sun=normalize(vec3(shaftSky.z,1.,shaftSky.w));
        float along=smoothstep(-.23,.91,dot(ray,sun));
        if(along>.001){
            int count=detailTier==3?15:8;
            float dt=(min(farT,15.)-.22)/float(count);
            float weight=0.,narrow=0.;
            for(int i=0;i<15;i++){
                if(i>=count)break;
                float amount=.22+(float(i)+phase)*dt;
                vec3 p=bankEye+ray*amount;
                vec2 ndc=(p.xz-p.y*shaftSky.zw-shaftSky.xy)/18.;
                float rim=max(abs(ndc.x),abs(ndc.y));
                if(rim>.96)break;
                float open=textureLod(shaftDepth,vec3(.25+.25*ndc,.5-p.y/128.-.00008),0.);
                float lamp=open*(1.-smoothstep(.55,.96,rim));
                if(canopyLight.y>0.){
                    vec2 sky=(p.xz-p.y*shaftSky.zw)*canopyLight.x+.5;
                    float leaf=textureLod(canopy,sky,.46).r;
                    float density=textureLod(canopy,sky,3.43).r;
                    // Keep skylight in the holes between crowns. Let diffuse light
                    // fill them only when the surrounding canopy is actually dense.
                    float gaps=smoothstep(.16,.70,density-leaf)*smoothstep(.23,.72,density);
                    narrow+=lamp*gaps*exp2(-.057*amount)*smoothstep(.84,4.9,amount);
                    lamp*=1.-.76*leaf;
                }
                weight+=lamp;
            }
            air+=vec3(1.,.875,.681)*(.0069*shaftGain.y*along*weight*dt);
            air+=vec3(1.,.758,.571)*(canopyLight.y*shaftGain.y*along*narrow*dt*
                smoothstep(.14,1.01,narrow*dt)*smoothstep(3.8,12.5,farT)/(1.+.295*narrow*dt));
        }
    }
    return air;
}

vec3 groundMist(vec3 base,vec2 uv,vec2 radial) {
#ifdef DC_FILM_TRACE
    if(omitEffect==1)return base;
#endif
    if(bankAir.z<=0.)return base;
    float raw=textureLod(sceneDepth,uv,0.).r;
    if(raw<=.03125)return base;
    vec3 ray=bankForward+(bankRight*(radial.x*displayAspect)+bankUp*radial.y)/focalLength;
    float farT=min(22.,viewZ(raw));
    // A low camera is inside the bank. Distant rays can rise through
    // the mist, and nearby leaves can end a ray partway through it.
    // Start at the same near limit as the integration below, so the
    // optical depth goes to zero continuously as the surface approaches.
    if(farT<=.16 || ray.y>=.64)return base;
    float upward=1.;
    if(ray.y>0.){
        float clearance=bankEye.y-bankAt((bankEye.xz-bankOrigin.xy)*bankOrigin.z).r;
        float limit=mix(.64,.12,smoothstep(.38,1.54,clearance));
        if(ray.y>=limit)return base;
        upward=1.-smoothstep(0.,limit,ray.y);
    }
    // Restrict samples to the lower section of the ray. The sample
    // height always comes from the local texel, including on a grade.
    vec2 farUV=(bankEye.xz+ray.xz*farT-bankOrigin.xy)*bankOrigin.z;
    float floorY=bankAt(clamp(farUV,0.,1.)).r;
    float arrival=(bankEye.y-floorY-1.48)/max(.045,-ray.y);
    float start=max(.16,min(arrival,farT*.84));
    float lengthT=(farT-start);
    float optical=0., lamp=0., edgeAir=0.;
    // Spend more samples near the floor when
    // looking down. Weight each interval by its length on the ray.
    float bias=.78*smoothstep(.12,.51,-ray.y);
    int steps=detailTier==3?14:detailTier==2?10:detailTier==1?7:5;
    float spacing=1./float(steps);
    float correction=steps==5?.01:.25*spacing*spacing;
    for(int i=0;i<14;i++){
        if(i>=steps)break;
        float u=(float(i)+.5)*spacing;
        float t=start+(u+bias*(u*(1.-u)-correction))*lengthT;
        vec3 p=bankEye+ray*t;
        vec2 fieldUV=(p.xz-bankOrigin.xy)*bankOrigin.z;
        vec2 edge=min(fieldUV,1.-fieldUV);
        float rim=smoothstep(.012,.165,min(edge.x,edge.y));
        vec4 s=bankAt(fieldUV);
        float h=p.y-s.x;
        // Even a fully raised tendril ends at 1.25 + lift * 1.62
        // (paper is in [-.5,.5]). Skip its three noise reads in clear air.
        if(rim<=0. || s.g<=0. || h<=-.29 || h>=1.25+1.62*max(0.,s.w))continue;
        vec2 q=p.xz-bankAir.xy;
        float swell=paper(q*.47+vec2(.38,.22)*h);
        float curl=paper(vec2(.82*q.x+.53*q.y,.63*q.y-.78*q.x)*1.42
                          +vec2(.23,-.11)*bankOrigin.w+vec2(.65,-.36)*h);
        float grain=paper(vec2(q.x+.57*q.y,.67*q.y)*3.9+vec2(.37,.61)*h);
        float tendrils=clamp(.54+swell*1.18+.72*curl+.35*grain,0.,1.);
        float bankShape=smoothstep(-.32,.19,swell+.24*curl);
        // Keep the leading edge thin when it slips under a doorway.
        float inlet=clamp(-4.*s.w,0.,1.);
        s.w=max(0.,s.w);
        float depth=mix(1.,.28+.25*s.g,inlet);
        float top=(.16+.93*tendrils+s.w*(1.28+.68*curl))*depth;
        float height=1.-smoothstep(.06,top+.16,h);
        float density=height*(.09+.92*bankShape)*mix(.34,1.,tendrils)*max(0.,1.+s.z*1.68);
        density+=s.w*(.42+.37*curl)*(1.-smoothstep(.03,.89,h));
        // At a threshold, break the thinning edge into short, low
        // ribbons. Wind carries the same curls through the opening.
        float edgeWeight=inlet*s.g;
        float thread=smoothstep(-.24,.22,curl+.43*swell+.39*grain);
        float front=edgeWeight*(.29+1.92*thread)*
                    (1.-smoothstep(.035,.19+.30*thread,h));
        float weight=rim*smoothstep(-.29,-.015,h)*(1.+bias*(1.-2.*u));
        front*=max(0.,1.+s.z*1.68);
        edgeAir+=front*weight;
        density=(density*s.g+front)*weight;
        optical+=density;
        vec2 l=p.xz-bankLight.xy;
        lamp+=density/(1.+.071*dot(l,l));
    }
    float thickness=optical*lengthT*spacing*length(ray)*bankAir.z;
    float alpha=(.60+.08*smoothstep(.65,1.34,bankAir.z))*(1.-exp(-thickness*1.7));
    // Blend the local veil into the colour of the distant bank before
    // the top of the ground field cuts the far end of the ray.
    alpha*=upward*(1.-.57*smoothstep(9.,22.,farT));
    vec3 cool=mix(vec3(.293,.421,.51),vec3(.38,.457,.521),bankAir.w);
    cool+=vec3(.16,.15,.137)*edgeAir/max(.003,optical);
    cool*=mix(vec3(1.),vec3(.39,.52,.61),bankCover)*(1.-.9*blackout);
    vec3 tint=mix(vec3(.22,.265,.39),vec3(.52,.21,.058),bankLight.z);
    cool+=tint*bankLight.w*lamp/max(.003,optical);
    return mix(base,cool,alpha);
}

uniform bool wetLens;
uniform sampler2D wetFilm;
vec3 faceShield(vec3 base,vec2 uv,vec2 radial) {
    // The lens is close to the eye. Read a defocused slope from the
    // height of the water, including any new ridge between merging drops.
    float h=textureLod(wetFilm,coord,0.).r;
    float peripheral=smoothstep(.29,.76,length(radial*vec2(1.18,1.)));
    if(h<.012 || peripheral<.001)return base;
    vec2 dx=1.08/vec2(textureSize(wetFilm,0));
    vec2 n=vec2(textureLod(wetFilm,coord+vec2(dx.x,0.),0.).r-
                textureLod(wetFilm,coord-vec2(dx.x,0.),0.).r,
                textureLod(wetFilm,coord+vec2(0.,dx.y),0.).r-
                textureLod(wetFilm,coord-vec2(0.,dx.y),0.).r);
    // Bend a soft sample of the actual street. Near a light the lower
    // lip catches its colour. Over the sky the same bead reads dark.
    vec2 lens=printStyle.zw*vec2(.5625,1.);
    vec2 shift=n*lens*.048;
    vec2 edge=printStyle.zw-.001;
    vec2 tangent=vec2(-n.y,n.x)*lens*.012;
    vec3 through=textureLod(scene,clamp(uv+shift+tangent,vec2(.001),edge),0.).rgb;
    through+=textureLod(scene,clamp(uv+shift-tangent,vec2(.001),edge),0.).rgb;
    vec3 surface=textureLod(scene,uv,0.).rgb;
    vec2 high=uv+lens*(vec2(-.041,.193)+n*.092);
    vec3 light=textureLod(scene,clamp(high,vec2(.001),edge),0.).rgb;
    vec3 refraction=(.5*through-surface)*.89;
    // An inclined highlight catches the underside of each bead. A thin
    // track has opposing slopes and only a narrow lip facing the sky.
    float rim=n.y-.32*n.x;
    float ridge=smoothstep(.055,.71,rim)+.29*smoothstep(.12,.56,-n.x);
    vec3 glint=(vec3(.068,.087,.103)+1.07*light)*ridge;
    vec3 dark=base*(.036+.46*smoothstep(-.08,.65,-rim));
    float density=smoothstep(.007,.38,h)*peripheral;
    return mix(base,base+refraction+glint-dark,.79*density);
}

void main(){
    // A small portrait has its own surface but retains the world's pen width.
    bool preview=printStyle.y>.5;
    vec2 texel=1./(preview ? vec2(textureSize(scene,0)) : settings.xy);
    vec2 uv=coord*printStyle.zw;
    vec2 px=gl_FragCoord.xy;
    vec4 original=textureLod(scene,uv,0.);
    if(preview&&original.a>.919)discard;
    bool camera=settings.w>=0.;
    bool detailed=detailTier>0;
    vec3 rgb=original.rgb;
    // Resolve a wider source footprint for supersampled scenes. Read the
    // centre ID separately to avoid inventing material tags at silhouettes.
    if(detailTier>=2 && sceneScale>1.){
        vec2 tap=texel*(.25*sceneScale);
        vec2 tilt=vec2(tap.x,-tap.y);
        vec3 area=.25*(textureLod(scene,uv+tap,0.).rgb+textureLod(scene,uv-tap,0.).rgb+
                       textureLod(scene,uv+tilt,0.).rgb+textureLod(scene,uv-tilt,0.).rgb);
        rgb=mix(rgb,area,smoothstep(1.,1.5,sceneScale));
    }
    vec2 radial=coord*2.-1.;
    float edge=dot(radial,radial);
    float fibres=paper(px);
    float figure=1.-smoothstep(.506,.628,original.a);
    vec4 adjacent=vec4(0.);
    if(smoothEdges) {
        vec4 east=textureLod(scene,uv+vec2(texel.x,0.),0.);
        vec4 west=textureLod(scene,uv-vec2(texel.x,0.),0.);
        vec4 north=textureLod(scene,uv+vec2(0.,texel.y),0.);
        vec4 south=textureLod(scene,uv-vec2(0.,texel.y),0.);
        adjacent=vec4(east.a,west.a,north.a,south.a);
        rgb=resolveEdge(uv,texel,rgb,east,west,north,south);
    }
    if(settings.w>.5){
        // Mild fringing on the outer lens, never through figures or small goggles.
        vec2 shift=texel*radial*min(.88,edge*.68)*(1.-.91*figure)*(detailed?.30:1.);
        if(!smoothEdges) {
            rgb.r=textureLod(scene,uv+shift,0.).r;
            rgb.b=textureLod(scene,uv-shift,0.).b;
        }
        vec3 soft=textureLod(scene,uv,2.25).rgb;
        vec3 halo=textureLod(scene,uv,4.7).rgb;
        // Keep two bloom scales separate from the midtone contrast.
        // Mip levels are already available for the viewfinder emulsion.
        vec3 glow=max(soft-.458,vec3(0.))*.205+max(halo-.392,vec3(0.))*.149;
        if(detailed){
            vec3 local=textureLod(scene,uv,1.27).rgb;
            vec3 sharpen=clamp(rgb-local,vec3(-.092),vec3(.096));
            rgb+=sharpen*.233*(1.-.69*figure);
        }else rgb=mix(rgb,soft,.032*(1.-figure));
        // A small amount of warm spill around practical lights. Hold the
        // emitter's core, then gate the spread by the receiving surface.
        vec3 bright=max(soft-.46,vec3(0.));
        vec3 air=max(halo-.314,vec3(0.));
        float core=smoothstep(.39,.674,dot(original.rgb,vec3(.235,.64,.125)));
        float hold=(1.-core)*(1.-.72*figure)*(1.-.82*blackout);
        vec3 bleed=vec3(.73,.49,.31)*(bright*.59+air*.53)*hold;
        rgb+=bleed;

        rgb+=glow*(1.-.49*rgb);
    }
    // The existing RGBA8 alpha stores boundaries. One thin, broken contour on
    // the inside of a visible figure, lighter and shorter on a building edge.
    // Don't ink the floor, leaves, sky, rain or distant fog.
    bool bold=printStyle.x>1.5;
    if(printStyle.x>.5&&original.a<.916&&(figure>.0||settings.w!=0.)){
        float tooth=paper(floor(px*.41));
        float width=(bold?1.74:.976)+.29*tooth+.20*fibres;
        vec2 nib=texel*width*clamp(settings.y/610.,1.,2.27);
        vec4 stroke=smoothEdges && !bold ? adjacent :
                    vec4(textureLod(scene,uv+vec2(nib.x,0.),0.).a,
                         textureLod(scene,uv-vec2(nib.x,0.),0.).a,
                         textureLod(scene,uv+vec2(0.,nib.y),0.).a,
                         textureLod(scene,uv-vec2(0.,nib.y),0.).a);
        vec4 gap=abs(stroke-original.a);
        float discontinuity=max(max(gap.x,gap.y),max(gap.z,gap.w));
        if(smoothEdges)discontinuity=mix(discontinuity,dot(gap,vec4(.25)),.16);
        float outer=smoothstep(.548,.693,max(max(stroke.x,stroke.y),max(stroke.z,stroke.w)));
        float interior=smoothstep(.037,.125,discontinuity);
        float broken=clamp(.945+.073*tooth+.042*fibres,.74,1.);
        float contour=figure*max(outer*(bold?.976:.962),interior*broken*(bold?.88:.65));
        float architecture=(1.-figure)*smoothstep(.047,.157,discontinuity)
                        *broken*(bold?.78:.56)*(1.-smoothstep(.795,.929,original.a));
        // The emissive plate has its own ID. Leave a luminous core on
        // thin waveforms while retaining the ink on the surrounding bezel.
        float phosphor=1.-smoothstep(.002,.021,abs(original.a-.502));
        float density=max(architecture,contour)*(1.-.892*phosphor);
        // A deep violet keyline, modulated by available light, without
        // a luminous border around anything that should be invisible at night.
        vec3 pigment=rgb*vec3(.067,.084,.122)+vec3(.009,.011,.026)*(1.-blackout);
        rgb=mix(rgb,pigment,density);
    }
    if(smoothEdges && (settings.w>1.5 || detailed) && focalLength>0. && original.a<.999){
        // Only real visible surfaces receive contact shading. Opaque
        // smoke carries no information about the depth of a hidden body.
        float water=(241.-original.a*255.)/6.;
        if(water>(detailed?.22:.58) && water<=1.05)
            rgb=roadReflection(rgb,uv,min(water,1.),adjacent,detailed);
        if(detailed){
            float visibility=mix(contact(uv,fibres),1.,smoothstep(.95,1.,original.a));
            rgb*=mix(vec3(visibility,visibility,visibility+.16*(1.-visibility)),vec3(1.),.63*figure);
        }
    }
    if(camera){
        float ink=dot(rgb,vec3(.26,.56,.18));
        float day=1.-blackout;
        vec3 raw=rgb;
        // Indigo blacks, petrol bounce. Keep film response continuous.
        vec3 vivid=max(vec3(0.),(rgb-.169)*1.24+.137);
        float shadow=1.-smoothstep(.06,.34,ink);
        vec3 low=vec3(.012,.027,.056)*(.4+.6*day);
        vec3 shade=mix(vivid,vivid*vec3(.62,1.06,1.23)+low,shadow);
        float cyan=smoothstep(.035,.194,ink)*(1.-smoothstep(.30,.534,ink))*(1.-figure);
        shade+=cyan*vec3(-.009,.028,.037)*day;
        shade+=vec3(.045,.014,-.021)*smoothstep(.43,.86,ink);
        if(industrial){
            // Silver highlights, petrol shadows. Keep the original hue in
            // ink, practical lights and the hands at the edge of the frame.
            float floorLight=1.-smoothstep(.18,.51,ink);
            float neutral=dot(raw,vec3(.24,.62,.14));
            vec3 stock=max(vec3(0.),(raw-.222)*1.16+.194);
            vec3 silver=vec3(max(0.,(neutral-.222)*1.16+.194));
            stock=mix(stock,silver,.142+.163*floorLight);
            stock=mix(stock,stock*vec3(.756,1.041,1.026)+vec3(.009,.023,.032),floorLight);
            shade=mix(stock,shade,figure);
        }
        float phosphor=1.-smoothstep(.002,.02,abs(original.a-.502));
        vec3 top=max(vec3(.0),shade-.814);
        shade=shade-top+top/(1.+4.13*top);
        rgb=mix(shade,raw,max(blackout*.72,phosphor*.85));
        rgb*=1.-.061*edge;
        float moving=paper(px+floor(settings.z*12.)*vec2(43.,73.));
        rgb+=clamp(.019*fibres+.012*moving,-.015,.015)*(.39+.96*smoothstep(.06,.41,ink))*
            (1.-.77*blackout)*(1.-.59*figure);

    }
    // Wet, irregular ink on the glass. HUD text is drawn afterwards.
    // Keep the sight picture clear and skip all texture work at full health.
    if(!preview && focalLength>0.) {
        if(bankAir.z>0.)rgb=groundMist(rgb,uv,radial);
        if(detailTier>0 && poleCount>0)
            rgb+=roadMist(uv,radial,fibres)*(1.-clamp(rgb,0.,1.));
        if(detailTier>=2)
            rgb+=shaftLight(uv,radial,fibres)*(1.-.83*figure)*(1.-clamp(rgb,0.,1.));
        if(wetLens)rgb=faceShield(rgb,uv,radial);
    }
    if(wound.x+wound.y>.001 && !preview) {
        float blood=min(1.,wound.x+wound.y);
        vec2 margin=1.-abs(radial);
        float border=min(margin.x,margin.y)*.83+margin.x*margin.y*.17;
        if(border<.57) {
            vec2 sheet=coord*vec2(240.,136.)+vec2(wound.z,0.);
            float coarse=paper(sheet*.16), fine=paper(sheet*1.37);
            float tide=border+.087*coarse+.033*fine+.014*fibres;
            float wash=1.-smoothstep(-.045,.38+.09*blood,tide);
            float rim=1.-smoothstep(.04,.1,tide-.08*blood);
            // A sparse second layer of droplets, with a small bright lip.
            vec2 area=sheet*vec2(.3,.27);
            vec2 cell=floor(area);
            float chance=paper(cell+31.);
            vec2 z=fract(area)-.5-vec2(paper(cell),paper(cell+13.))*.46;
            z.y*=.85;
            float radius=length(z);
            float fleck=(1.-smoothstep(.095,.159,radius))*smoothstep(.26,.47,chance)
                        *(1.-smoothstep(.05,.52,border));
            float body=clamp(.47*wash+.51*rim+.76*fleck,0.,1.);
            float shine=step(.064,radius)*step(radius,.087)*step(0.,z.y)*fleck;
            vec3 crimson=mix(vec3(.55,.009,.064),vec3(.162,.001,.026),rim);
            crimson+=vec3(.19,.045,.051)*(shine+.55*fine+.24*fibres);
            rgb=mix(rgb,crimson,body*blood);
        }
    }
    color=vec4(rgb,1.);
}
