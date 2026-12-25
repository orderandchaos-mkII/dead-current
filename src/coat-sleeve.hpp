#pragma once
#include "render.hpp"
#include "wardrobe-palette.hpp"

namespace dc::wear {
// One pattern on both arm rigs. The view weapon sets the wrist and elbow
// radii to clear the action. The fitted character uses its own joint sizes.
inline void garmentSleeve(Renderer &out,const Sleeves &sleeves,V3 wrist,V3 elbow,float wristRadius,float elbowRadius,float side) {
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
    auto point=[&](int i,float t,float fullness) {
        const float radius=(wristRadius+(elbowRadius-wristRadius)*t)*fullness;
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
    float start=0;
    auto sew=[&](float end,float fullness,V3 color,float bias=0.f) {
        std::array<Point,count> next;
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
        }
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
    } else if(sleeves.armwear==WorkCuffs) {
        sew(.058f,1.02f,binding);
        sew(.156f,1.13f,{.179f,.13f,.154f},.031f);
        sew(.218f,1.09f,{.93f,.436f,.115f},.031f);
        sew(.32f,1.04f,cloth*.65f);
        start=.32f;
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
