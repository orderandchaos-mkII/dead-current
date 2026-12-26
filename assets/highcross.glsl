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
// Municipal stencils cross the arris of a casting in a single continuous
// print. The mask changes albedo before lighting, grain and rain. Use the
// width of a screen pixel to soften the little rules as they recede.
vec3 hcStencil(vec3 p,vec3 form,vec3 paint,sampler2DArray ink) {
    vec2 st=vec2(form.x,255.-form.y)/255.;
    float id=floor(form.z+.5);
    float cell=mod(id,6.);
    vec2 grid=vec2(mod(cell,2.),floor(cell*.5));
    vec3 mask=texture(ink,vec3((grid+st*.99+.005)/vec2(2.,3.),WORKS_FIRST-1.)).rgb;
    float coverage=id<6.?mask.r:id<12.?mask.g:mask.b;
    float px=max(.002,fwidth(st.y));
    float field=smoothstep(.026-px,.026+px,st.y)*(1.-smoothstep(.916-px,.916+px,st.y));
    float rule=hcStroke(st.y-.957,.011,px);
    // The pigment lifts off in streaks under the parapet. Use the sum of
    // world axes so the weathering turns the corner with the paint.
    vec2 metres=vec2(p.x+p.z,p.y);
    vec3 stain=texture(ink,vec3(metres*vec2(.385,.105),68.)).rgb;
    // Use the extra cells below the arrows for broken patches, with
    // the casting's own streaks and seams deciding which patches lift.
    vec2 plate=st;
    if(mod(id,2.)>0.)plate.x=1.-plate.x;
    float chip=texture(ink,vec3(.029+.942*plate.x,.689+.287*plate.y,WORKS_FIRST-1.)).b;
    float edge=max(1.-smoothstep(.025,.21,st.y),smoothstep(.74,.946,st.y));
    float stress=chip+.56*stain.g+.41*(.69-stain.r)+edge*(.093+.076*st.x);
    float wear=smoothstep(.645,.774,stress);
    vec3 stock=vec3(.43,.458,.474);
    vec3 chalk=vec3(.939,.948,.918);
    vec3 carbon=vec3(.056,.068,.082);
    // Public stairs carry white type on a dark wrap. The works prints
    // directly on bare concrete, with a band of colour behind the letter.
    vec3 enamel=paint*1.067;
    vec3 print=paint.r>.5 && paint.g<.115?chalk:carbon;
    float opacity=clamp(field+rule,0.,1.);
    vec3 body=mix(stock,enamel,.93*opacity);
    if(id>=6.){
        // Bare concrete and worn stripes face the lorry inside the bay.
        // The band returns across the corner at the head and foot only.
        float post=smoothstep(.255-px,.255+px,st.x);
        float core=hcStroke(st.y-.471,.373,px);
        float reveal=(1.-post)*core;
        body=mix(body,stock*.758,reveal);
        print=mix(print,chalk,reveal);
    }
    body=mix(body,print,smoothstep(.175,.816,coverage));
    // A little oxidised primer shows in the transition to bare stone.
    vec3 chalking=mix(body,vec3(.48,.386,.299),.53*smoothstep(.59,.717,stress));
    vec3 exposed=stock*(.65+.41*stain.r-.45*stain.g);
    return mix(chalking,exposed,.045+.955*wear);
}
vec3 hcUpper(int kind, vec3 p, vec3 n, vec3 ray, vec3 paint, float daylight,
             float blackout, sampler2DArray ink) {
    if(kind==127)return paint*(1.25-.42*blackout);
    float u=dot(p.xz,vec2(n.z,-n.x));
    // Half-metre walls are common in this survey. Keep the hash boundary
    // off the wall plane so subpixel movement cannot switch whole windows.
    float datum=floor(dot(p.xz,n.xz)*2.+.037);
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
        else {
            // 3.18 m concrete lifts. Paired form ties, a dark joint and
            // a leached edge under each ledge. Let small marks merge at range.
            vec2 span=vec2(3.92,3.18);
            vec2 edge=abs(fract((metres+vec2(0.,-.61))/span+.5)-.5)*span;
            vec2 px=min(vec2(.11),.57*derivative);
            float joint=max(hcStroke(edge.x,.021,px.x),hcStroke(edge.y,.032,px.y));
            float scale=max(derivative.x,derivative.y);
            float hole=hcStroke(length(edge-vec2(.266,.289)),.052,.006+min(.092,scale*.6));
            float leak=(1.-smoothstep(.086,.884,edge.y))*(.32+sheet.g)*wet;
            body*=1.-.318*joint*(1.-smoothstep(.074,.375,scale))
                   -.394*hole*(1.-smoothstep(.033,.137,scale))-.186*leak;
        }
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
