#pragma once
#include <array>
#include <cstdint>

namespace dc {
constexpr int raiderCount=5;
namespace wear {
// Stable catalogue codes. Keep the codes when changing a display name
// or moving a piece around in the picker. Code zero is the original look.
enum Part : uint8_t { Hat=0, Helmet=1, Goggles=2, Mask=3, Jacket=4, Coat=5, Armour=6, Rig=7, Boots=8, Trousers=9, Parts };
enum Line : uint8_t { Original=0, Courier=1, Dock=2, Dispatch=3, Signal=4, Furnace=5, Wraith=6, Lines };
enum Dye : uint8_t { Factory, Ink, Pearl, Oxide, Saffron, Kelp, Lagoon, Cobalt, Orchid, Rose, Dyes };
constexpr const char *partNames[Parts]={"Hat","Helmet","Goggles","Mask","Jacket","Coat","Body armour","Rig","Boots","Trousers"};
constexpr const char *dyeNames[Dyes]={"Original","Carbon","Bone","Oxblood","Signal yellow","Olive","Lagoon","Cobalt","Violet","Hot pink"};
// An additional collection cannot silently enter the free reward pool.
enum class Source { Base, Starter, Extraction, Grant };
struct Collection {
    Source source;
    const char *name,*tier,*pieces[Parts];
};
constexpr Collection catalogue[Lines]={
    {Source::Base,"Raider issue","ORIGINAL",{"Original","Original","Original","Original","Original","Original","Original","Original","Original","Original"}},
    {Source::Starter,"Night Freight","ISSUE",{"Waybill cap","Haul shell","Road glare","Half filter","Dispatch bomber","Split duster","Transit plates","Parcel sling","Yard stompers","Cargo fatigues"}},
    {Source::Starter,"Floodline","ISSUE",{"Watch beanie","Salvage dome","Dive glass","Twin intake","Float jacket","Storm slicker","Buoyancy shell","Rescue straps","Waders","Oilskins"}},
    {Source::Extraction,"Civic Patrol","UNCOMMON",{"Patrol peak","Riot guard","Crowd shield","Grid respirator","Duty tunic","Watch overcoat","Riot cuirass","Patrol belt","Patrol boots","Dress stripe"}},
    {Source::Extraction,"Relay Crew","RARE",{"Aerial cap","Radio helm","Scan band","Vocoder","Patch jacket","Relay mantle","Relay housing","Line harness","Cable climbers","Splice cargos"}},
    {Source::Extraction,"Kiln Shift","RARE",{"Stoker wrap","Foundry helm","Arc lenses","Dust trap","Weld leathers","Heat shroud","Slag plates","Tool webbing","Steel toes","Forge canvas"}},
    {Source::Extraction,"Ghost Circuit","SIGNATURE",{"Circuit hood","Ghost shell","Phase visor","Blank face","Vector jacket","Razor tails","Ceramic scales","Covert rig","Silent tread","Night weave"}}
};
// Item IDs reserve the low nibble for the part. A set has an independent
// ID and grants its constituent pieces through the same ownership rules.
using Id=uint16_t;
constexpr Id item(int line,int part){return Id((line<<4)|part);}
constexpr Id bundle(int line){return Id(0x100|line);}
constexpr bool piece(Id id){return (id>>4)>0 && (id>>4)<Lines && (id&15)<Parts;}
// Reserve one part mask per encodable collection. Issuing another
// collection, or a single style in a new line, leaves all previous IDs
// and bit positions intact. The motion packet still costs one byte/part.
static_assert(Parts<=16 && Lines<=16 && Dyes<=16);
using Ownership=std::array<uint16_t,16>;
constexpr int total=(Lines-1)*Parts;
constexpr uint16_t whole=(1u<<Parts)-1;
constexpr Ownership available(bool starters) {
    Ownership result{};
    for(int i=1;i<Lines;++i)
        if(!starters || catalogue[i].source==Source::Starter)result[i]=whole;
    return result;
}
constexpr auto issued=available(true),all=available(false);
constexpr uint16_t bit(Id id){return uint16_t(1u<<(id&15));}
// A rain hood belongs to its garment. A hat covers it, and a helmet
// overrides the hat. Neither equipping nor dropping gear edits the preset.
enum class Cover { Bare, Hood, Hat, Helmet };
struct Headwear {
    Cover cover;
    int hood; // source of fabric, Parts for the raider's own hood, -1 for none
    bool folded() const {return hood>=0 && cover!=Cover::Hood;}
};
struct Outfit {
    std::array<uint8_t,Parts> codes{};
    int line(int part) const {return codes[part]&15;}
    int dye(int part) const {return codes[part]>>4;}
    void set(int part,int line,int dye=0){codes[part]=uint8_t(line|(dye<<4));}
    void apply(int line){codes.fill(uint8_t(line));}
    bool empty() const {for(auto v:codes)if(v)return false;return true;}
    bool valid() const {
        for(auto v:codes)if((v&15)>=Lines || (v>>4)>=Dyes || (v && !(v&15)))return false;
        return true;
    }
    Headwear headwear(int role,bool helmet) const {
        const int hat=line(Hat),coat=line(Coat);
        const bool lined=coat==Dock || coat==Signal || coat==Wraith;
        const int hood=hat==Wraith?Hat:lined?Coat:role==0 || role==1?Parts:-1;
        // The marsh collector starts in a sou'wester. The Circuit hood
        // replaces that hat just as an explicitly chosen cap would.
        const bool capped=hat?hat!=Wraith:role==2;
        return {helmet?Cover::Helmet:capped?Cover::Hat:hood>=0?Cover::Hood:Cover::Bare,hood};
    }
    bool matches(bool helmet,bool plates) const {
        if(!valid() || (!plates && line(Armour)))return false;
        return helmet?(!line(Hat) || line(Hat)==Wraith):!line(Helmet);
    }
    // A style cannot confer equipment. Keep unrendered choices saved.
    Outfit worn(bool helmet,bool armour,bool rig) const {
        Outfit result=*this;
        // The Circuit hood still needs its colour when it is folded.
        if(!helmet)result.codes[Helmet]=0;
        else if(line(Hat)!=Wraith)result.codes[Hat]=0;
        if(!armour)result.codes[Armour]=0;
        if(!rig)result.codes[Rig]=0;
        return result;
    }
};
static_assert(sizeof(Outfit)==Parts);
struct Wardrobe {
    Ownership owned=issued;
    std::array<Outfit,raiderCount> looks{};
    Id latest=0;
    bool owns(Id id) const {return piece(id) && (owned[id>>4]&bit(id));}
    int count() const {
        int n=0;
        for(auto mask:owned)for(;mask;mask&=mask-1)++n;
        return n;
    }
    bool permits(const Outfit &look) const {
        if(!look.valid())return false;
        for(int i=0;i<Parts;++i)
            if(look.line(i) && !owns(item(look.line(i),i)))return false;
        return true;
    }
    bool valid() const {
        for(unsigned line=0;line<owned.size();++line)
            if((owned[line]&issued[line])!=issued[line] || (owned[line]&~all[line]))return false;
        if(latest && (!owns(latest) || catalogue[latest>>4].source!=Source::Extraction))return false;
        for(const auto &look:looks)if(!permits(look))return false;
        return true;
    }
    bool untouched() const {
        if(owned!=issued || latest)return false;
        for(auto &look:looks)if(!look.empty())return false;
        return true;
    }
    // Only the authority grants items. Repeated grants are idempotent.
    // A client can request a look, never a change to the ownership mask.
    bool grant(Id id) {
        if(piece(id)) {owned[id>>4]|=bit(id);return true;}
        if(id<=bundle(Original) || id>=bundle(Lines))return false;
        owned[id&15]|=whole;
        return true;
    }
    Id discover(uint32_t seed) {
        latest=0;
        std::array<Id,total> pool{};
        unsigned left=0;
        for(int line=1;line<Lines;++line) {
            if(catalogue[line].source!=Source::Extraction)continue;
            for(int part=0;part<Parts;++part) {
                const auto id=item(line,part);
                if(!owns(id))pool[left++]=id;
            }
        }
        if(!left)return 0;
        latest=pool[seed%left];
        grant(latest);
        return latest;
    }
};
} // namespace wear
} // namespace dc
