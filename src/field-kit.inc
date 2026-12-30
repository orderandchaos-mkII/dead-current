// Part of Figure. The belt, body armour, webbing and pack use the same
// tilted frame as the garment. All measurements are in metres.
struct Trunk {
    V3 belt,neck,x,y,z;
    float height,swing,lift;
    Trunk(const HumanPose &pose,V3 at):belt(at),neck(pose.neck),
        x(unit(cross(pose.up,pose.front))),y(pose.up),z(pose.front),
        swing(pose.swing),lift(pose.lift) {
        const V3 d=neck-belt;
        height=std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
    }
    V3 at(float side,float level,float depth) const {
        return belt+x*side+y*(level*height)+z*depth;
    }
};
// A short folded tape through a brass keeper. The top edge rides its
// mounting seam. The low end swings a little behind the step and flips
// outwards when the wearer rises, including during a reverse stride.
void pullTab(const Trunk &t,V3 anchor,Color colour,bool reverse=false) {
    const V3 x=reverse?t.x*-1:t.x,f=reverse?t.z*-1:t.z;
    const V3 a=anchor+f*.004f;
    const V3 b=a+unit(t.y*-1+x*(.123f-.16f*t.swing)+f*.133f)*.034f;
    const V3 c=b+unit(t.y*-1+x*(.24f-.52f*t.swing+.14f*t.lift)+f*(.1f+.3f*std::abs(t.lift)))*.048f;
    const V3 w=x*.013f;
    panel(b-w,b+w,a+w,a-w,colour*.65f);
    panel(c-w,c+w,b+w,b-w,colour);
    patch(a+f*.001f,x*.018f,t.y*.01f,brass);
    patch(a+f*.002f,x*.012f,t.y*.005f,rubber);
    if(finish>=2) {
        patch(between(c,b,.23f)+f*.001f,w,(b-c)*.07f,enamel);
        patch(between(c,b,.43f)+f*.001f,w,(b-c)*.031f,tar);
    }
    if(finish>=3)for(float s:{-1.f,1.f}) {
        const V3 u=w*(s*.8f)+f*.0015f;
        patch(between(a,b,.47f)+u,x*.0013f,(a-b)*.24f,enamel*.71f);
    }
}
void garment(const Trunk &t,const wear::Outfit &look,Color cloth,bool near,bool detail) {
    const V3 x=t.x,y=t.y,f=t.z;
    const int jacket=look.line(wear::Jacket),coat=look.line(wear::Coat);
    const bool shortCut=look.outerPart()==wear::Jacket;
    const auto &p=wear::palettes[jacket?jacket:coat];
    const auto trim=jacket || coat?p.trim:look.torso()==3?tape:canvas;
    const auto cuff=jacket?p.contrast:cloth*.62f;
    const float w=jacket==wear::Dock?.215f:jacket==wear::Wraith?.185f:.202f;
    const float h=t.height;
    // One continuous closed garment, with a shaped waist and shoulder.
    // The issued poncho has its own lower folds.
    if(near) {
        mould(t.belt,x,y,cloth,{{-.057f,.19f,.144f},{.004f,w,.159f},
              {.056f,w+.008f,.164f,.003f,0,-.009f,1.08f},{h*.41f,w-.008f,.158f},
              {h*.78f,.223f,.175f},{h-.027f,.237f,.163f},{h+.027f,.154f,.118f}},3,rim);
    } else wrap(t.belt-y*.06f,t.neck+y*.012f,w,.219f,.79f,cloth,detail,3);
    if(!detail)return;
    if(shortCut) {
        const float band=jacket==wear::Furnace?.067f:.043f;
        wrap(t.belt-y*.038f,t.belt+y*band,w+.009f,w+.007f,.824f,cuff,near,3);
        if(jacket==wear::Signal || jacket==wear::Wraith)
            wrap(t.neck-y*.046f,t.neck+y*.025f,.17f,.137f,.93f,cloth,near,3);
        if(near)for(float s:{-1.f,1.f}) {
            const V3 pocket=t.at(.092f*s,.43f,.148f);
            const auto u=y+x*(s*(jacket==wear::Dispatch?.02f:.21f));
            block(pocket,x*.051f,u*.062f,(f+x*(s*.32f))*.012f,cloth*.81f);
            patch(pocket+u*.048f+f*.016f,(x-f*(s*.31f))*.049f,u*.007f,trim);
        }
    } else {
        for(float s:{-1.f,1.f}) {
            const V3 a=t.at(s*.16f,.965f,.116f),b=t.at(s*.059f,.65f,.176f);
            const V3 c=t.at(s*.031f,1,.16f);
            tri(a,b,c,f,coat==wear::Dispatch?trim:cloth*(s<0?1.22f:.85f));
            if(near)wrap(a+f*.008f,b+f*.006f,.009f,.005f,1,trim,false);
        }
    }
    const float zip=shortCut?0.f:-.024f;
    const V3 bottom=t.at(zip,.01f,.17f),middle=t.at(zip,.74f,.18f),top=t.at(zip,.99f,.162f);
    panel(bottom-x*.012f,bottom+x*.012f,middle+x*.012f,middle-x*.012f,cuff);
    panel(middle-x*.012f,middle+x*.012f,top+x*.012f,top-x*.012f,cuff);
    if(near) {
        if(shortCut) {
            patch(middle+f*.004f,x*.008f,y*.024f,trim);
            patch(between(bottom,middle,.5f)+f*.003f,x*.003f,(middle-bottom)*.5f,trim*.79f);
        } else for(int j=0;j<5;++j)
            patch(between(bottom,middle,.1f+.211f*j)+f*.004f,x*.006f,y*.007f,trim);
        if(finish) {
            pullTab(t,middle+f*.003f,trim);
            for(float s:{-1.f,1.f}) {
                // The left and right front panels meet the existing
                // placket. Follow the waist taper up to the chest.
                const V3 a=t.at(s*(w-.008f)*.5f,.41f,.137f);
                const V3 b=t.at(0,.41f,.16f),c=t.at(0,.78f,.177f);
                const V3 d=t.at(s*.1115f,.78f,.1535f);
                if(s>0)crease(d,c,b,cloth,.79f);
                else crease(a,b,c,cloth,.61f);
            }
            if(finish>=2)for(int i=0;i<9;++i) {
                const V3 tooth=between(bottom,middle,.056f+i*.101f)+f*.002f;
                patch(tooth-x*.008f,x*.002f,y*.006f,cloth*.39f);
                if(finish>=3)patch(tooth+x*.008f,x*.002f,y*.006f,cloth*.93f+enamel*.29f);
            }
        }
    }
}
// A shallow bevel catches a narrow rim of light on armour, flap edges
// and filled pouches. Use a box when the bevel would be sub-pixel.
void kitPanel(V3 p,V3 x,V3 y,V3 f,float w,float h,float d,Color colour,bool near) {
    if(!near) {block(p,x*w,y*h,f*d,colour);return;}
    constexpr Vec profile[]={{-.82f,1},{.82f,1},{1,.76f},{1,-.71f},
                             {.77f,-1},{-.77f,-1},{-1,-.71f},{-1,.76f}};
    mould(p,x,f,colour,{{-d,w*.94f,h*.91f,0,0,0,.68f},
          {d*.46f,w,h},{d,w*.928f,h*.89f,0,0,0,1.04f}},3,profile);
}
void protection(const Trunk &t,Item body,bool near,bool detail) {
    const V3 x=t.x,y=t.y,f=t.z;
    const bool hard=body==Carapace;
    const Color shell=hard?Color{.238f,.293f,.388f}:Color{.264f,.417f,.344f};
    const Color edge=hard?Color{.59f,.668f,.683f}:Color{.575f,.549f,.344f};
    const float width=hard?.224f:.207f;
    if(near) {
        const auto h=t.height;
        mould(t.belt,x,y,shell*.76f,{{.045f*h,width*.88f,.161f},{.102f*h,width,.185f},
              {.47f*h,width+.015f,.196f},{.72f*h,width+.008f,.193f},{.825f*h,width*.862f,.186f},
              {.891f*h,.135f,.175f}},3,rim);
        for(float s:{-1.f,1.f}) {
            const auto band=t.at(s*width,.437f,0);
            for(float offset:{-.045f,.047f}) {
                block(band+y*offset,x*.016f,y*.036f,f*.075f,shell*.43f);
                patch(band+y*offset+x*(s*.017f),f*(-s*.037f),y*.021f,shell*.86f);
            }
        }
    } else wrap(t.at(0,.05f,0),t.at(0,.89f,0),width,width+.012f,.887f,shell*.76f,detail,3);
    for(float s:{-1.f,1.f}) {
        const V3 anchor=t.at(s*.137f,.72f,.147f);
        const V3 high=t.at(s*.149f,1.f,.056f);
        wrap(anchor,high,.041f,.04f,.94f,shell,near,3);
        wrap(high,t.at(s*.145f,.78f,-.139f),.04f,.038f,1.18f,shell,near,3);
        if(near) {
            const auto latch=between(anchor,high,.238f)+f*.026f;
            block(latch,x*.036f,y*.026f,f*.012f,rubber);
            patch(latch+f*.013f,x*.028f,y*.008f,edge);
        }
    }
    if(hard) {
        // Stepped ceramic lames with dark reveals, front and back.
        const int rows=detail?3:1;
        for(int j=0;j<rows;++j) {
            const float half=t.height*.367f/rows;
            const V3 p=t.at(0,.094f+(j+.5f)*.793f/rows,.195f);
            const float w=j==2?.119f:.134f;
            kitPanel(p,x,y,f,w,half,.036f,shell*(1.f+.11f*j),near);
            for(float s:{-1.f,1.f}) {
                const auto wing=x-f*(s*.65f);
                block(p+x*(s*(w+.022f))-f*.022f,wing*.034f,y*(.97f*half),
                      (f+x*(s*.64f))*.027f,shell*.83f);
                if(near)patch(p+x*((w-.014f)*s)+f*.037f,x*.005f,y*.008f,edge);
            }
            if(detail)patch(p+f*.037f+y*(half*.71f),x*w,y*.005f,edge*.82f);
            if(finish) {
                auto lip=p+f*.037f-y*(half*.57f);
                patch(lip,x*(w*.71f),y*.004f,tar);
                if(finish>=2)chip(lip+x*((j%2?-1:1)*w*.41f)+f*.001f,x*.021f,y*.012f,steel);
            }
        }
        kitPanel(t.at(0,.49f,-.174f),x*-1,y,f*-1,.153f,.347f*t.height,.039f,shell,near);
        if(near)for(int i=0;i<3;++i) {
            const auto slat=t.at(0,.287f+i*.219f,-.215f);
            patch(slat,x*-.119f,y*.007f,tar);
            for(float s:{-1.f,1.f})patch(slat+x*(s*.109f),x*-.005f,y*.005f,steel);
        }
        if(detail) {
            const auto badge=t.at(0,.776f,.234f);
            for(int i=-1;i<=1;i++)patch(badge+x*(i*.024f),x*.008f,y*.016f-x*.009f,i?enamel:tape);
        }
    } else {
        // Soft quilted carrier with a single high chest pad.
        kitPanel(t.at(0,.52f,.181f),x,y,f,.139f,.368f*t.height,.024f,shell,near);
        if(near) {
            kitPanel(t.at(0,.49f,-.177f),x*-1,y,f*-1,.132f,.338f*t.height,.025f,shell*.79f,true);
            for(int row=0;row<3;++row) {
                const auto loop=t.at(0,.297f+row*.184f,-.205f);
                patch(loop,x*-.115f,y*.022f,shell*.48f);
                for(int j=-2;j<=2;++j)
                    patch(loop+x*(j*.046f)-f*.002f,x*-.018f,y*.021f,shell*.97f);
            }
        }
        if(detail) {
            for(int j=0;j<4;++j) {
                const auto strip=t.at(0,.272f+.135f*j,.207f);
                patch(strip,x*.124f,y*.007f,shell*.54f);
                if(near)for(int n=-2;n<=2;n++) {
                    const auto loop=strip+x*(n*.048f)+y*.016f+f*.002f;
                    patch(loop,x*.021f,y*.014f,shell*(.81f+j*.058f));
                    patch(loop+f*.002f+y*.011f,x*.021f,y*.003f,shell*1.17f);
                }
            }
            patch(t.at(.056f,.773f,.208f),x*.046f,y*.017f,edge);
            if(near)patch(t.at(.051f,.777f,.209f),x*.031f,y*.005f,tar);
        }
    }
}
void rigPocket(V3 p,V3 x,V3 y,V3 f,float w,float h,float d,Color pocket,bool mounted,bool near,bool detail) {
    const Color strap{.162f,.126f,.139f};
    kitPanel(p,x,y,f,w,h,d,pocket,near);
    if(!detail)return;
    const auto lip=p+y*(.543f*h);
    const auto flap=lip+f*(d*.84f);
    const auto face=p+f*(d+.014f);
    if(near && mounted) {
        // The top of the magazine remains exposed above its pouch.
        const auto top=p+y*h;
        block(top,x*(w*.81f),y*.017f,f*(d*.682f),rubber);
        patch(top+f*(d*.694f)+y*.01f,x*(w*.73f),y*.004f,steel);
    }
    kitPanel(flap,x,y,f,w*1.026f,h*.49f,.017f,pocket*.79f,near);
    patch(face+y*.017f,x*(w*.294f),y*(h*.646f),strap);
    const auto buckle=face-y*.013f+f*.003f;
    if(near) {
        patch(face-y*(h*.679f),x*(w*.75f),y*.004f,pocket*.57f);
        for(float s:{-1.f,1.f}) {
            const auto fold=face+x*(s*w*.81f);
            tri(fold-y*.04f,fold-x*(s*.013f),fold+y*.017f,f,pocket*.62f);
        }
        block(buckle,x*(w*.324f),y*.014f,f*.004f,brass);
        patch(buckle+f*.005f,x*(w*.239f),y*.006f,strap);
        patch(buckle+f*.006f,x*.003f,y*.011f,enamel);
        if(finish)for(float s:{-1.f,1.f}) {
            const V3 top=face+x*(s*w*.527f)+y*(h*.56f);
            patch(top,x*(w*.18f),y*(h*.228f),pocket*.41f);
            if(finish>=2)patch(top+f*.001f,x*(w*.09f),y*(h*.138f),brass);
            if(finish>=3)for(int i=0;i<3;++i)
                patch(face+x*(s*w*(.32f+.178f*i))-y*(h*.526f),x*(w*.063f),y*.0024f,enamel*.79f);
        }
    } else patch(buckle,x*(w*.262f),y*.009f,brass);
}
// A free-standing H harness wraps the back and shoulders. With a vest,
// the same inventory attaches to a shorter clip-on panel with mag cells.
void webbing(const Trunk &t,Item body,bool near,bool detail) {
    const V3 x=t.x,y=t.y,f=t.z;
    const bool mounted=body!=None;
    const Color strap{.209f,.153f,.128f},pocket{.587f,.374f,.215f};
    const float d=body==Carapace?.239f:body==Weave?.215f:.181f;
    if(mounted) {
        block(t.at(0,.398f,d),x*.155f,y*(t.height*.179f),f*.015f,strap);
        for(float s:{-1.f,1.f}) {
            const V3 clip=t.at(.115f*s,.635f,d);
            block(clip,x*.025f,y*.057f,f*.009f,strap);
            block(clip+y*.023f,x*.029f,y*.022f,f*.014f,rubber);
            if(near)patch(clip+y*.023f+f*.015f,x*.018f,y*.007f,brass);
            if(detail)block(t.at(s*.211f,.355f,0),x*.019f,y*.048f,f*.113f,strap);
        }
        for(int j=-1;j<=1;j++) {
            const V3 p=t.at(j*.095f,.379f,d+.04f);
            rigPocket(p,x,y,f,.043f,.069f,.032f,pocket*(j?.93f:1.12f),true,near,detail);
            if(finish && j==1)pullTab(t,p+f*.052f-y*.014f,tape);
        }
    } else {
        wrap(t.at(0,.07f,0),t.at(0,.184f,0),.229f,.223f,.845f,strap,detail,3);
        for(float s:{-1.f,1.f}) {
            const V3 waist=t.at(s*.118f,.15f,.172f);
            const V3 clavicle=t.at(s*.141f,.824f,.154f);
            const V3 top=t.at(s*.143f,1.03f,.032f);
            const V3 rear=t.at(s*.106f,.8f,-.155f);
            const V3 belt=t.at(s*.069f,.16f,-.175f);
            auto band=[&](V3 a,V3 b) {
                const V3 axis=unit(b-a);
                block(between(a,b,.5f),x*.028f,(b-a)*.517f,unit(cross(x,axis))*.015f,strap);
            };
            band(waist,clavicle);band(clavicle,top);band(top,rear);band(rear,belt);
            const V3 pouch=t.at(s*.116f,.169f,.201f);
            rigPocket(pouch,x,y,f,.067f,.071f,.041f,pocket,false,near,detail);
            if(detail) {
                const V3 catchPoint=between(waist,clavicle,.66f);
                block(catchPoint,x*.032f,y*.02f,f*.021f,brass);
                patch(catchPoint+f*.023f,x*.021f,y*.011f,tar);
                if(near) {
                    const auto seam=between(waist,clavicle,.323f)+f*.017f;
                    patch(seam,x*.019f,y*.066f,strap*.68f);
                    for(int i=0;i<4;++i)
                        patch(seam+f*.002f+y*(-.049f+i*.03f),x*.019f,y*.011f,strap*1.57f);
                    const auto tab=between(waist,clavicle,.84f)+f*.019f;
                    patch(tab,x*.013f,y*.038f,pocket);
                }
            }
        }
        block(t.at(0,.55f,-.173f),x*.095f,y*.031f,f*.013f,strap);
        const auto buckle=t.at(0,.135f,.19f);
        block(buckle,x*.037f,y*.029f,f*.012f,brass);
        if(near) {
            patch(buckle+f*.014f,x*.029f,y*.017f,tar);
            patch(buckle+f*.015f,x*.006f,y*.021f,steel);
        }
    }
}
void backpack(const Trunk &t,Item bag,Item body,bool rig,bool near,bool detail) {
    const bool small=bag==Satchel,large=bag==Hauler,survey=bag==Survey;
    const auto cut=wear::bags[bag-Satchel];
    const auto cloth=cut.cloth;
    const Color web{.126f,.119f,.149f};
    // Positive local depth points out through the back panel.
    const V3 x=t.x*-1,y=t.y,z=t.z*-1;
    const float back=body==Carapace?.206f:body==Weave?.182f:.155f;
    const V3 mid=t.at(small?.043f:0,cut.level,-back-cut.depth);
    const float h=cut.half,w=cut.width,d=cut.depth;
    const V3 face=mid+z*d;
    if(detail) {
        for(float s:{-1.f,1.f}) {
            // The small satchel uses a single sling. Wider packs have
            // padded shoulder loops outside the webbing attachment points.
            const float side=small?.139f:.174f*s;
            const auto end=mid+t.x*(s*w*.83f)+y*(h*.68f)-z*(d*.61f);
            const auto top=t.at(side,1.022f,-.043f);
            const auto shoulder=t.at(side,.91f,.115f);
            const auto strap=small?web:cloth*.55f;
            wrap(end,top,.021f,.033f,.79f,strap,near,3);
            if(small && s>0)continue;
            wrap(top,shoulder,.033f,.026f,.72f,strap,near,3);
            if(body!=None || rig) {
                wrap(shoulder,t.at(small?.16f:s*.191f,.48f,.119f),.025f,.021f,.81f,web,false,3);
            } else if(small) {
                const auto cross=t.at(0,.61f,.192f);
                wrap(shoulder,cross,.024f,.022f,.62f,web,false,3);
                wrap(cross,t.at(-.18f,.19f,.148f),.022f,.022f,.69f,web,false,3);
                if(near)block(cross,t.x*.021f,y*.021f,t.z*.014f,brass);
            } else {
                wrap(shoulder,t.at(s*.176f,.224f,.11f),.027f,.02f,.82f,web,false,3);
                block(t.at(s*.174f,.619f,.119f),t.x*.026f,y*.016f,t.z*.019f,canvas);
            }
        }
    }
    if(near) {
        constexpr Vec profile[]={{-.77f,1},{.77f,1},{1,.65f},{1,-.78f},
                                 {.8f,-1},{-.8f,-1},{-1,-.78f},{-1,.65f}};
        mould(mid,x,y,cloth,{{-h,w*.86f,d*.84f,0,0,0,.6f},{-h+.032f,w,d},
            {.068f,w*.98f,d*.99f,0,.003f,.009f,.94f},{h-.021f,w,d},{h,w*.86f,d*.87f}},3,profile);
    } else block(mid,x*w,y*h,z*d,cloth);
    auto clasp=[&](V3 at,float size) {
        block(at,x*size,y*(size*.71f),z*.006f,brass);
        if(near)patch(at+z*.007f,x*(size*.64f),y*(size*.42f),web);
    };
    auto pouch=[&](V3 at,float width,float height,Color fabric) {
        kitPanel(at,x,y,z,width,height,.031f,fabric,near);
        if(!detail)return;
        kitPanel(at+y*(height*.631f),x,y,z,width+.003f,height*.395f,.036f,fabric*1.16f,near);
        if(near) {
            patch(at+z*.037f+y*(height*.268f),x*(width*.86f),y*.004f,fabric*.55f);
            patch(at+z*.032f-y*(height*.763f),x*(width*.79f),y*.004f,fabric*.61f);
        }
        patch(at+z*.038f,x*.016f,y*(height*.65f),web);
        if(near)clasp(at+z*.041f-y*(height*.09f),.018f);
    };
    if(small) {
        const V3 flap=face+y*.057f;
        kitPanel(flap,x,y,z,w+.003f,.069f,.017f,cloth*1.17f,near);
        if(detail) {
            patch(flap+z*.019f-y*.049f,x*w,y*.009f,cloth*.53f);
            patch(face+z*.021f,x*.026f,y*.081f,web);
            clasp(face+z*.025f-y*.024f,.032f);
        }
        return;
    }
    if(large || bag==dc::Courier) {
        const float r=large?.081f:.056f;
        const V3 roll=mid+y*(h+.018f)+z*(large?.041f:0);
        const auto cover=large?Color{.899f,.382f,.115f}:canvas;
        wrap(roll-x*(w+.034f),roll+x*(w+.034f),r,r,1.21f,cover,detail,3);
        for(float s:{-1.f,1.f}) {
            if(near) {
                const auto end=roll+x*(s*(w+.035f));
                const auto out=x*s;
                wrap(end,end+out*.003f,r*.716f,r*.716f,1.21f,cover*.51f,true,2);
                wrap(end,end+out*.005f,r*.55f,r*.56f,1.21f,cover,true,2);
                if(!large) {
                    const auto hip=mid+x*(s*w)-y*.021f;
                    kitPanel(hip,z*(-s),y,out,.071f,.115f,.035f,cloth*.8f,true);
                    for(float k:{-.073f,.063f})
                        patch(hip+x*(s*.036f)+y*k,z*(-s*.063f),y*.014f,web);
                }
            }
            const auto cinch=roll+x*(s*.12f);
            if(detail) {
                wrap(cinch-x*.019f,cinch+x*.019f,r+.004f,r+.004f,1.21f,web,near);
                const auto strap=face+x*(s*.119f)+y*(h*.381f);
                patch(strap+z*.002f,x*.018f,y*(.638f*h),web);
                clasp(strap+z*.006f,.023f);
            }
            if(large) {
                const auto frame=mid+x*(s*(w+.008f));
                wrap(frame-y*(h+.022f),frame+y*(h+.01f),.018f,.018f,1,steel,detail,3);
                pouch(face+x*(s*.096f)-y*.118f+z*.018f,.083f,.118f,canvas*.83f);
            }
        }
        if(!large)pouch(face-y*.083f+z*.022f,.121f,.078f,cloth*.75f);
        if(detail) {
            const auto mark=face+y*(large?.164f:.109f)+z*.006f;
            patch(mark,x*.075f,y*.026f,web);
            patch(mark+z*.002f,x*.059f,y*.009f,large?tape:enamel);
            if(finish) {
                pullTab(t,face+x*.119f+y*(h*.381f)+z*.013f,large?enamel:tape,true);
                if(finish>=2)for(int j=-3;j<=3;++j) {
                    const float k=j*.014f;
                    patch(mark+x*k+z*.003f,x*(j%2?.003f:.0016f),y*.009f,web);
                }
            }
        }
    } else if(survey) {
        // Instrument housing, illuminated gauge and a rolled map tube.
        const V3 module=face+y*.072f;
        kitPanel(module,x,y,z,.135f,.098f,.027f,web,near);
        kitPanel(face-y*.119f,x,y,z,.159f,.065f,.041f,cloth*.85f,near);
        const V3 tube=mid+x*(w+.018f);
        wrap(tube-y*.205f,tube+y*.288f,.043f,.043f,1,canvas,detail,3);
        wrap(tube+y*.246f,tube+y*.293f,.046f,.046f,1,rubber,detail,2);
        if(detail) {
            patch(module+z*.029f,x*.111f,y*.076f,enamel);
            patch(module+z*.031f,x*.102f,y*.065f,tar);
            patch(module+z*.034f,x*.005f+y*.002f,y*.055f+x*.043f,mint,1);
            for(float s:{-1.f,1.f}) {
                const auto band=tube+y*(s*.134f);
                wrap(band-y*.02f,band+y*.02f,.046f,.046f,1,web,false);
                patch(face-y*.121f+x*(s*.103f)+z*.044f,x*.017f,y*.061f,web);
                if(near)clasp(face-y*.116f+x*(s*.103f)+z*.05f,.019f);
            }
            if(near)for(int i=-3;i<=3;i++)patch(module+x*(i*.024f)+z*.033f+y*.048f,x*.004f,y*.009f,enamel);
        }
    }
}
void landingNet(V3 crate,V3 up,V3 front,bool close) {
    const V3 pole = crate + X * .13f + front * -.024f;
    const V3 end = pole + X * .141f + up * .289f;
    wrap(pole, end, .019f, .013f, 1, canvas, false);
    const V3 rim = end + up * .121f;
    V3 old = end;
    for (int i = 1; i <= 10; ++i) {
        const float angle = i * (2 * pi / 10);
        const V3 p = rim + X * (.124f * std::sin(angle)) + up * (-.121f * std::cos(angle));
        if (close)
            wrap(old, p, .011f, .011f, 1, canvas, false);
        else {
            const V3 offset = unit(cross(sub(p, old), front)) * .011f;
            panel(sub(old, offset), sub(p, offset), p + offset, old + offset, canvas);
        }
        if (close && i < 9)
            patch(between(p, end + front * -.121f, .5f), X * .005f,
                  sub(p, end + front * -.121f) * .5f, rubber);
        old = p;
    }
}
void loopAerial(V3 bag,V3 up,V3 front,bool detail,bool close,bool includeTube=true) {
    const V3 base = bag + up * .147f + X * .138f;
    const V3 centre = base + up * .362f + X * .143f;
    const V3 tip = centre + up * .213f;
    const V3 bottom = centre + up * -.205f;
    wrap(base, bottom, .023f, .017f, 1, brass, false);
    for (float side : {-1.f, 1.f}) {
        const V3 corner = centre + X * (side * .139f);
        wrap(bottom, corner, .014f, .012f, 1, brass, false);
        wrap(corner, tip, .012f, .011f, 1, brass, false);
        if (close)
            block(corner, X * .018f, up * .023f, front * .021f, rubber);
    }
    if (detail) {
        wrap(bottom, tip, .007f, .006f, 1, canvas, false);
        block(bottom, X * .042f, up * .043f, front * .032f, rubber);
        if(!includeTube)return;
        const V3 tube = bag + X * -.207f;
        wrap(tube + up * -.232f, tube + up * .35f, .049f, .047f, 1, enamel, close, 3);
        if (close)
            wrap(tube + up * .33f, tube + up * .371f, .052f, .052f, 1, canvas, true, 2);
    }
}
void climbingPoles(V3 bag,V3 up,bool detail) {
    for (float side : {-1.f, 1.f}) {
        const V3 socket = bag + X * (-.146f + side * .035f);
        const V3 tip = socket + up * (.651f + .049f * side) + X * (-.166f + .022f * side);
        wrap(socket, tip, .026f, .015f, 1, enamel, false, detail ? 0 : 2);
        if (detail)
            wrap(between(socket, tip, .861f), tip, .023f, .02f, 1, tape, false, 2);
    }
}
void rescueLine(V3 bag,V3 up,V3 front,bool close) {
    const V3 coil = bag + X * .285f + up * -.013f + front * .222f;
    const V3 span = X * .105f + front * .162f;
    const int n = close ? 10 : 8;
    V3 old = coil + up * .342f;
    V3 oldEdge = up * -.037f;
    for (int i = 1; i <= n; ++i) {
        const float t = i * (2 * pi / n);
        const V3 next = coil + span * std::sin(t) + up * (.342f * std::cos(t));
        if (close) {
            const V3 shift = unit(sub(next, old)) * .011f;
            wrap(sub(old, shift), next + shift, .034f, .034f, 1, tape, false);
        } else {
            // The two segments on either side of a bend must use
            // the same cross-section or the pink line breaks up.
            const V3 tangent = span * std::cos(t) - up * (.342f * std::sin(t));
            const V3 edge = unit(cross(tangent, front)) * .037f;
            panel(sub(old, oldEdge), sub(next, edge), next + edge, old + oldEdge, tape);
            oldEdge = edge;
        }
        old = next;
    }
    if (close) {
        block(coil + up * .299f, X * .052f, up * .047f, front * .066f, canvas);
        block(coil + up * -.307f, X * .063f, up * .046f, front * .07f, tar);
    }
}
static V3 utilityMount(const Trunk &t,Item body,bool rig) {
    const float front=body==Carapace?.231f:body==Weave?.206f:.169f;
    return t.at(rig?-.038f:-.077f,rig?.754f:.589f,front+.024f);
}
void accessory(const Trunk &t,int kind,Item body,bool rig,bool detail,bool near) {
    const auto x=t.x,y=t.y,z=t.z;
    const auto chest=utilityMount(t,body,rig);
    switch(kind) {
    case wear::Radio:
        block(chest,x*.062f,y*.074f,z*.043f,tar);
        patch(chest+z*.045f,x*.053f,y*.066f,canvas);
        if(near) {
            for(int i=0;i<4;i++)patch(chest+z*.047f+y*(.014f*i+.001f),x*.043f,y*.005f,tar);
            patch(chest+z*.047f-y*.022f,x*.029f,y*.007f,mint,1);
        }
        wrap(chest-x*.046f,chest-x*.15f+y*.328f,.008f,.004f,1,tar,false);
        break;
    case wear::Tester:
        block(chest,x*.077f,y*.069f,z*.034f,rubber);
        patch(chest+z*.035f,x*.063f,y*.045f,steel);
        if(detail) {
            patch(chest+z*.037f,x*.057f,y*.039f,tar);
            patch(chest+z*.038f,x*.006f+y*.004f,y*.029f+x*.027f,mint,1);
        }
        break;
    case wear::Lanterns:
        for(float s:{-1.f,1.f}) {
            const auto clip=t.at(s*.195f,.075f,rig?.215f:.143f);
            const auto light=clip-y*(.189f-s*.039f);
            wrap(clip-z*.081f,clip,.018f,.014f,1,canvas,false,3);
            wrap(clip,light,.009f,.008f,1,tar,false);
            wrap(light,light+y*.127f,.041f,.038f,1,rubber,detail,3);
            patch(light+z*.042f+y*.063f,x*.025f,y*.046f,{.48f,1,.38f},1);
            if(near)for(float h:{.047f,.077f})patch(light+z*.043f+y*h,x*.026f,y*.004f,tar);
        }
        break;
    case wear::Pass:
        for(float side:{-1.f,1.f})
            wrap(t.at(.086f*side,.952f,.131f),chest+x*(side*.017f)+y*.044f,.008f,.006f,1,berry,false);
        block(chest,x*.048f,y*.061f,z*.007f,canvas);
        if(detail) {
            patch(chest+z*.008f,x*.041f,y*.05f,enamel);
            patch(chest+z*.009f+y*.033f,x*.04f,y*.009f,berry);
            patch(chest+z*.009f-y*.003f+x*.018f,x*.017f,y*.021f,teal);
            if(near)for(int i=0;i<5;i++)
                patch(chest+z*.009f-y*.039f+x*(.014f*i-.028f),x*.003f,y*.005f,tar);
        }
        break;
    }
}
void backTool(const Trunk &t,int kind,Item bag,Item body,bool detail,bool near) {
    const auto x=t.x,y=t.y,z=t.z;
    const float baseDepth=body==Carapace?.206f:body==Weave?.182f:.155f;
    const float back=bag==None?baseDepth:baseDepth+wear::bags[bag-Satchel].depth*1.79f;
    const auto anchor=t.at(0,.556f,-back);
    switch(kind) {
    case wear::Rope: {
        // Stow the coil against the outer face of the fitted pack or
        // on the harness. Its two keepers pass through the top loops.
        const auto middle=anchor+x*.107f-z*.059f;
        const auto axis=x*.092f-z*.032f;
        const int edges=near?13:8;
        for(int j=0;j<(near?3:1);++j) {
            const auto at=middle-z*(j*.018f);
            const auto radius=near?.014f:.025f;
            const float h=.214f-.011f*j;
            const auto c=j==1?berry:j==2?Color{.944f,.335f,.152f}:tape;
            V3 prev=at+y*h;
            for(int i=1;i<=edges;++i) {
                const float a=i*(2*pi/edges);
                const auto next=at+y*(h*std::cos(a))+axis*std::sin(a);
                const auto join=unit(next-prev)*.004f;
                wrap(prev-join,next+join,radius,radius,1,c,false);
                prev=next;
            }
        }
        for(float s:{-1.f,1.f}) {
            const auto clip=middle+y*(s*.199f)-z*.015f;
            block(clip,x*.033f,y*.037f,z*.053f,canvas);
            wrap(clip,clip+z*(back-baseDepth+.166f),.022f,.026f,1,tar,false,3);
            if(near)patch(clip-z*.054f,x*-.016f,y*.016f,brass);
        }
        return;
    }
    case wear::Aerial:loopAerial(anchor-y*.061f,y,z,detail,near,false);break;
    case wear::Poles:climbingPoles(anchor,y,detail);break;
    case wear::Net:landingNet(anchor+y*.106f,y,z,near);break;
    default:break;
    }
    {
        const auto side=x*(kind==wear::Poles?-.144f:.135f);
        const V3 base=anchor+side;
        kitPanel(base,x*-1,y,z*-1,.061f,.119f,.027f,rubber,near);
        for(float h:{-.074f,.083f}) {
            block(base+y*h,x*.071f,y*.019f,z*.041f,canvas);
            if(near)patch(base+y*h-z*.043f,x*-.018f,y*.012f,tar);
            wrap(base+y*h,base+y*h+z*(back-.081f),.019f,.022f,1,canvas,false,2);
        }
    }
}
