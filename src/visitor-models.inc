// Included in Study. Coordinates in metres, Y up, Z forward.
    void phosphor(const Axes &tv,float age) {
        const Color glass{.031f,.108f,.115f};
        const Color glow=wind>.67f || attack>.36f ? pink : mint;
        auto line=[&](float x,float y,float w,float h,float depth,Color c,float emission=0) {
            s.strip(tv.at(x-w,y-h,depth),tv.at(x+w,y-h,depth),
                    tv.at(x+w,y+h,depth),tv.at(x-w,y+h,depth),tv.z,c,emission);
        };
        line(0,.025f,.214f,.121f,.249f,glass);
        if(dead) {line(0,.023f,.149f,.002f,.253f,steel);return;}
        // The same sitter at different ages. Lines slip sideways while
        // the glass stays put. No camera flashes or full-screen strobes.
        float eye=.043f+.008f*age;
        float chin=-.045f-.017f*age;
        float shear=std::sin(t*6.1f)*.014f;
        float cry=std::max(attack,.52f*wind);
        V3 head=tv.at(shear,.026f,.252f);
        disk(s,head,tv.x*(.079f+.014f*age),tv.y*(.096f+.014f*age),tv.z,glow*.63f,16,1);
        disk(s,tv.at(shear-.012f,-.081f,.251f),tv.x*.147f,tv.y*.014f,tv.z,glow*.48f,12,1);
        for(float sign:{-1.f,1.f}) {
            float offset=sign*(.04f+.005f*age)+shear;
            float squint=.93f-.83f*std::pow(std::max(0.f,std::cos(t*1.956f+.19f*sign)),216.f);
            disk(s,tv.at(offset,eye,.255f),tv.x*.027f,tv.y*(.014f*squint),tv.z,voidInk,8);
            line(offset+.014f*gaze,eye,.0059f,.007f*squint,.258f,glow,1);
            line(offset,eye+.022f,.027f,.0044f,.255f,oil);
            if(age>.49f) {
                line(offset,eye-.019f,.017f,.0028f,.255f,oil);
                line(offset,eye+.042f,.028f,.0019f,.255f,oil);
            }
        }
        line(shear-.009f,.011f,.005f,.016f,.256f,green);
        disk(s,tv.at(shear+.005f,chin+.029f,.255f),tv.x*.032f,tv.y*(.006f+cry*.027f),tv.z,voidInk,12);
        if(detail)for(int i=0;i<14;i++) {
            float y=.023f+(i-6)*.015f;
            if(std::abs(y-eye)<.014f)continue;
            float phase=std::sin(i*58.31f+std::floor(17*t)*.469f);
            line(0,y,.202f,.0016f,.261f,phase>.92f?glow*.42f:glass,phase>.92f);
            if(phase>.64f)line(phase*.155f-.039f,y,.048f,.003f,.263f,pink*.57f,1);
        }
        line(0,-.079f+.212f*loop(t*.85f),.188f,.0019f,.266f,glow*.77f,1);
    }
    void operatorModel() {
        constexpr Color drills{.214f,.237f,.371f},bib{.552f,.535f,.343f},rubber{.081f,.063f,.114f};
        const auto joints=operatorJoints();
        const auto &hip=joints.hip,&body=joints.body,&tv=joints.tv;
        float clearance[2]{};
        for(float sign:{-1.f,1.f}) {
            const auto [root,knee,ankle,foot]=operatorLeg(hip,sign);
            // Project into the coat frame. During a running step the raised
            // ankle can be farther in front of the hem than the kneecap.
            const float y=dot(knee-body.c,body.y),z=dot(knee-body.c,body.z);
            const float shin=clamp((y+.48f)/std::max(.01f,dot(knee-ankle,body.y)),0.f,1.f);
            clearance[sign>0]=z+.186f+std::max(0.f,shin*dot(ankle-knee,body.z));
            size_t leg=r.data.size();
            s.section(root,knee,.144f,.121f,1.03f,drills,detail?7:5,3);
            s.section(knee,ankle,.127f,.094f,1.14f,drills*.79f,detail?7:5,3);
            for(int j=0;j<(detail?3:1);j++) {
                float u=.072f*j;
                V3 low=knee+(ankle-knee)*u;
                s.section(low,low+(ankle-knee)*.095f,.138f-u*.13f,.12f,1.04f,drills*(j%2?.88f:.69f),detail?6:5,3);
            }
            part(Anatomy::Boot,Axes(foot,sign*.134f),{.154f,.287f,.195f},rubber);
            limb(leg,sign>0,root,knee,ankle,.158f);
        }
        part(Anatomy::Coat,body,{.321f,.73f,.226f},drills);
        V3 nape=body.at(0,.738f,.015f);
        s.section(nape-body.y*.113f,nape+body.y*.138f,.112f,.085f,1,rubber,detail?8:5,3);
        // Shape the apron over the leading knee on each side. Pelvis yaw
        // and a raised thigh both change where the fabric leaves the leg.
        auto apron=[&](float x,float u) {
            const float w=.199f+.114f*u;
            // The pleat spans the middle of the bib. Interpolating only
            // between two knees lets the leading shin pierce the centre.
            float over=std::max(clearance[0]*smooth((1-x)*1.08f),
                                clearance[1]*smooth((1+x)*1.08f));
            float depth=.241f-.029f*x*x+.077f*u+.018f*breath*u*u;
            depth+=smooth((u-.304f)/.35f)*std::max(0.f,over-depth);
            float hem=u*u*(.013f*std::sin(7.5f*x+.4f*breath)+.051f*shift*x);
            return body.at(w*x,.61f-1.016f*u+hem,depth);
        };
        auto trim=[&](float x,float u){return apron(x,u)+body.z*.013f;};
        const int cols=detail?8:4,rows=detail?6:4;
        V3 column[7];
        for(int j=0;j<=rows;j++)column[j]=apron(-1,float(j)/rows);
        for(int i=0;i<cols;++i) {
            float x=2.f*i/cols-1,z=x+2.f/cols;
            V3 lower=apron(z,0);
            for(int j=0;j<rows;++j) {
                float a=float(j)/rows,b=float(j+1)/rows;
                V3 upper=apron(z,b);
                s.strip(column[j],lower,upper,column[j+1],body.z,bib*(i%2?.94f:.86f));
                column[j]=lower;
                lower=upper;
                if(!j || !detail)continue;
                if(i==0 || i==4)r.beam(trim(x,a),trim(x,b),.0037f,canvas*.86f);
            }
            column[rows]=lower;
            r.beam(trim(x,.966f),trim(z,.966f),.005f,canvas);
            r.beam(trim(x,.423f),trim(z,.423f),.029f,rubber);
            if(detail) {
                r.beam(trim(x,.435f)+body.z*.022f,trim(z,.435f)+body.z*.022f,.004f,brass);
                if(i==4 || i==6)r.beam(trim(x,.58f),trim(x,.854f),.006f,canvas*.77f);
                if(i==4 || i==5)r.beam(trim(x,.854f),trim(z,.854f),.005f,canvas);
                if(i>=4 && i<6)r.beam(trim(x,.593f),trim(z,.593f),.009f,canvas);
            }
        }
        // A crossed beam loses one face parallel to the belt in the
        // neutral pose. Keep the buckle plates in the moving bib frame.
        auto clasp=[&](V3 centre,float width,float height,Color colour) {
            V3 w=body.x*width,h=body.y*height;
            s.strip(centre-w-h,centre+w-h,centre+w+h,centre-w+h,body.z,colour);
        };
        const V3 buckle=trim(0,.422f)+body.z*.035f;
        clasp(buckle,.061f,.022f,brass);
        clasp(buckle+body.z*.003f,.047f,.012f,rubber);
        for(float side:{-1.f,1.f}) {
            V3 key=trim(.721f+side*.106f,.43f)+body.z*.038f;
            V3 tip=key-Y*.159f+Z*(.027f*std::sin(t*4+side))+
                X*(.069f*shift+.029f*side);
            s.section(key,tip,.036f,.034f,1,brass,detail?6:4,3);
            if(detail)s.section(key*.82f+tip*.18f,key*.73f+tip*.27f,.039f,.04f,1,rubber,7);
        }
        for(float sign:{-1.f,1.f}) {
            const auto [shoulder,elbow,fist]=operatorArm(body,sign);
            V3 buckle=apron(sign*.762f,.059f)+body.z*.014f;
            r.beam(body.at(.148f*sign,.723f,-.041f),buckle,.045f,rubber);
            clasp(buckle+body.z*.023f,.038f,.025f,brass);
            size_t arm=r.data.size();
            s.section(shoulder,elbow,.125f,.092f,1,drills,detail?7:5,3);
            V3 crease=elbow*.86f+fist*.14f;
            s.section(elbow,crease,.121f,.099f,1,drills*1.21f,detail?6:5,3);
            s.section(crease,fist,.079f,.056f,1,brass*.81f,detail?6:4,3);
            V3 cuff=fist*.74f+elbow*.26f;
            s.section(cuff,fist,.077f,.061f,1,rubber,detail?6:4,3);
            s.section(fist-Y*.077f,fist+Y*.071f,.067f,.059f,1,rubber,detail?6:4,3);
            if(sign<0) {
                const auto [a,b]=operatorReceiver(fist);
                const V3 plug=trim(-.791f,.431f);
                float slack=.364f+.116f*wind;
                if(dead)lead={a,b,plug,slack};
                else {
                    handsetGrip(s,a,b,{.93f,.01f,.32f},gold,detail);
                    phoneCord(s,a,plug,slack,rust,detail?10:0,t*4);
                }
                if(float reach=operatorReach();reach>.1f) {
                    const float arc=smooth(reach*1.54f);
                    const V3 tip=b+(V3{0,.264f,reach}-b)*arc;
                    phoneCord(s,b,tip,.084f*arc,pink,detail?12:0,t*12);
                    s.section(tip,tip+Z*.12f,.049f,.026f,1,brass,6,3,1);
                }
            }
            limb(arm,2+(sign>0),shoulder,elbow,fist,sign<0?.189f:.106f);
        }
        s.section(body.at(0,.141f,-.018f),body.at(0,.204f,-.018f),.331f,.324f,.816f,rubber,detail?10:7,3);
        brace(tv.c,body.at(0,.09f,.157f),.257f);
        part(Anatomy::Cathode,tv,{.29f,.225f,.263f},vellum);
        phosphor(tv,std::floor(loop(t*.139f)*4)/3);
        // Four converging scan corners belong to the tilted glass.
        if(!dead && wind>.06f)for(float side:{-1.f,1.f})for(float up:{-1.f,1.f}) {
            float radius=.212f-.147f*wind;
            V3 p=tv.at(radius*side,.029f+(.119f-.055f*wind)*up,.281f);
            for(V3 d:{tv.x*(-.041f*side),tv.y*(-.035f*up)})
                r.beam(p,p+d,.006f,wind>.66f?pink:mint,1);
        }
        phoneCord(s,tv.at(.233f,-.164f,.15f),trim(.761f,.409f),.194f,rubber,detail?15:0,t*6);
        r.beam(tv.at(-.144f,.208f,0),tv.at(-.255f,.491f,-.024f),.009f,steel);
    }
#include "negative-model.inc"
#include "kiln-model.inc"
    void draw() {
        switch(id) {
        case 11:listener();break;
        case 12:hart();break;
        case 13:porter();break;
        case 14:bell();break;
        case 16:moth();break;
        case 17:collector();break;
        case 18:operatorModel();break;
        case 19:negative();break;
        case 20:ox();break;
        }
    }
