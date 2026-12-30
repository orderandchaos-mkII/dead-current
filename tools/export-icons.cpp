// Offline geometry bridge for the Blender icon studio. Extract the real
// fictional devices from the same CPU mesh builder as the workbench.
#include "item_art.hpp"
#include "device-inspection.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <zlib.h>

namespace {
using namespace dc;
constexpr const char *keys[] = {
    "Water","Ration","Patch","Cell","Cable","Motor","Tape","Circuit","Amber","Pearl","Recording","Sample","BlackBox",
    "Prism","Oracle","Reservoir","Flux","Hush","Surge","Echo","Glass","Bandage","Trauma","Stim","Salts","Flare",
    "Glowstick","Torch","NightGlass","Liner","Satchel","Courier","Survey","Hauler","Webbing","Shell","Visor","Weave",
    "Carapace","Lumen","Vesper","Kite","Cassette","Coil","Idol","Antiserum","FogCapsule","EchoLure","FlareBulb",
    "TanglePad","LumenShard","VesperRibbon","KiteSpark","LumenCinder","VesperLace","KiteWisp",
    "SplitJaw","GallBladder","HaloEye","SumpMucus","NerveWhorl",
    "RelaySlip","SpindleSlip","ColdSlip","RailSlip","ChapelSlip","DrainSlip","DredgeSlip","FerrySlip","RedReel","DiverBell",
    "Keel","Shrike","Morrow","Breaker","Toll","Buck","Slug",
    "Pinpoint","Horizon","Drum","Flywheel","Choke","Veil","Gyro","Cascade","Laser","Spur","Walnut","Rake","Post",
    "Cradle","Strut","Lance","Stub","Dross","Fray","Damp","SaltShot","Aurora","Razor","Needle","Furnace",
    "QuickMag","WellMag","SpineMag","HeelMag","Credits","DuskCoil","RedlineCoil",
    "ChoirLarynx","OperatorCord","ListenerHorn","HartAntler","PorterTendon",
    "BellClapper","MothWing","TollThumb","NegativeLens","KilnRib",
    "RaspHock","VeninFang","HaloFilament","CankerBladder","ChoirReed","OperatorNode","ListenerDrum",
    "HartHeart","PorterDisc","BellYoke","MothAntenna","TollGland","NegativePetal","KilnLung",
    "MatLoom", "MatSeal", "MatSterile", "MatBush", "MatDriver", "MatPanel", "MatCloth",
    "MatBrine", "MatPlate", "MatFilter", "MatMarrow", "MatTile", "MatBlank", "MatKelp",
    "MatBraid", "MatDie", "MatQuartz", "MatRotor", "MatLamp", "MatSlide", "MatFlask",
    "MatSnips", "MatAwl", "MatMeter", "MatShears", "MatRivet", "MatScale", "MatForceps",
    "MatGauge", "MatSpigot", "MatOpticKey", "MatShuttle", "MatVice", "RadioKey", "LabKey",
    "PayKey", "RescueKey", "TestKey", "GuardKey"
};
static_assert(std::size(keys)==Count);
using Triangle=std::array<int,13>;
using Mesh=std::vector<Triangle>;

Mesh triangles(const Renderer &renderer,fit::Range range) {
    Mesh result;
    for (size_t i=range.first;i<range.last;i+=3) {
        Triangle t{};
        for (int j=0;j<3;++j) {
            V3 v=renderer.data.at(i+j).p;
            t[3*j]=std::lround(-v.z*100000);
            t[3*j+1]=std::lround(v.x*100000);
            t[3*j+2]=std::lround(v.y*100000);
        }
        const auto &a=renderer.data[i];
        auto channel=[](float c) { return int(std::lround(std::clamp(c,0.f,1.f)*255)); };
        t[9]=channel(a.c.x); t[10]=channel(a.c.y); t[11]=channel(a.c.z);
        t[12]=int(a.material>.5f);
        result.push_back(t);
    }
    return result;
}
Mesh scene(Renderer &renderer, Item frame, Item part=None, Item paired=None) {
    Kit kit{frame};
    if (part!=None) kit.parts.at(items[part].slot)=part;
    if (paired!=None) kit.parts.at(items[paired].slot)=paired;
    // Echo is a separate drawing layer. Its Flux prerequisite is applied
    // by the loadout validator before a player can ever see that pairing.
    renderer.data.clear();
    deviceModel(renderer,kit,0,true,true);
    return triangles(renderer,{0,renderer.data.size()});
}
// Multiset subtraction preserves the generator's triangle order. This
// leaves the live renderer and simulation independent of any baking code.
Mesh difference(const Mesh &a, const Mesh &b) {
    std::map<Triangle,int> seen;
    for (const auto &t:b) ++seen[t];
    Mesh out;
    for (const auto &t:a) {
        auto &n=seen[t];
        if (n) --n;
        else out.push_back(t);
    }
    return out;
}
void writeMesh(std::ostream &out,const Mesh &mesh) {
    if (mesh.empty()) throw std::runtime_error("Missing icon mesh");
    out<<'[';
    for (size_t i=0;i<mesh.size();++i) {
        out<<(i?",[":"[");
        for (size_t j=0;j<mesh[i].size();++j) out<<(j?",":"")<<mesh[i][j];
        out<<']';
    }
    out<<']';
}
bool library(const std::filesystem::path &path,const std::map<string,Mesh> &pieces) {
    std::ostringstream file;
    file<<'{';
    size_t n=0;
    for(const auto &[key,mesh]:pieces) {
        if(n++)file<<',';
        file<<std::quoted(key)<<':';
        writeMesh(file,mesh);
    }
    file<<'}';
    const auto bytes=file.str();
    auto f=gzopen(path.string().c_str(),"wb9");
    if(!f)return false;
    const int written=gzwrite(f,bytes.data(),bytes.size());
    return gzclose(f)==Z_OK && written==int(bytes.size());
}
}
int main(int argc,char **argv) {
    if (argc!=2) {std::cerr<<"Usage: export-icons <output-directory>\n";return 1;}
    namespace fs=std::filesystem;
    const fs::path dst=argv[1];
    fs::create_directories(dst);
    std::ofstream manifest(dst/"catalogue.json");
    manifest<<"[\n";
    for (int k=0;k<Count;++k) {
        Item item=Item(k);
        auto size=footprint(item);
        manifest<<"  {\"id\":"<<k<<",\"key\":"<<std::quoted(keys[k])<<",\"name\":"<<std::quoted(items[k].name)
                <<",\"group\":"<<std::quoted(groupName[itemGroup(item)])<<",\"width\":"<<size.w
                <<",\"height\":"<<size.h<<",\"slot\":"<<items[k].slot
                <<(requiresBench(k)?",\"bench\":true":"")<<"}"<<(k==Count-1?"\n":",\n");
    }
    manifest<<"]\n";
    manifest.close();
    if (!manifest) return 1;
    // Keep the art layers intact. An index into each stock mesh lets the
    // web inspector draw the removable pack on its native insertion axis.
    std::ofstream mounts(dst/"mounts.json");
    mounts<<"{";
    Renderer renderer;
    std::map<string,Mesh> pieces,hands;
    for (Item frame:frames) {
        const string key=keys[frame];
        const auto normal=scene(renderer,frame);
        pieces[key]=normal;
        const auto optics=scene(renderer,frame,Pinpoint);
        pieces[key+".body"]=difference(normal,difference(normal,optics));
        // Empty callouts use the same landmarks as the fitted models.
        mounts<<(frame==frames.front()?"\n":",\n")<<"  "<<std::quoted(key)<<": {";
        const auto vectors=[&](const char *label,auto points) {
            mounts<<std::quoted(label)<<":[";
            for(int i=0;i<partCount;i++) {
                const V3 p=points(frame,i)*.001f;
                mounts<<(i?",":"")<<'['<<0-p.z<<','<<p.x<<','<<p.y<<']';
            }
            mounts<<"],";
        };
        vectors("pins",fit::pin);
        vectors("travel",fit::travel);
        mounts<<"\"seats\":[";
        for(int i=0;i<partCount;i++)mounts<<(i?",":"")<<std::quoted(fit::seat(frame,i));
        mounts<<"],\"standard\":[";
        for(int i=0;i<partCount;i++)mounts<<(i?",":"")<<std::quoted(fit::standard[i]);
        mounts<<"],\"release\":"<<fit::release<<",\"opening\":"<<.001f*fit::jawOpening
              <<",\"extension\":"<<.001f*fit::extension;
        renderer.data.clear();
        Kit sample{frame};
        sample.parts[0]=Pinpoint;
        if(!isSidearm(frame))sample.parts[6]=Post;
        const auto ranges=fit::inspect(renderer,sample,{});
        // The two rails are mirrored copies. Record the moving cheeks
        // within the shared shoe, relative to the start of each module.
        const auto jaw=ranges.jaws[0];
        const size_t skip=jaw.first-ranges[0].first,count=jaw.last-jaw.first;
        if(!count || (!isSidearm(frame) && (ranges.jaws[1].first-ranges[6].first!=skip ||
                                           ranges.jaws[1].last-ranges.jaws[1].first!=count)))
            throw std::logic_error("Unregistered rail shoe on "+key);
        mounts<<",\"jaw\":["<<skip/3<<','<<count/3<<']';
        if(hasCoil(frame)) {
            const auto coil=ranges[coilSlot];
            if(coil.first>=coil.last || coil.last!=ranges[fit::Feed].first)
                throw std::logic_error("Unregistered coil on "+key);
            mounts<<",\"coil\":["<<coil.first/3<<','<<(coil.last-coil.first)/3<<']';
        }
        if(!isShotgun(frame)) {
            const auto range=ranges[fit::Feed];
            const auto &body=pieces.at(key+".body");
            if(range.first>=range.last || range.last!=3*body.size() ||
               !std::equal(body.begin(),body.end(),normal.begin()))
                throw std::logic_error("Unregistered feed on "+key);
            const V3 d=feedTravel(frame)*.001f;
            mounts<<",\"feed\":["<<range.first/3<<','<<(range.last-range.first)/3
                  <<','<<0-d.z<<','<<d.x<<','<<d.y<<']';
        }
        mounts<<"}";
        // One trigger hand per frame. Only the foregrip changes the
        // support pose at rest. These pieces never enter the item atlas.
        for(Item front:{None,Rake,Post}) {
            if(front!=None && !frameAccepts(frame,front))continue;
            renderer.data.clear();
            Kit hold{frame};
            hold.parts[6]=front;
            const auto pose=fit::inspect(renderer,hold,{});
            if(front==None)hands[key+".trigger"]=triangles(renderer,pose[fit::Right]);
            hands[key+"."+std::to_string(front==None?0:int(front))]=triangles(renderer,pose[fit::Left]);
        }
        for (int i=0;i<Count;++i) {
            Item item=Item(i);
            if (item==Glass || !frameAccepts(frame,item)) continue;
            string part=key+"."+keys[item];
            if(isCoil(item)) {
                // The display and feed also react to the coil in-game.
                // Only the cartridge itself belongs to the swappable mesh.
                renderer.data.clear();
                Kit fitted{frame};
                fitted.parts[coilSlot]=item;
                const auto pose=fit::inspect(renderer,fitted,{});
                pieces[part]=triangles(renderer,pose[coilSlot]);
            } else pieces[part]=difference(scene(renderer,frame,item),normal);
            if (item==Prism || item==Oracle)
                pieces[part+".Glass"]=difference(scene(renderer,frame,item,Glass),normal);
            // An extended barrel moves the muzzle attachment. Keep that
            // shifted attachment independent from the barrel itself.
            if (items[item].slot==2 && frameAccepts(frame,Lance))
                pieces[part+".Lance"]=difference(scene(renderer,frame,item,Lance),scene(renderer,frame,Lance));
        }
    }
    mounts<<"\n}\n";
    mounts.close();
    if(!mounts || !library(dst/"devices.json.gz",pieces) || !library(dst/"hands.json.gz",hands))return 1;
    std::cout<<int(Count)<<" catalogue items, "<<pieces.size()<<" device meshes, "<<hands.size()<<" glove poses\n";
}
