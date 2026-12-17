#pragma once
#include "choir-pose.hpp"
#include "tissue.hpp"

namespace dc::choral {
using namespace tissue;
using C=Choir;
// A continuous shell from round crown to pointed chin. Work in the face's
// own coordinates so the ink, the pupils and the split follow the curvature
// during a turn. X is a fraction of the width at that particular height.
struct Mask {
    Sculpt &s;
    V3 centre, right, top, normal;
    float size;
    bool close;
    struct Row {float y,width,depth,shift;};
    static constexpr Row rows[]{
        {-1.12f,.035f,.061f,.52f},{-.91f,.206f,.344f,.419f},{-.68f,.374f,.519f,.337f},
        {-.425f,.611f,.703f,.205f},{-.174f,.814f,.814f,.132f},{.085f,.982f,.952f,.053f},
        {.291f,1.f,1.f,0.f},{.505f,.914f,.944f,-.046f},{.703f,.743f,.753f,-.078f},
        {.859f,.522f,.548f,-.079f},{.956f,.267f,.302f,-.063f},{1.f,.01f,.018f,-.046f}
    };
    V3 point(Row row,float x,float z) const {
        return centre+(right*(row.width*x)+top*(row.y*1.88f)+normal*(row.depth*z+row.shift))*size;
    }
    V3 skin(float x,float y,float lift) const {
        int i=1;
        while(i<11 && rows[i].y<y)++i;
        auto a=rows[i-1],b=rows[i];
        float v=clamp((y-a.y)/(b.y-a.y),0.f,1.f);
        float z=std::sqrt(std::max(0.f,1-x*x));
        return point(a,x,z)*(1-v)+point(b,x,z)*v+normal*((lift+(close?.005f:.022f))*size);
    }
    void streak(float x,float y,float end,float bottom,float width,Color ink=voidInk,float offset=.026f) {
        V3 a=skin(x,y,offset),b=skin(end,bottom,offset);
        V3 w=Sculpt::unit(Sculpt::cross(b-a,normal))*(size*width);
        s.face(a-w,a+w,b,normal,ink);
    }
    void shell(bool lead) {
        // The six outer masks are smaller than the central face. Keep
        // their brow and jaw profiles, reducing the sweep first.
        const int steps=close?(lead?16:12):8;
        constexpr int distant[]{0,2,4,6,8,9,11};
        const int rings=close?12:7;
        Vertex old[12];
        for(int i=0;i<=steps;i++) {
            float a=(i%steps)*2*pi/steps,x=std::sin(a),z=std::cos(a);
            Vertex last{};
            for(int row=0;row<rings;row++) {
                int j=close?row:distant[row];
                const auto lower=rows[std::max(0,j-1)],upper=rows[std::min(11,j+1)];
                const float dy=(upper.y-lower.y)*1.88f;
                const float radial=(upper.width-lower.width)*x*x+
                                  (upper.depth-lower.depth)*z*z+(upper.shift-lower.shift)*z;
                const V3 n=Sculpt::unit(right*x+normal*z-top*(radial/dy));
                float edge=.93f+.075f*z-.11f*std::abs(x);
                if(z<-.28f)edge*=.72f;
                const Color glaze=Color{.927f,.843f,.793f}*edge;
                Vertex next{point(rows[j],x,z),glaze,n,13};
                if(i && row)s.r.data.insert(s.r.data.end(),{old[row-1],last,next,next,old[row],old[row-1]});
                if(row)old[row-1]=last;
                last=next;
            }
            old[rings-1]=last;
        }
    }
    void details(int k,float t,float gaze,float still,float opened,float voice,float slack) {
        shell(k==0);
        const float eyelid=eyeOpen(t+.033f*k,k+3,7,3.81f);
        const float awake=(1-.53f*still)*(1-slack);
        const float openness=clamp(opened,0.f,1.f);
        const float stillness=1-openness;
        for(float sign:{-1.f,1.f}) {
            const float x=sign*.485f,y=.229f+.022f*sign;
            float eye=.09f+.89f*eyelid*awake+.19f*voice;
            V3 orbit=skin(x,y,.012f),across=(right-normal*(.56f*sign))*size;
            disk(s,orbit,across*.151f,top*(size*(.06f+.128f*eye)),normal,voidInk,close?8:6);
            if(close) {
                streak(x-sign*.052f,y-.033f,x+sign*.054f,y-.399f-.034f*k,.032f);
                streak(x+sign*.067f,y-.05f,x+sign*.101f,y-.258f,.024f);
                streak(x+sign*.13f,y-.108f,x+sign*.214f,y-.336f,.012f,oil);
                streak(x-sign*.071f,y+.04f,x-sign*.071f,y+.198f,.017f);
                streak(x+sign*.047f,y+.025f,x+sign*.116f,y+.145f,.025f);
                // Small, irregular dry brush marks along the turned edge.
                for(int j:{0,1,3,6,8}) {
                    float f=std::sin(72.25f*j+79.f*k+sign);
                    float px=sign*(.768f+.195f*std::abs(f)), py=.913f-.173f*j;
                    streak(px,py,px*.97f,py-.10f-.142f*std::abs(f),j%3?.011f:.025f,
                           j%2?oil:Color{.275f,.178f,.244f});
                }
            }
            if(slack<.94f && eye>.125f) {
                V3 iris=orbit+normal*(size*.031f)+across*(.04f*gaze)-top*(.033f*size*still);
                disk(s,iris,across*.081f,top*(size*.093f*eye),normal,
                     Color{.226f,1.28f,.676f}*(.68f+.44f*awake),close?8:6,1);
                if(close && eye>.61f)
                    disk(s,iris+(normal*.012f+top*.034f-right*.017f)*size,
                         right*(.026f*size),top*(.025f*size),normal,white,5,1);
            }
        }
        if(close) {
            float sx=k%2?-.071f:.103f;
            streak(sx,.871f,-.081f,.608f,.017f,oil);
            streak(-.081f,.612f,.06f,.549f,.016f,oil);
            streak(.062f,.554f,-.206f,.319f,.012f);
            streak(-.023f,.522f,-.231f,.566f,.019f,oil);
            streak(-.17f,-.553f,-.239f,-.906f,.02f,oil);
            streak(.234f,-.734f,.155f,-.975f,.014f,oil);
            for(int j=0;j<13;j++) {
                float x=.655f*std::sin(43.19f*j+k),y=.281f+.492f*std::cos(48.2f*j+k);
                streak(x,y,x-.026f,y-.021f-(j%5)*.008f,.008f+.006f*(j%3),oil);
            }
        }
        // Fit the gap against the shell in strips. A flat disc would come
        // loose at the sides when the long pointed chin turns in profile.
        const int bands=close?10:6;
        const float amplitude=.019f+.308f*openness;
        const float centreY=-.309f-.021f*openness;
        V3 prevL{},prevM{},prevR{},insideL{},insideR{};
        bool glow=false;
        for(int j=0;j<=bands;j++) {
            float a=j*pi/bands;
            float u=std::cos(a),v=std::sin(a);
            float y=centreY+u*amplitude;
            float w=(.231f+.112f*openness)*v*(1-.15f*u);
            float arc=.021f*stillness*(v*v);
            V3 l=skin(-w,y+arc,.023f),r=skin(w,y+arc,.023f);
            V3 mid=skin(0,y+arc,.024f);
            // Each end of the opening closes at one point. Two full
            // strips there would pinch into overlapping slivers.
            if(j==1) {
                s.face(prevM,mid,l,normal,voidInk);
                s.face(prevM,r,mid,normal,voidInk);
            } else if(j==bands) {
                s.face(prevL,prevM,mid,normal,voidInk);
                s.face(prevM,prevR,mid,normal,voidInk);
            } else if(j) {
                s.strip(prevL,prevM,mid,l,normal,voidInk);
                s.strip(prevM,prevR,r,mid,normal,voidInk);
            }
            if(openness>.22f && u<.11f) {
                float root=.70f*v*(1-smooth((u+.58f)*1.59f));
                V3 left=skin(-w*root,y+.006f,.042f),right=skin(w*root,y+.006f,.042f);
                if(glow && j<bands) {
                    s.strip(insideL,insideR,right,left,normal,
                        Color{1.24f,.039f,.356f}*((.58f+.36f*voice)*openness),1);
                    if(close && u<-.45f && u>-.86f)for(int count=-3;count<=3;count++) {
                        float x=w*root*count*.23f;
                        auto tip=skin(x+.018f,y+.056f+.078f*std::abs(std::sin(t*16+count*7.76f)),.052f);
                        s.face(skin(x-.042f,y,.052f),skin(x+.036f,y,.052f),tip,normal,
                               Color{.86f,.032f,.281f}*openness,1);
                    }
                }
                glow=true;
                insideL=left;
                insideR=right;
            }
            prevM=mid;
            prevL=l;
            prevR=r;
        }
    }
};
} // namespace dc::choral
