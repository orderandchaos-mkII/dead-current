// Export the public pages of the archive plus the actual game catalogue.
// Never ship the post-contract discoveries as promotional copy.
#include "archive.hpp"
#include "audio.hpp"
#include "foley.hpp"
#include "relay.hpp"
#include "contract-view.hpp"
#include "facilities.hpp"
#include "field-guide.hpp"
#include "specimens.hpp"
#include <iostream>
#include <iomanip>

int main(int argc,char **argv) {
    using namespace dc;
    using std::cout;
    using std::quoted;
    if(argc==2 && std::string(argv[1])=="--calls") {
        // Same dry recordings as the runtime, including its unusual attack
        // envelopes. No positional filters or added mastering on the site.
        for(int i=0;i<visitorCount;i++)for(auto cue:{Call::Idle,Call::Wind}) {
            const auto &clip=visitorClip(Visitor(i),cue);
            auto put=[](unsigned n,int bytes){for(int b=0;b<bytes;b++)std::cout.put(char(n>>(8*b)));};
            put(unsigned(clip.size()),4);
            for(float v:clip)put(uint16_t(std::lround(v*32767)),2);
        }
        return !std::cout;
    }
    cout<<"{\"audio\":["<<foley::programs<<","<<foley::takes<<","<<foley::calls<<","<<foley::forms
        <<","<<foley::sob<<","<<foley::chorus<<","<<foley::tide<<","<<foley::breach<<"],\"records\":[";
    for(int i=0;i<relay::openLeaves;i++) {
        const auto &r=relay::records[i];
        if (i) cout<<",";
        cout<<"["<<quoted(folio::stems[r.plate])<<","<<quoted(r.title)<<","<<quoted(r.source)
            <<","<<quoted(r.a)<<","<<quoted(r.b)<<","<<quoted(r.c)<<"]";
    }
    cout<<"],\"reports\":[";
    for(int i=0;i<bestiary::count;i++) {
        const auto &r=bestiary::reports[i];
        if(i) cout<<",";
        cout<<"["<<quoted(r.subject)<<","<<quoted(r.threat)<<","<<quoted(r.source);
        for(auto p:r.paragraphs) cout<<","<<quoted(p);
        // All Hollow forms share the figure. Each has its own front plate.
        const char *forms[]={"hollow","venin","halo","canker"};
        cout<<","<<quoted(r.warning)<<","<<quoted(i<4?forms[i]:folio::stems[r.plate])
            <<","<<visitorIndex(r.plate)<<"]";
    }
    // Link the field guide to the items without publishing the server's drop weights.
    cout<<"],\"harvest\":{\"start\":"<<Tolerance::start<<",\"floor\":"<<Tolerance::floor
        <<",\"interval\":"<<Tolerance::interval<<",\"delay\":"<<scentDelaySeconds<<",\"parts\":{";
    bool firstPart=true;
    auto part=[&](Item k,int report) {
        const auto dose=doseFor(k);
        const auto info=benefitInfo[int(dose.benefit)];
        if(!firstPart)cout<<",";
        firstPart=false;
        cout<<quoted(std::to_string(int(k)))<<":{\"report\":"<<report<<",\"effect\":"<<quoted(info.name)
            <<",\"seconds\":"<<dose.seconds<<",\"use\":"<<quoted(info.use)<<"}";
    };
    for(int i=0;i<bestiary::count;++i) {
        const auto kind=bestiary::reports[i].kind;
        if(kind==HorrorKind::Count)continue;
        const auto &s=salvageTable[int(kind)];
        part(s.common,i);
        part(s.uncommon,i);
    }
    part(NerveWhorl,-1);
    cout<<"}},\"catalogue\":[";
    for(int i=0;i<Count;i++) {
        if(i) cout<<",";
        auto &it=items[i];
        cout<<"["<<quoted(it.name)<<","<<it.kg<<","<<quoted(it.desc)<<","<<maxStack(i);
        if(sold(i)){
            const auto o=offer(i);
            const auto j=unlockJob(o);
            cout<<",{\"vendor\":"<<quoted(traders[o.vendor])<<",\"level\":"<<o.level;
            if(j>=0)cout<<",\"job\":"<<quoted(contracts::code(j));
            cout<<"}";
        }else cout<<",null";
        for(const auto &r:recipes)if(r.output==i) {
            cout<<",{\"tool\":"<<quoted(r.tool)<<",\"job\":"<<quoted(contracts::code(r.job))
                <<",\"first\":"<<quoted(items[r.first].name)<<",\"units\":"<<r.input
                <<",\"second\":"<<quoted(items[r.second].name)<<",\"count\":"<<r.count<<"}";
        }
        cout<<"]";
    }
    cout<<"],\"production\":[";
    for(int i=0;i<facility::orders;++i) {
        const auto &p=facility::plans[i];
        if(i)cout<<",";
        cout<<"{\"station\":"<<quoted(facility::names[p.station])<<",\"level\":"<<p.tier
            <<",\"minutes\":"<<p.minutes<<",\"power\":"<<p.power;
        if(p.build())cout<<",\"upgrade\":"<<quoted(p.label);
        else cout<<",\"item\":"<<int(p.out)<<",\"count\":"<<p.count;
        if(p.restore)cout<<",\"restore\":"<<p.restore<<",\"ceiling\":"<<p.ceiling;
        if(p.job>=0)cout<<",\"job\":"<<quoted(contracts::code(p.job));
        cout<<",\"input\":[";
        bool first=true;
        for(auto cost:p.input)if(cost.units) {
            if(!first)cout<<",";
            first=false;
            cout<<"["<<(cost.item==None?-1:int(cost.item))<<","<<int(cost.units)<<","<<int(cost.recovered)<<"]";
        }
        cout<<"],\"tools\":[";
        first=true;
        for(auto tool:p.tool)if(tool!=None){
            if(!first)cout<<",";
            first=false;
            cout<<int(tool);
        }
        cout<<"]}";
    }
    cout<<"],\"materials\":{";
    for(int i=MatLoom;i<=MatVice;++i){
        if(i!=MatLoom)cout<<",";
        cout<<"\""<<i<<"\":{\"source\":"<<quoted(facility::source(Item(i)));
        int job=facility::loanJob(Item(i));
        if(job>=0)cout<<",\"loan\":"<<quoted(contracts::code(job));
        cout<<"}";
    }
    cout<<"},\"keys\":{";
    for(auto &r:locks::plans){
        if(r.key!=RadioKey)cout<<",";
        const char from=r.source==mapSize::highcross?'H':'P',to=r.district==mapSize::highcross?'H':'P';
        const int n=r.key-RadioKey+1;
        cout<<"\""<<int(r.key)<<"\":{\"search\":\""<<from<<"KS"<<n<<"\",\"lock\":\""<<to<<"RK"<<n
            <<"\",\"area\":"<<quoted(r.area)<<",\"door\":"<<quoted(r.address)<<"}";
    }
    cout<<"},\"benchOnly\":[";
    bool comma=false;
    for(int k=0;k<Count;k++)if(requiresBench(k)) {
        cout<<(comma?",":"")<<k;
        comma=true;
    }
    cout<<"],\"partCount\":"<<partCount<<",\"fits\":[";
    bool first=true;
    // Always pair compatible coils and magazine mods in the sampler.
    // Keep a small selection of other sockets and their native IDs for the handoff.
    struct Preview { Item frame; std::array<Item,3> a,b,c{None,None,None}; };
    constexpr Preview samples[]={
        {Lumen,  {None,Prism,Oracle},   {None,Hush,Surge},    {None,Glass,Gyro}},
        {Vesper, {None,Reservoir,Flux}, {None,Echo,Cascade},  {None,Torch,Laser}},
        {Kite,   {None,Pinpoint,None},  {None,Hush,Veil}},
        {Keel,   {None,Oracle,Horizon}, {None,Hush,Surge}},
        {Shrike, {None,Drum,Flywheel},  {None,Rake,Post}},
        {Morrow, {None,Gyro,Cascade},   {None,Torch,Laser},   {None,Spur,Walnut}},
        {Breaker,{None,Choke,Veil},     {None,Rake,Post},     {None,Lance,Stub}},
        {Toll,   {None,Prism,Pinpoint}, {None,Choke,Surge},   {None,Strut,Cradle}}
    };
    static_assert(std::size(samples)==frameCount);
    for(auto &[frame,one,second,third]:samples)
    for(int i=0;i<3 && (!i || one[i]!=None);++i)
    for(auto b:second) for(int j=0;j<3 && (!j || third[j]!=None);++j)
    for(Item mag:{None,QuickMag,WellMag,SpineMag,HeelMag})
    for(auto coil:windings) for(int tier:{1,0,2,3}) {
        if(coil.part!=None && !hasCoil(frame))continue;
        if(mag!=None && !frameAccepts(frame,mag))continue;
        Kit k{frame};
        for(auto m:{one[i],b,third[j],mag,coil.part})if(m!=None)k.parts.at(items[m].slot)=m;
        auto charge=ammoTypes(frame)[tier];
        k.choose(charge);
        k.charge=uint8_t(k.capacity());
        if (!k.valid()) continue;
        if (!first) cout<<",";
        first=false;
        cout<<"["<<int(frame);
        for(auto part:k.parts) cout<<","<<(part==None ? -1 : int(part));
        const auto pulse=k.pulse();
        cout<<","<<int(k.ammo())<<","<<pulse.power<<","<<k.fullShots()<<","<<k.zoom()
            <<","<<items[frame].kg+k.extraWeight()<<","<<std::lround(pulse.range)<<","<<(usesPack(k.frame)?k.capacity():0)<<",[";
        // Print the native curve in tenths of power and whole centimetres.
        // Readers never need to reimplement a gameplay rule in JavaScript.
        for(int m=0;m<=160;m+=10) {
            if(m)cout<<",";
            cout<<std::lround(10*pulse.power*pulse.retained(float(m)))<<","
                <<std::lround(100*pulse.drop(float(m)));
        }
        cout<<"]]";
    }
    cout<<"]}\n";
}
