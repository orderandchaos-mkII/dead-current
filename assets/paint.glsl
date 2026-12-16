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

// The colour fields and normals carry most of the form. Pigment varies
// slowly across large shapes and breaks up around the terminator.
vec3 painted(vec3 colour, vec3 normal, vec3 viewDir, vec3 lightDir,
             float across, vec4 mask, float foil, float fill) {
    float nv=sat(abs(dot(normal,viewDir)));
    float pigment=mask.x-.5;
    float grain=mask.y-.5;
    float incidence=dot(normal,lightDir)+pigment*.157+grain*.072;
    float tone=valueOf(colour);
    float lit=smoothstep(.01,.43,incidence);
    float upward=smoothstep(-.58,.49,normal.y);
    float distress=sat(.17+mask.w*1.1+.23*grain);
    vec3 undercoat=colour*(1.+.363*pigment+.21*grain);
    undercoat=mix(undercoat,vec3(tone),.093);
    undercoat*=1.-.122*distress;
    vec3 col=undercoat*diffuseRamp(incidence);
    // The reflected fill picks out the right side of a shadowed hood.
    col+=vec3(.027,.044,.085)*(.63+.67*upward)*(1.-.76*lit);
    col+=undercoat*vec3(.052,.092,.146)*upward*(1.-lit);
    float stroke=mask.z*(.38+.62*(1.-lit))*(.63+.37*upward);
    col*=1.-.67*stroke;
    // Broad highlights with narrower, patchy lobes on enamel and oiled metal.
    vec3 h=normalize(viewDir+lightDir+vec3(.001));
    float h2=sq(max(0.,dot(h,normal)));
    float shine=sq(sq(h2));
    float spot=smoothstep(.18,.73,shine+grain*.23);
    float sheen=(.034+.17*foil)*spot+foil*.15*sq(sq(shine));
    col+=porcelain*sheen*(.815+.38*pigment)*(1.-mask.z*.74);
    float crescent=sq(1.-nv);
    float grazing=smoothstep(.12,.91,crescent+.1*grain);
    float side=smoothstep(-.62,.76,across);
    vec3 rim=mix(berry,river,side);
    float crest=(.055+.20*upward)*crescent + (.135+.19*foil)*grazing;
    col+=rim*crest*(.83+.37*pigment);
    col+=porcelain*(.102+.22*foil)*mask.w*(.31+.69*lit);
    col+=vec3(.07,.13,.17)*max(.0,normal.y)*(.32+grazing);
    return col*fill;
}

// Keep the ink field independent of moving lights. Large differences mark
// the outside silhouette. Small ones separate adjacent pigments or folds.
float pigmentID(vec3 base,vec3 n,bool glow) {
    float hue=dot(base,vec3(.14,.122,.056))+.055*(base.r-base.g);
    return glow?.502:clamp(.104+hue+dot(n,vec3(.061,.047,.042)),.034,.441);
}
