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
              bool shield,bool near,bool detail,int role) {
    using namespace wear;
    const bool helmet=headwear.cover==Cover::Helmet;
    const int slot=helmet?Helmet:Hat;
    const int cap=look.line(slot),lens=look.line(Goggles),mask=look.line(Mask);
    const auto base=palettes[(role+1)%Lines];
    const auto shell=cap?dyed(look,slot):helmet?enamel:base.fabric;
    const auto trim=palettes[cap].trim;
    const auto filter=mask?dyed(look,Mask):base.contrast;
    const auto glass=lens?dyed(look,Goggles):role==1?Color{.31f,.91f,.39f}:role==2?tape:base.glass;
    const auto face=h+f*.137f;
    const FaceFit fit{lens};
    const bool peaked=helmet && (cap==Dispatch || cap==wear::Furnace);
    const bool baseMask=role==0;
    if(baseMask)mould(h,X,y,rubber,{{-.155f,.081f,.087f},{-.086f,.125f,.112f,.007f},{.036f,.128f,.137f},
                        {.1f,.094f,.096f,-.004f}},3,rim);
    headPart(GarmentRange::HeadCover);
    if(helmet) {
        // Low courier shell, salvage bowl, riot peak, receiver, welding
        // hood and faceted composite. The ear shields share the lining.
        const float w=cap==wear::Furnace?.183f:cap==Wraith?.156f:.168f;
        const float lift=cap==Dock?.208f:cap==Signal?.191f:.176f;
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
            const float half=cap==Dispatch?.024f:.011f;
            const auto stripe=(cap==Dock || cap==Wraith)?trim:shell*.66f;
            patch(between(brow,crown,.5f),X*half,(crown-brow)*.5f,stripe);
            patch(between(crown,ridge,.5f),X*half,(ridge-crown)*.5f,stripe);
            patch(between(ridge,top,.5f),X*half,(top-ridge)*.5f,stripe);
            patch(top-f*.044f,X*half,f*-.044f,stripe);
        }
        if(peaked)peak(h,y,f,shell,true,false,cap==wear::Furnace?.034f:.021f);
        for(float side:{-1.f,1.f}) {
            const V3 e=h+X*(side*(w-.019f))-f*.041f;
            const auto out=X*side;
            const bool round=cap==Dock || cap==Signal;
            const auto axis=e+out*(round?.046f:.032f);
            mould(e,y,out,shell*.84f,{{.146f-w,.101f,.092f},{round?.046f:.032f,.078f,round?.075f:.064f}},3);
            if(detail) {
                mould(axis,y,out,tar,{{0,.057f,.057f},{.007f,.051f,.051f}},2);
                if(round) {
                    mould(axis,y,out,trim,{{.006f,.045f,.045f},{.018f,.039f,.039f}},2);
                    if(near)for(int i=-1;i<=1;++i)
                        patch(axis+out*.019f+f*(i*.014f),f*.003f,y*.022f,shell*.29f);
                } else patch(axis+out*.009f,f*.033f,y*.007f,trim);
            }
            if(shield)
                block(h+y*.041f+out*.154f+f*.05f,X*.01f,y*.022f,f*.034f,steel*.68f);
            if(cap==Signal && side<0) {
                wrap(e,e+y*.235f-f*.058f,.012f,.006f,1,tar,false,2);
                block(e+y*.231f-f*.058f,X*.009f,y*.015f,f*.009f,trim);
            }
            if(cap==Wraith) {
                V3 lower=h+X*(side*.126f)+y*.112f-f*.094f;
                wrap(lower,lower-X*(side*.053f)+y*.074f+f*.072f,.035f,.018f,1.51f,shell*.52f,true,3);
            }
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
    } else if(!cap && role==2) {
        rainHat(h,f,y,hood);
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
                }
            }
        } else {
            const float height=lens==Dispatch?.041f:lens==Wraith?.015f:.031f;
            visor(bridge+f*.008f,y,f,.125f,height,.05f,glass,0,near?.008f:0,height*.25f);
            if(detail)visor(bridge+f*.011f+y*(height*.48f),y,f,.111f,.004f,.035f,glass*.46f+enamel*.54f);
            if(lens==Signal && near)for(int j=-2;j<3;++j)
                patch(bridge+X*(.02f*j)+f*(.013f-.004f*std::abs(j)),X*.002f,y*.029f,tar);
        }
    }
    // Fit a short band to the ear cups, or wrap all the way around the
    // skull. The hood has its own lining, which covers both anchor points.
    if(detail && headwear.cover!=Cover::Hood && (lens || role!=3)) {
        headPart(GarmentRange::Head);
        const bool cup=helmet || cap==Signal || (role==3 && headwear.cover==Cover::Bare);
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
        const bool open=!mask && (role==3 || role==4);
        const V3 chin=h-y*(open?.144f:.17f);
        // Wrap both rails around the widest cartridge. The lower return
        // sits under the filters, leaving the centre free for the hose.
        for(float s:{-1.f,1.f}) {
            const auto side=X*s;
            const V3 hinge=h+side*.178f+f*.087f+y*.041f;
            const V3 corner=brow+side*.17f+f*.103f;
            const V3 base=chin+side*(open?.143f:.17f)+f*(open?.083f:.133f);
            auto bar=[&](V3 a,V3 b,float half) {
                block(between(a,b,.5f),(b-a)*(.5f*s),y*half,f*.009f,edge);
            };
            const V3 upper=brow+side*.094f+f*.185f;
            const V3 lower=chin+side*.092f+f*(open?.129f:.202f);
            if(!peaked) {
                bar(brow+f*.201f,upper,.007f);
                bar(upper,corner,.007f);
            }
            if(mask || !baseMask)bar(chin+f*(open?.164f:.229f),lower,.011f);
            bar(lower,base,.011f);
            const V3 pin=hinge+side*.014f;
            wrap(pin,corner,.012f,.012f,1,edge,near,3);
            wrap(pin,base,.016f,.016f,1,edge,true,3);
            mould(hinge,y,side,steel,{{-.01f,.031f,.031f},{.033f,.028f,.028f}},3);
            if(near)mould(hinge,y,side,trim,{{.033f,.016f,.016f},{.04f,.014f,.014f}},2);
        }
    }
    if(!mask)return;
    headPart(GarmentRange::Respirator);
    // Only the front half projects over the jaw. Return the sides into
    // the cheeks before the neck and the shell's padded ear cups.
    constexpr Vec jawLine[]={{-1,0},{-.866f,.5f},{-.5f,.866f},{0,1},{.5f,.866f},{.866f,.5f},{1,0}};
    mould(h,X,y,filter,{{-.15f,.063f,.06f,.057f},{-.108f,.111f,.115f,.036f},
                         {fit.seal(),.12f,.12f,.034f,0,0,1.13f}},3,jawLine);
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

void outerwear(const wear::Outfit &look,const HumanPose &pose,V3 belt,bool vest,bool near,bool detail) {
    using namespace wear;
    const V3 u=pose.up;
    const V3 x=unit(cross(u,pose.front)),f=unit(cross(x,u));
    const V3 chest=between(belt,pose.neck,.58f);
    const int jacket=look.line(Jacket),coat=look.line(Coat),arm=look.line(Armour),rig=look.line(wear::Rig);
    const auto accents=[](int i){return palettes[i].trim;};
    if(jacket) {
        const auto fabric=dyed(look,Jacket);
        const float width=jacket==Dock?.218f:jacket==Wraith?.184f:.203f;
        const float high=jacket==wear::Furnace?.084f:.044f;
        wrap(belt-u*.036f,pose.neck-u*.027f,width,width+.019f,.86f,fabric,near,3);
        wrap(belt-u*.048f,belt+u*high,width+.011f,width+.006f,.91f,palettes[jacket].contrast,near,3);
        if(detail) {
            const V3 zip=chest+f*.184f;
            block(zip,x*.011f,u*.184f,f*.009f,accents(jacket));
            for(float s:{-1.f,1.f}) {
                const V3 pocket=chest+x*(.094f*s)+f*.176f;
                if(jacket==wear::Courier || jacket==Dock || jacket==wear::Furnace)
                    block(pocket,x*.057f,(u+x*(s*.23f))*.067f,f*.015f,fabric*.69f);
                patch(pocket+u*.043f+f*.017f,(x+u*(s*.14f))*.052f,u*.009f,accents(jacket));
            }
        }
        if(jacket==Signal || jacket==Wraith)
            wrap(pose.neck-u*.046f,pose.neck+u*.046f,.204f,.174f,.97f,fabric,near,3);
    }
    if(coat) {
        const auto fabric=dyed(look,Coat);
        // Open panels leave the zip, belt, plate and load carriage visible.
        for(float side:{-1.f,1.f}) {
            V3 a=pose.neck+x*(side*.156f);
            V3 b=belt+x*(side*.167f);
            wrap(a,b,coat==Dock?.1f:.084f,.078f,1.54f,fabric,near,3);
            if(detail) {
                V3 flap=a+f*.142f;
                V3 end=chest+x*(side*.112f)+f*.188f;
                tri(flap+x*(.068f*side),flap-x*(.056f*side),end,f,
                    coat==Dispatch?accents(coat):fabric*1.25f);
                wrap(a+f*.153f,end,.013f,.009f,1,accents(coat),false);
            }
        }
        if(coat==wear::Furnace || coat==Dispatch)
            wrap(pose.neck-u*.041f,pose.neck+u*.028f,.206f,.196f,.92f,fabric,near,3);
    }
    if(vest && arm) {
        const auto shell=dyed(look,Armour);
        const int rows=arm==Wraith?4:arm==Dock?3:arm==wear::Furnace?1:2;
        const float t=.328f/rows;
        for(int i=0;i<rows;++i) {
            const float w=(arm==wear::Furnace?.202f:.171f)-.017f*i/rows;
            const V3 p=belt+u*(.064f+(i+.5f)*t)+f*.193f;
            const auto plate=shell*(1.f-.22f*(i%2));
            // Fold each plate around the ribs. Leave a dark seam under
            // the raised rim so rows stay legible when the dyes match.
            const float wing=w*.26f;
            block(p,x*(w-wing),u*(t*.45f),f*.038f,plate);
            for(float s:{-1.f,1.f}) {
                const auto q=x*(w*s),edge=q*(1-.5f*wing/w);
                block(p+edge-f*.012f,(x-f*(s*.48f))*(wing*.52f),u*(t*.414f),
                      (f+x*(s*.41f))*.032f,plate*.86f);
            }
            if(detail) {
                const auto line=p+f*.039f;
                patch(line-u*(t*.30f),x*(w*.69f),u*.006f,accents(arm));
                if(arm==Signal || arm==Dispatch)
                    patch(line+x*.061f,x*.048f,u*.021f,palettes[arm].contrast);
                for(float s:{-1.f,1.f})patch(line+x*(s*(w*.64f)),x*.006f,u*.006f,tar);
            }
        }
        for(float side:{-1.f,1.f})
            wrap(chest+x*(side*.17f)+f*.143f,pose.neck+x*(side*.16f),.04f,.051f,1.26f,shell,detail,3);
    }
    if(rig) {
        const auto canvas=dyed(look,wear::Rig);
        const float depth=vest?.249f:.207f;
        const V3 front=f*depth;
        const bool crossbody=rig==wear::Courier || rig==Signal;
        for(float side:{-1.f,1.f}) {
            const V3 bottom=belt+x*(side*.148f)+front;
            const V3 strap=pose.neck+x*((crossbody?-side:side)*.164f)+front-u*.035f;
            wrap(strap,pose.neck+x*((crossbody?-side:side)*.164f)-f*.102f,
                 .035f,.041f,.79f,canvas,detail,3);
            wrap(bottom,strap,.035f,.029f,.71f,canvas,detail,3);
            if(detail) {
                const auto buckle=between(bottom,strap,.68f)+f*.019f;
                block(buckle,x*.04f,u*.021f,f*.008f,accents(rig));
                patch(buckle+f*.009f,x*.024f,u*.01f,tar);
            }
        }
        const int pockets=rig==Signal?2:rig==wear::Furnace?5:rig==wear::Courier?3:4;
        const float size=.347f/pockets;
        for(int i=0;i<pockets;++i) {
            const float height=rig==Dock?.066f:rig==Wraith?.043f:.057f;
            V3 centre=belt+front+x*((i-(pockets-1)*.5f)*size)+u*(height+.016f);
            block(centre,x*(size*.45f),u*height,f*.042f,canvas);
            if(!detail)continue;
            block(centre+u*(height*.55f)+f*.039f,x*(size*.45f),u*.019f,f*.009f,canvas*1.29f);
            patch(centre+f*.05f,x*.009f,u*.019f,accents(rig));
        }
    }
}
void uniformLeg(const wear::Outfit &look,V3 hip,V3 knee,V3 ankle,float side,bool detail) {
    using namespace wear;
    const int leg=look.line(Trousers),shoe=look.line(Boots);
    auto &data=out.data;
    if(leg) {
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
