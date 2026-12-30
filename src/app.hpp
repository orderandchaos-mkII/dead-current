#pragma once
#include "audio.hpp"
#include "net.hpp"
#include "render.hpp"
#include "inventory.hpp"
#include "settings.hpp"
#include "raid-map.hpp"
namespace dc {
string kitLabel(const Kit &kit);
// dcPage exposes these IDs to the web client. Leave the former roster ID unused.
enum Page { Base, Raid, Briefing, Help, Bench, Shop, Market, Pack, Leave, Options, Archive, Triage, Relay, FieldGuide,
            Debrief=15, RaidMap, Closet, StashSpace, Facilities };
struct App {
    SDL_Window *window = nullptr;
    Game game;
#ifdef DC_DISTRICT_TRIAL
    std::unique_ptr<Game> liveRaid;
    int walkPin=-1,walkCar=-1,walkView=-1;
    bool indoors=false;
    void walkTrial();
    void leaveTrial();
    void goTo(Vec pos,float yaw,float pitch,const string &where,float deck=0);
    void visitPin(int n,bool inside);
    int visitCar(int n);
    void visitView(int n);
#endif
    Renderer scene;
    Ui ui;
    View v;
    Client net;
    Audio audio;
    Settings settings{};
    int waitingForBag=-1;
    int id = 0, mx = 0, my = 0, scroll = 0, ask = 90, chosen = -1;
    bool online = false, alive = false, running = true, click = false, showPerf = false, focused = true;
    bool fire = false, ads = false, fired = false;
    Input controls{};
    Page page = Base;
    string savePath, msg;
    // Local presentation time is independent of host snapshots.
    float watchTap=0,watchHold=0,dropTap=0;
    bool showExits=false;
    float message = 0, elapsed = 0, fps = 0, p95 = 0;
    double debt = 0;
    vector<float> timings;
    explicit App(unsigned seed,const string &assets={}) : game(seed),audio(assets) {game.cast=audio.mixer.cast;}
    InventoryInput inv{};
    array<uint16_t,Count-Shell> listingCopy{};
    array<uint16_t,Count> listingStack{};
    int marketScroll=0;
    vector<OpenBag> bagTrail;
    const Pockets *pockets(Place place);
    const Pocket *pocket(Slot grid);
    Kit itemKit(Slot source);
    Slot bagGrid(Slot host);
    void openBag(Slot host);
    void popBag(bool all = false);
    void checkBags();
    Slot inventorySlot(const InventoryLayout &layout);
    void selectBag(int direction);
    uint32_t selectedCopy(Item k) const;
    float bagWeight(Slot host);
    int vendor = 0, contract = 0, lastArm = -1;
    int jobPage=0;
    struct PlantView {
        enum Tab { Stations, Jobs, Storage, Tools } tab=Stations;
        facility::Station station=facility::Service;
        int order=-1,option=0;
    } plant;
    void facilityPage();
    void traderTools();
    void choosePlan(int order);
    void chooseStation(facility::Station station);
    bool facilityKey(SDL_Scancode key);
    int recommended(int contact = -1);
    void visit(int j);
    void chooseDistrict(int area);
    void deploy();
    void chime(bool confirm = false);
    Item lastOptic = None;
    SDL_Keymod modifiers = SDL_KMOD_NONE;
    Loadout &equipment() { return alive ? pack().gear : user().gear; }
    bool tableOpen=false,tableMiddle=false;
    int tableScroll=0;
    bool closeTable();
    const Bag *store();
    const Bag *stock(Place p) {return tableSlot(p) ? (alive ? nullptr : &user().table) : store();}
    Slot owner(Slot where);
    Item itemAt(Slot where);
    int slotUnits(Slot where);
    bool rotated(Slot where);
    Slot dropTarget(Slot over);
    bool inventoryEvent(const SDL_Event &e);
    bool dispatch(Command c);
    Command moveRequest(Item k, Slot from, Slot to, bool turn, uint16_t quantity);
    bool moveItem(Item k, Slot from, Slot to, bool turn = false, uint16_t quantity = 0);
    bool moveToBag(Item k, Slot from,const OpenBag &bag);
    void quickMove(Item k, Slot from, bool equip);
    void showItem(Slot source,Item k,ItemPanel panel);
    bool prioritizeBag=false;
    void hotbar();
    Actor &me() { return game.a[id]; }
    bool vaulting() const {
        return game.a[id].vault.active() || (online && net.prediction.valid && net.prediction.actor.vault.active());
    }
    Player &pack() { return game.p[id]; }
    Profile &user() { return game.user[id]; }
    void save();
    void load();
    void loadProfile(const string &file);
    void notify(string text) {
        msg = std::move(text);
        message = 2.3f;
    }
    void show(Page n);
    void command(Action op, int k = 0, int value = 0);
    void event(const SDL_Event &e);
    void update(float dt, int observer = -1);
    Command nearby() const;
    bool button(float x, float y, float w, const string &s, bool primary = false, float h = 38);
    void draw();
    void base();
    int sounding=-1,previewLane=0;
    array<array<int,dialogue::slots>,raiderCount> choice{};
    const dialogue::Reading *selectedLine(int role,int tone) const;
    void cycleLine(int role,int tone,int step,bool group=false);
    float soundedAt=0;
    bool speaking=false, logVoices=false;
    Vec pointer{};
    int quadrant=-1, voiceRest=0;
    int character() {return alive ? me().raider() : user().wardrobe.voice;}
    struct Fitting {
        Page from=Base;
        wear::Outfit look{};
        static constexpr int Voice=wear::Choices;
        int part=wear::Jacket,voice=0;
        void open(const wear::Wardrobe &stock) {
            voice=stock.voice;
            look=stock.look;
            if(wear::outer(part))part=look.outerPart();
        }
        float yaw=-.34f;
        bool close=false,faceDetail=true,drag=false;
        bool faceSlot() const {return part==wear::Face || part==wear::Hair;}
        bool &zoom() {return faceSlot()?faceDetail:close;}
    } fitting;
    void dressing();
    void dressEvent(const SDL_Event &e);
    void saveLook();
    Actor fittedActor() const;
    void characterPreview(float x,float y,float w,float h,bool full=false,float turn=-.28f);
    void voiceSamples(float x,float y,float w);
    void voiceWheel();
    bool voiceEvent(const SDL_Event &e);
    void audition(int cue);
    void hud();
    void raidInstruments(Action interaction);
    void raidClock();
    Page mapReturn=Base;
    MapView mapView{};
    Vec mapPosition() {return online && net.prediction.valid ? net.prediction.actor.pos : me().pos;}
    void mapEvent(const SDL_Event &e);
    void raidMap();
    void panel();
    void briefing();
    void help();
    void inventory();
    int confirmShelf=-1;
    void stashSpace();
    void triage();
    Zone focusZone=Zone::Auto;
    struct Workbench {
        Slot target{};
        Item frame=None;
        bool rack=false, presets=false, naming=false, overwrite=false;
        bool handling=false, catalogue=false;
        int filter=-1, selected=-1, deleting=-1;
        string name;
    } work;
    void modWeapon(Slot where);
    void weaponRack();
    void buildList(Slot source,const Kit &arm,Kit &display,const std::array<int,Count> &spares,string &hint,Color &hintColor);
    void saveBuild();
    bool benchKey(const SDL_Event &event);
    DeviceInspection inspection;
    int benchSpin=0, benchTilt=0, benchSlot=-1;
    bool benchDrag=false, benchLarge=false;
    float benchHeight() const { return benchLarge?409.f:172.f; }
    Bounds benchViewport() const {
        const float w=ui.w*.56f-68;
        const float side=benchLarge?10:std::min(112.f,w*.2f),inset=benchLarge?36:0;
        return {52+side,134+inset,w-2*side,benchHeight()-inset*2};
    }
    void trade();
    void bench();
    void market();
    int archiveId=0, archiveView=0, archiveClip=0;
    float archiveYaw=-.32f, archiveStart=0;
    bool archiveDrag=false;
    int archiveForm=0, archiveEnvelope=-1;
    float archiveBearing=-.22f;
    array<array<float,60>,2> archiveBars{};
    void archive();
    void stopRecording();
    int leaf=0;
    void relayLog();
    int report=0;
    void fieldGuide();
    void backToFile();
    void turnLeaf(int delta);
    void footer();
    bool showHunts=false;
    void debrief();
#if defined(DC_FULL_DISTRICTS) && !defined(DC_WEB)
    string liveAssetsDir;
    uint64_t liveRev = 0, liveTeleportRev = 0;
    float livePollAccum = 0;
    void initLiveHotReload(const string &assets);
    void enterLivePlay(bool walkOnly, bool useTeleport);
    bool hotReloadDistrict(const string &label);
    void pollLiveReload(float dt);
#endif
};
} // namespace dc
