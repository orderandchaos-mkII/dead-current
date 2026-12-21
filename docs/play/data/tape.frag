// Keep bloom and the camera emulsion away from HUD type. The same pass
// composites the archive's isolated, depth-tested figure when requested.
in vec2 coord;
out vec4 color;
uniform sampler2D scene, dust;
uniform vec4 settings;   // source dimensions, time, -1 clean / 0 Eco / 1–4 film / 5 Ultra
uniform vec4 printStyle; // line weight, lightbox, used fraction of colour buffer
uniform float blackout;
uniform vec3 wound; // initial hit, continuing loss, stable stain pattern
float paper(vec2 px) { return textureLod(dust,px/128.,0.).r-.5; }

void main(){
    vec2 texel=1./settings.xy;
    vec2 uv=coord*printStyle.zw;
    vec2 px=gl_FragCoord.xy;
    vec4 original=textureLod(scene,uv,0.);
    bool preview=printStyle.y>.5;
    if(preview&&original.a>.919)discard;
    bool camera=settings.w>=0.;
    bool ultra=settings.w>4.5;
    vec3 rgb=original.rgb;
    vec2 radial=coord*2.-1.;
    float edge=dot(radial,radial);
    float fibres=paper(px);
    float figure=1.-smoothstep(.506,.628,original.a);
    if(settings.w>.5){
        // Mild fringing on the outer lens, never through figures or small goggles.
        vec2 shift=texel*radial*min(.88,edge*.68)*(1.-.91*figure)*(ultra?.30:1.);
        rgb.r=textureLod(scene,uv+shift,0.).r;
        rgb.b=textureLod(scene,uv-shift,0.).b;
        vec3 soft=textureLod(scene,uv,2.25).rgb;
        vec3 halo=textureLod(scene,uv,4.7).rgb;
        rgb+=max(soft-.435,vec3(0.))*.193+max(halo-.365,vec3(0.))*.166;
        rgb=mix(rgb,soft,.042*(1.-figure));
    }
    // The existing RGBA8 alpha stores boundaries. One thin, broken contour on
    // the inside of a visible figure, lighter and shorter on a building edge.
    // Don't ink the floor, leaves, sky, rain or distant fog.
    bool bold=printStyle.x>1.5;
    if(printStyle.x>.5&&original.a<.916&&(figure>.0||settings.w!=0.)){
        float tooth=paper(floor(px*.41));
        float width=(bold?1.74:.976)+.29*tooth+.20*fibres;
        vec2 nib=texel*width*clamp(settings.y/610.,1.,2.27);
        vec4 stroke=vec4(textureLod(scene,uv+vec2(nib.x,0.),0.).a,
                         textureLod(scene,uv-vec2(nib.x,0.),0.).a,
                         textureLod(scene,uv+vec2(0.,nib.y),0.).a,
                         textureLod(scene,uv-vec2(0.,nib.y),0.).a);
        vec4 gap=abs(stroke-original.a);
        float discontinuity=max(max(gap.x,gap.y),max(gap.z,gap.w));
        float outer=smoothstep(.548,.693,max(max(stroke.x,stroke.y),max(stroke.z,stroke.w)));
        float interior=smoothstep(.037,.125,discontinuity);
        float broken=clamp(.805+.345*tooth+.193*fibres,.45,1.);
        float contour=figure*max(outer*(bold?.954:.858),interior*broken*(bold?.825:.605));
        float architecture=(1.-figure)*smoothstep(.047,.157,discontinuity)
                        *broken*(bold?.78:.642)*(1.-smoothstep(.795,.929,original.a));
        // The emissive plate has its own ID. Leave a luminous core on
        // thin waveforms while retaining the ink on the surrounding bezel.
        float phosphor=1.-smoothstep(.002,.021,abs(original.a-.502));
        float density=max(architecture,contour)*(1.-.892*phosphor);
        // A deep violet keyline, modulated by available light, without
        // a luminous border around anything that should be invisible at night.
        vec3 pigment=rgb*vec3(.121,.085,.165)+vec3(.014,.006,.018)*(1.-blackout);
        rgb=mix(rgb,pigment,density);
    }
    if(camera){
        float ink=dot(rgb,vec3(.26,.56,.18));
        rgb=max(vec3(0.),(rgb-.092)*1.076+.074);
        rgb+=mix(vec3(.046,.032,.066),vec3(.007,.009,.019),blackout)*(1.-smoothstep(0.,.361,ink));
        rgb*=1.-.052*edge;
        float moving=paper(px+floor(settings.z*12.)*vec2(43.,73.));
        vec2 screen=mat2(.818,.575,-.575,.818)*px;
        float dotInk=sin(screen.x*2.)*sin(screen.y*2.);
        rgb*=.987+.013*cos(px.y*3.14159265);
        rgb+=(ultra?.55:1.)*(fibres*.039+moving*.026+dotInk*.014)*(.60+min(.72,ink*2.))*
             (1.-.61*blackout)*(1.-.54*figure);
    }
    // Wet, irregular ink on the glass. HUD text is drawn afterwards.
    // Keep the sight picture clear and skip all texture work at full health.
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
