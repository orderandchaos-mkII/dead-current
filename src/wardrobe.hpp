#pragma once
#include <array>
#include <cstdint>

namespace dc {
constexpr int raiderCount=5;
namespace wear {
// Only the first seven entries have unlockable styles. Jacket and Coat
// share a single place on the body. Keeping their distinct item IDs lets
// a player collect either independently.
enum Part : uint8_t { Hat, Goggles, Mask, Jacket, Coat, Boots, Trousers, Parts,
                      Face=Parts, Hair, Collar, Accessory, BackTool, Armwear, Choices };
enum Line : uint8_t { Original, Courier, Dock, Dispatch, Signal, Furnace, Wraith, Lines };
enum Dye : uint8_t { Factory, Ink, Pearl, Oxide, Saffron, Kelp, Lagoon, Cobalt, Orchid, Rose, Dyes };
enum Extra : uint8_t { NoExtra, Radio, Tester, Lanterns, Pass, Extras };
enum Tool : uint8_t { NoTool, Rope, Aerial, Poles, Net, Tools };
enum ArmDetail : uint8_t { Plain, Armband, WorkCuffs, RescueBand, Prosthesis, ArmDetails };
constexpr const char *partNames[Choices]={"Hat + hood","Goggles","Mask","Jacket","Coat","Boots","Trousers",
                                         "Face","Hair","Collar","Utility","Back tool","Arm detail"};
constexpr const char *dyeNames[Dyes]={"Original","Carbon","Bone","Oxblood","Signal yellow","Olive","Lagoon","Cobalt","Violet","Hot pink"};
enum class Source { Base, Starter, Extraction, Grant };
struct Collection {
    Source source;
    const char *name,*tier,*pieces[Parts];
};
constexpr Collection catalogue[Lines]={
    {Source::Base,"Raider issue","ORIGINAL",{"Original","Original","Original","Original","Original","Original","Original"}},
    {Source::Starter,"Night Freight","ISSUE",{"Waybill cap","Road glare","Half filter","Dispatch bomber","Split duster","Yard stompers","Cargo fatigues"}},
    {Source::Starter,"Floodline","ISSUE",{"Watch beanie","Dive glass","Twin intake","Float jacket","Storm slicker","Waders","Oilskins"}},
    {Source::Extraction,"Civic Patrol","UNCOMMON",{"Patrol peak","Crowd shield","Grid respirator","Duty tunic","Watch overcoat","Patrol boots","Dress stripe"}},
    {Source::Extraction,"Relay Crew","RARE",{"Aerial cap","Scan band","Vocoder","Patch jacket","Relay mantle","Cable climbers","Splice cargos"}},
    {Source::Extraction,"Kiln Shift","RARE",{"Stoker wrap","Arc lenses","Dust trap","Weld leathers","Heat shroud","Steel toes","Forge canvas"}},
    {Source::Extraction,"Ghost Circuit","SIGNATURE",{"Circuit hood","Phase visor","Blank face","Vector jacket","Razor tails","Silent tread","Night weave"}}
};
// Stable IDs and mask bits. The old helmet (1), body armour (6) and
// webbing (7) slots stay retired. No clothing reward can grant equipment.
using Id=uint16_t;
constexpr int slotCode[Parts]={0,2,3,4,5,8,9};
constexpr int partOf(Id id) {
    for(int i=0;i<Parts;++i)if(slotCode[i]==(id&15))return i;
    return -1;
}
constexpr Id item(int line,int part){return unsigned(part)<Parts?Id((line<<4)|slotCode[part]):0;}
constexpr Id bundle(int line){return Id(0x100|line);}
constexpr bool piece(Id id){return (id>>4)>0 && (id>>4)<Lines && partOf(id)>=0;}
constexpr uint16_t bit(Id id){return uint16_t(1u<<(id&15));}
using Ownership=std::array<uint16_t,16>;
constexpr int total=(Lines-1)*Parts;
constexpr uint16_t collectionMask() {
    uint16_t result=0;
    for(auto code:slotCode)result|=1u<<code;
    return result;
}
constexpr uint16_t whole=collectionMask();
constexpr Ownership available(bool starters) {
    Ownership result{};
    for(int i=1;i<Lines;++i)
        if(!starters || catalogue[i].source==Source::Starter)result[i]=whole;
    return result;
}
constexpr auto issued=available(true),all=available(false);
// The low nibble selects a collection, an original individual piece or
// explicit removal. Only collection styles can carry a high-nibble dye.
constexpr int Classic=8,Off=15;
static_assert(Lines<=Classic && Classic+raiderCount<=Off && Dyes<=16);
constexpr bool outer(int part){return part==Jacket || part==Coat;}
constexpr bool classic(int part,int code) {
    if(code==Off)return part==Hat || part==Mask || part==Goggles;
    if(code<Classic || code>=Classic+raiderCount)return false;
    int i=code-Classic;
    if(part==Hat)return i<=3;
    if(!i)return false; // Zero is the original courier piece.
    if(part==Mask)return i<=2;
    if(outer(part))return (part==Coat)==(i==2);
    return part==Goggles || part==Boots || part==Trousers;
}
enum class Cover { Bare, Hood, Hat, Helmet };
struct Headwear {
    Cover cover;
    int hood; // dye source, Parts for an issue hood, -1 for none
    bool folded() const {return hood>=0 && cover!=Cover::Hood;}
};
struct Outfit {
    std::array<uint8_t,Choices> codes{};
    int choice(int part) const {return codes[part]&15;}
    int line(int part) const {return part<Parts && choice(part)<Lines?choice(part):0;}
    int dye(int part) const {return codes[part]>>4;}
    bool off(int part) const {return choice(part)==Off;}
    int original(int part) const {return choice(part)>=Classic && !off(part)?choice(part)-Classic:0;}
    int outerPart() const {return codes[Jacket]?Jacket:Coat;}
    int torso() const {return original(outerPart());}
    void set(int part,int value,int colour=0) {
        if(value && outer(part))codes[part==Jacket?Coat:Jacket]=0;
        codes[part]=uint8_t(value|(colour<<4));
    }
    void uncover(){for(auto part:{Hat,Goggles,Mask})set(part,Off);}
    void apply(int line,int cut=Jacket) {
        for(int i=0;i<Parts;++i)codes[i]=uint8_t(!outer(i) || i==cut?line:0);
    }
    static Outfit issue(int role) {
        Outfit out{};
        if(!role)return out;
        out.set(Face,role);out.set(Hair,role);out.set(Collar,role);
        out.set(role==2?Coat:Jacket,Classic+role);
        out.set(Boots,Classic+role);out.set(Trousers,Classic+role);
        out.set(Hat,role==2 || role==3?Classic+role:Original);
        out.set(Goggles,Classic+role);
        out.set(Mask,role>=3?Off:Classic+role);
        out.set(Accessory,role==1?Tester:role==2?Lanterns:NoExtra);
        out.set(BackTool,role==3?Rope:role==4?Aerial:NoTool);
        out.set(Armwear,role==1?WorkCuffs:role==3?RescueBand:role==4?Prosthesis:Plain);
        return out;
    }
    bool empty() const {for(auto v:codes)if(v)return false;return true;}
    bool valid() const {
        if((codes[Jacket] && codes[Coat]) || codes[Face]>=raiderCount || codes[Hair]>raiderCount ||
           codes[Collar]>raiderCount || codes[Accessory]>=Extras || codes[BackTool]>=Tools ||
           codes[Armwear]>=ArmDetails)return false;
        for(int i=0;i<Parts;++i) {
            const int v=codes[i];
            if(!v || classic(i,v))continue;
            if(!line(i) || dye(i)>=Dyes)return false;
        }
        return true;
    }
    Headwear headwear(bool helmet) const {
        const int hat=choice(Hat),coat=line(Coat);
        const bool lined=coat==Dock || coat==Signal || coat==Wraith;
        const bool hooded=hat==Wraith || hat==Classic || hat==Classic+1;
        const int hood=hooded?Hat:lined?Coat:(!line(outerPart()) && torso()<2)?Parts:-1;
        const bool capped=hat && !hooded && hat!=Off;
        return {helmet?Cover::Helmet:capped?Cover::Hat:hood>=0 && hat!=Off?Cover::Hood:Cover::Bare,hood};
    }
    bool matches(bool helmet) const {
        return valid() && (!helmet || headwear(false).cover!=Cover::Hat);
    }
    Outfit worn(bool helmet) const {
        Outfit result=*this;
        if(helmet && headwear(false).cover==Cover::Hat)result.codes[Hat]=0;
        return result;
    }
};
static_assert(sizeof(Outfit)==Choices);
struct Wardrobe {
    Ownership owned=issued;
    Outfit look{};
    uint8_t voice=0;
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
        return voice<raiderCount && permits(look);
    }
    bool untouched() const {
        return owned==issued && !latest && look.empty() && !voice;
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
