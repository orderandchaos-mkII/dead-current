// Highcross print room. Read the same repeatable inks on the concrete
// columns, service walls and upper dwellings. Units are world metres.
#define HIGHCROSS 1
#ifdef GL_ES
// The print functions precede the uniforms from scene.frag.
precision highp sampler2DArray;
#endif
float hcRandom(vec2 p) {
    vec3 a = fract(p.xyx*vec3(.1031,.11369,.13787));
    a += dot(a,a.yzx+19.19);
    return fract((a.x+a.y)*a.z);
}
float hcStroke(float edge,float halfWidth,float pixel) {
    return 1.-smoothstep(halfWidth-pixel,halfWidth+pixel,abs(edge));
}
vec3 hcUpper(int kind, vec3 p, vec3 n, vec3 ray, vec3 paint, float daylight,
             float blackout, sampler2DArray ink) {
    if(kind==127)return paint*(1.25-.42*blackout);
    float u=dot(p.xz,vec2(n.z,-n.x));
    float datum=floor(dot(p.xz,n.xz)*2.);
    vec2 metres=abs(n.y)>.52?p.xz:vec2(u,p.y);
    vec3 sheet=texture(ink,vec3(metres*vec2(.18,.14),kind==124?70.:68.)).rgb;
    vec3 body=paint*(sheet.r*1.44-.4*sheet.g)*daylight;
    if(abs(n.y)>.52)return body*(n.y>0.?1.:.49);
    // A slim, unfenestrated shaft separates long runs of ribbon windows.
    // Pattern and stain both turn the corner without a screen-space seam.
    vec2 derivative=max(fwidth(metres),vec2(.001));
    float rib=hcStroke(fract(u*.51)-.5,.07,min(.145,derivative.x*.43));
    if(kind==123 || kind==124) {
        float wet=hcRandom(vec2(floor(u*1.4),datum));
        body*=1.-.22*rib-.19*wet;
        if(kind==124)body+=vec3(.023,.033,.047)*sheet.b;
        return body;
    }
    float height=kind==122?3.78:kind==125?4.33:3.18;
    float width=kind==121?3.04:kind==126?1.91:kind==120?4.32:2.64;
    float tier=p.y/height;
    float bay=u/width;
    vec2 cell=floor(vec2(bay,tier));
    float floorKey=hcRandom(vec2(datum,cell.y));
    float key=hcRandom(cell+vec2(datum,17.));
    float room=hcRandom(cell.yx+vec2(30.,datum));
    float y=fract(tier);
    float x=fract(bay);
    float px=clamp(derivative.x/width*.58,.001,.12);
    float py=clamp(derivative.y/height*.58,.001,.13);
    float sill=kind==122?.21:kind==125?.553:kind==126?.12:.32;
    float top=kind==121?.81:kind==126?.82:.871;
    float strip=smoothstep(sill-py,sill+py,y)*(1.-smoothstep(top-py,top+py,y));
    float jamb=kind==121?.194:kind==125?.106:kind==122?.077:.028;
    float recess=strip*hcStroke(x-.5,.5-jamb,px);
    float beam=hcStroke(y-top-.022,.032,py);
    float drip=hcStroke(y-sill+.024,.017,py);
    float frame=hcStroke(x-.5,.014,px);
    if(kind==120 || kind==122)
        frame=max(frame,hcStroke(abs(x-.5)-.244,.009,px));
    vec3 pane=vec3(.087,.133,.177)*(.54+.8*room);
    pane+=vec3(.095,.135,.157)*smoothstep(-.11,.31,ray.y)*(.44+.61*floorKey);
    pane*=daylight;
    // A few rooms have a lamp on. The irregular blind height and the
    // dark silhouette of the partition belong to that flat alone.
    float occupied=kind==126?.58:kind==125?.021:kind==122?.057:.087;
    float lit=1.-step(occupied,key);
    vec3 light=room<.36?vec3(.44,.84,.76):room<.78?vec3(1.,.615,.296):vec3(.55,.68,.91);
    float shade=mix(.44,.95,smoothstep(.18+room*.5,.25+room*.5,y));
    float blinds=hcStroke(fract(y*11.)-.5,.12,.12)*(1.-smoothstep(.025,.061,py));
    light*=shade*(1.-.3*blinds)*(.53+.78*floorKey)*(1.-.68*blackout);
    light*=1.-.56*hcStroke(x-.21-.61*room,.066,px);
    pane=mix(pane,light,lit);
    pane*=1.-.81*frame;
    pane*=1.-.52*smoothstep(top-.113,top,y);
    body*=.91+.13*floorKey-.4*drip-.22*beam;
    body+=vec3(.046,.056,.062)*daylight*hcStroke(y-sill+.053,.013,py);
    return mix(body,pane,recess);
}
