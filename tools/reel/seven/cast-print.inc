// Included in the off-line print tool. Two beats of titles, fifteen
// 36-frame performances, and a final spread use the studio exposures.
struct CastFilm {
    static Image still(int i,int f) {
        Image image(base/"square"/(number(1000+i*36+f)+".png"));
        if(image.width!=1080 || image.height!=1080)throw std::runtime_error("Missing square camera");
        return image;
    }
    static bool figure(const Image &im,int x,int y){
        if(x<0 || x>=1080 || y<0 || y>=1080)return false;
        auto a=im.pixel(x,y);
        return a.r!=0 || a.g!=255 || a.b!=0;
    }
    static Image profile(int i,int f){
        auto &info=lineup[i];
        const RGB accent=rgb(info.color),paper=rgb(white),navy=rgb(black);
        Image im=still(i,f),page=im;
        float u=f/35.f;
        for(int y=0;y<1080;++y)for(int x=0;x<1080;++x) {
            float dx=x-540.f,dy=y-485.f;
            float dist=std::sqrt(dx*dx+dy*dy);
            float band=x*.139f+y;
            float sun=sat((406.f+42*u-dist)*.56f);
            float ray=ripple(std::atan2(dy,dx)*11/pi+.39f*u);
            float shade=dots(x,y,12.2f,.11f+sat(dist/620)*.261f);
            RGB v=navy+accent*(.038f+shade*.156f);
            float line=sat(47*(ray-.143f))*ramp(dist,100,385);
            v=mix(v,accent*(.88f-.23f*shade+.094f*line)+paper*(.25f*(1-y/1080.f)),sun);
            if(!sun && line>0)v=v+accent*(line*.18f);
            if(band>869) v=mix(v,navy,.81f);
            if(figure(im,x+22,y-15))v=navy;
            if(figure(im,x-7,y+5))v=paper;
            if(figure(im,x+6,y-6))v=navy;
            if(figure(im,x,y))v=develop(im.pixel(x,y),1.074f)+mono(3);
            page.set(x,y,v+mono(6.2f*tooth(x,y)));
        }
        Ink art(1080,1080);
        art.bar(32,37,336,63,black);
        art.mark(53,45,46,info.color);
        word(art.p,"DEAD CURRENT",226,69,221,30,6.5);art.fill(white);
        art.bar(866,37,154,63,black);
        art.label((i<9?"0"+std::to_string(i+1):std::to_string(i+1))+"/15",897,67,34,info.color,2.5f);
        float q=1-pop((f+1)/6.f);
        int count=int(string(info.name).size());
        art.lean(540+69*q,914+28*q,-.051f);
        float height=count>=12?119:count>=9?137:163;
        float width=clamp(count*89.f,573.f,938.f);
        art.headline(info.name,0,0,width,height,white,info.color);
        cairo_restore(art.p);
        art.apply(page);
        return page;
    }
    // A moving three-panel cover. Cut into the first full turn on beat 3.
    static Image cover(int f){
        Image canvas;canvas.width=canvas.height=1080;
        constexpr int order[]={3,8,11};
        float u=f/23.f;
        for(int j=0;j<3;++j) {
            int i=order[j];
            auto shot=still(i,f);
            auto color=rgb(lineup[i].color);
            // Follow the three eyes. The Hart dips low before it leaps.
            float eyeX=j==0?674-38*u:j==1?418+74*u:581-83*u;
            float eyeY=j==0?505+164*ramp(f,-1,10)-239*ramp(f,13,20):j==1?288:332+95*u;
            float zoom=1.54f+.29f*u;
            for(int y=0;y<1080;y++){
                int x0=360*j-std::lround((y-500)*.12f);
                for(int x=j==0?0:x0;x<(j==2?1080:x0+360);x++){
                    float a=eyeX+(x-196-j*360)/zoom;
                    float b=eyeY+(y-334)/zoom;
                    auto v=figure(shot,int(a),int(b))?develop(shot.sample(a,b),1.14f):
                        color*(.95f-.23f*dots(x,y,11,.29f));
                    if(j!=0 && x<x0+7)v=rgb(black);
                    canvas.set(x,y,mix(v,rgb(black),ramp(y,470,985)*.97f)+mono(5*tooth(x,y)));
                }
            }
        }
        Ink art(1080,1080);
        art.lean(539,798+55*(1-pop((f+1)/6.f)),-.068f);
        art.headline("THE",-59,-174,338,122,red,black,true);
        art.headline("HORRORS",0,0,917+24*u,221,white,red);
        cairo_restore(art.p);
        art.apply(canvas);
        return canvas;
    }
    std::once_flag once;
    vector<Image> spread;
    struct Crop {float x,y,width;};
    std::array<Crop,15> crops;
    Image end(int f){
        std::call_once(once,[this]{
            for(int i=0;i<15;i++){
                Image im=still(i,20);
                int left=1080,top=1080,right=0,bottom=0;
                for(int y=0;y<1080;y++)for(int x=0;x<1080;x++){
                    if(figure(im,x,y)){
                        left=std::min(left,x);top=std::min(top,y);
                        right=std::max(right,x);bottom=std::max(bottom,y);
                    }else im.set(x,y,rgb(lineup[i].color));
                }
                crops[i]={(left+right)*.5f,(top+bottom)*.5f,
                          std::max((right-left)/184.f,(bottom-top)/209.f)};
                spread.emplace_back(std::move(im));
            }
        });
        Image page;page.width=page.height=1080;
        for(int y=0;y<1080;y++)for(int x=0;x<1080;x++){
            int row=std::min(2,y/236),col=x/216;
            float motion=(1-pop((f+1-col*.61f)/6.f))*171*(col%2?1:-1);
            Crop crop=crops[row*5+col];
            float scale=crop.width*(1.031f-.0021f*f);
            float a=crop.x+(x%216-110)*scale;
            float b=crop.y+(y-row*236-118)*scale+motion;
            RGB v=spread[row*5+col].sample(a,b);
            if(x%216<4 || y%236<4)v=rgb(black);
            page.set(x,y,mix(v,rgb(black),ramp(y,568,743))+mono(tooth(x,y)*5.1f));
        }
        Ink art(1080,1080);
        art.lean(540,771,-.043f);
        art.headline("DEAD CURRENT",0,0,949,155,white,red);
        art.warning("PLAY THE DEMO",-254,142,508,76,cyan);
        cairo_restore(art.p);
        art.apply(page);
        return page;
    }
    Image frame(int f){
        if(f<24)return cover(f);
        if(f>=564)return end(f-564);
        return profile((f-24)/36,(f-24)%36);
    }
};
