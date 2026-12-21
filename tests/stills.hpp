#pragma once
// Native OpenGL production renderer. The test rig only supplies a camera,
// starting poses and a larger target. All light, material, ink and atmospheric
// work remains in the game shaders. One readback per view, no image filters.
#include <png.h>
namespace dc {
// Published stills use the player preset. Hiding the device must not
// switch off the Ultra materials or change the first-person field of view.
constexpr int stillWidth=1920, stillHeight=1080;
inline void ultraStill(View &v,bool clean=true) {
    v.quality=View::Ultra;
    v.cleanPlate=clean;
}
struct Sheet {
    int w,h;
    vector<uint8_t> pixels;
    Sheet(int width,int height):w(width),h(height),pixels(w*h*4,0) {
        for(int i=0;i<w*h;i++)pixels[i*4+3]=255;
    }
    void take(int x,int y,int width,int height) {
        if(x<0||y<0||x+width>w||y+height>h)throw std::runtime_error("Bad camera rectangle");
        glPixelStorei(GL_PACK_ROW_LENGTH,w);
        glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,&pixels[((h-y-height)*w+x)*4]);
        glPixelStorei(GL_PACK_ROW_LENGTH,0);
        if(auto code=glGetError())throw std::runtime_error("Still readback "+std::to_string(code));
    }
    void save(string path)const{
        png_image img{};
        img.version=PNG_IMAGE_VERSION;img.width=w;img.height=h;img.format=PNG_FORMAT_RGBA;
        if(!png_image_write_to_file(&img,(path+".png").c_str(),0,pixels.data(),-4*w,nullptr))
            throw std::runtime_error(img.message);
        std::cout<<path<<".png  "<<w<<" x "<<h<<std::endl;
    }
};

// Preserve the game's logical 720-unit UI, including the narrow-window
// regression shots. Publish the standard 16:9 views at full HD.
inline void screenStill(App &app,const string &path,int logicalWidth=1280){
    app.ui.w=float(logicalWidth);
    int w=logicalWidth==1280?stillWidth:logicalWidth;
    int h=logicalWidth==1280?stillHeight:720;
    ultraStill(app.v,false);
    app.scene.render(app.game,app.id,app.v,w,h);
    app.draw();
    Sheet frame(w,h);
    frame.take(0,0,w,h);
    frame.save(path);
}

inline void stills(App& app,const string& folder, int width,const string& set){
    int height=width/3, third=width/3, monsterHeight=width*4/15;
    auto& g=app.game;
    auto& v=app.v;
    app.command(Action::Deploy);
    auto reset=[&](Vec location,float eye,float pitch,float focal,int district=0){
        g.bits=WorldState(0,district);
        g.a={};g.beacons={};g.haunt={};g.time=431;
        g.night=false;
        g.loot.clear();
        auto& a=app.me();a.pos=location;a.pose=2;a.jump=eye-.39f;a.hp=100;
        auto& p=app.pack();p.exits=0;p.torch=p.vision=0;
        v={};v.time=12.37f;v.pitch=pitch;v.menu=false;ultraStill(v);
        v.ads=1;v.optic=true;v.zoom=focal/1.47f;
    };
    auto draw=[&](int w,int h){app.scene.render(g,0,v,w,h);};
    if(set=="districts" || set=="locations" || set.substr(0,5)=="site-") {
        struct Study {const char *name; Vec from,inside,focus; float tilt,lens;};
        const Study places[]={
          {"relay",{8.48f,72.19f},{-2.89f,-.34f},{-5.44f,-3.1f},.206f,1.942f},
          {"spindle",{15.63f,31.6f},{-3.88f,-8.4f},{10.31f,6.28f},.219f,1.636f},
          {"bonded",{-35.51f,33.472f},{-.1f,5.35f},{-9.1f,-3},.138f,1.53f},
          {"bunker",{31.1f,-7.426f},{-.9f,3.65f},{-6.25f,-5.86f},.061f,1.76f},
          {"barn",{-45.52f,-23.68f},{6.91f,-4.26f},{-2.67f,3.26f},.168f,1.657f},
          {"exchange",{-3.3f,-37.1f},{1.48f,1.02f},{9.85f,-1.04f},.12f,1.69f},
          {"pump",{45.21f,44.35f},{.66f,-3.01f},{5.666f,1.607f},.113f,1.836f},
          {"forecourt",{8.79f,-17.09f},{16.92f,-35.71f},{19.24f,-32.4f},.088f,1.343f},
          {"chapel",{.82f,78.25f},{-.59f,2.15f},{-.57f,-6.42f},.31f,1.336f},
          {"drain",{14.76f,10.18f},{-6.44f,5.66f},{9.74f,-1.24f},.196f,1.33f},
          {"marsh-barn",{-42.24f,50.64f},{-.11f,5.18f},{-5.42f,-3.35f},.316f,1.208f},
          {"sluice",{44.82f,31.06f},{-4.1f,5.2f},{8.81f,-1.81f},.215f,1.32f},
          {"lodge",{-52.5f,-14.46f},{-1.25f,1.1f},{-4.66f,-3.39f},.274f,1.436f},
          {"mill",{19.51f,-36.72f},{-1.8f,4.86f},{5.43f,-3.67f},.266f,1.23f},
          {"ferry",{46.9f,69.57f},{-.52f,-.846f},{-4.22f,-2.74f},.114f,1.671f}
        };
        const bool sheet=set=="districts";
        const int cols=sheet?3:1,rows=sheet?5:1;
        const int w=width/cols,h=w*4/9;
        Sheet album(width+(cols-1)*6,rows*(2*h+9)-6);
        int cell=0;
        for(int i=0;i<int(std::size(places));i++){
            const Study &site=places[i];
            if(!sheet&&set!="locations"&&set!="site-"+string(site.name)) continue;
            int area=i>=8?1:0;
            const Vec centre=i==7?Vec{15.8f,-27.6f}:Vec(districts[area].rooms[i-8*area]);
            for(int inside=0;inside<2;inside++){
                const Vec at=inside ? (i==7?site.inside:centre+site.inside):site.from;
                Vec target=inside ? (i==7?site.focus:centre+site.focus) : centre;
                reset(at,1.53f,inside?(i==1||i==9?.241f:i==8?.075f:.009f):site.tilt,inside?1.64f:site.lens,area);
                g.bits.doors=0x3fff;
                v.yaw=std::atan2(target.x-at.x,at.z-target.z);
                v.time=21.83f;
                if(blocked(at,g.bits,.12f)) throw std::runtime_error(string("Obstructed view at ")+site.name);
                draw(w,h);
                album.take((cell%cols)*(w+6),(cell/cols)*(2*h+9)+inside*(h+3),w,h);
            }
            if (set=="locations")album.save(folder+"site-"+site.name);
            else cell++;
        }
        if(set=="locations")return;
        if (!cell) throw std::invalid_argument("Unknown site study");
        album.save(folder+set);
        return;
    }
    auto cast=[&](int district,int variant){
        float centre=district?-.3f:0, z=district?68.35f:75.04f;
        reset({centre,z},.94f,.021f,3.19f,district);
        constexpr int faction[]={3,3,3,3,0,1,1,1};
        constexpr int look[]={0x24,0x16,0x05,0x37,7,16,0,32};
        constexpr float bias[]={-.39f,.305f,-.17f,.43f,-.32f,.18f,-.285f,.23f};
        constexpr float forward[]={.3f,-.03f,.43f,-.24f,.25f,.045f,.39f,-.21f};
        constexpr float pitch[]={-.04f,.12f,.035f,-.09f,.06f,.11f,-.041f,.02f};
        for(int i=0;i<8;i++) {
            int slot=i+1;
            auto&r=g.a[slot];
            float d=4.68f-forward[i];
            float x=(i-3.5f)*.352f*d/1.595f;
            r.pos={centre+x,z-d};r.hp=72;r.faction=faction[i];r.look=look[i];
            r.yaw=pi+std::atan2(x,d)+bias[i];r.pitch=pitch[i];
            r.speed=i==3||i==6?.85f:.166f;
        }
        if(variant==1) {
            g.beacons[0]={{centre-2.88f,z-7.4f},531,Glowstick};
            g.beacons[1]={{centre+2.82f,z-7.19f},486,Flare};
        }else if(variant==2) v.ink=2;
    };
    if(set=="legs"||set=="poses"||set=="close"){
        const bool full=set!="legs";
        int rowH=full?width*4/9:height;
        int rows=set=="close"?2:4;
        Sheet display(width,rows*rowH+(rows-1)*6);
        for(int j=0;j<rows;j++){
            cast(0,1);
            app.me().jump=(full?.88f:.519f)-.39f;
            v.pitch=full?.021f:0;
            v.zoom=(full?3.95f:5.98f)/1.47f;
            v.time=j==1?2.926f:12.37f;
            int outfit[][4]={{0,2,4,6},{2,4,7,6},{0,1,5,4},{3,2,6,4}};
            auto catalogue=g.a;
            for(int i=1;i<actors;i++)g.a[i].hp=0;
            for(int i=0;i<4;i++){
                auto&r=g.a[i+1];
                int index=rows==2?4*j+i:outfit[j][i];
                r=catalogue[1+index];
                float d=full?4.4f:3.55f;
                float x=(i-1.5f)*(full?1.17f:.875f);
                r.pos={x,75.04f-d};
                float bias=rows==2?(i%2?.445f:-.31f):(j==0?.025f:j==1?1.36f:j==2?-.58f:3.69f);
                r.yaw=pi+std::atan2(x,d)+bias;
                r.speed=j==1&&rows==4?3.05f:0.f;
                r.pose=j==2;
            }
            draw(width,rowH);
            display.take(0,j*(rowH+6),width,rowH);
        }
        display.save(folder+set);
        return;
    }
    if(set=="cast"||set=="tests"){
        Sheet sheet(width,height);
        for(int i=0;i<(set=="tests"?4:1);i++){
            cast(i==2,i==1?1:i==3?2:0);
            draw(width,height);
            sheet.take(0,0,width,height);
            sheet.save(folder+"cast"+std::to_string(i));
        }
        return;
    }
    Sheet all(width,height+monsterHeight+6);
    cast(0,1);
    draw(width,height);
    all.take(0,0,width,height);
    Sheet humans(width,height);
    humans.take(0,0,width,height); humans.save(folder+"floodplain");
    Sheet beasts(width,monsterHeight);
    for(int i=0;i<3;i++){
        if(!i){
            reset({.036f,52.38f},1.64f,.094f,2.08f);
            g.haunt.choirAt=250;
        }else if(i==1){
            reset({0,67.58f},1.09f,.061f,2.44f,1);
            auto&r=g.a[1];r.hp=94;r.pos={0,63.01f};r.faction=2;r.yaw=pi+.048f;
            v.time=.41f;
        }else{
            reset({58.72f,48.88f},1.38f,.092f,2.54f);
            g.haunt.breach={58.7f,40.36f};g.haunt.breachAt=200;
        }
        draw(third,monsterHeight);
        all.take(i*third,height+6,third,monsterHeight);
        beasts.take(i*third,0,third,monsterHeight);
    }
    all.save(folder+"cast");beasts.save(folder+"horrors");
}
}
