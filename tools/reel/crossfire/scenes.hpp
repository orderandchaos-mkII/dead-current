#include "raid.hpp"
void run(Roll &film,const string &name,int frames) {
    if(name=="breaker")film.handling(Breaker);
    else if(name=="lumen")film.handling(Lumen);
    else if(name=="shrike")film.handling(Shrike);
    else if(name=="vesper")film.handling(Vesper);
    else {
        Scene s(film,name,frames?frames:408);
        if(name=="hook"||name=="leap")s.hook();
        else if(name=="rail-shrike"||name=="witness-shrike")s.railStudy(Shrike,name=="witness-shrike");
        else if(name=="rail-toll"||name=="witness-toll")s.railStudy(Toll,name=="witness-toll");
        else if(name=="rail-kite"||name=="witness-kite")s.railStudy(Kite,name=="witness-kite");
        else if(name=="reflex"||name=="moon"||name=="title")s.closing();
        else if(name=="duel"||name=="ram"||name=="face"||name=="vent"||name=="rail"||name=="furnace")s.faceOff();
        else if(name=="exit"||name=="ferry")s.exitRun();
        else if(name=="venin"||name=="halo"||name=="sky"||name=="rush")s.flare();
        else if(name.rfind("runline",0)==0||name=="flight")s.manHunt();
        else if(name=="mill"||name=="steel")s.works();
        else if(name=="approach"||name=="docks"||name=="hero"||name=="lamps")s.docks();
        else if(name=="intercept"||name=="loot"||name=="ice"||name=="ice-wide"||name=="guard"||name=="charge"||name=="hit"||name=="pursuit")s.ice();
        else if(name=="ox-wide"||name=="ox-low"||name=="rear"||name=="claw"||name=="punch"||name=="strike"||
                name=="high"||name=="side"||name=="chase"||name=="pincer"||name=="hunted"||name=="back"||
                name=="crane"||name=="fence"||name=="reverse"||name=="clash"||name=="cross")s.cross();
        else throw std::runtime_error("No camera for "+name);
    }
}
