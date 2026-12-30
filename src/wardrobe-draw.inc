// Part of Figure. All distances are in the coordinates of the live rig.
// A loose double fold, fixed to the shoulder line. The rim rests on top
// of a rucksack and the back of the cloth hangs lower without one.
void foldedHood(V3 neck,V3 up,V3 front,Color cloth,bool pack,bool near) {
    const V3 x=unit(cross(up,front));
    const int count=near?14:8;
    V3 previous[6]{};
    for(int k=0;k<=count;++k) {
        const float a=(float(k)/count-.5f)*3.86f;
        const float side=std::sin(a),back=std::cos(a);
        const float sag=std::max(0.f,back)*(pack?.065f:.166f);
        const V3 axis=x*side-front*back;
        const V3 rim=neck+x*(side*.216f)-front*(back*.236f+.035f)
                     +up*(.069f-.042f*back*back+.011f*std::sin(a*3));
        const V3 edge=rim+axis*.025f;
        const V3 row[]={neck+axis*.126f+up*.008f,rim-up*.021f,rim+axis*.006f,
                        edge-up*.014f,edge-up*(.05f+sag*.28f)+axis*.009f,
                        rim-up*(.105f+sag)-axis*.039f};
        constexpr float shade[]={.41f,.81f,1.16f,.91f,.72f};
        for(int j=0;j<6;++j) {
            if(j && k)panel(previous[j-1],row[j-1],row[j],previous[j],cloth*(shade[j-1]*(k%3?.97f:1.06f)));
        }
        if(near && k) {
            const V3 middle=between(row[4],row[5],.35f)+axis*.018f;
            const V3 last=between(previous[4],previous[5],.35f)+
                          unit(previous[3]-previous[1]-up*.007f)*.018f;
            panel(previous[4],row[4],middle,last,cloth*.96f);
            panel(last,middle,row[5],previous[5],cloth*.59f);
        }
        std::copy_n(row,6,previous);
    }
}

// A bill wraps from temple to temple. The root is inside the sweatband,
// with a shallow roll over the lens and a dipped edge at either corner.
void peak(V3 h,V3 y,V3 f,Color cloth,bool hard,bool shortBill,float thickness) {
    const float reach=hard?.222f:shortBill?.218f:.253f;
    const V3 depth=y*thickness;
    V3 last[3];
    constexpr int divisions=6;
    for(int i=0;i<=divisions;++i) {
        const float u=2.f*i/divisions-1.f,t=u*u;
        const V3 row[]={
            h+X*(u*(hard?.148f:.123f))+f*(.128f-.067f*t)+y*(.058f-.022f*t),
            h+X*(u*(hard?.157f:.132f))+f*(.183f-.034f*t)+y*(.051f-.012f*t),
            h+X*(u*(hard?.151f:.116f))+f*(reach-(hard?.046f:.061f)*t)+y*(.038f-.017f*t)};
        for(int j=0;j<2;++j) {
            if(i) {
                panel(last[j],row[j],row[j+1],last[j+1],cloth*.48f);
                panel(last[j]+depth,last[j+1]+depth,row[j+1]+depth,row[j]+depth,cloth);
            }
            if(!i)panel(row[j],row[j+1],row[j+1]+depth,row[j]+depth,cloth*.72f);
            if(i==divisions)panel(row[j+1],row[j],row[j]+depth,row[j+1]+depth,cloth*.81f);
        }
        if(i)panel(last[2],row[2],row[2]+depth,last[2]+depth,cloth*.86f);
        std::copy_n(row,3,last);
    }
}

// The turned cuff is a separate fold. It hangs low over the ears and
// gathers across the brow, catching the very top of the goggle frame.
void knitHat(V3 h,V3 y,V3 f,Color cloth,Color cuff,bool beanie,bool near) {
    const float top=beanie?.196f:.164f;
    mould(h,X,y,cloth,{{.009f,.148f,.149f,-.012f,0,0,.7f,.05f},
         {.093f,.152f,.166f,-.008f},{top-.052f,.123f,.142f,-.032f},
         {top,.059f,.066f,-.061f,.016f}},2,rim);
    mould(h,X,y,cuff,{{-.014f,.143f,.156f,-.01f,0,0,.58f,.055f},
         {-.018f,.158f,.167f,-.006f,0,0,.82f,.055f},
         {-.009f,.164f,.174f,-.006f,0,0,1.08f,.054f},
         { .041f,.168f,.179f,-.006f,0,0,.95f,.05f},
         { .05f,.156f,.168f,-.006f,0,0,1.08f,.048f},
         { .044f,.144f,.149f,-.006f,0,0,.78f,.047f}},0,rim);
    if(near && beanie) {
        for(int k=-3;k<3;++k) {
            const Vec a=rim[(k+12)%12],b=rim[(k+13)%12];
            for(float t:{.18f,.5f,.82f}) {
                const float x=a.x+(b.x-a.x)*t,z=a.z+(b.z-a.z)*t;
                const V3 rib=h+X*(.168f*x)+f*(.179f*z-.006f)+y*(.016f+.052f*std::min(1.f,z*1.42f));
                patch(rib,(X*(b.x-a.x)+f*(b.z-a.z))*.004f,y*.022f+X*(x*.0018f)+f*(z*.0022f),cuff*.73f);
            }
        }
    }
}

// The face liner, crown, lenses and breather have independent attachment
// points. Turning the head moves the stack together.
void headgear(const wear::Outfit &look,V3 h,V3 y,V3 f,wear::Headwear headwear,Color hood,
              bool shield,bool near,bool detail,int role,bool player,float guardLift=0,bool removeMask=false) {
    using namespace wear;
    const bool helmet=headwear.cover==Cover::Helmet;
    const int cap=helmet?0:look.line(Hat),lens=look.line(Goggles);
    const auto base=palettes[(role+1)%Lines];
    const auto shell=cap?dyed(look,Hat):helmet?enamel:base.fabric;
    const auto trim=palettes[cap].trim;
    const auto glass=lens?dyed(look,Goggles):role==1?Color{.31f,.91f,.39f}:role==2?tape:base.glass;
    const FaceFit fit{lens};
    const bool baseMask=player && !look.choice(Goggles);
    headPart(GarmentRange::HeadCover);
    if(helmet) {
        // Both found helmets seat on the same crown. The sealed one
        // adds a guard and pivots below.
        const float w=.168f,lift=.176f;
        const float shoulder=.076f,bend=lift*.75f;
        mould(h,X,y,shell,{{-.031f,w-.014f,.15f,-.01f,0,0,.43f,.083f},
             {-.029f,w,.17f,-.011f,0,0,.66f,.074f},
             {.012f,w+.003f,.181f,-.012f,0,0,.9f,.057f},
             {shoulder,w+.003f,.185f,-.012f},
             {bend,w-.018f,.158f,-.017f},{lift,w*.54f,.082f,-.01f,0,0,1.05f},
             {lift+.013f,w*.256f,.044f,-.013f,0,0,.8f}},3,rim);
        if(near) {
            const V3 brow=h+f*.175f+y*shoulder;
            const V3 crown=h+f*.143f+y*bend;
            const V3 ridge=h+f*.073f+y*(lift+.002f);
            const V3 top=h+f*.031f+y*(lift+.015f);
            const float half=.011f;
            const auto stripe=shell*.66f;
            patch(between(brow,crown,.5f),X*half,(crown-brow)*.5f,stripe);
            patch(between(crown,ridge,.5f),X*half,(ridge-crown)*.5f,stripe);
            patch(between(ridge,top,.5f),X*half,(top-ridge)*.5f,stripe);
            patch(top-f*.044f,X*half,f*-.044f,stripe);
            if(finish) {
                // Split the enamel across the two crown facets. The centre
                // stripe and visor lift still have their original clearance.
                for(float side:{-1.f,1.f}) {
                    const V3 x=X*side;
                    auto at=[&](float u,float v) {
                        const float wide=.171f-.021f*v,depth=.185f-.027f*v;
                        return h+x*(wide*.5f*u)+y*(shoulder+v*(bend-shoulder))+
                               f*(depth*(1-.1339746f*u)-.009f-.005f*v);
                    };
                    panel(at(.22f,.1f),at(.74f,.1f),at(.79f,.24f),at(.27f,.24f),rubber);
                    if(finish>=2)for(int j=0;j<3;++j) {
                        const float u=.38f+.18f*j;
                        panel(at(u,.32f),at(u+.087f,.32f),at(u+.19f,.72f),
                              at(u+.103f,.72f),j?steel:trim);
                    }
                    if(finish>=3 && side<0)
                        chip(at(.36f,.78f),X*.011f-f*.003f,y*.009f-f*.004f,rust);
                }
            }
        }
        for(float side:{-1.f,1.f}) {
            const V3 e=h+X*(side*(w-.019f))-f*.041f;
            const auto out=X*side;
            const auto axis=e+out*.032f;
            mould(e,y,out,shell*.84f,{{.146f-w,.101f,.092f},{.032f,.078f,.064f}},3);
            if(detail) {
                mould(axis,y,out,tar,{{0,.057f,.057f},{.007f,.051f,.051f}},2);
                patch(axis+out*.009f,f*.033f,y*.007f,trim);
                if(finish>=2)for(float s:{-1.f,1.f}) {
                    const V3 p=axis+out*.009f+y*(s*.024f);
                    patch(p,f*(-side*.026f),y*.005f,steel);
                    patch(p+out*.001f,f*(-side*.017f),y*.002f,ink);
                }
            }
            if(shield)
                block(h+y*.041f+out*.154f+f*.05f,X*.01f,y*.022f,f*.034f,steel*.68f);
        }
        if(detail) {
            visor(h+y*shoulder+f*.175f,y,f,.128f,.006f,.051f,trim);
            for(float s:{-1.f,1.f})
                wrap(h+X*(s*.123f)+y*.066f+f*.079f,h+X*(s*.174f)+y*.023f,
                     .012f,.011f,1.18f,rubber,false,2);
        }
    } else if(headwear.cover==Cover::Hood) {
        rainHood(h,f,y,hood,near);
        if(cap==Wraith && detail)for(float s:{-1.f,1.f}) {
            const V3 temple=h+X*(s*.173f)+y*.067f-f*.024f;
            patch(temple,f*(s*.043f)+y*.026f,y*.009f,trim);
        }
    } else if(headwear.cover==Cover::Bare) {
        // Keep the raider's own hair when only a face accessory is worn.
    } else if(!cap && (player?look.original(Hat)==2:role==2)) {
        rainHat(h,f,y,issueCloth[2]);
    } else if(!cap && player && look.original(Hat)==3) {
        // The headphones leave the forehead, cheeks and jaw open.
        V3 last[4]{};
        for(int i=0;i<=16;i++) {
            const float a=pi*i/16;
            const auto arc=h-X*(.145f*std::cos(a))+y*(.151f*std::sin(a));
            const auto radial=unit(arc-h)*.009f;
            const V3 band[]={arc+radial+f*.026f,arc-radial+f*.026f,
                             arc-radial-f*.026f,arc+radial-f*.026f};
            if(i)for(int j=0;j<4;++j) {
                const int k=(j+1)%4;
                panel(last[j],band[j],band[k],last[k],j==3?steel:rubber);
            }
            std::copy_n(band,4,last);
        }
        for(float s:{-1.f,1.f}) {
            const V3 ear=h+X*(s*.145f)-f*.009f;
            mould(ear,y,X*s,enamel,{{-.021f,.081f,.081f},{.027f,.069f,.069f}},3);
            if(detail)mould(ear,y,X*s,canvas,{{.027f,.047f,.047f},{.04f,.037f,.037f}},2);
        }
    } else if(cap==Dock || cap==wear::Furnace) {
        knitHat(h,y,f,shell,cap==Dock?shell*.81f:trim,cap==Dock,near);
    } else {
        const float top=cap==Dispatch?.177f:.151f;
        mould(h,X,y,shell,{{-.012f,.129f,.143f,-.005f,0,0,.51f,.058f},
                           {-.009f,.147f,.149f,-.004f,0,0,.72f,.055f},
                           {.026f,.151f,.155f,-.003f,0,0,.95f,.049f},
                           {top-.048f,.154f,.157f,.012f},{top,.111f,.113f,.013f}},2,rim);
        peak(h,y,f,cap==Dispatch?tar:shell*.78f,false,cap==Signal,.014f);
        if(detail) {
            patch(h+f*.171f+y*(top-.054f),X*.039f,y*.013f,trim);
            if(cap==Signal)for(float side:{-1.f,1.f})
                mould(h-f*.009f,y,X*side,trim,{{.124f,.073f,.073f},{.18f,.055f,.055f}},3);
        }
    }
    // Curved wraparound glass or a pair of recessed, ringed lenses.
    const V3 bridge=h+f*.142f;
    if(lens || baseMask) {
        headPart(GarmentRange::Eyewear);
        visor(bridge,y,f,.13f,fit.frame(),.052f,tar,0,detail?.02f:0,.011f);
        if(const float r=fit.radius()) {
            for(float s:{-1.f,1.f}) {
                const V3 p=bridge+X*(s*.062f);
                wrap(p-f*.035f,p+f*.02f,r*1.04f,r,.93f,palettes[lens].contrast,true,3);
                wrap(p+f*.02f,p+f*.025f,r*.81f,r*.79f,.93f,glass,true,2);
                if(near) {
                    patch(p+f*.026f+y*.011f,X*(r*.49f)+y*.003f,y*.004f,enamel);
                    patch(p+f*.026f-y*.012f+X*.012f,X*.005f,y*.002f,glass*.46f);
                    if(finish) {
                        const V3 centre=p+f*.0268f;
                        tri(centre-X*(r*.63f),centre-y*(r*.43f),centre+X*(r*.48f)-y*(r*.26f),
                            f,glass*.41f);
                        if(finish>=2)
                            patch(centre+X*(r*.29f)+y*.005f,X*.004f,y*(r*.37f)+X*.007f,white);
                    }
                }
            }
        } else {
            const float height=lens==Dispatch?.041f:lens==Wraith?.015f:.031f;
            visor(bridge+f*.008f,y,f,.125f,height,.05f,glass,0,near?.008f:0,height*.25f,true);
            if(detail)visor(bridge+f*.011f+y*(height*.48f),y,f,.111f,.004f,.035f,glass*.46f+enamel*.54f);
            if(lens==Signal && near)for(int j=-2;j<3;++j)
                patch(bridge+X*(.02f*j)+f*(.013f-.004f*std::abs(j)),X*.002f,y*.029f,tar);
        }
    }
    // Fit a short band to the ear cups, or wrap all the way around the
    // skull. The hood has its own lining, which covers both anchor points.
    if(detail && !look.off(Goggles) && headwear.cover!=Cover::Hood && (player || lens || role!=3)) {
        headPart(GarmentRange::Head);
        const bool cup=helmet || cap==Signal || (player?look.original(Hat)==3:role==3);
        const V3 axis=h;
        for(float s:{-1.f,1.f}) {
            const V3 x=X*s;
            const V3 a=lens || baseMask?axis+x*.13f+f*.083f:
                       role==2?axis+x*.13f+f*.095f:axis+x*.098f+f*.125f;
            const V3 b=axis+x*(cup?.139f:role>2?.12f:.14f)+f*.019f;
            const V3 band=y*(s*(role==4 && !lens?.009f:.019f));
            auto strap=[&](V3 p,V3 q) {panel(p-band,q-band,q+band,p+band,rubber);};
            strap(a,b);
            if(lens || baseMask)
                patch(between(a,b,.39f)+x*.002f,(b-a)*.14f,band*1.05f,palettes[lens].trim);
            if(!cup) {
                const V3 rear=axis+x*(role>2?.116f:.128f)-f*.066f;
                const V3 turn=axis+x*.071f-f*.125f;
                strap(b,rear);
                strap(rear,turn);
                strap(turn,axis-f*.143f);
            }
        }
    }
    // The sealed Visor carries a deeper brow, side pivots and a jaw
    // guard. Keep the tinted lenses and respirator visible in the gap.
    if(helmet && shield) {
        // Like the goggle band, the two pivot spacers belong to the
        // attachment layer. Each seats flush against both moving parts.
        headPart(GarmentRange::Head);
        for(float s:{-1.f,1.f})
            block(h+y*.041f+X*(s*.166f)+f*.079f,X*.002f,y*.009f,f*.009f,tar);
        headPart(GarmentRange::Guard);
        const auto edge=shell*.54f;
        const V3 brow=h+y*.054f;
        const bool open=look.off(Mask);
        // The lower hoop pivots about the side pins. The brow rail, its
        // spacers and the lenses stay fixed to the shell.
        const float angle=guardLift*2.38f;
        const float cs=std::cos(angle),sn=std::sin(angle);
        const auto vertical=y*cs-f*sn,forward=f*cs+y*sn;
        const auto pivot=h+y*.041f+f*.087f;
        const auto chin=pivot-vertical*(open?.185f:.211f)-forward*.087f;
        // Wrap both rails around the widest cartridge. The lower return
        // sits under the filters, leaving the centre free for the hose.
        for(float s:{-1.f,1.f}) {
            const auto side=X*s;
            const V3 hinge=pivot+side*.178f;
            const V3 corner=brow+side*.17f+f*.103f;
            const V3 base=chin+side*(open?.143f:.17f)+forward*(open?.083f:.133f);
            auto bar=[&](V3 a,V3 b,bool hinged) {
                block(between(a,b,.5f),(b-a)*(.5f*s),hinged?vertical*.011f:y*.007f,
                      (hinged?forward:f)*.009f,edge);
            };
            const V3 upper=brow+side*.094f+f*.185f;
            const V3 lower=chin+side*.092f+forward*(open?.129f:.202f);
            bar(brow+f*.201f,upper,false);
            bar(upper,corner,false);
            if(look.choice(Mask))bar(chin+forward*(open?.164f:.229f),lower,true);
            bar(lower,base,true);
            const V3 pin=hinge+side*.014f;
            wrap(pin,corner,.012f,.012f,1,edge,near,3);
            wrap(pin,base,.016f,.016f,1,edge,true,3);
            mould(hinge,y,side,steel,{{-.01f,.031f,.031f},{.033f,.028f,.028f}},3);
            if(near)mould(hinge,y,side,trim,{{.033f,.016f,.016f},{.04f,.014f,.014f}},2);
        }
    }
    if(!removeMask)lowerMask(look,h,y,f,near,detail,player);
}

void lowerMask(const wear::Outfit &look,V3 h,V3 y,V3 f,bool near,bool detail,bool player) {
    using namespace wear;
    const int mask=look.line(Mask);
    if(!mask && (!player || look.off(Mask)))return;
    const FaceFit fit{look.line(Goggles)};
    const auto filter=mask?dyed(look,Mask):rubber;
    const auto face=h+f*.137f;
    headPart(GarmentRange::Respirator);
    // Only the front half projects over the jaw. Return the sides into
    // the cheeks before the neck and the shell's padded ear cups.
    constexpr Vec jawLine[]={{-1,0},{-.866f,.5f},{-.5f,.866f},{0,1},{.5f,.866f},{.866f,.5f},{1,0}};
    mould(h,X,y,filter,{{-.15f,.063f,.06f,.057f},{-.108f,.111f,.115f,.036f},
                         {fit.seal(),.12f,.12f,.034f,0,0,1.13f}},3,jawLine);
    if(!mask)return; // Original valves and cartridges mount on this same seal.
    const V3 jaw=face-y*.102f;
    if(mask==Dock || mask==wear::Furnace || mask==wear::Courier) {
        for(float s:{-1.f,1.f}) {
            if(mask==wear::Courier && s>0)continue;
            const V3 socket=jaw+X*(s*.074f)-f*.027f;
            const V3 dir=unit(X*(s*.5f)+f-y*.043f);
            const float r=mask==wear::Furnace?.044f:.037f;
            wrap(socket,socket+dir*.069f,r,r,1,filter,true,3);
            wrap(socket+dir*.042f,socket+dir*.054f,r+.003f,r+.003f,1,palettes[mask].trim,true);
            wrap(socket+dir*.07f,socket+dir*.074f,r*.78f,r*.75f,1,tar,true,2);
            if(near) {
                const V3 vent=socket+dir*.075f;
                const V3 tangent=unit(cross(y,dir));
                for(int i=-2;i<=2;++i)
                    patch(vent+y*(r*.215f*i),tangent*(r*(.59f-.062f*std::abs(i))),y*.002f,steel);
            }
        }
        if(detail) {
            const V3 centre=jaw+f*.021f;
            for(int i=-1;i<=1;++i)patch(centre+y*(.009f*i),X*.029f,y*.002f,steel);
        }
    } else if(mask==Wraith) {
        for(float s:{-1.f,1.f})
            tri(jaw+X*(s*.104f)+y*.043f-f*.032f,jaw+f*.036f+y*.046f,jaw+f*.018f-y*.054f,
                unit(f+X*(s*.32f)),filter*(s<0?.73f:1.11f));
    } else {
        block(jaw+f*.012f,X*.072f,y*.031f,f*.013f,filter);
        if(detail)for(int i=-3;i<=3;++i)
            patch(jaw+X*(.016f*i)+f*.026f,X*.0045f,y*(mask==Signal?.012f+.005f*(3-std::abs(i)):.021f),
                  mask==Signal?palettes[mask].trim:tar);
    }
}

void uniformLeg(const wear::Outfit &look,V3 hip,V3 knee,V3 ankle,float side,bool detail,bool tucked) {
    using namespace wear;
    const int leg=look.line(Trousers),shoe=look.line(Boots);
    auto &data=out.data;
    if(leg && !tucked) {
        DC_ZONE(Thigh,side);
        const V3 axis=unit(hip-knee),across=unit(cross(axis,Z)),f=unit(cross(across,axis));
        const V3 p=between(knee,hip,.52f)+across*(side*.106f);
        const auto cloth=dyed(look,Trousers),trim=palettes[leg].trim;
        if(leg==wear::Courier || leg==Signal || leg==wear::Furnace) {
            block(p,across*.038f,axis*.091f,f*.083f,cloth*.79f);
            block(p+axis*.054f+across*(side*.032f),across*.016f,axis*.021f,f*.085f,trim);
        } else {
            wrap(p-axis*.165f,p+axis*.152f,.018f,.023f,1.6f,trim,false,3);
            if(leg==Dock)wrap(between(knee,hip,.09f),between(knee,hip,.21f),.129f,.133f,1,trim,detail,3);
        }
    }
    if(shoe) {
        DC_ZONE(Shin,side);
        const auto body=dyed(look,Boots),trim=palettes[shoe].trim;
        const float h=shoe==Dock?.85f:shoe==Dispatch?.76f:shoe==Wraith?.36f:.56f;
        const V3 top=between(ankle,knee,h);
        const auto up=unit(knee-ankle),x=unit(cross(up,cross(X,up))),f=cross(x,up);
        const V3 d=top-ankle;
        const float height=std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
        const float upper=shoe==wear::Furnace?.112f:.101f;
        if(detail) {
            mould(ankle,x,up,body,{{-.018f,.077f,.081f,.002f,0,0,.68f},
                    {.049f,.079f,.087f},{height*.44f,.088f,.093f,0,0,0,.78f},
                    {height*.79f,upper,.104f,0,0,.004f,1.06f},
                    {height,upper,.103f,-.009f,0,0,.8f}},3);
            const auto placket=shoe==Dock?body*.69f:palettes[shoe].contrast;
            for(int j=0;j<3;++j) {
                V3 p=ankle+up*(height*(.28f+.184f*j))+f*(.092f+.004f*j);
                patch(p,x*.037f,up*(height*.101f),placket);
                if(shoe!=Dock)for(float s:{-1.f,1.f})
                    patch(p+f*(.004f+s*.001f),x*.031f+up*(s*height*.051f),up*.004f,trim);
            }
        } else wrap(ankle,top,.081f,upper,.98f,body,false,3);
        wrap(between(ankle,knee,h-.044f),top,upper+.005f,upper+.006f,1.03f,trim,detail,3);
        if(detail) {
            const V3 tab=top-up*.039f+x*(side*upper);
            block(tab,x*.009f,up*.031f,f*.026f,rubber);
            patch(tab+x*(side*.011f),f*.018f,up*.014f,trim);
        }
        if(detail && (shoe==Signal || shoe==wear::Courier || shoe==wear::Furnace))
            for(int i=0;i<(shoe==wear::Courier?1:2);++i) {
                const float t=.16f+i*.15f;
                wrap(between(ankle,knee,t),between(ankle,knee,t+.062f),.101f,.102f,1,trim,false,3);
            }
    }
}
