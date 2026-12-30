#include "orders.hpp"
#include "militia.hpp"

namespace dc::garrison {
namespace {
// The uniform also decides who gives orders. Keep that hierarchy reflected
// in the odds without turning every Warden into a guaranteed jackpot.
struct Issue {
    int two,three,four; // cumulative chances, per thousand
    int bare,pack,rig,spares,valuable,vestUpgrade;
    // Cumulative frame weights in catalogue order.
    int frame[frameCount];
};
constexpr Issue constable{ 94, 22, 5, 608,240,375, 79, 12,180, {185,465,591,600,776,860,888,1000}};
constexpr Issue patrol   {224, 60,16, 413,410,578,156, 25,115, {265,498,560,591,765,824,910,1000}};
constexpr Issue warden   {387,155,46, 228,600,760,244, 51,325, {367,552,562,642,803,836,973,1000}};
const Issue &rank(const Actor &v) {
    return v.costume()==5 ? warden : v.costume()==7 ? patrol : constable;
}
struct Draw {
    unsigned seed;
    int serial=0;
    int next(int n) {return int(orders::decision(seed,73,++serial)%unsigned(n));}
    bool odds(int permille) {return next(1000)<permille;}
    template<size_t N> Item pick(const Item (&items)[N]) {return items[next(int(N))];}
};

// Choose without replacement, including socket conflicts. A high roll can
// carry one specialist component. The other fittings are trade-offs such as
// a quick magazine or stock. No premium rounds or stacked damage boosts.
void fit(Kit &kit,Draw &draw,int count,bool watch) {
    constexpr Item specialist[]{Oracle,Horizon,Reservoir,Drum,Veil,WellMag,SpineMag,
                                DuskCoil,RedlineCoil,Flux,Lance,Cradle};
    constexpr Item everyday[]{Spur,Walnut,QuickMag,Post,Rake,Strut,Stub,Torch,Pinpoint,
                             Hush,Flywheel,HeelMag,Gyro};
    auto add=[&](const auto &choices) {
        Item pool[std::size(everyday)];
        static_assert(std::size(specialist)<=std::size(everyday));
        int n=0;
        for(Item part:choices) {
            const int slot=items[part].slot;
            if(!frameAccepts(kit.frame,part) || kit.parts[slot]!=None)continue;
            // Reserve long optics for the authored overwatch positions.
            if((part==Oracle || part==Horizon) && !watch)continue;
            if(part==Pinpoint && (count<2 || isShotgun(kit.frame)))continue;
            Kit candidate=kit;
            candidate.parts[slot]=part;
            if(candidate.valid() && candidate.capacity()>=std::min(3,frameProfile(kit.frame).capacity))pool[n++]=part;
        }
        if(!n)return;
        Item part=pool[draw.next(n)];
        kit.parts[items[part].slot]=part;
    };
    if(watch) {
        kit.parts[0]=(count>=3 && draw.odds(340)) ? (draw.odds(680)?Oracle:Horizon) : Prism;
        --count;
    }
    if(count>=3 && !watch && !isSidearm(kit.frame)) {
        add(specialist);
        --count;
    }
    for(int i=0;i<count;++i)add(everyday);
}
}

void issue(Actor &v,Bot &b,unsigned seed,bool overwatch) {
    b.supplySeed=seed;
    b.passKey=None;
    Draw draw{seed};
    auto &kit=b.issued;
    kit={};
    const auto &table=rank(v);
    const int frame=draw.next(1000);
    for(int i=0;i<frameCount;++i)if(frame<table.frame[i]){kit.frame=frames[i];break;}
    if(overwatch)kit.frame=frame<250 ? Keel : Lumen;
    const int roll=draw.next(1000);
    const int count=roll<table.four?4 : roll<table.three?3 : roll<table.two?2 : roll<1000-table.bare?1 : 0;
    fit(kit,draw,std::max(int(overwatch),count),overwatch);
    // Patrol marksmanship resolves a single projectile. Issue slugs in
    // those chambers and keep cheaper buck for the reserve stack.
    if(isShotgun(kit.frame))kit.choose(Slug);
    kit.charge=uint8_t(kit.capacity());
    v.weapon={kit.frame,kit.parts};
    v.swing.grip=isSidearm(kit.frame)?Grip::Short:Grip::Long;
    v.look=uint8_t((v.look&~7)|int(overwatch));
    if(draw.odds(table.pack))v.look|=4;
    if(draw.odds(table.vestUpgrade))v.look|=2;
}

void remains(Loot &c,const Actor &v,const Bot &b,int credits) {
    const auto &table=rank(v);
    Draw draw{b.supplySeed^0x5dffa1c7u};
    // The actual weapon, including partial coil draw and every fitted part,
    // is a single item. A soldier killed reloading leaves an empty gun.
    Kit kit=b.issued;
    if(isFrame(kit.frame)) {
        const int units=std::max(0,kit.capacity()*ticksPerUnit-b.firedRounds*kit.winding().draw);
        kit.charge=uint8_t((units+ticksPerUnit-1)/ticksPerUnit);
        kit.spent=uint8_t(kit.charge*ticksPerUnit-units);
        c.packs.setKit(Pockets::storeKey(kit.frame),kit);
        ++c.bag[kit.frame];
    }
    for(int slot=0;slot<2;++slot) {
        const Item part=slot?policeVest(v):Shell;
        if(part==None)continue;
        c.bag[part]++;
        c.packs.setLoss(Pockets::storeKey(part),b.wornLoss[slot]);
    }
    if(credits)c.bag[Credits]=credits;
    if(roomKey(b.passKey))c.bag[b.passKey]++;
    const Item rig=draw.odds(table.rig)?Webbing:None;
    const int packRoll=draw.next(1000);
    const Item pack=!(v.look&4)?None:packRoll<32 && v.costume()==5?Hauler:
            packRoll<165?Survey:packRoll<580?Courier:Satchel;
    if(rig!=None)++c.bag[rig];
    if(pack!=None)++c.bag[pack];
    // Reserve magazines stay in the rig. Personal finds must actually fit
    // the bag. Indexing a worn container by its stock key lets searches,
    // folding, trading and taking the entire bag follow the normal path.
    auto stash=[&](Item k,Item holder,int units=1) {
        if(holder!=None) {
            auto &grid=c.packs.nodes.try_emplace(Pockets::storeKey(holder),holder).first->second;
            bool turn=false;
            int pos=grid.space(k,turn);
            if(pos>=0) {
                grid.set(pos,k,turn,0,0,units);
                return;
            }
        }
        c.bag[k]+=units;
    };
    if(isFrame(kit.frame)) {
        Item ammo=ammoFor(kit.frame);
        int lot=stockLot(ammo);
        stash(ammo,rig,lot/2+draw.next(lot));
        if(draw.odds(table.spares))
            stash(kit.ammo(),pack,1+draw.next(std::max(1,stockLot(kit.ammo())/2)));
    }
    constexpr Item medical[]{Bandage,Bandage,Patch,Patch,Salts,Stim};
    constexpr Item personal[]{Ration,Water,Water,Cell,Glowstick,Flare,Tape,MatPlate,MatBrine,MatFilter};
    constexpr Item service[]{Cable,Tape,MatCloth,MatTile,MatShuttle,MatPlate,MatSnips,MatGauge,
                             MatKelp,MatBlank,MatVice,Circuit,MatAwl,MatFilter};
    constexpr Item kitBag[]{FogCapsule,TanglePad,Torch,Laser,Spur,Walnut,Trauma,MatMeter,MatShears,MatRivet,Antiserum};
    constexpr Item prize[]{Amber,MatLamp,MatBraid,MatRotor,MatQuartz,MatSlide,MatFlask,MatDie,Oracle,
                           NightGlass,MatOpticKey,MatScale};
    if(draw.odds(716))stash(draw.pick(medical),rig);
    if(draw.odds(586))stash(draw.pick(personal),None);
    const int finds=draw.next(1000);
    const int n=(finds<425)+(finds<158)+(finds<41)+(pack!=None);
    for(int j=0;j<n;++j) {
        const int roll=draw.next(1000);
        stash(roll<table.spares ? draw.pick(kitBag) : roll<600 ? draw.pick(service) : draw.pick(personal),pack);
    }
    if(draw.odds(table.valuable))stash(draw.pick(prize),pack);
}
} // namespace dc::garrison
