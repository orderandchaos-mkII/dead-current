#include "foley.hpp"
#include <zlib.h>
#ifndef DC_WEB
#include <filesystem>
#else
#include "asset_error.hpp"
#endif
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace dc::foley {
namespace {
#ifndef DC_WEB
namespace fs=std::filesystem;
#endif
array<Cue,programs> catalog() {
    array<Cue,programs> entries;
    constexpr const char *surfacesName[]={"road","metal","water","earth","timber"};
    constexpr const char *motion[]={"walk","quiet","run","crawl","land"};
    constexpr const char *voice[]={"lumen","vesper","kite","watch","keel","shrike","morrow","breaker","toll"};
    static_assert(std::size(voice)==calls-reports);
    constexpr const char *personae[]={"rasp","venin","halo","canker"};
    for(int gait=0;gait<gaits;gait++)
        for(int s=0;s<surfaces;s++)
            entries[gait*surfaces+s]={string("boots-")+surfacesName[s]+"-"+motion[gait],
                                       {"boot","ground","fabric"},Sound::Step,gait,Floor(s)};
    for(int i=0;i<calls-reports;i++)
        entries[reports+i]={string("pulse-")+voice[i],{"attack","body","release"},Sound::Pulse,i};
    for(int i=0;i<forms;i++) {
        string name=string("hollow-")+personae[i];
        entries[calls+i]={name+"-call",{"body","contact","uncanny"},Sound(int(Sound::BreathRasp)+i),0};
        entries[warnings+i]={name+"-warning",{"body","contact","uncanny"},Sound(int(Sound::RushTell)+i),0};
        entries[claws+i]={name+"-stride",{"mass","scrape","joints"},Sound::Scrape,i};
        entries[challenge+i]={name+"-challenge",{"throat","rattle","harmonic"},Sound::Scrape,4+i};
        entries[listen+i]={name+"-listen",{"intake","cartilage","tick"},Sound::Scrape,8+i};
        entries[launch+i]={name+"-release",{"air","snap","tail"},Sound::Scrape,12+i};
    }
    constexpr const char *material[]={"fist","grip","stock","throughborn","masonry","metal","timber","earth","water"};
    static_assert(std::size(material)==unsigned(ContactSound::Count));
    for(int i=0;i<3;++i)
        entries[swipe+i]={string("swipe-")+material[i],{"air","cuff","gear"},Sound::Swipe,i};
    for(int i=0;i<int(ContactSound::Count);++i)
        entries[contact+i]={string("contact-")+material[i],{"attack","weight","texture"},Sound::Contact,i};
    // Only bake actions a given frame can perform. Long guns and pistols
    // share three phases. The pump and the hinge use their own sequences.
    constexpr const char *verb[]{"release","seat","rack","feed","hinge","lock"};
    static_assert(std::size(verb)==int(Handle::Count));
    for(Item f:frames) {
        int i=frameIndex(f);
        string name=string("load-")+voice[i+(i>=3)];
        entries[magDraw+i]={name+"-draw",{"fabric","body","catch"},Sound::Mag,i};
        for(int a=0;a<int(Handle::Count);++a) {
            int tone=handlingTone(f,Handle(a));
            int patch=program(Sound::Handling,tone);
            if(patch>=0)entries[patch]={name+"-"+verb[a],{"stroke","body","steel"},Sound::Handling,tone};
        }
    }
    entries[zip]={"bag-zip",{"runner","teeth","canvas"},Sound::Zip,0};
    for(int i=0;i<3;++i)
        entries[coilFit+i]={string("fit-")+windings[i].label,{"knurl","detent","coil"},Sound::CoilFit,i};
    for(int i=0;i<surfaces;++i)
        entries[casing+i]={string("case-")+surfacesName[i],{"brass","floor","skip"},Sound::Casing,i,Floor(i)};
    entries[gear]={"pack-sway",{"strap","buckle","loose"},Sound::Clink,0};
    entries[latch]={"relay-door",{"latch","hinge","frame"},Sound::Door,0};
    entries[fatigue]={"breath",{"inhale","exhale","mask"},Sound::Breath,0};
    entries[stormCloud]={"thunder",{"crack","body","distant"},Sound::Thunder,0};
    entries[search]={"rummage",{"fabric","fastener","contents"},Sound::Clink,1};
    entries[landing]={"hollow-rasp-land",{"weight","claws","shell"},Sound::Scrape,16};
    entries[sob]={"choir-sob",{"weeping","catch","air"},Sound::Choir,1};
    entries[chorus]={"choir-note",{"throat","breath","overtone"},Sound::Choir,0};
    entries[tide]={"undertide-rise",{"tank","chain","undertow"},Sound::Undertide,0};
    entries[bite]={"undertide-bite",{"jaw","teeth","saliva"},Sound::Undertide,3};
    entries[pain]={"raider-hurt",{"chest","gasp","thud"},Sound::Hurt,0};
    entries[fracture]={"raider-fracture",{"chest","gasp","crack"},Sound::Hurt,1};
    entries[expel]={"undertide-spit",{"heave","spray","breath"},Sound::Undertide,4};
    entries[lash]={"undertide-lash",{"draw","rattle","whip"},Sound::Undertide,2};
    entries[breach]={"undertide-breach",{"shell","surge","howl"},Sound::Undertide,1};
    return entries;
}
constexpr uint32_t magic=0x33424344; // DCB3. Dry mixes, packed mechanical stops, trailing CRC.
constexpr size_t maxBankBytes=48*1024*1024;
uint32_t checksum(uint32_t crc,const vector<int16_t> &pcm) {
    auto frames=uint32_t(pcm.size());
    crc=crc32(crc,reinterpret_cast<const Bytef *>(&frames),sizeof(frames));
    return crc32(crc,reinterpret_cast<const Bytef *>(pcm.data()),uInt(pcm.size()*sizeof(int16_t)));
}
template <class T> bool put(std::ostream &out, const T &x) {
    return bool(out.write(reinterpret_cast<const char *>(&x),sizeof(x)));
}
template <class T> bool get(std::istream &in, T &x) {
    return bool(in.read(reinterpret_cast<char *>(&x),sizeof(x)));
}
bool duration(int patch,size_t n) {
    if(patch==tide) return n==3*rate;
    if(patch==lash) return n==Haunting::warning*(rate/60);
    if(patch>=warnings && patch<claws) return n==size_t(tellTicks[patch-warnings]*rate/60);
    return n>=rate/20 && n<=size_t(rate)*(patch==stormCloud?6:patch>=calls&&patch<warnings?3:2);
}
}

const Cue &describe(int patch) {
    static const auto entries=catalog();
    return entries.at(patch);
}
int program(Sound kind,int tone,Floor surface) {
    if(kind==Sound::Mag)return magDraw+clamp(tone,0,frameCount-1);
    if(kind==Sound::Zip)return zip;
    if(kind==Sound::CoilFit)return coilFit+clamp(tone,0,2);
    if(kind==Sound::Casing)return casing+clamp(int(surface),0,surfaces-1);
    if(kind==Sound::Handling) {
        if(tone<0 || tone>=frameCount*int(Handle::Count))return -1;
        int frame=tone/int(Handle::Count),a=tone%int(Handle::Count);
        if(frames[frame]==Breaker) return a==int(Handle::Feed) ? mechanisms+18 :
                                             a==int(Handle::Lock) ? mechanisms+19 : -1;
        if(frames[frame]==Toll)return a>=3 ? mechanisms+20+a-3 : -1;
        return a<3 ? mechanisms+3*frame+a : -1;
    }
    if(kind==Sound::Swipe)return swipe+clamp(tone,0,2);
    if(kind==Sound::Contact)return contact+clamp(tone,0,int(ContactSound::Count)-1);
    if(kind==Sound::Step && surface<=Timber) return clamp(tone,0,gaits-1)*surfaces+int(surface);
    if(kind==Sound::Pulse) return reports+clamp(tone,0,calls-reports-1);
    if(kind==Sound::Scrape) return tone>=4 && tone<=16 ? challenge+tone-4 : claws+clamp(tone,0,forms-1);
    if(kind==Sound::Choir) return tone==1 ? sob : chorus;
    if(kind==Sound::Undertide) return tide+clamp(tone,0,4);
    if(kind>=Sound::RushTell && kind<=Sound::BileTell) return warnings+int(kind)-int(Sound::RushTell);
    if(kind>=Sound::BreathRasp && kind<=Sound::BreathCanker) return calls+int(kind)-int(Sound::BreathRasp);
    if(kind==Sound::Clink) return tone==1 ? search : gear;
    if(kind==Sound::Door) return latch;
    if(kind==Sound::Breath) return fatigue;
    if(kind==Sound::Hurt) return tone ? fracture : pain;
    if(kind==Sound::Thunder) return stormCloud;
    return -1;
}
string filename(int patch,int take) {
    return describe(patch).name+"-"+std::to_string(take+1)+".wav";
}
#ifndef DC_WEB
Layers render(int patch,int take) {
    const Cue &cue=describe(patch);
    if(take<0 || take>=takes) throw std::out_of_range("Bad sound take");
    if(patch<reports) return footstep(cue.surface,cue.tone,take);
    if(patch<calls) return pulse(cue.tone,take);
    if(patch<claws) return hollow((patch-calls)%forms,patch>=warnings,take);
    if(patch==stormCloud) return storm(take);
    if(patch>=swipe) return texture(cue.kind,cue.tone,take);
    if(patch>=pain) return grunt(patch==fracture,take);
    if(patch>=challenge) return creature(patch,take);
    return texture(cue.kind,cue.tone,take);
}
vector<float> combine(const Layers &parts) {
    auto mix=parts[0];
    if (parts[1].size()!=mix.size() || parts[2].size()!=mix.size())
        throw std::runtime_error("Misaligned dry layers");
    for(size_t j=0;j<mix.size();j++) mix[j]+=parts[1][j]+parts[2][j];
    return mix;
}
void Bank::generate() {
    thunderOverride={};
    movements.assign(stopSamples,0);
    vector<float> action;
    for(int patch=0;patch<programs;patch++)
        for(int take=0;take<takes;take++) {
            auto &clip=clips[patch][take];
            if(patch>=reports && patch<calls) {
                const int tone=patch-reports;
                clip=combine(pulse(tone,take,&action));
                for(size_t k=0;k<std::size(stops);++k)if(stops[k].tone==tone) {
                    const int start=stops[k].start(take);
                    auto *dst=movements.data()+(k*takes+take)*Stop::length;
                    for(int j=0;j<Stop::length;++j) {
                        const float x=action.at(start+j);
                        if(!std::isfinite(x) || std::abs(x)>1)
                            throw std::runtime_error("Invalid mechanical stop for "+filename(patch,take));
                        dst[j]=int16_t(std::lround(x*32767));
                    }
                }
            } else clip=combine(render(patch,take));
            if(!duration(patch,clip.size()) || !std::all_of(clip.begin(),clip.end(),
                [](float v){return std::isfinite(v) && std::abs(v)<1;}))
                throw std::runtime_error("Invalid dry mix for "+filename(patch,take));
        }
}
size_t Bank::bytes() const {
    size_t n=movements.size()*sizeof(int16_t);
    for(const auto &cue:clips) for(const auto &v:cue) n+=v.size()*sizeof(float);
    return n;
}
bool Bank::save(const string &path) const {
    if(bytes()>maxBankBytes || movements.size()!=stopSamples) return false;
    for(int p=0;p<programs;p++) for(const auto &clip:clips[p])
        if(!duration(p,clip.size()) || !std::all_of(clip.begin(),clip.end(),
           [](float v){return std::isfinite(v) && std::abs(v)<=1;})) return false;
    std::ofstream out(path,std::ios::binary);
    if(!put(out,magic) || !put(out,uint32_t(programs*takes))) return false;
    vector<int16_t> data;
    uint32_t crc=0;
    for (const auto &cue:clips) for(const auto &clip:cue) {
        if(!put(out,uint32_t(clip.size()))) return false;
        data.resize(clip.size());
        for(size_t j=0;j<data.size();j++) data[j]=int16_t(std::lround(clip[j]*32767));
        crc=checksum(crc,data);
        if(!out.write(reinterpret_cast<const char *>(data.data()),data.size()*2)) return false;
    }
    crc=checksum(crc,movements);
    return put(out,uint32_t(movements.size())) &&
           out.write(reinterpret_cast<const char *>(movements.data()),movements.size()*2) &&
           put(out,crc) && bool(out.flush());
}
#endif
bool Bank::load(const string &path) {
    std::ifstream in(path,std::ios::binary);
    uint32_t tag=0,count=0;
    if(!get(in,tag) || tag!=magic || !get(in,count) || count!=programs*takes) return false;
    Bank candidate;
    vector<int16_t> data;
    size_t total=0;
    uint32_t crc=0,expected=0;
    for(int p=0;p<programs;p++) for(auto &v:candidate.clips[p]) {
        uint32_t n=0;
        if(!get(in,n) || !duration(p,n) || (total+=size_t(n)*sizeof(float))>maxBankBytes) return false;
        data.resize(n);
        if(!in.read(reinterpret_cast<char *>(data.data()),n*2)) return false;
        crc=checksum(crc,data);
        v.resize(n);
        for(size_t j=0;j<n;j++) v[j]=data[j]/32767.f;
    }
    uint32_t n=0;
    if(!get(in,n) || n!=stopSamples || total+stopSamples*sizeof(int16_t)>maxBankBytes)return false;
    candidate.movements.resize(stopSamples);
    if(!in.read(reinterpret_cast<char *>(candidate.movements.data()),n*2))return false;
    crc=checksum(crc,candidate.movements);
    if(!get(in,expected) || crc!=expected || in.peek()!=std::char_traits<char>::eof()) return false;
    std::swap(clips,candidate.clips);
    movements.swap(candidate.movements);
    thunderOverride={};
    return true;
}
#ifdef DC_WEB
// Use the verified native mix. DAW overrides and offline baking stay on desktop.
std::shared_ptr<const Bank> prepare(const string &assets) {
    auto bank=std::make_shared<Bank>();
    if (!bank->load(assets+"soundbank.dcb")) assetError("Invalid sound bank");
    return bank;
}
#else
int Bank::replace(const string &folder,vector<string> &errors) {
    std::error_code ec;
    if(!fs::is_directory(folder,ec)) return 0;
    int n=0;
    for(int patch=0;patch<programs;patch++) for(int take=0;take<takes;take++) {
        auto file=(fs::path(folder)/filename(patch,take));
        if(!fs::is_regular_file(file,ec)) continue;
        string why;
        vector<float> mix;
        if(!readWave(file.string(),mix,why)) {
            errors.push_back(file.string()+" — "+why);
            continue;
        }
        if(!duration(patch,mix.size())) {
            string why=patch>=warnings && patch<claws ?
                "allow exactly "+std::to_string(tellTicks[patch-warnings]*rate/60)+" samples for this attack" :
                "duration outside the allowed range";
            errors.push_back(file.string()+" — "+why);
            continue;
        }
        clips[patch][take]=std::move(mix);
        if(patch==stormCloud)thunderOverride[take]=true;
        // A user-supplied mono mix has no matching isolation track.
        if(movements.size()==stopSamples)for(size_t i=0;i<std::size(stops);++i)if(patch==reports+stops[i].tone)
            std::fill_n(movements.data()+(i*takes+take)*Stop::length,Stop::length,0);
        n++;
    }
    return n;
}
std::shared_ptr<const Bank> prepare(const string &assets) {
    if (assets.empty()) {
        // Tests and command line listening tools can share one immutable bank.
        static auto original=[] {
            auto bank=std::make_shared<Bank>();
            bank->generate();
            return bank;
        }();
        return original;
    }
    auto bank=std::make_shared<Bank>();
    if (!bank->load((fs::path(assets)/"soundbank.dcb").string())) bank->generate();
    vector<string> errors;
    int n=bank->replace((fs::path(assets)/"audio").string(),errors);
    for(const auto &msg:errors) std::cerr<<"Keeping original sound for "<<msg<<"\n";
    if(n) std::clog<<"Loaded "<<n<<" custom sound take"<<(n==1?"":"s")<<"\n";
    return bank;
}
#endif
} // namespace dc::foley
