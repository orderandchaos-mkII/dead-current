// Dress a disposable local profile. The collection here is for an editorial
// demonstration. Gameplay still checks ownership and equipment separately.
namespace w=wear;
inline w::Outfit style(int revision) {
    auto set=w::Outfit::issue(2);
    if(revision==0)return set;
    set.uncover();
    set.set(w::Face,3);set.set(w::Hair,1);
    if(revision>=2)set.set(w::Mask,w::Furnace,w::Ink);
    if(revision>=3)set.set(w::Goggles,w::Signal,w::Pearl);
    if(revision>=4)set.set(w::Hat,w::Wraith,w::Cobalt);
    if(revision>=5)set.set(w::Jacket,w::Dock,w::Oxide);
    if(revision>=6)set.set(w::Coat,w::Signal,w::Orchid);
    if(revision>=7)set.set(w::Coat,w::Signal,w::Saffron);
    if(revision>=8){
        set.set(w::Hat,w::Wraith,w::Pearl);
        set.set(w::Coat,w::Signal,w::Pearl);
    }
    if(revision>=9){
        set.set(w::Trousers,w::Dispatch,w::Ink);set.set(w::Boots,w::Dock,w::Oxide);
        set.set(w::Accessory,w::Radio);set.set(w::Armwear,w::WorkCuffs);
    }
    if(revision>=10)set.set(w::BackTool,w::Aerial);
    return set;
}
inline void collection(App &app){
    auto &stock=app.user().wardrobe;
    for(int line=1;line<w::Lines;++line)stock.grant(w::bundle(line));
    if(!stock.valid())throw std::runtime_error("Invalid preview profile");
}
inline void tickEditor(App &app,bool save){
    auto &m=app.audio.mixer;
    m.play(m.bank[int(Sound::Clink)],{0,1,3000,0},.105f,1.6f);
    if(save)m.play(m.bank[int(Sound::Note)],{.15f,1,1900,.032f},.077f,1.5f);
}
inline void fittings(Camera &camera) {
    auto &app=camera.app;auto &g=app.game;
    collection(app);
    app.v.menu=true;
    app.show(Closet);
    auto &f=app.fitting;
    struct Change {int length,revision,part;bool close;float from,to;};
    const Change marks[]={
        {54,0,w::Coat,false,-.84f,.34f},
        {48,1,w::Face,true,.34f,-.28f},
        {35,2,w::Mask,true,-.28f,-.57f},
        {39,3,w::Goggles,true,-.57f,.14f},
        {38,4,w::Hat,true,.14f,.53f},
        {35,5,w::Jacket,false,.53f,.05f},
        {23,6,w::Coat,false,.05f,-.37f},
        {23,7,w::Coat,false,-.37f,-.46f},
        {45,8,w::Coat,false,-.46f,.42f},
        {33,9,w::Boots,true,.42f,-.48f},
        {60,10,w::BackTool,false,-.85f,.48f},
        {50,10,w::Coat,false,1.13f,-.2f}
    };
    for(const auto &m:marks){
        f.part=m.part;f.look=style(m.revision);f.zoom()=m.close;
        if(!app.user().wardrobe.permits(f.look))throw std::runtime_error("Look refused");
        std::cerr<<"Change "<<camera.clock/2<<" "<<m.part<<" "<<m.revision<<std::endl;
        for(int i=0;i<2*m.length && camera.running();i++){
            float t=i/float(2*m.length-1);
            f.yaw=m.from+(m.to-m.from)*Haunting::curve(t);
            app.v.time=camera.clock*tick;
            auto &mix=app.audio.mixer;
            mix.insideRoom=true;mix.targetHum=.037f;mix.targetRain=.062f;
            if(!i)tickEditor(app,false);
            if(camera.expose())camera.picture(true);
            camera.tickSound();
        }
    }
    if(!g.command(0,Command::dress(2,style(10))))throw std::runtime_error("Look save rejected");
    if(!camera.running())return;
    tickEditor(app,true);
    app.show(Pack);
    for(int i=0;i<2*85 && camera.running();i++){
        app.v.time=camera.clock*tick;
        if(camera.expose())camera.picture(true);
        camera.tickSound();
    }
}
