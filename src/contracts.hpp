#pragma once
// Included by gear.hpp inside dc, after the inventory definitions. A bit is
// a stable job ID. Story rows run M, V, I for each chapter, then side jobs.
enum class Objective : uint8_t { Recover, Survey, Supply, Militia, Horror };
struct Mission {
    const char *name;
    Item item;
    int site, building, reward, district, vendor;
    const char *brief;
    Objective objective=Objective::Recover;
    int needs=0;
    const char *address="";
    const char *venue=""; // Secondary buildings have no district.rooms index.
};
inline constexpr const char *traders[]={"Mara","Vale","Ion"};
constexpr int contractRadius=110;
constexpr bool combatJob(const Mission &m) {
    return m.objective==Objective::Militia || m.objective==Objective::Horror;
}
#ifdef DC_FULL_DISTRICTS
enum Contract {
    Mara1,Vale1,Ion1, Mara2,Vale2,Ion2, Mara3,Vale3,Ion3, Mara4,Vale4,Ion4, Mara5,Vale5,Ion5,
    HomeVisit,SpringRun,DeadSpot, MedicalRun,Escort,PrivateLine, Isolation,DrillStock,Darkroom,
    Rescue,HeavyLift,ClearAir, DayRate,GuardPost,LongFocus
};
constexpr int needs(int a,int b=-1,int c=-1) {
    return (1<<a)|(b<0?0:1<<b)|(c<0?0:1<<c);
}
// Only a reason is authored here. The tracker, trader and atlas derive
// the verb, target, floor, payment and prerequisites from the same row.
inline constexpr Mission jobs[]={
    // 1991. More strikes, unreliable power. Recovery jobs teach extraction.
    {"Cold chain",Sample,3,3,155,mapSize::highcross,0,
     "The blood bank lost power.",Objective::Recover,0,"B01","Outpatients"},
    {"Both ends",Coil,4,2,170,mapSize::blackpine,1,
     "Even a severed cable is live. We need an isolated pickup.",Objective::Recover,0,"C01","Kerr's Toolroom"},
    {"Time base",Circuit,0,0,145,mapSize::highcross,2,
     "The strike reports need a common clock.",Objective::Recover,0,"C01","Control Room"},

    {"On reserve",Cassette,363,-1,210,mapSize::highcross,0,
     "Match the ward outage to the meter log.",Objective::Survey,needs(Mara1,Ion1),"E20","Meter calibration shop"},
    {"Cold load",Circuit,0,0,235,mapSize::blackpine,1,
     "The idle furnace gives us a clean power reading.",Objective::Recover,needs(Vale1,Mara1),"B01","Furnace Control"},
    {"Clock drift",BlackBox,2,3,250,mapSize::blackpine,2,
     "Check the signal clock against the scales recorder.",Objective::Recover,needs(Ion1,Vale1),"A01","Dispatch Scales"},

    // The guards took over the laboratories. Identify the test and its records.
    {"Roll call",RailSlip,3,6,290,mapSize::blackpine,0,
     "Find which scientists the guards held at the lab.",Objective::Survey,needs(Mara2,Ion2),"H01","Barracks One"},
    {"Proof glass",Prism,1,1,325,mapSize::blackpine,1,
     "We need the optical standard to check the test trace.",Objective::Recover,needs(Vale2,Ion2),"F01","Sight Assembly"},
    {"Paper trail",Cassette,4,2,300,mapSize::highcross,2,
     "Trace the lab records through civilian dispatch.",Objective::Recover,needs(Ion2,Vale2),"C03","Public Records"},

    {"Forwarding",FerrySlip,1,1,390,mapSize::highcross,0,
     "The lab dispatch number is on the parcel register.",Objective::Survey,needs(Mara3,Ion3),"D01","Parcel Exchange"},
    {"Misfire",SpindleSlip,299,-1,575,mapSize::blackpine,1,
     "A clerk hid the 1982 test report in the till.",Objective::Survey,needs(Vale3,Mara3,Ion3),"F05","Test records"},
    {"Eight seconds",Recording,2,4,510,mapSize::highcross,2,
     "The recording smuggled out of the lab has surfaced.",Objective::Recover,needs(Ion3,Mara4,Vale4),"A01","Tenants' Union"},

    // Supply the team before the recorded events at the flooded facility.
    {"High water",Bandage,43,-1,460,mapSize::blackpine,0,
     "The recovery team needs dry dressings.",Objective::Supply,needs(Mara4,Ion4),"G09","Outfall watch"},
    {"Pump house",Motor,585,-1,525,mapSize::highcross,1,
     "The approach is flooded. The pump needs a spare.",Objective::Recover,needs(Vale4,Ion4),"F05","Valve store"},
    {"Open channel",Cell,52,-1,690,mapSize::blackpine,2,
     "Power the radio link before the team goes in.",Objective::Supply,needs(Ion4,Mara5,Vale5),"H07","Radio command"},

    // Optional contracts are leaves. No equipment or payout here gates a story job.
    {"Home visit",Patch,8,-1,130,mapSize::highcross,0,
     "The night nurse is down to her last patch.",Objective::Supply,needs(Mara1),"A03","Night nurse's maisonette"},
    {"Return spring",Spur,259,-1,150,mapSize::highcross,1,
     "Check the spring sizes for Vale's twin shotguns.",Objective::Survey,needs(Vale1),"D09","Switch motor shop"},
    {"Dead spot",Cell,27,-1,145,mapSize::blackpine,2,
     "The north signal box has gone quiet.",Objective::Supply,needs(Ion1),"D09","North signal box"},

    {"Triage",Trauma,114,-1,185,mapSize::blackpine,0,
     "Copy the burns unit's dressing layout.",Objective::Survey,needs(Mara2),"B05","Burns centre"},
    {"Escort",SplitJaw,31,-1,250,mapSize::highcross,1,
     "A Horror is cutting off medical deliveries.",Objective::Horror,needs(Vale2),"B13","Medical stores"},
    {"Private line",Cell,178,-1,335,mapSize::highcross,2,
     "The repair shop needs power to test quiet emitters.",Objective::Supply,needs(Ion2),"C02","Pocket radios and clocks"},

    {"Isolation",SumpMucus,93,-1,440,mapSize::highcross,0,
     "A Horror has trapped the pharmacist.",Objective::Horror,needs(Mara3),"A09","Estate dispensary"},
    {"Drill stock",Carapace,357,-1,270,mapSize::blackpine,1,
     "Check the plate sizes on the garrison order.",Objective::Survey,needs(Vale3),"H06","Quartermaster"},
    {"Darkroom",NightGlass,335,-1,405,mapSize::highcross,2,
     "The sales slips list the night lens coating.",Objective::Survey,needs(Ion3),"E13","Photo lab"},

    {"Quarry call",Trauma,316,-1,670,mapSize::blackpine,0,
     "The rescue crew has run out of trauma kits.",Objective::Supply,needs(Mara4),"G03","Quarry rescue"},
    {"Heavy lift",Hauler,588,-1,325,mapSize::highcross,1,
     "Copy the load test for the heavy harness.",Objective::Survey,needs(Vale4),"F08","Motor rewind"},
    {"Clear air",Vesper,56,-1,310,mapSize::blackpine,2,
     "Militia have the repeater under guard.",Objective::Militia,needs(Ion4),"H10","Hill repeater"},

    {"Day rate",Lumen,414,-1,680,mapSize::highcross,0,
     "A militia roadblock is holding up the ambulances.",Objective::Militia,needs(Mara5),"F13","Hire cars"},
    {"Guard post",Shrike,30,-1,710,mapSize::blackpine,1,
     "A patrol is blocking the optical works.",Objective::Militia,needs(Vale5),"F04","Plant security"},
    {"Long focus",Glass,287,-1,390,mapSize::blackpine,2,
     "The long scopes need a reference lens.",Objective::Recover,needs(Ion5),"F02","Lens grinding"}
};
inline constexpr int storyCount=Ion5+1;
inline constexpr int jobCount=int(std::size(jobs));
static_assert(jobCount==30 && jobCount==LongFocus+1);
constexpr int traderLevel(int vendor,int done) {
    int level=1;
    while(level<5 && (done & (1<<(level*3+vendor)))) ++level;
    return level;
}
struct Offer {
    int vendor=-1, level=1, extra=-1;
};
constexpr Offer offer(int k) {
    switch(k) {
    case Water: case Ration: case Patch: case Bandage: case Cell: case Glowstick: return {0};
    case Salts: return {0,1,HomeVisit};
    case Trauma: case Flare: return {0,2};
    case Stim: return {0,3};
    case Antiserum: return {0,4};
    case FlareBulb: return {0,5};

    case Courier: case Webbing: case Shell: case Weave: case Lumen: case Spur: case QuickMag: return {1};
    case Toll: return {1,1,SpringRun};
    case Vesper: case Morrow: case Survey: case HeelMag: case TanglePad: return {1,2};
    case Shrike: case Visor: case Rake: case Strut: case FogCapsule: return {1,3};
    case Carapace: return {1,3,DrillStock};
    case Breaker: case Stub: case Post: case SpineMag: return {1,4};
    case Hauler: return {1,4,HeavyLift};
    case Keel: case Lance: case Cradle: case Walnut: return {1,5};

    case Dross: case Fray: case Damp: case SaltShot: case LumenShard: case VesperRibbon:
    case KiteSpark: case Buck: case Torch: case Pinpoint: return {2};
    case Laser: return {2,1,DeadSpot};
    case DuskCoil: case Prism: case Reservoir: case Choke: case EchoLure: case Liner: return {2,2};
    case Hush: return {2,2,PrivateLine};
    case Flux: case Surge: case Glass: case WellMag: return {2,3};
    case NightGlass: return {2,3,Darkroom};
    case RedlineCoil: case Oracle: case Gyro: case Echo: case Flywheel: return {2,4};
    case Veil: case Cascade: case Drum: return {2,5};
    case Horizon: return {2,5,LongFocus};
    default: return {};
    }
}
constexpr int stockist(int k) {return offer(k).vendor;}
constexpr bool sold(int k) {return stockist(k)>=0;}
constexpr int unlockJob(Offer o) {
    return o.extra>=0 ? o.extra : o.level>1 ? 3*(o.level-1)+o.vendor : -1;
}
constexpr bool unlocked(int k,int done) {
    const auto o=offer(k);
    return o.vendor>=0 && traderLevel(o.vendor,done)>=o.level && (o.extra<0 || (done&(1<<o.extra)));
}
struct Recipe {
    int job;
    const char *tool;
    Item first,second,output;
    int input,count;
};
inline constexpr Recipe recipes[]={
    {MedicalRun,"Medical tray",Bandage,Patch,Trauma,2,1},
    {Escort,"Shell press",Buck,Tape,Slug,4,2},
    {ClearAir,"Charge jig",LumenShard,Cell,LumenCinder,12,6},
    {ClearAir,"Charge jig",VesperRibbon,Cell,VesperLace,18,9},
    {ClearAir,"Charge jig",KiteSpark,Cell,KiteWisp,8,4},
};
// A single job can unlock several listings but no side job can become
// a hidden prerequisite. Check the dependency graph at compile time.
constexpr bool validContracts() {
    for(int j=0;j<jobCount;++j) {
        const auto &m=jobs[j];
        if(m.vendor!=j%3 || (m.needs&~((1<<std::min(j,storyCount))-1)) || m.reward<=0) return false;
        for(int i=0;i<j;++i)if(m.district==jobs[i].district && m.site==jobs[i].site)return false;
    }
    return true;
}
static_assert(validContracts());
inline constexpr auto enclosure=[] {
    std::array<Item,jobCount> notes{};
    for(auto &note:notes)note=None;
    notes[Mara1]=ColdSlip; notes[Vale1]=DrainSlip; notes[Ion1]=RelaySlip;
    return notes;
}();
#else
// Small deterministic test districts use independent fixtures.
inline constexpr Mission jobs[]={
    {"Field call",Recording,0,0,140,0,0,"Recover the recording."},
    {"Cold chain",Sample,31,3,240,0,1,"Recover the sample."},
    {"Clock drift",BlackBox,30,1,320,0,2,"Recover the black box."},
    {"Inspection",Idol,0,0,340,1,0,"Recover the idol."},
    {"Both ends",Coil,30,1,225,1,2,"Recover the coil."}
};
inline constexpr Item enclosure[]={RelaySlip,ColdSlip,SpindleSlip,ChapelSlip,DrainSlip};
inline constexpr int jobCount=int(std::size(jobs)), storyCount=jobCount;
constexpr bool unlocked(int k,int){return sold(k);}
constexpr int traderLevel(int,int){return 1;}
#endif
// Buying both pairs of shelves early leaves every mission reward intact.
#ifdef DC_FULL_DISTRICTS
inline constexpr int starterRows=20,rowsPerShelf=2;
inline constexpr int shelfPrices[]={600,1600};
inline constexpr int paidShelves=int(std::size(shelfPrices));
constexpr int extraRows(int j) {
    return j==HomeVisit || j==Darkroom ? 2 : j==HeavyLift ? 4 : 0;
}
constexpr int stashRows(int done,int shelves) {
    int rows=starterRows+rowsPerShelf*shelves;
    for(int j=storyCount;j<jobCount;j++)if(done&(1<<j))rows+=extraRows(j);
    return rows;
}
static_assert(stashRows((1<<jobCount)-1,paidShelves)==storeRows);
#else
inline constexpr int starterRows=storeRows,paidShelves=0;
constexpr int extraRows(int) {return 0;}
constexpr int stashRows(int,int){return storeRows;}
#endif
static_assert(std::size(jobs)==std::size(enclosure));
inline constexpr int jobMask=(1<<jobCount)-1,storyMask=(1<<storyCount)-1;
constexpr bool jobOpen(int j,int done) {
    return j>=0 && j<jobCount && (jobs[j].needs&done)==jobs[j].needs;
}
constexpr bool validProgress(int flags,int done) {
    if((flags|done)&~jobMask)return false;
    for(int j=0;j<jobCount;++j)if(((flags|done)&(1<<j))&&!jobOpen(j,done))return false;
    return true;
}
inline const char *objectiveName(const Mission &job) {
    switch(job.objective) {
    case Objective::Survey:return "Search the container";
    case Objective::Supply:return items[job.item].name;
    case Objective::Militia:return "Kill 1 militia guard";
    case Objective::Horror:return "Kill 1 Horror";
    default:return items[job.item].name;
    }
}
