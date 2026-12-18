// Offline geometry bridge for the Blender icon studio. Extract the real
// fictional devices from the same CPU mesh builder as the workbench.
#include "item_art.hpp"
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
    "QuickMag","WellMag","SpineMag","HeelMag"
};
static_assert(std::size(keys)==Count);
using Triangle=std::array<int,13>;
using Mesh=std::vector<Triangle>;

Mesh scene(Renderer &renderer, Item frame, Item part=None, Item paired=None) {
    Kit kit{frame};
    if (part!=None) kit.parts.at(items[part].slot)=part;
    if (paired!=None) kit.parts.at(items[paired].slot)=paired;
    // Echo is a separate drawing layer. Its Flux prerequisite is applied
    // by the loadout validator before a player can ever see that pairing.
    renderer.data.clear();
    deviceModel(renderer,kit,0,true,true);
    Mesh result;
    for (size_t i=0;i<renderer.data.size();i+=3) {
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
                <<",\"height\":"<<size.h<<",\"slot\":"<<items[k].slot<<"}"<<(k==Count-1?"\n":",\n");
    }
    manifest<<"]\n";
    manifest.close();
    if (!manifest) return 1;
    Renderer renderer;
    std::map<string,Mesh> pieces;
    for (Item frame:frames) {
        const string key=keys[frame];
        const auto normal=scene(renderer,frame);
        pieces[key]=normal;
        const auto optics=scene(renderer,frame,Pinpoint);
        pieces[key+".body"]=difference(normal,difference(normal,optics));
        for (int i=0;i<Count;++i) {
            Item item=Item(i);
            if (item==Glass || !frameAccepts(frame,item)) continue;
            string part=key+"."+keys[item];
            pieces[part]=difference(scene(renderer,frame,item),normal);
            if (item==Prism || item==Oracle)
                pieces[part+".Glass"]=difference(scene(renderer,frame,item,Glass),normal);
            // An extended barrel moves the muzzle attachment. Keep that
            // shifted attachment independent from the barrel itself.
            if (items[item].slot==2 && frameAccepts(frame,Lance))
                pieces[part+".Lance"]=difference(scene(renderer,frame,item,Lance),scene(renderer,frame,Lance));
        }
    }
    std::ostringstream file;
    file<<'{';
    size_t n=0;
    for (const auto &[key,mesh]:pieces) {
        if (mesh.empty()) {std::cerr<<"Missing icon mesh for "<<key<<"\n";return 1;}
        if (n++) file<<',';
        file<<std::quoted(key)<<':';
        writeMesh(file,mesh);
    }
    file<<'}';
    const auto bytes=file.str();
    auto f=gzopen((dst/"devices.json.gz").string().c_str(),"wb9");
    if (!f || gzwrite(f,bytes.data(),bytes.size())!=int(bytes.size()) || gzclose(f)!=Z_OK) return 1;
    std::cout<<int(Count)<<" catalogue items, "<<n<<" device meshes\n";
}
