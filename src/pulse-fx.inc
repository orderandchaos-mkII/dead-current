// Thin tapered sheets in the existing depth-tested passes. Their profiles
// are shaded across the width, so the white core can be subpixel at range.
namespace {
struct Sparks {
    vector<Vertex> &out;
    V3 right,vertical;
    void quad(V3 p,V3 x,V3 y,Color dye,float material=7,float alpha=1,V3 phase={}) {
        for(Vec uv:{Vec{-1,-1},{1,-1},{1,1},{1,1},{-1,1},{-1,-1}})
            out.push_back({p+x*uv.x+y*uv.z,dye,{uv.x,uv.z,alpha},material,phase});
    }
    void glow(V3 p,float r,Color dye) {quad(p,right*r,vertical*r,dye);}
    void ray(V3 a,V3 b,float w,float end,Color dye,float heat=0,V3 fuel={}) {
        const V3 d=b-a;
        const V3 axis=right*dot(vertical,d)-vertical*dot(right,d);
        const V3 side=unit(axis,right);
        auto point=[&](V3 p,float width,float x,float y) {
            out.push_back({p+side*(x*width),dye,{x,y,heat},101,fuel});
        };
        point(a,w,-1,0);point(a,w,1,0);point(b,end,1,1);
        point(a,w,-1,0);point(b,end,1,1);point(b,end,-1,1);
    }
    void puff(V3 p,float size,Color dye,float alpha,float spin,float age,float seed) {
        const V3 x=right*std::cos(spin)+vertical*std::sin(spin);
        const V3 y=vertical*std::cos(spin)-right*std::sin(spin);
        quad(p,x*size,y*(size*.78f),dye,102,alpha,{seed,age,0});
    }
};
} // namespace

void Gunfire::glow(Renderer &r,V3 eye,V3 right,V3 vertical,int quality) const {
    Sparks pen{r.data,right,vertical};
    for(int i=0;i<count;++i) {
        const auto &h=flashes[i];
        if(h.blocked)continue;
        const auto gun=h.style.frame;
        const auto print=h.style.print();
        // Sight protection is a camera effect. Nearby walls receive the
        // same flash regardless of the shooter's zoom.
        const float heat=h.light*(1-.49f*h.aim);
        const float u=h.age/.078f;
        if(u>=2.3f)continue;
        const auto up=unit(cross(h.side,h.axis),vertical);
        const V3 side=unit(cross(h.axis,up),right);
        const float intensity=h.style.flash();
        const float scale=h.scale*std::sqrt(intensity)*(1-.26f*h.aim);
        const float radius=scale*print.width*(h.local?1.43f:1.15f);
        const float len=print.length*(h.local?1.f:h.scale)*std::sqrt(intensity)*(1-.5f*h.aim);
        const Color dye=print.dye;
        Dice rnd{h.seed};
        // The bore exhaust and the gas ports have different lifetimes.
        // Motion along the axis makes a flash read from either camera.
        if(heat>.001f) {
            const float reach=len*(.93f+.24f*rnd())*(1+.56f*u);
            const V3 mouth=h.at+h.axis*.009f;
            const float swell=radius*(.88f+.36f*u)*(isShotgun(gun)?.93f:1.f);
            const V3 end=mouth+h.axis*reach;
            const float tip=gun==Keel?.14f:gun==Vesper?.39f:.25f;
            pen.glow(mouth+h.axis*(reach*.13f),swell*2.12f,dye*(heat*.76f));
            pen.glow(mouth,swell*.65f,(dye+white)*heat);
            const V3 turbulence{1+float(h.seed%79),u,0};
            pen.ray(mouth,end,swell*.55f,swell*.019f,dye*(1.4f*heat),1,turbulence);
            if(gun==Keel && !(h.style.timbre&4)) {
                // Split induction ring. The arc rides forward along the
                // bore and opens radially before the two halves quench.
                const V3 pole=mouth+h.axis*(reach*(.13f+.21f*u));
                const float r=swell*(1.09f+.57f*u);
                const int sections=quality?12:6;
                for(float sign:{-1.f,1.f}) {
                    V3 last{};
                    for(int k=0;k<=sections;++k) {
                        const float t=float(k)/sections;
                        const float a=(t-.5f)*2.57f+u*.74f+.38f;
                        V3 tip=pole+(side*std::cos(a)+up*std::sin(a))*(sign*r);
                        if(k)pen.ray(last,tip,scale*.021f,scale*.012f,
                                     (dye+blue*.35f)*(heat*std::sin(pi*(t-.5f/sections))),.74f);
                        last=tip;
                    }
                }
                pen.glow(end,r*.75f,dye*heat);
            }
            // Vesper's two long prongs, the Keel's narrow axial discharge
            // and the broad fan of the shotguns read even in greyscale.
            const float roll=(gun==Keel?.41f:gun==Vesper?.67f:rnd()*pi)+rnd.signedUnit()*.14f;
            for(int j=0;j<print.vents;++j) {
                const float pitch=gun==Vesper?pi-.82f:2*pi/print.vents;
                const float a=roll+j*pitch+rnd.signedUnit()*.083f;
                const V3 dir=side*std::cos(a)+up*std::sin(a);
                const float spread=swell*(.77f+rnd()*.57f)*(gun==Vesper?1.38f:gun==Keel?1.54f:1.f);
                const V3 root=mouth+h.axis*(reach*.061f);
                const V3 outer=root+dir*spread+h.axis*(reach*(tip+.183f*rnd()));
                const float wide=swell*(gun==Keel?.13f:gun==Vesper?.34f:.35f);
                pen.ray(root,outer,wide,.003f*scale,dye*(1.28f*heat),.83f,turbulence);
                pen.ray(root+dir*(.15f*spread),outer+h.axis*(.16f*reach),wide*.56f,.001f,
                        (dye*.7f+white*.51f)*heat,.42f);
                if(quality && gun!=Keel) {
                    V3 tooth=outer+dir*(spread*.39f)+h.axis*(.15f*reach);
                    pen.ray(outer-dir*(spread*.21f),tooth,wide*.23f,.0008f,dye*heat);
                }
            }
            // A short flare across the lens, most visible looking into a
            // distant barrel. Above the sights, leave the aim point clear.
            const float face=clamp(dot(h.axis,unit(eye-mouth)),0.f,1.f);
            const float width=gun==Keel?4.04f:gun==Vesper?2.68f:1.79f;
            pen.quad(mouth,right*(swell*width),vertical*(swell*.115f),
                     (dye+white*.14f)*(heat*(.48f+face)));
        }
        if(h.style.timbre&4)continue;
        const int flecks=(isShotgun(gun)?10:4)+(quality?4:0);
        rnd={h.seed^0x37b90571u};
        for(int j=0;j<flecks;++j) {
            const float a=rnd()*2*pi;
            const V3 kick=side*std::cos(a)+up*std::sin(a);
            const float phase=h.age/(.081f+.093f*rnd());
            const float reach=radius*(.41f+1.63f*rnd());
            const V3 drift=kick*reach+h.axis*(len*(.51f+1.51f*rnd()));
            if(phase>=1)continue;
            auto at=[&](float t){return h.at+drift*t-V3{0,.093f*t*t*scale,0};};
            const Color dust=isShotgun(gun)?gold:dye;
            pen.ray(at(.24f+phase),at(.39f+.92f*phase),.007f*scale,.001f*scale,
                    (dust+white*.37f)*((1-smooth(phase))*(1-h.aim*.72f)),.2f);
        }
    }
}
