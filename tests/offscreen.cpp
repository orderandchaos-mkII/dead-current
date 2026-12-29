#include "search-fixture.hpp"
// Optional native renderer smoke test for a machine with ANGLE and SwiftShader.
// Link with EGL and GLESv2 in place of desktop GL, compile with DC_OFFSCREEN.
#include "benchmark.hpp"
#include <iostream>
#include <fstream>
#include <stdexcept>
#ifdef DC_STILLS
#include "stills.hpp"
#include "weapon-stills.hpp"
#include "hunt-stills.hpp"
#include "dose-stills.hpp"
#ifdef DC_DISTRICT_TRIAL
#include "district-survey.hpp"
#endif
#include "item_sheet.hpp"
#include "prop_sheet.hpp"
#include "loot-stills.hpp"
#include "investigate-stills.hpp"
#include "creature-stills.hpp"
#include "choir-stills.hpp"
#include "cast-stills.hpp"
#include "health-stills.hpp"
#include "district-stills.hpp"
#include "wayfinding-stills.hpp"
#include "melee-stills.hpp"
#include "undertide-stills.hpp"
#include "puddle-stills.hpp"
#include "visitor-stills.hpp"
#include "kiln-stills.hpp"
#include "fall-stills.hpp"
#include "tour.hpp"
#include "encounter-stills.hpp"
#include "field-stills.hpp"
#include "squad-stills.hpp"
#include "recordings.hpp"
#include "supply-stills.hpp"
#include "stow-stills.hpp"
#include "../tools/reel/camera.hpp"
#include "../tools/reel/seven/portraits.hpp"
#include "../tools/reel/turntables/stage.hpp"
#include "../tools/reel/seven/rollcall.hpp"
#endif
extern "C" {
void *eglGetProcAddress(const char *);
int eglInitialize(void *, int *, int *);
int eglChooseConfig(void *, const int *, void **, int, int *);
void *eglCreateContext(void *, void *, void *, const int *);
void *eglCreatePbufferSurface(void *, void *, const int *);
int eglMakeCurrent(void *, void *, void *, void *);
}
int main(int argc, char **argv) {
    try {
        if (argc < 3)
            return 1;
        auto get = reinterpret_cast<void *(*)(int, void *, const int *)>(
            eglGetProcAddress("eglGetPlatformDisplayEXT"));
        int platform[] = {0x3203, 0x3450, 0x3209, 0x3487, 0x3038};
        auto d = get(0x3202, nullptr, platform);
        if (!eglInitialize(d, nullptr, nullptr))
            throw std::runtime_error("No EGL display");
        void *cfg = nullptr;
        int n = 0;
        int config[] = {0x3033, 1, 0x3040, 64, 0x3025, 24, 0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3038};
        if (!eglChooseConfig(d, config, &cfg, 1, &n) || !n)
            throw std::runtime_error("No EGL config");
        int target=1280;
#ifdef DC_STILLS
        if(argc>4&&std::string(argv[3])=="--stills")target=std::clamp(std::atoi(argv[4])/15,96,320)*15;
#endif
        const bool reel=argc>4&&std::string(argv[3])=="--reel";
        const bool seven=argc>5&&std::string(argv[3])=="--seven";
        const bool portraits=seven && std::string(argv[5]).find("square")==0;
        const bool studio=argc>4&&std::string(argv[3])=="--turntable";
        if(studio)target=std::clamp(std::atoi(argv[4])/32,20,80)*32;
        if(seven)target=std::clamp(std::atoi(argv[4])/32,16,100)*32;
        if(portraits)target=std::atoi(argv[4])==1080?1080:540;
        if(reel) target=std::clamp(std::atoi(argv[4])/32,16,100)*32;
        const bool tour=argc>3 && std::string(argv[3])=="--tour";
        if(tour)target=1600;
        const bool props=argc>5 && std::string(argv[5])=="props";
        const bool containers=argc>3 && std::string(argv[3])=="--containers";
        if (containers) target=2160;
        int size[] = {0x3057, target, 0x3056, std::max(720,(reel||seven||studio)?target*9/16:tour?900:(props||containers)?target*5/6:target*4/9), 0x3038}, api[] = {0x3098, 3, 0x3038};
        if(seven && std::string(argv[5]).find("tall")==0) {
            size[1]=target*9/16;
            size[3]=target;
        }
        if(portraits)size[3]=target;
#ifdef DC_STILLS
        if(tour || (argc>3 && (std::string(argv[3])=="--dose" || std::string(argv[3])=="--hunts" || std::string(argv[3])=="--survey" || std::string(argv[3])=="--bags" || std::string(argv[3])=="--workbench" || std::string(argv[3])=="--credits"))){
            size[1]=std::max(size[1],dc::stillWidth);
            size[3]=std::max(size[3],dc::stillHeight);
        }
#endif
        auto surface = eglCreatePbufferSurface(d, cfg, size), ctx = eglCreateContext(d, cfg, nullptr, api);
        if (!eglMakeCurrent(d, surface, surface, ctx))
            throw std::runtime_error("No EGL context");
        std::cout << glGetString(GL_RENDERER) << "\n";
        dc::App app(1986,argv[1]);
        app.scene.init(argv[1]);
        app.ui.init(argv[1]);
#ifdef DC_STILLS
#ifdef DC_DISTRICT_TRIAL
        if(argc>3 && std::string(argv[3])=="--survey"){
            dc::survey(app,argc,argv);
            return 0;
        }
#endif
        if(argc>3 && std::string(argv[3])=="--weapons") {
            dc::weaponStills(app,argv[2],argc>4?argv[4]:"",argc>5?argv[5]:"");
            return 0;
        }
        if(studio) { dc::turntable::capture(app,argc,argv,target); return 0; }
        if(portraits) { dc::seven::rollcall(app,argv[2],target,std::string(argv[5])); return 0; }
        if(seven) { dc::seven::capture(app,argc,argv,target); return 0; }
        if(reel) { dc::showreel::capture(app,argc,argv,target); return 0; }
        if(argc>3 && std::string(argv[3])=="--dose") {
            const std::string cut=argc>4?argv[4]:"test";
            std::vector<std::string> cuts;
            if(cut=="poses")cuts={"crouch","prone","wall"};
            else if(cut=="fit")cuts={"filters","mask","fists","bare","radio","shield"};
            else if(argc>4)cuts.assign(argv+4,argv+argc);
            else cuts={cut};
            for(size_t k=0;k<cuts.size();++k) {
                if(k) {
                    app.game=dc::Game(1986);
                    app.alive=false;
                    app.show(dc::Base);
                }
                dc::doseStills(app,argv[2],cuts[k],argv[1]);
            }
            return 0;
        }
        if(argc>3 && std::string(argv[3])=="--hunts") {
            dc::huntStills(app,argv[2]);
            return 0;
        }
        if(argc>3 && std::string(argv[3])=="--workbench") {
            // A reproducible, local safehouse profile. Show real inventory,
            // mounted hardware, handling and a saved recipe comparison.
            using namespace dc;
            app.v.time=2;
            auto capture=[&](const char *name){screenStill(app,std::string(argv[2])+name);};
            auto &u=app.user();
            u.gear.active=Sling;
            auto &gun=u.gear.arms[Sling];
            gun={Lumen,{Prism,Reservoir,Hush,None,Laser,Walnut,Post,Cradle,None,WellMag,DuskCoil},26};
            for(Item k:{Lumen,Keel,Shrike,RedlineCoil,Veil,Surge,Lance,Echo,Gyro,Oracle,Spur,Flywheel,Pinpoint,Strut,Rake,Stub}) {
                if(!u.stash.add(k))throw std::runtime_error("No room in workbench sample");
            }
            u.builds[0]={Lumen,gun.parts,"NIGHT WATCH"};
            u.builds[1]={Lumen,{Oracle,None,Surge,Gyro,None,Walnut,Post,Cradle,Lance,WellMag,RedlineCoil},"OVERLOOK"};
            u.builds[2]={Lumen,{Pinpoint,Flywheel,Veil,None,Laser,Spur,Rake,Strut,Stub,None,DuskCoil},"CLOSE QUARTERS"};
            if(!u.valid())throw std::runtime_error("Invalid workbench sample");
            app.show(Pack);
            app.inv.selected=Lumen;
            app.inv.chosen={Place::Wear,Sling};
            capture("bench-inventory");
            app.show(Bench);
            app.benchSlot=coilSlot;
            capture("bench");
            app.work.handling=true;
            app.mx=935;app.my=188;
            capture("bench-handling");
            app.work.catalogue=true;
            app.benchSlot=0;
            app.mx=982;app.my=271;
            capture("bench-catalogue");
            app.work.catalogue=false;
            app.work.presets=true;
            app.work.selected=1;
            app.benchSlot=-1;
            app.mx=24;app.my=48;
            capture("bench-builds");
            app.work.rack=true;
            capture("bench-weapons");
            return 0;
        }
        if(argc>3&&std::string(argv[3])=="--items"){
            dc::itemSheet(app.ui,argv[2]);
            return 0;
        }
        if(argc>3 && std::string(argv[3])=="--credits") {
            dc::creditStills(app,argv[2]);
            return 0;
        }
        if(argc>3 && std::string(argv[3])=="--bags") {
            dc::bagStills(app,argv[2]);
            return 0;
        }
        if(tour && argc>5 && std::string(argv[4])=="--lighting"){dc::lightStills(app.ui,argv[2],argv[5]);return 0;}
        if(tour && argc>4 && (std::string(argv[4])=="--pursuit" || std::string(argv[4])=="--swallow")){
            dc::diveStudy(app,argv[2],std::string(argv[4])=="--swallow",argc>5&&std::string(argv[5])=="film");return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--operator"){
            if(argc>5 && std::string(argv[5])=="receivers")dc::receiverPlates(app,argv[2]);
            else dc::operatorStudy(app,argv[2],argc>5 && std::string(argv[5])=="film");
            return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--ordnance"){
            dc::ordnanceStudy(app,argv[2],argc>5 && std::string(argv[5])=="film");return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--throws"){
            dc::throwStudy(app,argv[2],argc>5 && std::string(argv[5])=="film");return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--negative"){
            dc::negativeStudy(app,argv[2],argc>5 && std::string(argv[5])=="film");return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--porter"){
            if(argc>5 && std::string(argv[5])=="combo") {
                dc::VisitorFilm reel(app,argv[2],"porter-combo",false);
                dc::porterCombo(reel,0);
            } else if(argc>5 && std::string(argv[5])=="loot")dc::porterLoot(app,argv[2]);
            else if(argc>5 && std::string(argv[5])=="floors")dc::porterFloors(app,argv[2]);
            else dc::porterStudy(app,argv[2],argc>5 && std::string(argv[5])=="film");
            return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--moth"){
            dc::mothStudy(app,argv[2],argc>5 && std::string(argv[5])=="film");return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--kiln"){
            if(argc>5 && std::string(argv[5])!="plates")dc::kilnStudy(app,argv[2],std::string(argv[5])=="film");
            else dc::kilnPlates(app,argv[2]);
            return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--visitors"){
            if(argc>5 && std::string(argv[5])=="field")dc::visitorField(app,argv[2]);
            else if(argc>5 && std::string(argv[5])=="falls")dc::visitorFalls(app,argv[2]);
            else if(argc>5)dc::visitorAttacks(app,argv[2],std::string(argv[5])=="film");
            else dc::visitorStills(app,argv[2]);
            return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--rain"){
            dc::puddleStills(app,argv[2],argc>5?argv[5]:"all");return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--undertide"){
            dc::undertideStills(app,argv[2],argc>5 && std::string(argv[5])=="film");return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--openings"){dc::openingStills(app,argv[2]);return 0;}
        if(tour && argc>4 && std::string(argv[4])=="--gates"){dc::gateStills(app,argv[2]);return 0;}
        if(tour && argc>4 && std::string(argv[4])=="--growths"){dc::growthStills(app,argv[2]);return 0;}
        if(tour && argc>4 && std::string(argv[4])=="--prints"){dc::printStills(app,argv[2]);return 0;}
        if(tour && argc>4 && std::string(argv[4])=="--melee"){
            dc::meleeStills(app,argv[2],argc>5 ? argv[5] : "all");return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--wayfinding"){
            dc::wayfindingStills(app,argv[2],argc>5 ? argv[5] : "all");return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--arrivals"){dc::arrivalStills(app,argv[2]);return 0;}
        if(tour && argc>4 && std::string(argv[4])=="--choir"){
            if(argc>5 && std::string(argv[5])=="film")dc::choirFilm(app,argv[2]);
            else dc::choirStills(app,argv[2]);
            return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--clock"){dc::clockStills(app,argv[2]);return 0;}
        if(tour && argc>4 && std::string(argv[4])=="--health"){dc::healthStills(app,argv[2]);return 0;}
        if(tour && argc>4 && std::string(argv[4])=="--cast"){dc::castStills(app,argv[2]);return 0;}
        if(tour && argc>4 && std::string(argv[4])=="--kits"){dc::stowStills(app,argv[2]);return 0;}
        if(tour && argc>4 && std::string(argv[4])=="--supplies"){dc::supplyStills(app,argv[2]);return 0;}
        if(tour && argc>4 && std::string(argv[4])=="--creatures"){
            dc::creatureFilm(app,argv[2],argc>5 && std::string(argv[5])=="film");
            return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--studies"){dc::studyStills(app,argv[2]);return 0;}
        if(tour && argc>4 && std::string(argv[4])=="--falls"){
            dc::fallStills(app,argv[2],argc>5 && std::string(argv[5])=="film");return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--anatomy"){dc::anatomyStills(app,argv[2]);return 0;}
        if(tour && argc>4 && std::string(argv[4])=="--encounters"){dc::encounterStills(app,argv[2]);return 0;}
        if(tour && argc>4 && std::string(argv[4])=="--investigate"){
            dc::investigationStills(app,argv[2],argc>5 && std::string(argv[5])=="film");
            return 0;
        }
        if(tour && argc>4 && std::string(argv[4])=="--field"){dc::fieldStills(app,argv[2]);return 0;}
        if(tour && argc>4 && std::string(argv[4])=="--recordings"){dc::recordingStills(app,argv[2]);return 0;}
        if(tour && argc>4 && std::string(argv[4])=="--squads"){dc::squadStills(app,argv[2]);return 0;}
        if(tour){dc::districtTour(app,argv[2],argc>4?argv[4]:"");return 0;}
        if(containers){dc::containerSheets(app,argv[2],target,argc>4 && std::string(argv[4])=="distant");return 0;}
        if(props){dc::propSheet(app,argv[2],target);return 0;}
        if(target!=1280){
            dc::stills(app,argv[2],target,argc>5?argv[5]:"all");
            return 0;
        }
#endif
        if (argc > 3) {
            dc::benchmark(app, 3);
            return 0;
        }
        auto capture = [&](const char *name) {
            app.scene.render(app.game, 0, app.v, 1280, 720);
            app.draw();
            std::vector<uint8_t> pixels(1280 * 720 * 4);
            glReadPixels(0, 0, 1280, 720, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
            std::ofstream out(std::string(argv[2]) + name + ".rgba", std::ios::binary);
            out.write((const char *)pixels.data(), pixels.size());
            auto err = glGetError();
            if (err)
                throw std::runtime_error("GL error " + std::to_string(err));
            std::cout << name << " " << app.scene.tris << " triangles " << app.scene.draws
                      << " scene draws\n";
        };
        auto click=[&](int x,int y) {
            SDL_Event event{};
            event.type=SDL_EVENT_MOUSE_BUTTON_DOWN;
            event.button.button=SDL_BUTTON_LEFT;
            event.button.x=float(x);
            event.button.y=float(y);
            app.event(event);
            app.draw();
            event.type=SDL_EVENT_MOUSE_BUTTON_UP;
            app.event(event);
            app.update(.016f);
        };
        app.v.time = 2;
        capture("base");
        click(580,672);
        if(app.page!=dc::Relay) throw std::runtime_error("Relay log entry");
        capture("relay-log");
        click(132,666);
        click(441,672);
        if (app.page != dc::Archive) throw std::runtime_error("Field archive entry");
        click(676,37);
        click(150,249);
        if (app.archiveId != 5) throw std::runtime_error("Scavenger file");
        capture("archive");
        click(1148,474);
        if (app.archiveView != 1) throw std::runtime_error("Field archive headshot");
        capture("headshot");
        click(1047,520);
        if(app.archiveView!=2)throw std::runtime_error("Motion study");
        capture("motion");
        click(711,592);
        if(app.archiveClip!=3) throw std::runtime_error("Search clip selection");
        app.archiveStart=app.v.time-1.4f;
        app.archiveYaw=-.82f;
        capture("search");
        click(150,347);
        if(app.archiveId!=7 || app.archiveView!=2)throw std::runtime_error("Motion study subject");
        click(464,591);
        if(app.archiveClip!=1)throw std::runtime_error("Walk clip selection");
        capture("walk");
        click(959,37);
        click(150,249);
        click(941,474);
        if (app.archiveId != 23 || app.archiveView) throw std::runtime_error("Authority file");
        capture("authority");
        click(1148,37);
        click(150,249);
        if(app.archiveId!=29) throw std::runtime_error("Coming soon subjects");
        capture("coming-soon");
        click(788,37);
        click(150,361);
        click(147,592);
        if(app.page!=dc::FieldGuide || app.report!=0) throw std::runtime_error("FieldGuide navigation");
        capture("horror-guide");
        click(150,314);
        if(app.report!=6)throw std::runtime_error("Operator report");
        capture("guide-operator");
        click(140,590);
        if(app.page!=dc::Archive || app.archiveView!=2)throw std::runtime_error("Operator in motion");
        click(954,376);
        if(app.archiveClip!=3)throw std::runtime_error("Operator recording");
        app.archiveStart=app.v.time-.68f;
        capture("operator-motion");
        click(150,592);
        click(150,536);
        if(app.report!=14)throw std::runtime_error("Kiln report");
        capture("guide-kiln");
        click(150,121);
        click(140,667);
        if(app.page!=dc::Archive || app.archiveView!=2) throw std::runtime_error("Recording shortcut");
        click(132,666);
        if (app.page != dc::Base) throw std::runtime_error("Field archive exit");
        click(100,660);
        if (app.page!=dc::Options) throw std::runtime_error("Settings navigation");
        capture("settings");
        app.show(dc::Base);
        click(1063,575);
        if(app.page!=dc::Shop || app.vendor!=0) throw std::runtime_error("First contact");
        capture("traders");
        click(127,576);
        if(!app.user().accepted) throw std::runtime_error("First job");
        app.message = 0;
        capture("contract");
        click(270,662);
        if (app.page!=dc::Pack) throw std::runtime_error("Gear after accepting");
        capture("loadout");
        app.show(dc::Bench);
        capture("bench");
        app.show(dc::Pack);
        click(1160,36);
        if (app.page!=dc::Briefing || app.alive) throw std::runtime_error("Select district");
        capture("briefing");
        click(1100,117);
        if(!app.game.bits.district) throw std::runtime_error("Switch to Silt");
        capture("silt-briefing");
        click(710,113);
        click(1110,664);
        if (app.page != dc::Raid)
            throw std::runtime_error("Failed deployment");
        app.message = 0;
        capture("raid");
        app.v.ads=1;
        capture("optic");
        app.v.optic=false;
        capture("iron");
        app.v.ads=0;
        app.v.optic=true;
        app.show(dc::Pack);
        capture("field");
        {
            auto player=app.pack();
            auto actor=app.me();
            app.pack().gear.set(7,dc::Trauma);
            app.game.damage(0,23,6,dc::Zone::RightArm);
            app.game.damage(0,49,7,dc::Zone::LeftLeg);
            app.show(dc::Triage);
            app.focusZone=dc::Zone::LeftLeg;
            capture("health");
            app.show(dc::Raid);
            capture("bleeding");
            app.pack()=player;
            app.me()=actor;
            app.game.effects.clear();
        }
        app.show(dc::Raid);
        app.game.night = true;
        capture("night");
        app.command(dc::Action::Light,0);
        capture("torch");
        app.command(dc::Action::Light,0);
        app.command(dc::Action::Use,dc::Glowstick);
        capture("stick");
        app.command(dc::Action::Use,dc::Flare);
        capture("flare");
        app.game.beacons = {};
        app.game.night = false;
        app.watchHold=5;
        app.showExits=true;
        capture("extracts");
        app.show(dc::Help);
        capture("help");
        app.show(dc::Raid);
        app.me().pos = {-4, 55};
        app.v.yaw = .88f;
        app.v.pitch = -.14f;
        capture("relay");
        app.me().pos = {0, 10};
        app.v.yaw = 0;
        app.v.pitch = .1f;
        capture("factory");
        app.me().pos = {-43, 44};
        capture("forest");
        app.me().pos = dc::sites[0];
        app.command(dc::Action::Inspect, 0);
        dc::finishSearch(app.game);
        app.show(dc::Pack);
        capture("pack");
        app.show(dc::Raid);
        app.me().pos = {1, 52.3f};
        app.v.yaw = 0;
        app.v.pitch = .15f;
        app.game.time = 181;
        app.game.haunt.choirAt = 1;
        capture("choir");
        app.me().pos = {0, 71};
        app.v.pitch = -.04f;
        app.game.a[7].pos = {0, 66};
        app.game.a[7].faction = 2;
        app.game.a[7].yaw = dc::pi;
        capture("hollow");
        app.me().pos = {42, 51};
        app.v.pitch = .16f;
        app.game.haunt.breach = {41, 43};
        app.game.haunt.breachAt = 1;
        app.game.time = 231;
        capture("undertide");
        app.game.a[7].faction=1;
        app.game.a[7].pos={-.35f,66};
        app.game.a[7].yaw=2.86f;
        app.me().pos={0,69.8f};
        app.v.pitch=-.145f;
        capture("warden");
        app.game.a[7].faction=0;
        app.game.a[7].look=7;
        capture("courier");
        app.game.a[7].faction=dc::scavFaction;
        app.game.a[7].look=0x16;
        capture("scavenger");
        app.game.a[7].look=0x24;
        app.game.a[7].yaw=.2f;
        capture("runner");
        app.game.a[7].look=0x05|dc::scavSearch;
        app.game.a[7].yaw=2.12f;
        app.game.a[7].pose=1;
        app.game.a[7].pos={-.62f,66.5f};
        app.game.loot[28].pos={.03f,66.93f};
        app.v.pitch=-.241f;
        capture("looting");
        {
            auto &g=app.game;
            app.me().pos={1.1f,61.9f};
            app.me().yaw=app.v.yaw=0;
            app.v.pitch=-.21f;
            g.a[7]={};
            g.a[7].hp=65;
            g.a[7].pos={.62f,58.4f};
            g.a[7].faction=1;
            g.a[7].look=0x17;
            g.a[7].yaw=dc::pi;
            auto frame=[&](float dt) {
                app.scene.updateEffects(g,dt,0);
                g.effects.clear();
            };
            for (int k=0; k<8; k++) {
                g.trace(0,{app.me().pos,{1.5f+.10f*k,56},1.49f,1.15f+.13f*(k%4)},false,g.bits);
                frame(.065f);
            }
            g.damage(7,28,0,dc::Zone::Chest);
            frame(.11f);
            g.trace(0,{app.me().pos,g.a[7].pos,1.59f,1.28f},true,g.bits);
            g.damage(7,48,0,dc::Zone::Chest);
            frame(.016f);
            frame(.06f);
            capture("impact");
            app.v.pitch=-.32f;
            for(int j=0;j<175;j++) frame(1.f/60);
            capture("aftermath");
            app.me().pos={1.35f,60.45f};
            app.v.pitch=-.47f;
            app.v.yaw=-.15f;
            capture("remains");
        }
        app.game.settle(0,true);
        app.update(.016f);
        app.show(dc::Briefing);
        click(1100,110);
        click(1120,669);
        if(app.page!=dc::Raid || app.game.bits.district!=1)
            throw std::runtime_error("Silt deployment");
        app.message=0;
        capture("silt");
        app.me().pos={0,54};
        app.v.pitch=.14f;
        app.v.yaw=-.48f;
        capture("chapel");
        // A staged cast shot also exercises every model in one dynamic batch.
        for(int j=1;j<dc::actors;j++)app.game.a[j].hp=0;
        app.me().pos={0,66};
        app.v.pitch=-.13f;
        app.v.yaw=0;
        for(int i=0;i<4;i++){
            auto &r=app.game.a[dc::firstScav+i];
            r.hp=72;
            r.look=uint8_t((i<<4)|4|(i==0||i==3?1:0)|(i%2?2:0));
            r.pos={-2.1f+i*1.4f,60.6f};
            r.pose=0;
            r.yaw=dc::pi+(i-1.5f)*.17f;
        }
        app.me().pos={0,66};
        app.pack().gear.active=dc::Holster;
        capture("rivals");
        app.game.night=true;
        app.game.a[dc::firstScav].look|=8;
        app.game.a[dc::firstScav+3].look|=8;
        capture("rival-lights");
    } catch (const std::exception &e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
