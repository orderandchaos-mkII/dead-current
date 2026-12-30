#pragma once
#include "render.hpp"
#include "wardrobe-palette.hpp"

namespace dc::wear {
// One pattern on both arm rigs. The view weapon sets the wrist and elbow
// radii to clear the action. The fitted character uses its own joint sizes.
inline void garmentSleeve(Renderer &out,const Sleeves &sleeves,V3 wrist,V3 elbow,float wristRadius,float elbowRadius,
                          float side,int detail=0,float swing=0,Bleed wound=Bleed::None) {
    const int cut=sleeves.cut;
    const auto &palette=palettes[cut?cut:sleeves.jacket];
    const V3 cloth=sleeves.cloth,binding=palette.contrast,tape=palette.trim;
    const V3 arm=elbow-wrist,axis=V3::unit(arm);
    const V3 across=V3::unit(V3::cross(axis,std::abs(axis.x)<.999f?V3{1,0,0}:V3{0,0,1}));
    const V3 depth=V3::cross(axis,across);
    constexpr Vec rim[]={{1,0},{.72f,.72f},{0,1},{-.72f,.72f},
                         {-1,0},{-.72f,-.72f},{0,-1},{.72f,-.72f}};
    constexpr int count=std::size(rim);
    struct Point { V3 p,rest; };
    V3 spoke[count];
    for(int i=0;i<count;++i)spoke[i]=across*rim[i].x+depth*rim[i].z;
    const float fitting=sleeves.armwear==Prosthesis && side>0?.366f:sleeves.armwear==WorkCuffs?.32f:0;
    auto point=[&](int i,float t,float fullness) {
        float radius=(wristRadius+(elbowRadius-wristRadius)*t)*fullness;
        if(detail && t>fitting && t<1) {
            // Accordion folds close on opposite sides as the wrist changes
            // direction. Leave the hard fittings and both joint rings fixed.
            const float u=(t-fitting)/(1-fitting);
            const float pull=side*rim[i].z*(.49f*axis.y+.51f*swing);
            radius*=1-u*(1-u)*(.089f+.074f*pull)*(i%2?1.47f:.29f);
        }
        // The view gun uses the height in rest space to distinguish cloth
        // from metal. Keep the weave on a relaxed 32 cm arm as it reaches.
        const float r=(.066f+.028f*t)*fullness;
        return Point{wrist+arm*t+spoke[i]*radius,{rim[i].x*r,-.2f-.32f*t,rim[i].z*r}};
    };
    auto face=[&](Point a,Point b,Point c,V3 n,V3 dye) {
        for(auto v:{a,b,c})out.data.push_back({v.p,dye,n,0,v.rest});
    };
    std::array<Point,count> last;
    for(int i=0;i<count;++i)last[i]=point(i,0,1);
    auto cap=[&](V3 normal,V3 color,bool flip) {
        for(int i=1;i<count-1;++i)
            face(last[0],last[flip?i+1:i],last[flip?i:i+1],normal,color);
    };
    cap(axis*-1,binding*.72f,true);

    // Distance along the arm, fullness relative to its taper and bias of
    // the seam. Each row starts at the preceding edge, including the two
    // peaks of a pointed cuff. No floating bands or overlapping shells.
    float start=0,prior=0;
    bool tagged=false;
    auto sew=[&](float end,float fullness,V3 color,float bias=0.f) {
        std::array<Point,count> next;
        const bool tag=detail && !tagged && end>=.26f && end-prior>.103f && start==fitting;
        for(int i=0;i<count;++i) {
            const float t=end+bias*std::abs(rim[i].x);
            next[i]=point(i,start+(1-start)*t,fullness);
        }
        for(int i=0;i<count;++i) {
            const int j=(i+1)%count;
            const V3 n=V3::unit(V3::cross(last[j].p-last[i].p,next[i].p-last[i].p));
            const V3 shade=color*(.92f+.17f*n.y-.095f*n.x);
            face(last[i],last[j],next[j],n,shade);
            face(next[j],next[i],last[i],n,shade);
            if(!detail || i<2 || i>5)continue;
            // Draw into the two triangles we just cut. Pigment and thread
            // interpolate in the same relaxed cloth coordinates as the dye.
            auto at=[&](float u,float v,float height=.00064f) {
                const auto &corner=u>v?last[j]:next[i];
                const float a=1-std::max(u,v),b=std::abs(u-v),c=std::min(u,v);
                return Point{last[i].p*a+corner.p*b+next[j].p*c+n*height,
                             last[i].rest*a+corner.rest*b+next[j].rest*c};
            };
            auto stitch=[&](float x,float y,float w,float h,Color dye,float z=.00074f,float lean=0) {
                const Point a=at(x,y,z),b=at(x+w,y,z),c=at(x+w+lean,y+h,z),d=at(x+lean,y+h,z);
                face(a,b,c,n,dye);
                face(c,d,a,n,dye);
            };
            const bool inside=i==(side<0?4:3);
            const Color shadow=shade*.43f+ink*.23f,lit=shade*.88f+white*.23f;
            if(inside && detail>=2) {
                // Folded selvage and intermittent top stitching. The wrist
                // end of the binding continues through short ribbed panels.
                stitch(.875f,0,.125f,1,shadow);
                if(detail>=3 && end-prior>.053f)
                    stitch(.91f,.15f,.044f,.49f,lit,.00112f);
            }
            if(tag && inside) {
                // A woven diagonal lightning mark with a contrasting tail.
                const Color trim=cut || sleeves.jacket?tape:Color{.95f,.29f,.182f};
                stitch(.075f,.075f,.727f,.852f,binding*.52f,.00107f);
                stitch(.142f,.166f,.111f,.658f,trim,.00155f,.131f);
                face(at(.424f,.17f,.00159f),at(.729f,.17f,.00159f),at(.469f,.636f,.00159f),n,white*.93f);
                face(at(.411f,.47f,.00159f),at(.698f,.47f,.00159f),at(.403f,.86f,.00159f),n,white*.93f);
                if(detail>=3)for(int k=0;k<4;++k)
                    stitch(.103f+k*.178f,.857f,.093f,.04f,gray,.00153f);
            } else if(end-prior>.099f && (detail>=2 || i==3 || i==4)) {
                const bool turn=(i%2)==(side<0);
                const float x=turn?.03f:.85f,sign=turn?1.f:-1.f;
                const float rise=.12f+.61f*std::abs(end-.37f)+.069f*(i-2);
                face(at(x,.035f),at(x+sign*.79f,rise),at(x+sign*.18f,.25f),n,shadow);
                if(detail>=2)face(at(x,.23f),at(x+sign*.51f,rise+.045f),at(x,.29f),n,lit);
                if(detail>=3 && i%2) {
                    face(at(.04f,.81f),at(.89f,.64f),at(.63f,.79f),n,shade*.68f);
                    face(at(.11f,.82f),at(.53f,.796f),at(.23f,.86f),n,lit);
                }
            }
            // Local arm wounds stain the adjacent cloth while the wound
            // is open. No timer, extra network field or screen overlay.
            if(tag && wound!=Bleed::None && i==(side<0?3:4)) {
                const bool heavy=wound==Bleed::Heavy;
                const Color wine=shade*.18f+Color{.32f,.009f,.037f};
                face(at(.11f,.87f,.0015f),at(.29f,.31f,.0015f),at(.72f,.62f,.0015f),n,wine);
                face(at(.23f,.34f,.0015f),at(.84f,.28f,.0015f),at(.59f,.69f,.0015f),n,wine*.78f);
                face(at(.07f,.27f,.0015f),at(.15f,.16f,.0015f),at(.18f,.32f,.0015f),n,wine);
                if(heavy) {
                    face(at(.08f,.32f,.0018f),at(.78f,.06f,.0018f),at(.88f,.76f,.0018f),n,wine*.68f);
                    face(at(.42f,.74f,.0018f),at(.57f,.26f,.0018f),at(.82f,.97f,.0018f),n,wine);
                }
            }
        }
        tagged|=tag;
        prior=end;
        last=next;
    };
    // Gather the selected garment above an optional wrist fitting.
    // The same tailored pattern continues from that edge to the elbow.
    if(sleeves.armwear==Prosthesis && side>0) {
        const V3 seal{.116f,.115f,.166f},brass{.82f,.439f,.172f},ivory{.85f,.793f,.674f};
        sew(.056f,1.01f,seal);
        sew(.102f,1.08f,brass);
        sew(.131f,.96f,seal);
        sew(.151f,1.09f,brass);
        sew(.273f,1.07f,ivory,.028f);
        sew(.311f,1.13f,brass,.028f);
        sew(.366f,1.01f,seal);
        start=.366f;
        prior=0;
    } else if(sleeves.armwear==WorkCuffs) {
        sew(.058f,1.02f,binding);
        sew(.156f,1.13f,{.179f,.13f,.154f},.031f);
        sew(.218f,1.09f,{.93f,.436f,.115f},.031f);
        sew(.32f,1.04f,cloth*.65f);
        start=.32f;
        prior=0;
    }
    if(!cut && !sleeves.jacket) {
        constexpr V3 trims[]={{.23f,.878f,.803f},{.9f,.397f,.217f},{.439f,.255f,.182f},
                             {1,.055f,.31f},{.9f,.84f,.68f}};
        const auto trim=trims[sleeves.issue];
        sew(.091f,1.01f,binding);
        sew(.116f,1.08f,trim);
        sew(.185f,1.03f,cloth*.67f);
        sew(.23f,1.12f,sleeves.issue==2?trim:binding);
        sew(.407f,1.08f,sleeves.issue==4?trim:cloth);
        sew(.467f,1.14f,sleeves.issue==3?trim:cloth*.83f,.037f);
        sew(.541f,1.03f,cloth*.69f,.043f);
        sew(.683f,1.1f,cloth);
    } else if(!cut) {
        switch(sleeves.jacket) {
        case Courier: // Gathered bomber cuff and double rib
            sew(.104f,1.01f,binding);
            sew(.123f,1.03f,tape);
            sew(.147f,1.03f,binding);
            sew(.167f,1.09f,tape);
            sew(.207f,1.18f,cloth*.72f);
            sew(.37f,1.2f,cloth,.029f);
            sew(.427f,1.08f,cloth*.68f,.057f);
            sew(.548f,1.18f,cloth);
            break;
        case Dock: // Padded flotation chambers
            sew(.081f,1.03f,binding);
            for(float t:{.091f,.333f,.575f}) {
                sew(t+.019f,1.04f,tape);
                sew(t+.156f,1.19f,cloth);
                sew(t+.232f,1.01f,cloth*.63f);
            }
            break;
        case Dispatch: // Slanted service cuff
            sew(.076f,1.01f,cloth);
            sew(.119f,1.09f,tape,.112f);
            sew(.168f,1.02f,binding,.112f);
            sew(.364f,1.05f,cloth,.065f);
            sew(.39f,1.08f,cloth*.66f,.065f);
            break;
        case Signal: // Bound oversleeve
            sew(.108f,1.04f,binding);
            sew(.175f,1.14f,cloth,.091f);
            sew(.349f,1.12f,cloth);
            sew(.383f,1.14f,tape);
            sew(.428f,1.11f,binding);
            sew(.459f,1.14f,tape);
            sew(.522f,1.02f,cloth*.71f);
            break;
        case Furnace: // Stiff leather with twin lapped seams
            sew(.055f,1.04f,tape);
            sew(.137f,1.08f,binding);
            sew(.21f,1.11f,cloth);
            sew(.226f,1.13f,binding);
            sew(.421f,1.12f,cloth);
            sew(.438f,1.13f,binding);
            sew(.579f,1.03f,cloth*.87f);
            break;
        case Wraith: // Tapered gauntlet, inset signal stripe
            sew(.063f,1.02f,binding);
            sew(.097f,1.09f,tape,.057f);
            sew(.124f,1.08f,binding,.057f);
            sew(.284f,1.03f,cloth,.152f);
            sew(.337f,1.08f,cloth*.76f,.156f);
            break;
        }
    } else switch(cut) {
    case Courier: // Split duster. Turned-back cuff with a bound lip.
        sew(.107f,1.01f,binding);
        sew(.137f,1.12f,tape);
        sew(.26f,1.09f,cloth*.82f,.059f);
        sew(.286f,1.16f,cloth*1.12f,.059f);
        sew(.312f,.99f,binding,.059f);
        sew(.473f,1.14f,cloth,-.052f);
        sew(.536f,1.03f,cloth*.69f,-.056f);
        break;
    case Dock: // Storm slicker. Gathered seal and twin reflective strips.
        sew(.102f,1,binding);
        sew(.137f,1.15f,cloth*.72f);
        sew(.194f,1.05f,cloth);
        sew(.257f,1.14f,cloth*.79f,-.019f);
        sew(.328f,1.17f,tape,-.019f);
        sew(.369f,1.2f,cloth,-.019f);
        sew(.394f,1.21f,tape,-.019f);
        sew(.486f,1.19f,cloth,.035f);
        sew(.54f,1.05f,cloth*.66f,.044f);
        sew(.656f,1.14f,cloth);
        break;
    case Dispatch: // Watch overcoat. Deep uniform cuff with red piping.
        sew(.054f,1.06f,cloth);
        sew(.226f,1.08f,binding,.109f);
        sew(.263f,1.1f,tape,.109f);
        sew(.298f,.99f,binding*.74f,.109f);
        sew(.56f,1.07f,cloth);
        break;
    case Signal: // Relay mantle. Parallel chevrons on a short sleeve flap.
        sew(.078f,1.03f,binding);
        sew(.167f,1.12f,cloth,.103f);
        sew(.193f,1.12f,tape,.103f);
        sew(.248f,1.12f,binding,.103f);
        sew(.275f,1.14f,tape,.103f);
        sew(.304f,1.02f,binding*.68f,.103f);
        sew(.552f,1.13f,cloth,-.052f);
        sew(.619f,1.04f,cloth*.74f,-.052f);
        break;
    case Furnace: // Heat shroud. Flared leather gauntlet and a doubled welt.
        sew(.086f,1.09f,binding);
        sew(.113f,1.12f,cloth);
        sew(.142f,1.04f,binding*.63f);
        sew(.355f,1.17f,binding,-.061f);
        sew(.394f,1.22f,tape,-.061f);
        sew(.462f,1.23f,binding,-.061f);
        sew(.49f,1.01f,binding*.63f,-.061f);
        sew(.615f,1.15f,cloth);
        break;
    case Wraith: // Razor tails. Long split point over a fitted undersleeve.
        sew(.057f,1.02f,binding);
        sew(.156f,.988f,binding*.81f,.264f);
        sew(.185f,1.065f,tape,.264f);
        sew(.239f,1.07f,cloth*.77f,.264f);
        sew(.621f,1.02f,cloth);
        break;
    }
    sew(1,1,cloth);
    cap(axis,cloth*.67f,false);
}
} // namespace dc::wear
