// Included inside Study. No copies of the container geometry or textures.
// The printed shell uses its original UVs, including the lining on the open
// mesh. Weathering on the other two is a colour wash over the original cloth.
    static constexpr Color fitGreen{.483f,1.f,.296f},leather{.244f,.137f,.094f},
                           flax{.643f,.54f,.394f},thread{.423f,.313f,.214f};
    // A gathered gusset runs from the original rear seam into the load.
    // Anchor both ends on every pose so even a swinging pack has no flat
    // back panel visible between the canvas and its straps.
    void gusset(const Parcel &bag,const vector<V3> &rim,V3 base) {
        if(bag.caught<.79f || rim.empty())return;
        const auto &p=bag.mount;
        const bool field=bag.type==Pool::Field;
        const V3 normal=field?p.z:p.y;
        const auto load=porterJoints().load;
        V3 seat=load.at(0,.657f,-.086f);
        float tighten=smooth((bag.caught-.79f)/.21f);
        struct Row {V3 edge,fold,inner,n;};
        auto point=[&](int i) {
            V3 a=rim[i],edge=base+(p.x*a.x+p.y*a.y+p.z*a.z)*bag.size;
            V3 radius=(p.x*a.x+(field?p.y*(a.y-.15f):p.z*a.z))*bag.size;
            V3 lateral=V3::unit(radius);
            float puff=(.032f+.023f*std::sin(i*4.12f+.33f*breath))*tighten;
            V3 lip=edge+lateral*.009f;
            V3 fold=lip+lateral*puff-normal*(tighten*(.115f+.22f*puff));
            V3 inner=lip+((seat+radius*1.044f)-lip)*(.76f*tighten);
            return Row{lip,fold,inner,lateral};
        };
        auto b=point(int(rim.size())-1);
        for(int i=0;i<int(rim.size());++i) {
            auto a=point(i);
            auto n=V3::unit(a.n+b.n);
            float tone=.805f+.091f*std::sin(10.5f*i);
            s.strip(a.edge,b.edge,b.fold,a.fold,n,thread*tone,13);
            s.strip(a.fold,b.fold,b.inner,a.inner,n,flax*tone*.841f,13);
            if(detail) {
                auto d=(b.edge-a.edge);
                V3 hem=normal*.013f;
                s.strip(a.edge-hem,b.edge-hem,b.edge+hem,a.edge+hem,n,leather);
                V3 x=a.edge+d*.24f+n*.014f;
                s.strip(x,x+d*.35f,x+d*.35f+normal*.011f,x+normal*.011f,n,flax);
                x=a.fold+n*.009f;
                s.face(x,x+(b.fold-a.fold)*.236f,x+(a.inner-a.fold)*.56f,n,leather*.663f);
            }
            b=a;
        }
    }
    void stolen(const Parcel &bag) {
        const auto &p=bag.mount;
        auto rotate=[&](V3 v){return p.x*v.x+p.y*v.y+p.z*v.z;};
        const auto &model=r.finds.models[surfaceItems+int(bag.type)][bag.open];
        const auto &mesh=model.detail[detail?0:1];
        const auto &seams=model.seams[detail?0:1];
        const V3 base=p.c-p.y*(bag.halfHeight()*bag.size);
        bool field=bag.type==Pool::Field,duffel=bag.type==Pool::Duffel;
        const V3 pin=field?V3{0,.29526f,-.09334f}:V3{0,.15912f,-.22272f};
        const float gap=clamp(bag.aperture,0.f,1.f);
        const float angle=-(field?1.713f:1.402f)*gap;
        const float cs=std::cos(angle),sn=std::sin(angle);
        auto hinge=[&](V3 v){return V3{v.x,v.y*cs-v.z*sn,v.z*cs+v.y*sn};};
        auto at=[&](V3 v){return base+rotate(v)*bag.size;};
        auto lift=[&](V3 v){return at(pin+hinge(v-pin));};
        for(size_t i=0;i<mesh.size();++i) {
            const auto &v=mesh[i];
            Color c=v.c;
            V3 pos=v.p,n=v.n;
            if(duffel) {
                c=c*(1-.23f*bag.caught);
                if(bag.open) {
                    // Draw both lips together. The bottom and handles stay
                    // at full width regardless of how far the zip has run.
                    float pinch=smooth((pos.y-.131f)/.083f)*(1-gap)*.91f;
                    pos.z*=1-pinch;
                    pos.y+=pinch*.029f;
                }
            } else if(gap>0 && seams.lid[i/3]) {
                pos=pin+hinge(pos-pin);
                n=hinge(n);
            }
            if(v.material==13 && !duffel) {
                float w=bag.caught;
                const float shade=.28f*c.x+.54f*c.y+.18f*c.z;
                bool hardware=c.x>.81f && c.y>.49f;
                auto tint=hardware ? brass*shade:
                          c.x>c.y*1.43f ? leather*1.13f:
                          field ? Color{.516f,.849f,.899f}*shade:
                          Color{1.44f,1.052f,.791f}*shade;
                c=c*(1-w)+tint*w;
            }
            r.data.push_back({at(pos),c,rotate(n),v.material,v.paint});
        }
        gusset(bag,seams.rim,base);
        if(bag.type==Pool::Suitcase && bag.caught>.97f) {
            V3 normal=rotate(hinge(Y));
            for(float dir:{-1.f,1.f}) {
                V3 end=lift({.194f*dir,.258f,-.231f}),start=lift({.194f*dir,.258f,.231f});
                webbing(start,end,p.x*.028f,normal,true);
                webbing(end,lift({.194f*dir,.158f,-.231f}),p.x*.028f,rotate(hinge(Z))*-1);
            }
        }
        if(bag.caught<1 && unpack>.098f) {
            // Two cords tighten on the floor bag before the harness clears
            // the opening. Neither end can drift off as the load pivots.
            const float tension=smooth((unpack-.096f)*12)*smooth((1-bag.caught)*11);
            for(float sign:{-1.f,1.f}) {
                V3 root=base+p.x*(sign*bag.size*.211f)+p.z*(.062f*bag.size);
                V3 end=porterJoints().load.at(sign*.36f,.612f,.209f);
                V3 joint=root+(end-root)*.27f+V3{sign*.156f,.052f,.112f};
                rope(root,joint,(joint+end)*.5f,end,.017f*tension);
            }
        }
        if(gap<.138f || dead || bag.caught<.74f)return;
        // The unzipping lips occlude the first glints, then individual
        // eyes wake from left to right. Even at full gape they stay inside.
        float y=field?.294f:duffel?.193f:.167f;
        float size=field?.22f:duffel?.281f:.298f;
        float depth=field?.092f:duffel?.069f*gap:.193f;
        V3 deep=at({0,y,0});
        V3 face=V3::unit(p.y+p.z*(field?.521f:.167f));
        V3 up=V3::unit(V3::cross(face,p.x));
        s.strip(deep-p.x*size-p.z*depth,deep-p.x*size+p.z*depth,
                deep+p.x*size+p.z*depth,deep+p.x*size-p.z*depth,p.y,voidInk*.46f);
        const int count=field?3:duffel?5:7;
        for(int i=0;i<count;i++) {
            float show=smooth((gap-.142f-.042f*i)*2.3f);
            if(show<.04f)continue;
            float x=(i-.5f*(count-1))*(field?.121f:duffel?.096f:.078f);
            float h=y+.007f+.017f*show,z=depth*(.257f+.44f*std::sin(i*4.21f));
            peep(at({x,h,z}),p.x,up,face,(field?.043f:duffel?.039f:.042f)*show,19+i+field*6);
        }
    }
    void peep(V3 c,V3 right,V3 up,V3 face,float radius,int i) {
        float blink=eyeOpen(t+.074f*std::sin(13.6f*i),i%15,15,3.52f+.051f*(i%4));
        const float high=radius*(.45f+.106f*std::cos(3.18f*i));
        const Color signal=fitGreen*(.759f+.175f*std::sin(i*1.18f));
        // The black lining already surrounds each tiny eye. Only the
        // inner lids and moving pupil are visible close to the opening.
        if(detail) {
            float lock=std::max(act,investigate);
            Vec aim{.681f*gaze+.316f*(1-lock)*std::sin(t*2.68f+.74f*i),
                    -.39f*lock+.28f*std::sin(t*1.73f+8.41f*i)};
            eye(s,c,right,up,face,radius,high,aim,dead?.03f:blink,signal,green*.417f,false,!dead,true);
        } else if(!dead && blink>.013f) {
            V3 w=right*radius,h=up*(high*blink),tip=c+face*(radius*.256f);
            s.face(c-w,c+h,tip,face,signal,1);
            s.face(c+h,c+w,tip,face,signal,1);
            s.face(c+w,c-h,tip,face,signal,1);
            s.face(c-h,c-w,tip,face,signal,1);
        }
    }
    void webbing(V3 a,V3 b,V3 width,V3 normal,bool clasp=false) {
        s.strip(a-width,a+width,b+width,b-width,normal,leather,13);
        if(!detail)return;
        for(float sign:{-1.f,1.f}) {
            V3 edge=width*(sign*.819f)+normal*.003f;
            s.strip(a+edge,b+edge,b+edge+width*.064f,a+edge+width*.064f,normal,flax);
        }
        if(!clasp)return;
        V3 mid=(a+b)*.5f+normal*.008f,w=width*1.3f,h=V3::unit(b-a)*.051f;
        // Stamped rectangular frame with a hole through the middle. The
        // tongue sits proud of the fabric without five lengths of tube.
        V3 dw=V3::unit(w)*.008f,dh=V3::unit(h)*.008f;
        for(float sign:{-1.f,1.f}) {
            V3 edge=mid+h*sign,side=mid+w*sign;
            s.strip(edge-w-dh,edge+w-dh,edge+w+dh,edge-w+dh,normal,brass);
            s.strip(side-h-dw+dh,side-h+dw+dh,side+h+dw-dh,side+h-dw-dh,normal,brass);
        }
        s.strip(mid-h-dw+dh,mid-h+dw+dh,mid+h*.4f+dw,mid+h*.4f-dw,normal,ochre);
    }
    void sack(const Axes &frame,float scale,bool back=false) {
        const int rows=detail?16:10,across=detail?(back?16:18):12;
        const int first=detail?4:3,last=detail?13:8;
        constexpr float centre=.17f,span=.564f;
        constexpr float zipStart=centre-span,zipEnd=centre+span;
        const float rx=.568f*scale,ry=.756f*scale,rz=.542f*scale;
        auto twist=[&](float u) {return .067f*std::sin(4*u+t*.39f)+.038f*breath+.056f*u;};
        auto opening=[&](float u) {
            float q=(u-centre)/span;
            float f=std::max(0.f,1.f-q*q);
            return (back?.147f:.172f)*std::pow(f,.817f)*(1+.086f*breath+.312f*act);
        };
        auto surface=[&](float u,float side) {
            // Wrinkles fan out of the zip. Gather the shoulders to a knot,
            // leaving more slack and broad folds in the lower corners.
            float aperture=opening(u);
            float angle=twist(u)+aperture+side*(2*pi-2*aperture);
            float radius=std::pow(std::max(.00024f,1-std::pow(std::abs(u),2.34f)),.391f);
            float gather=smooth((u-.32f)/.586f);
            float pleat=std::sin(21.51f*u+4.14f*std::cos(angle)+2.72f*std::sin(3*angle));
            float fold=1+.017f*pleat+.031f*std::sin(angle*7+5*u)+.029f*std::sin(3*angle-1.53f*u);
            float amp=radius*fold*(1-.196f*u-gather*(.156f+.048f*std::sin(11*angle)));
            float x=rx*amp*std::sin(angle),z=rz*amp*std::cos(angle);
            return frame.at(x,u*ry-.017f*std::cos(6*angle+u*8)*radius,z);
        };
        const Color cloth=back?Color{.421f,.311f,.215f}:Color{.604f,.457f,.326f};
        array<V3,19> lower{},upper{};
        for(int i=0;i<=rows;i++) {
            // Pin a ring at both ends of the zip for either level of
            // detail. The gathered ends each taper to a single point.
            float u=i==0?-1.f:i==rows?1.f:
                    i<first?zipStart-(zipStart+.91f)*(first-i)/(first-1):
                    i>last?zipEnd+(.91f-zipEnd)*(i-last)/(rows-1-last):
                    zipStart+2*span*(i-first)/(last-first);
            if(!i || i==rows)upper.fill(frame.at(0,u*ry,0));
            else {
                for(int j=0;j<across;j++)upper[j]=surface(u,float(j)/across);
                upper[across]=i>first && i<last?surface(u,1):upper[0];
            }
            if(!i){lower=upper;continue;}
            for(int j=0;j<across;j++) {
                V3 a=lower[j],b=lower[j+1],c=upper[j+1],d=upper[j];
                V3 flat=V3::unit(V3::cross((i==1?c:b)-a,d-a));
                V3 radial=V3::unit((a+b+c+d)*.25f-frame.c-frame.y*(ry*(u-.046f)*.49f));
                V3 n=V3::unit(flat*.37f+radial*.63f);
                float stain=.95f+.031f*std::sin(1.72f*i+5.47f*j)+.022f*n.y;
                size_t start=r.data.size();
                if(i>1)s.face(a,b,c,n,cloth*stain,13);
                if(i<rows)s.face(c,d,a,n,cloth*stain,13);
                for(size_t k=start;k<r.data.size();k++)r.data[k].paint=r.data[k].p;
                if(detail && (j<3 || j>across-3) && i>2 && i<rows-1) {
                    V3 lip=(j<3?a:b)+n*.002f;
                    V3 crease=(j<3?b-a:a-b)*(.43f+.321f*std::sin(i*8.154f));
                    s.face(lip,lip+crease+(d-a)*(.81f-u),lip+(d-a)*.09f,n,leather*.804f);
                }
                if(detail && i>1 && (i*13+j*17)%9==0) {
                    V3 x=a+n*.004f;
                    s.face(x,x+(b-a)*.74f,x+(d-a)*.21f,n,thread*.72f);
                }
            }
            // Black gusset behind both rows of teeth, with leather
            // returns that keep the opening deep from oblique angles.
            auto inset=[&](V3 p){return p-frame.z*(.083f*scale);};
            V3 a=lower[0],b=lower[across],c=upper[across],d=upper[0];
            if(i<=first || i>last){lower=upper;continue;}
            if(i>first+1)s.face(inset(a),inset(b),inset(c),frame.z,voidInk*.551f);
            if(i<last)s.face(inset(c),inset(d),inset(a),frame.z,voidInk*.551f);
            for(int edge:{0,across}) {
                const float dir=edge?-1.f:1.f;
                V3 l=lower[edge],h=upper[edge],w=frame.x*(dir*.048f*scale);
                V3 axis=h-l,band=l+frame.z*.011f;
                s.strip(l,h,inset(h),inset(l),frame.x*(-dir),oil*.529f);
                s.strip(band-w*.144f,band+axis-w*.144f,band+axis+w,band+w,frame.z,leather*.49f);
                if(detail) {
                    s.strip(band+w*.51f,band+axis+w*.51f,band+axis+w*.726f,band+w*.726f,frame.z,flax);
                    const int teeth=back?3:4;
                    for(int j=0;j<teeth;j++) {
                        V3 top=band+axis*((j+.13f+(dir>0?.13f:0.f))/teeth)+frame.z*.004f;
                        V3 end=top+axis*(.627f/teeth);
                        s.strip(top-w*.22f,end-w*.22f,end+w*.486f,top+w*.486f,frame.z,
                                (j+i)%5?Color{1.f,.765f,.466f}:brass);
                    }
                    V3 trim=band+w+frame.z*.003f;
                    s.strip(trim,trim+axis,trim+axis+w*.32f,trim+w*.32f,frame.z,thread);
                } else {
                    // Teeth run together at distance. Match their average
                    // colour so the zip stays visible when the mesh changes.
                    V3 rail=band-w*.144f+frame.z*.004f;
                    s.strip(rail,rail+axis,rail+axis+w*.63f,rail+w*.63f,frame.z,brass);
                }
            }
            lower=upper;
        }
        // The bright eyes are recessed in the actual slit. Different
        // depths let the lining and teeth occlude them as he turns.
        for(int i=0;i<(back?7:13);i++) {
            float u=-.292f+i*(back?.151f:.075f);
            V3 right=surface(u,0),left=surface(u,1);
            float side=.5f+(i%2?-.208f:.213f)+.079f*std::sin(i*2.12f);
            V3 p=left*(1-side)+right*side-frame.z*(scale*(.034f+.017f*std::sin(i*4.83f)));
            const float size=scale*(.032f+.006f*std::sin(4.23f*i))*(1-.48f*std::abs(u-.14f));
            peep(p,V3::unit(frame.x+frame.y*.265f),V3::unit(frame.y-frame.x*.265f),
                 frame.z,size,i+back*3);
        }
        // Lay the bindings against the same animated cloth as the zip.
        // The darker return runs behind the strands at the bottom of the loop.
        auto tie=[&](float u,float side,float height) {
            V3 point=surface(u,side);
            V3 out=V3::unit(point-frame.c-frame.y*(u*ry*.59f));
            return point+out*height;
        };
        if (!back) {
            const int count=detail ? 14 : 8;
            for(int j=0;j<2;j++) {
                V3 last;
                for(int i=0;i<=count;i++) {
                    const float v=2*pi*i/count;
                    float u=.31f+(.477f+.045f*j)*std::cos(v);
                    float side=.886f+.052f*std::sin(v)-.013f*j;
                    const auto next=tie(u,side,.026f+.036f*std::sin(v*.5f));
                    if (i) {
                        s.section(last,next,.027f,.027f,1,i%2 ? flax*.847f : thread,detail?4:3,0,13);
                        if (detail) {
                            auto h=V3::unit(V3::cross(next-last,frame.z))*.019f;
                            auto edge=frame.z*.024f;
                            s.strip(last-h+edge,next+h+edge,next+h+edge*1.18f,last-h+edge*1.18f,frame.z,flax);
                        }
                    }
                    last=next;
                }
            }
            if(detail)for(int j=0;j<3;j++) {
                float at=.61f+j*.031f;
                s.section(tie(at,.903f,.067f),tie(at,.819f,.072f),.013f,.014f,1,
                          j==1?brass:leather,4,0,13);
            }
        }
        // A canvas strap goes over the crown and down to the bottom seam.
        // Unlike a straight chord, it stays visible on the bulging sack.
        for(float sign:{-1.f,1.f}) {
            if(!back && sign<0)continue;
            const int count=detail ? 12 : 8;
            V3 last;
            for(int i=0;i<=count;++i) {
                float v=float(i)/count, u=.958f-1.88f*v;
                float side=(sign<0?1.f:0.f)+sign*(.101f+.041f*v+.015f*std::cos(v*5.06f));
                V3 next=tie(u,side,.016f);
                if(i) {
                    V3 across=V3::unit(V3::cross(frame.y,next-frame.c));
                    V3 n=V3::unit((next+last)*.5f-frame.c);
                    webbing(last,next,across*.039f,n,i==count/2);
                }
                last=next;
            }
        }
        // Folded metal slider, ring and a separate stamped tab. Keep the
        // opening through the end of the pull visible in silhouette.
        V3 tongue=(surface(-.364f,0)+surface(-.364f,1))*.5f+frame.z*.046f;
        const V3 drag=V3::unit(frame.y*(-1)+frame.x*(.147f*std::sin(4.85f*t)*walk-.163f+.417f*shift)
                                      +frame.z*(.41f+.206f*act));
        V3 side=V3::unit(V3::cross(frame.z,drag)),brightSide=V3::unit(V3::cross(drag,side));
        const Color alloy{.982f,.712f,.407f};
        auto tab=[&](float x,float y,float z=0.f) {
            return tongue+(side*x+drag*y+brightSide*z)*scale;
        };
        s.section(tab(0,-.043f),tab(0,.023f),.046f,.037f,.73f,brass,detail?6:4,3);
        s.section(tab(-.041f,.003f,.02f),tab(.041f,.003f,.02f),.014f,.014f,1,alloy,detail?4:3,3);
        for(float hand:{-1.f,1.f}) {
            s.section(tab(hand*.019f,.006f,.026f),tab(hand*.034f,.146f,.027f),.011f,.015f,1,alloy,detail?4:3);
        }
        s.section(tab(-.031f,.148f,.027f),tab(.031f,.148f,.027f),.016f,.016f,1,alloy,detail?4:3);
        s.strip(tab(-.021f,.02f,.029f),tab(.021f,.02f,.029f),
                tab(.028f,.086f,.029f),tab(-.028f,.086f,.029f),brightSide,brass);
        if(detail)s.section(tab(-.028f,.086f,.028f),tab(.028f,.086f,.028f),.009f,.009f,1,alloy,4);
    }
    void bedroll(const Axes &load) {
        Axes bed=sling(load.at(-.305f,1.496f,.088f),.467f+.134f*shift,.06f,.194f-.071f*investigate);
        V3 tip=bed.x*.428f;
        const int facets=detail?12:8;
        s.section(bed.c-tip,bed.c+tip,.173f,.174f,1,canvas*1.4f,facets,3,13);
        for(float sign:{-1.f,1.f}) {
            auto edge=bed.c+tip*sign;
            auto buckle=bed.c+bed.x*(sign*.267f);
            s.section(buckle-bed.x*.041f,buckle+bed.x*.041f,.181f,.183f,1,leather,facets,0,13);
            if(!detail)continue;
            rollEnd(edge,bed,sign);
            V3 web=buckle+bed.z*.181f;
            webbing(web-bed.y*.078f,web+bed.y*.072f,bed.x*.034f,bed.z,true);
        }
    }
    void rollEnd(V3 edge,const Axes &bed,float sign) {
        V3 normal=bed.x*sign;
        edge=edge+normal*.003f;
        // The spiral is ink on the flat cut end of the blanket. Share
        // the edges of its strokes so the line stays continuous.
        V3 last=edge,width=bed.z*.007f;
        for(int i=1;i<=32;i++) {
            float a=i*(pi/6.f),rad=.159f*i/32;
            V3 dir=bed.y*std::sin(a)+bed.z*std::cos(a);
            V3 q=edge+dir*rad,w=dir*.007f;
            s.strip(last-width,last+width,q+w,q-w,normal,oil*.725f);
            last=q;width=w;
        }
    }
    void rope(V3 a,V3 b,V3 c,V3 d,float radius) {
        V3 prev=a;
        const int n=detail?8:5;
        for(int i=1;i<=n;i++) {
            const float u=float(i)/n,f=1-u;
            V3 p=a*(f*f*f)+b*(3*f*f*u)+c*(3*f*u*u)+d*(u*u*u);
            s.section(prev,p,radius,radius,1,i%2?thread:thread*1.192f,detail?4:3,0,13);
            if(detail) {
                V3 off=V3::unit(V3::cross(p-prev,Z))*radius;
                s.strip(prev-off+Z*.019f,p+off+Z*.019f,p+off+Z*.023f,prev-off+Z*.023f,Z,ochre);
            }
            prev=p;
        }
    }
    void lastTag(const Axes &load,const Parcel &duffel) {
        V3 mount=duffel.mount.at(.12f,.154f,.186f);
        float swing=.061f*shift+.03f*std::sin(t*3.71f)+.092f*act;
        V3 hinge=mount+V3{swing,-.224f,.037f};
        V3 dip=V3::unit(V3{swing,-.41f,.031f});
        s.section(mount,hinge,.009f,.009f,1,oil,3);
        const int facets=detail?6:4;
        s.section(hinge,hinge+dip*.242f,.027f,.028f,1,green,facets,3);
        s.section(hinge+dip*.03f,hinge+dip*.216f,.029f,.031f,1,fitGreen*(dead?.36f:.814f),
                  facets,0,dead?0:1);
        V3 tag=load.at(.421f,.461f,.667f);
        auto pt=[&](float x,float y){return tag+V3{x-.22f*y+swing*4*y,y,-.31f*y};};
        s.strip(pt(-.055f,0),pt(.055f,0),pt(.055f,-.208f),pt(-.055f,-.208f),Z,vellum,13);
        if(!detail)return;
        for(int i=0;i<6;i++) {
            float y=-.07f-.017f*i;
            V3 bias{0,0,.003f};
            s.strip(pt(-.036f,y)+bias,pt(.034f,y)+bias,pt(.034f,y-.006f)+bias,
                    pt(-.036f,y-.006f)+bias,Z,i<2?crimson:oil);
        }
        disk(s,pt(0,-.024f)+Z*.005f,X*.012f,Y*.012f,Z,oil,6);
        rope(pt(0,-.015f),tag+Y*.15f,load.at(.38f,.5f,.381f),load.at(.42f,.51f,.311f),.009f);
    }
    void porterClaw(V3 elbow,V3 wrist,float sign) {
        const float shut=std::max(fists,.416f*stroke(sign));
        V3 forward=V3::unit(wrist-elbow);
        V3 right=V3::unit(V3::cross(forward,V3{0,.082f,1}));
        V3 across=V3::unit(V3::cross(right,forward));
        V3 palm=wrist+forward*(.143f-.032f*shut);
        r.anatomy.limb(r.data,Anatomy::Palm,detail,wrist,palm,across,.116f+.064f*shut,.119f+.043f*shut);
        float curl=1.024f*shut;
        const int facets=detail?4:3;
        for(int n=0;n<4;n++) {
            float spread=(n-1.5f)*.055f;
            V3 base=palm+right*spread;
            V3 knuckle=base+forward*(.126f-.043f*shut)+right*(spread*(.58f-.51f*shut))
                           +across*(.025f+.038f*shut);
            V3 joint=knuckle+forward*(.114f-.166f*curl)+across*(.043f+.053f*curl);
            V3 tip=joint+forward*(.061f-.177f*curl)+across*(-.057f*curl+.019f)-right*(sign*.019f);
            float width=.019f+.014f*shut;
            s.section(base,knuckle,width*1.14f,width,1,brass,facets,3);
            s.section(knuckle,joint,width,.017f,1,jaw*.73f,facets,2);
            s.section(joint,tip,.021f,.003f,1,flax*1.359f,facets,2);
        }
        V3 thumb=palm+right*(sign*.137f)+across*.073f;
        s.section(wrist,thumb,.041f,.035f,1,brass,facets,3);
        s.section(thumb,thumb+forward*.073f-right*(sign*(.062f+.115f*shut)),
                  .039f,.013f,1,jaw*.83f,facets,2);
    }
    void porter() {
        const auto [load,hood]=porterJoints();
        if(!dead && unpack<.169f && bait!=Pool::Search) {
            // The rest of the load is still completely below the floor.
            stolen(parcel(load,bait==Pool::Duffel?0:bait==Pool::Suitcase?1:2));
            return;
        }
        legs(load,.181f,.694f,true,.093f,-1);
        brace(load.at(0,1.312f,-.025f),load.at(-.094f,.124f,.467f),.284f);
        if(dead) {
            const V3 centre=load.at(0,.627f,-.033f);
            rig.carrier={centre.x,centre.y,centre.z};
        }
        rags(Axes(load.at(0,.346f,-.068f),0,-.075f),.449f,.376f,.438f,thread*.776f,19);
        sack(hood,1);
        sack(sling(load.at(-.066f,.578f,-.246f),pi+.196f*shift,.16f,-.239f+.13f*shift),.964f,true);
        for(float sign:{-1.f,1.f}) {
            auto [root,elbow,hand]=porterArm(load,sign);
            size_t arm=r.data.size();
            bone(root,elbow,.684f);
            bone(elbow,hand,.576f);
            porterClaw(elbow,hand,sign);
            limb(arm,2+(sign>0),root,elbow,hand,.147f);
            V3 shoulder=load.at(sign*.261f,1.35f,-.167f);
            V3 clasp=load.at(sign*.443f,.589f,.395f);
            V3 bottom=load.at(sign*.348f,.025f,.355f);
            webbing(shoulder,clasp,load.x*.052f,load.z,true);
            webbing(clasp,bottom,load.x*.047f,load.z,true);
            V3 turn=load.at(sign*.414f,.716f,-.586f);
            webbing(shoulder,turn,load.x*.051f,load.z*-1);
            webbing(turn,load.at(sign*.287f,.034f,-.436f),load.x*.05f,load.z*-1,true);
            if(detail) {
                rope(root,load.at(sign*.781f,.454f,.013f),load.at(sign*.846f,.142f,-.249f),
                     load.at(sign*.212f,.071f,-.176f),.018f);
                for(int j=0;j<4;j++)
                    ribbon(load.at(sign*(.517f-.073f*j),.167f,-.144f+.117f*j),
                           .289f+.106f*std::sin(8*j+sign),t*3+j,oil,.016f);
            }
        }
        const auto duffel=parcel(load,0);
        for(int i=0;i<4;i++) {
            const size_t from=r.data.size();
            stolen(i?parcel(load,i):duffel);
            if(bags)(*bags)[i]={from,r.data.size()};
        }
        bedroll(load);
        V3 knot=load.at(-.273f,1.152f,.414f);
        rope(load.at(.172f,1.366f,.18f),load.at(-.121f,1.384f,.462f),knot+Y*.071f,knot,.036f);
        s.section(knot-X*.047f,knot+X*.055f,.042f,.05f,1,flax*.86f,detail?6:4,3);
        rope(knot,load.at(-.697f,1.344f,.081f),load.at(-.801f,1.114f,-.704f),
             load.at(.253f,.947f,-.578f),.033f);
        if(duffel.caught>.94f)lastTag(load,duffel);
    }
