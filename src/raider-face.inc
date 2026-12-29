// Part of Figure. Skull space follows the same pitch and yaw as fitted
// hats. Face, hair, glasses and mouth protection are independent meshes.
static constexpr Color skinTone[raiderCount]={
    {.779f,.459f,.32f},{.531f,.268f,.164f},{.908f,.63f,.449f},
    {.659f,.342f,.205f},{.812f,.545f,.397f}
};
static constexpr Color hairTone[raiderCount]={
    {.097f,.112f,.169f},{.519f,.199f,.125f},{.079f,.204f,.239f},
    {.126f,.09f,.123f},{.829f,.813f,.702f}
};
void features(V3 h,V3 y,V3 f,const wear::Outfit &look,bool covered,bool near,bool detail,float time,float gape=0) {
    const int face=look.choice(wear::Face);
    const Color skin=skinTone[face],line{.075f,.041f,.072f};
    const bool eyes=look.off(wear::Goggles),mouth=look.off(wear::Mask);
    const bool senior=face==4;
    // Each cross-section has flat planes under the eyes. Insets at the
    // temples let lenses and bands sit flush without moving the crown.
    struct Bone {float temple,jaw,chin,lip,slant,brow,nose;Color iris;};
    static constexpr Bone shapes[]={
        {110,96,52,32, 2,21,33,{.184f,.59f,.62f}},
        {109,87,46,36,-1,24,24,{.777f,.457f,.138f}},
        {107,75,36,30, 5,25,25,{.313f,.483f,.304f}},
        {106,83,42,33, 3,23,30,{.497f,.256f,.152f}},
        {109,89,46,34,-3,27,36,{.417f,.532f,.623f}}
    };
    const auto &shape=shapes[face];
    auto pos=[&](float x,float u,float z){return h+(X*x+y*u+f*z)*.001f;};
    const float cheek=shape.temple*.001f;
    const bool lined=!eyes && !mouth;
    const bool hair=look.choice(wear::Hair)<raiderCount;
    const auto crownStart=out.data.size();
    const Color flesh=lined && covered && look.original(wear::Hat)!=3?rubber:skin;
    constexpr Vec profile[]={{-.49f,1},{.49f,1},{.767f,.887f},{.953f,.542f},{1,.058f},{.84f,-.576f},
                             {.453f,-.93f},{0,-1},{-.453f,-.93f},{-.84f,-.576f},{-1,.058f},{-.953f,.542f},{-.767f,.887f}};
    if(detail && (eyes || mouth || !covered)) {
        mould(h,X,y,flesh,{
            {-.136f,shape.chin*.00078f,.04f,.052f,0,0,.76f},
            {-.124f,shape.chin*.001f,.075f,.035f},
            {-.092f,shape.jaw*.001f,.092f,.02f},
            {-.041f,cheek,.111f,.004f},
            {-.015f,cheek,.119f,-.001f,0,0,1.07f},
            {.007f,cheek*.991f,.117f,-.003f,0,0,.86f},
            {.035f,cheek,.122f,-.002f,0,0,1.07f},
            {.077f,cheek*.984f,.112f,-.003f},
            {.111f,.085f,.087f,-.009f},
            {covered?.123f:.136f,.041f,.045f,-.011f}},3,profile);
    } else mould(h,X,y,flesh,{{-.134f,.059f,.073f,.028f},{-.044f,cheek,.113f},
               {.053f,cheek,.117f},{.118f,.079f,.083f}},3);
    // Use the hair roots directly on the skull at the nape and temples.
    // The short cut still has to read under a pair of ear defenders.
    if(hair)for(size_t i=crownStart;i<out.data.size();++i) {
        auto &v=out.data[i];
        const auto p=v.p-h;
        float rise=p.y*y.y+p.z*y.z,depth=p.y*f.y+p.z*f.z;
        if(rise>.074f || (depth<.007f && rise>.002f) ||
           (depth<.086f && rise>.032f && std::abs(p.x)>.052f))
            v.c=hairTone[look.choice(wear::Hair)]*.79f;
    }
    if(lined && (!covered || look.original(wear::Hat)==3)) {
        mould(h,X,y,rubber,{{-.115f,.091f,.114f,.016f},{-.027f,.113f,.129f,.005f},
                             {.047f,.112f,.125f}},3,profile);
    }
    if(!covered || eyes || mouth)for(float s:{-1.f,1.f}) {
        const V3 ear=pos(s*106,-22,1);
        mould(ear,y,X*s,skin,{{-.017f,.047f,.031f},{.008f,.036f,.024f},{.014f,.021f,.017f}},3);
        if(near) {
            patch(ear+X*(s*.015f),f*(-s*.009f),y*.017f,skin*.61f);
            if((face==2 || face==3) && !covered)
                wrap(ear-y*.027f,ear-y*(face==2?.056f:.039f),.005f,.004f,1,brass,false,3);
        }
    }
    if(!detail || (!mouth && !eyes))return;
    // Short tapered strokes are modelled on the brow, lids and lower lip.
    auto stroke=[&](V3 a,V3 b,float left,float right,Color c) {
        const V3 side=unit(cross(f,b-a))*.001f;
        panel(a-side*left,b-side*right,b+side*right,a+side*left,c);
    };
    if(eyes)for(float s:{-1.f,1.f}) {
        const float slope=shape.slant;
        auto eye=[&](float x,float u,float z=0.f) {
            return pos(s*x,u+slope*(x-46)/31,121.4f+z-std::max(0.f,x-51)*.398f);
        };
        const V3 inner=eye(17,-4),outer=eye(78,3),top=eye(46,face==1?11:9);
        const V3 bottom=eye(46,face==1?-12:-10,1.8f);
        const Color ink=senior?Color{.265f,.193f,.173f}:line;
        const float blink=std::fmod(time+face*.671f+1.4f,4.12f);
        if(blink>.117f || time<=0) {
            const V3 tail=eye(63,8);
            const auto white=Color{.966f,.879f,.714f};
            tri(inner,bottom,top,f,white);tri(top,bottom,tail,f,white);tri(tail,bottom,outer,f,white);
            const V3 iris=eye(44,-1,1.9f);
            const float r=face==1?.011f:.0093f;
            wrap(iris-f*.003f,iris,r,r,1,line,true,2);
            wrap(iris,iris+f*.001f,r*.8f,r*.8f,1,shape.iris,true,2);
            patch(iris+f*.0016f+y*.001f,X*(r*.42f),y*(r*.69f),line);
            if(near)patch(iris+f*.002f+y*.004f-X*.003f,X*.0023f,y*.0021f,enamel,1);
            stroke(eye(16,-4,3),eye(45,face==1?11:9,3),1.f,2.7f,ink);
            stroke(eye(45,face==1?11:9,3),eye(63,8,3),2.7f,3.2f,ink);
            stroke(eye(63,8,3),eye(84,3,3),3.2f,.51f,ink);
            stroke(eye(28,-7,2),bottom+f*.001f,.4f,1.f,ink);
            stroke(bottom+f*.001f,eye(77,2,3),.81f,1.68f,ink);
        } else stroke(inner,outer,1.8f,2.1f,ink);
        const float rise=shape.brow;
        stroke(eye(17,rise-5,4),eye(51,rise+3,4),face==0?5:3.5f,4.1f,ink);
        stroke(eye(51,rise+3,4),eye(82,rise,5),4.1f,.65f,ink);
        if(near) {
            stroke(eye(26,12,2),eye(57,15,2),.33f,1,skin*.67f);
            stroke(eye(44,-16),eye(66,-12),.43f,1.1f,skin*.68f);
            if(senior) {
                stroke(eye(29,-17),eye(48,-24),.3f,1.3f,skin*.55f);
                stroke(eye(48,-24),eye(73,-18),1.3f,.17f,skin*.55f);
                stroke(eye(68,-6),eye(88,-8),1.f,.16f,skin*.48f);
            }
        }
    }
    if(mouth) {
        const auto shade=skin*.71f;
        const V3 nose=pos(0,-44,eyes?114+shape.nose:137);
        for(float s:{-1.f,1.f}) {
            const auto edge=pos((face==1?17:13)*s,-51,119);
            const auto wing=pos(9*s,-49,126);
            tri(pos(0,9,116),wing,nose,unit(f+X*(s*.89f)),skin*(s>0?.817f:1.087f));
            tri(pos(0,9,116),edge,wing,unit(f+X*(s*.36f)),skin*.948f);
            tri(nose,wing,pos(0,-55,122),unit(f-y*.44f),shade);
            tri(wing,edge,pos(0,-55,122),unit(f-y*.14f),skin*.76f);
            if(near) {
                stroke(pos(5*s,-52,130),pos(13*s,-51,123),1.21f,.78f,line);
                if(senior)stroke(pos(s*22,-52,116),pos(s*38,-83,115),.6f,1.2f,shade);
            }
        }
        const Color lip=face==0?skin*.76f:Color{skin.x*.83f,skin.y*.435f,skin.z*.63f};
        if(gape>0) {
            // Open the jaw on each contraction. The stream starts inside
            // the dark lip line instead of projecting from a closed face.
            const auto top=pos(0,-80+6*gape,119);
            const auto low=pos(0,-82-21*gape,119);
            for(float s:{-1.f,1.f}) {
                const auto corner=pos(s*shape.lip*(1-.21f*gape),-82-4*gape,116);
                tri(top,corner,low,f,line*.7f);
                stroke(top,corner,2.4f,1.1f,lip);
                stroke(low,corner,3.1f,1.1f,lip);
            }
            return;
        }
        const V3 mid=pos(0,-80,117);
        for(float s:{-1.f,1.f}) {
            const float level=face==1?-78:face==3?-79-3*s:senior?-86:-83;
            const V3 tip=pos(s*shape.lip,level,115);
            tri(mid,tip,pos(0,-89,116),f,lip);
            tri(pos(0,-79,116),tip,pos(s*8,-75,116),f,lip*.82f);
            stroke(mid+f*.002f,tip+f*.001f,1.94f,1.02f,line);
        }
        if(near) {
            stroke(pos(-12,-87,117),pos(6,-88,117),.62f,1.17f,skin*1.18f);
            stroke(pos(-14,-94,115),pos(12,-94,115),1.19f,.52f,shade);
        }
    }
    if(near && eyes) {
        if(face==0) {
            stroke(pos(32,43,124),pos(41,12,127),.8f,1.7f,skin*1.24f);
            stroke(pos(47,-11,124),pos(63,-38,117),1.7f,.54f,skin*.58f);
        } else if(face==1) {
            for(float s:{-1.f,1.f})for(int j=0;j<6;++j)
                patch(pos(s*(28+j*8),-26-((7*j+int(s)*3)%11),119-std::max(0,j-3)*3),
                      X*.00162f,y*.00166f,skin*.53f);
        } else if(face==2)patch(pos(-51,-25,120),X*.002f,y*.0021f,line);
        else if(face==3) {
            stroke(pos(-36,-44,119),pos(-68,-31,114),6.7f,6.7f,enamel*.88f);
            stroke(pos(46,17,129),pos(50,33,129),1.4f,1.5f,skin);
        } else {
            stroke(pos(-47,47,121),pos(26,46,121),.3f,.77f,skin*.72f);
            stroke(pos(-23,53,119),pos(43,54,119),.79f,.31f,skin*.7f);
        }
    }
}
void hairStyle(V3 h,V3 y,V3 f,const wear::Outfit &look,wear::Cover cover,bool near,bool detail) {
    const int style=look.choice(wear::Hair);
    if(style>=raiderCount)return;
    const auto hair=hairTone[style];
    if(cover!=wear::Cover::Bare) {
        const bool headphones=cover==wear::Cover::Hat && look.original(wear::Hat)==3;
        mould(h,X,y,hair,{{-.091f,.084f,.049f,-.06f},{.012f,.114f,.082f,-.036f},
              {.071f,.114f,.092f,-.015f},{.119f,.079f,.07f,-.008f}},3);
        if(headphones) {
            const auto root=out.data.size();
            mould(h,X,y,hair,{{.044f,.118f,.118f,.003f,0,style==2?.014f:0.f},
                  {.074f,.129f,.136f,-.002f},{.111f,.111f,.117f,-.01f},
                  {.143f,.074f,.078f,-.016f},{.148f,.037f,.041f,-.014f}},3,rim);
            // Flatten the crown under the arc. The fringe and the back
            // of the cut retain their volume outside the band.
            for(size_t i=root;i<out.data.size();++i) {
                auto &p=out.data[i].p;
                const auto d=p-h;
                const float b=d.y*y.y+d.z*y.z;
                const float z=std::abs(d.y*f.y+d.z*f.z);
                const float u=d.x/.138f;
                const float top=.137f*std::sqrt(std::max(0.f,1-u*u))+
                                clamp(z-.028f,0.f,.044f)*.46f;
                if(b>top)p=p-y*(b-top);
            }
        }
        if(detail) {
            // Cut down the top of each lock to fit under the hat.
            for(float s:{-1.f,1.f}) {
                const auto ear=h+X*(s*.101f)+f*.054f;
                wrap(ear+y*.066f,ear+f*.013f-y*(style==2?.088f:.029f),.02f,.011f,1.27f,hair,near,3);
            }
            if(headphones || cover==wear::Cover::Hood)for(int i=-2;i<=2;++i) {
                const auto base=h+X*(i*.032f)+y*.078f+f*(.123f-i*i*.005f);
                const auto tip=base+X*(style==2?.026f:-.018f)-y*(.042f+.008f*(i%2))+f*.008f;
                tri(base-X*.024f,base+X*.025f,tip,f,hair*(1.f+.13f*(i%2)));
            }
        }
        return;
    }
    // Receding sides, a cropped bob, or a tied nape below the top cap.
    const bool bob=style==2,coils=style==1,plait=style==4;
    const float low=bob?-.159f:plait?-.101f:-.065f;
    mould(h,X,y,hair,{{low,bob?.14f:.095f,bob?.081f:.052f,-.059f,.004f,bob?-.012f:0.f,.71f},
           {.008f,.127f,.096f,-.044f},{.081f,.132f,.119f,-.025f},
           {.136f,.106f,.123f,-.022f},{.166f,.054f,.057f,-.036f}},3,rim);
    mould(h,X,y,hair,{{.061f,.111f,.117f,.003f,0,style==2?.018f:0},
          {.083f,.132f,.14f,-.001f},{.126f,.113f,.128f,-.009f},
          {.153f,.083f,.104f,-.018f},{.17f,.036f,.06f,-.026f}},3);
    if(!detail)return;
    auto at=[&](float a,float b,float c) {return h+(X*a+y*b+f*c)*.001f;};
    // Thin facets on each lock pick up the flat highlights of the ink pass.
    auto lock=[&](V3 root,V3 tip,float size,Color dye) {
        const auto d=unit(tip-root),crossing=unit(cross(f,d))*size;
        const auto a=root-crossing,b=root+crossing;
        const auto edge=between(root,tip,.55f)+f*(.91f*size);
        tri(a,edge,tip,unit(f-unit(crossing)*.39f),dye*.88f);
        tri(edge,b,tip,unit(f+unit(crossing)*.54f),dye*1.12f);
        tri(a,b,edge,unit(f-d*.4f),dye*1.18f);
        tri(a,b,tip,f*-1,dye*.75f);
        if(near)tri(between(a,edge,.52f),between(a,edge,.71f),between(edge,tip,.41f),
                    f,dye*.82f+Color{.071f,.079f,.13f});
    };
    for(float s:{-1.f,1.f}) {
        // Short sideburns have a tapered edge. The bob fans out at
        // the jaw and crosses back over the ear in two overlapping locks.
        const auto side=at(s*104,0,61);
        if(bob) {
            mould(side,X,y,hair,{{-.13f+s*.009f,.018f,.029f,-.034f,.017f*s,0,.74f},
                  {-.063f,.028f,.044f,-.007f,.012f*s},{.036f,.033f,.057f},
                  {.086f,.03f,.051f,.001f,-.007f*s}},3);
            lock(at(100*s,76,84),at(93*s,-116-13*s,91),.025f,hair*.88f);
            lock(at(93*s,69,83),at(88*s,-58-17*s,108),.018f,hair*1.07f);
        } else {
            mould(side,X,y,hair,{{plait?-.013f:-.045f,.007f,.008f,.004f,.002f*s},
                  {.016f,.017f,.031f,-.001f,.001f*s},
                  {.077f,.032f,.056f,-.012f,-.004f*s}},3);
            lock(at(98*s,87,78),at(96*s,plait?7:-31,87),.018f,hair*.88f);
        }
        if(style==3) {
            lock(at(107*s,74,-10),at(158*s,112,-47),.045f,hair);
            lock(at(97*s,112,-5),at(144*s,147,-42),.039f,hair*.94f);
        }
    }
    if(coils) {
        // Offset the curls by half a turn on the crown. Round, irregular
        // clumps should read as a single mass even against a bright sky.
        for(int i=0;i<14;++i) {
            const bool top=i>=10;
            const float a=top?(i-10)*pi/2+.413f:i*pi/5;
            const float sway=.011f*std::sin(a*3+.93f);
            const auto radial=X*std::sin(a)+f*std::cos(a);
            const auto base=h+radial*(top?.046f:.106f)+y*((top?.145f:.095f)+sway);
            const float r=top?.063f:.051f+.003f*(i%3);
            const auto dye=hair*(.874f+.064f*(i%4));
            mould(base,X,y,dye,{{-r*1.13f,r*.31f,r*.35f,0,-.007f,0,.55f},
                  {-r*.53f,r*.89f,r*.88f,.003f,-.003f,0,.754f},
                  {.004f,r,r,.005f,.004f},{r*.763f,r*.78f,r*.79f,.002f,.009f},
                  {r*1.03f,r*.23f,r*.32f,0,.006f}},3);
            if(near && !top) {
                const auto tangent=cross(y,radial);
                const auto p=base+radial*(r+.005f);
                tri(p-y*.013f-tangent*.015f,p+y*.019f,p+y*.006f+tangent*.018f,
                    radial,dye*1.31f);
            }
        }
        for(int i=-2;i<=2;i++)
            lock(at(i*35,105,141-6*i*i),at(i*37+23,28+6*i*i,141-6*i*i),.018f,hair);
    } else if(style==3) {
        for(int i=-3;i<=3;i++) {
            const float x=i*29;
            lock(at(x,104,90-i*i*6),at(x+36+7*i,223-7*i*i-16*(i%2),-35+9*i),
                 .041f,hair*(1.03f+.078f*(i%3)));
            const float rise=181-3*i*i-12*(i%2);
            lock(at(x,87,129-i*i*6),at(x+48,rise,58-3*i*i),.031f,hair*(1.f-.1f*(i%3)));
        }
        lock(at(75,99,119),at(39,29,141),.026f,hair);
        lock(at(54,118,123),at(14,44,141),.026f,hair*.74f);
    } else {
        const float shift=plait?-42:bob?48:-23;
        for(int i=-3;i<=3;i++) {
            const float d=i*32;
            const float height=bob?39+9*i:plait?63-5*i:41+9*(i%2);
            lock(at(d,137-4*i*i,112-6*i*i),at(d+shift,height,144-7*i*i-i*.33f*shift),
                 .029f,hair*(.91f+.068f*(i%3)));
        }
        if(style==0) {
            for(float i:{-2.f,-1.f,0.f,1.f})
                lock(at(i*46,110,6),at(i*47+39,183-6*i*i,-22),.046f,hair*1.09f);
            lock(at(-39,93,121),at(-56,17,133),.02f,hair);
        }
        if(plait)for(int i=-2;i<=2;++i)
            lock(at(i*42,87,111-8*i*i),at(i*35,147,-98+7*i*i),.025f,hair*.84f);
    }
}
void braid(V3 back,V3 crown,V3 neck,V3 up,V3 front,Color hair,bool detail,bool close) {
    const V3 root=back+X*.087f-crown*.052f;
    const V3 shoulder=neck+up*.075f+X*.188f+front*.151f;
    const V3 tip = neck + up * -.174f + X * .144f + front * .206f;
    const V3 loop=neck+up*.061f+X*.181f;
    wrap(root,loop,.049f,.043f,1,hair,detail);
    wrap(loop,shoulder,.043f,.042f,1,hair,detail);
    V3 prev = shoulder;
    const int links = close ? 6 : 1;
    for (int i = 1; i <= links; ++i) {
        const V3 next = between(shoulder, tip, float(i) / links) + X * (i % 2 ? .012f : -.012f);
        wrap(prev, next, .044f, .034f, 1, hair * (i % 2 ? .84f : 1.f), false, 2);
        prev = next;
    }
    if (detail)
        wrap(prev, prev + up * -.035f, .038f, .03f, 1, berry, false, 2);
}
