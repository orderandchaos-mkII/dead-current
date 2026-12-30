// Pigment, illumination and contours are independent. The marks live in
// undeformed model space. The key, reflected light and highlights move.
uniform sampler2D bristles;
in vec3 Fibre;
const vec3 porcelain = vec3(1.0, .873, .683);
const vec3 berry = vec3(1.0, .164, .356);
const vec3 river = vec3(.187, .898, .783);
const vec3 shadowInk = vec3(.092, .069, .152);
float valueOf(vec3 rgb) { return dot(rgb,vec3(.27,.58,.15)); }
float sat(float x) { return clamp(x,0.,1.); }
float sq(float x) { return x*x; }

vec4 fibres(vec3 p, float scale) {
    // Two skewed projections avoid seams at elbows and shoulders. The second
    // contributes broken scumbles on sides where a planar projection stretches.
    vec2 uv=vec2(p.x+.39*p.z+.085*p.y,p.y-.27*p.z-.126*p.x)*scale;
    vec4 first=texture(bristles,uv);
    vec4 second=texture(bristles,vec2(p.z-.58*p.x,p.y+.31*p.z)*scale*1.69+.34);
    return vec4(mix(first.xy,second.xy,.28),max(first.z,second.z*.34),max(second.w,first.w));
}

// Warm at the light boundary, with a cool reflected underside. A pair of
// smooth transitions keeps shapes readable through fog and at low resolution.
vec3 diffuseRamp(float d) {
    float range=smoothstep(-.47,.78,d);
    float lit=smoothstep(.018,.245,d);
    float border=smoothstep(-.21,.115,d)*(1.-smoothstep(.11,.335,d));
    vec3 bounce=mix(vec3(.38,.393,.566),vec3(.732,.66,.728),range);
    return bounce + vec3(.417,.432,.295)*lit +
           vec3(.105,.057,.013)*range + vec3(.206,-.033,-.049)*border;
}

// Paint colours as clean, broad shapes. A daub can bend the shadow
// boundary without roughening every square millimetre of enamel.
vec3 painted(vec3 colour, vec3 normal, vec3 viewDir, vec3 lightDir,
             float across, vec4 mask, float foil, float fill) {
    float nv=sat(abs(dot(normal,viewDir)));
    float tone=valueOf(colour);
    float enamel=smoothstep(.21,.64,tone)*foil;
    float wobble=.085*(mask.x-.5)+.018*(mask.y-.5);
    float facing=dot(normal,lightDir)+wobble;
    // The lighter paints break into light a little earlier.
    float cut=mix(.082,-.087,smoothstep(.15,.66,tone))-.067*foil;
    float feather=clamp(fwidth(facing)*.72,.024,.14);
    float mainKey=smoothstep(cut-feather,cut+feather,facing);
    float low=smoothstep(-.42-feather,-.42+feather,facing);
    float upward=smoothstep(-.4,.6,normal.y);
    vec3 dye=colour*(1.+.098*(mask.x-.5)+.033*(mask.y-.5)-.044*mask.w);
    vec3 blue=dye*vec3(.261,.339,.558)+vec3(.009,.017,.048);
    vec3 indigo=dye*vec3(.516,.552,.729)+vec3(.020,.032,.084);
    vec3 bright=dye*vec3(1.168,1.057,.977)+vec3(.039,.027,.024);
    vec3 col=mix(mix(blue,indigo,low),bright,mainKey);
    float boundary=(1.-smoothstep(.018,.073+feather,abs(facing-cut-.047)))*mainKey;
    col+=boundary*vec3(.138,.024,.003);
    col+=upward*(1.-mainKey)*vec3(.022,.063,.099)*(.58+.42*foil);
    float edge=1.-nv+.72*wobble;
    float side=smoothstep(-.23,.1,across);
    // Narrow colour holds at grazing incidence, interrupted on undersides.
    vec3 reflected=mix(vec3(1.,.322,.238),vec3(.359,.86,.99),side);
    float rim=smoothstep(.632-.08*foil,.69-.08*foil,edge)*(.2+.8*upward);
    float trace=smoothstep(.795,.866,edge);
    col+=reflected*(.179*rim+(.083+.22*foil)*trace)*(.54+.46*low);
    vec3 h=normalize(viewDir+lightDir+vec3(.001));
    float lobe=dot(h,normal)+.68*wobble;
    float glint=smoothstep(.835,.858,lobe)*(.029+.153*foil);
    glint+=smoothstep(.942,.962,lobe)*(.04+.203*foil);
    col+=vec3(1.,.941,.792)*(glint+(.031+.211*enamel)*mask.w)*(.97-.72*mask.z);
    col*=1.-mask.z*(.41-.16*mainKey);
    return col*fill;
}


// Keep the ink field independent of moving lights. Large differences mark
// the outside silhouette. Small ones separate adjacent pigments or folds.
float pigmentID(vec3 base,vec3 n,bool glow) {
    float hue=dot(base,vec3(.14,.122,.056))+.055*(base.r-base.g);
    return glow?.502:clamp(.104+hue+dot(n,vec3(.061,.047,.042)),.034,.441);
}

// Square ink pulses, analytically box-filtered in phase. Zero mean
// keeps the average wash steady as a family of lines disappears.
float threadIntegral(float phase, float duty) {
    float t=phase+.5*duty;
    return floor(t)*duty+min(fract(t),duty);
}
float scratchBand(float phase,float footprint,float duty){
    float w=max(footprint,.006);
    float area=(threadIntegral(phase+.5*w,duty)-threadIntegral(phase-.5*w,duty))/w;
    return (area-duty)*(1.-smoothstep(.30,.76,w));
}
// Interleaved lines share a single phase in object space. Keep the width
// of a near line close to a nib, then fade it as its footprint grows.
float crossStroke(vec2 st, vec2 grad, float shade) {
    float dark=smoothstep(.22,.81,shade);
    float duty=min(.102,.018+1.19*grad.x);
    float sparse=scratchBand(st.x,grad.x,duty);
    float pairs=scratchBand(st.x+.5,grad.x,duty*.72);
    float second=scratchBand(st.y,grad.y,min(.09,.018+grad.y));
    return sparse+dark*(.83*pairs+.32*second);
}

vec3 engraving(vec3 colour,vec3 position,vec3 normal,vec4 marks,bool district){
  // Short groups of parallel nib strokes live in the paint, so they do
  // not travel when a player walks past a cabinet or the light swings.
  float s=position.x+.73*position.z-.628*position.y;
  float nib=s*34.+.36*marks.x;
  // Soften fine strokes on fixed furnishings before they reach a
  // single pixel. Keep the stronger costume and inventory engraving.
  float footprint=fwidth(nib);
  float fade=district ? .49*(1.-smoothstep(.14,.37,footprint))
                     : 1.-smoothstep(.23,.515,footprint);
  float direction=1.-smoothstep(.19,.53,dot(normal,vec3(-.57,.74,.382)));
  float bundle=smoothstep(.41,.69,marks.x+.151*marks.y);
  float pen=1.-smoothstep(.09,.251+min(.12,footprint*.36),abs(fract(nib)-.5));
  return colour*(1.-.643*fade*pen*bundle*direction);
}

// Share clothing, skin, lacquer and engraving between the full inspection
// pass and the small portrait program.
vec4 lightbox(vec3 C,vec3 n,vec3 pigmentPos,int M,bool printedCase,bool radiant){
    vec4 mask=fibres(pigmentPos,1.04);
    float enamel=smoothstep(1.39,1.64,pigmentPos.y)*.55+.159;
    if(M==14 || M==68)enamel=.87;
    if(M==110){mask=mix(vec4(.5,.5,0.,0.),mask,.19);enamel=.105;}
    vec3 col=painted(C,n,vec3(0.,0.,1.),vec3(-.582,.689,.431),n.x,mask,enamel,1.);
    if(M==13||printedCase){
      col=engraving(col,pigmentPos,n,mask,false);
      col-=.56*max(col-.84,vec3(0.));
    }
    if(radiant) col=C*1.22;
    return vec4(col,pigmentID(C,n,radiant));
}
