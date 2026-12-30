#include "foley.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>

using namespace dc;
using namespace dc::foley;
namespace fs=std::filesystem;
namespace {
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error( \
    string(__func__)+" "+std::to_string(__LINE__)+" "+#expr); } while (false)

struct Scratch {
    fs::path dir;
    explicit Scratch(const fs::path &parent) {
        auto token=std::chrono::steady_clock::now().time_since_epoch().count();
        dir=parent/("wave-test-"+std::to_string(token));
        CHECK(fs::create_directory(dir));
    }
    ~Scratch() { std::error_code ec;fs::remove_all(dir,ec); }
};
void write(const fs::path &file,const string &data) {
    std::ofstream out(file,std::ios::binary);
    CHECK(out.write(data.data(),data.size()).flush());
}
string read(const fs::path &file) {
    std::ifstream in(file,std::ios::binary);
    string data(fs::file_size(file),'\0');
    CHECK(in.read(data.data(),data.size()));
    return data;
}
string le(uint32_t n,int width=4) {
    string bytes;
    for(int i=0;i<width;i++) bytes+=char(n>>(i*8));
    return bytes;
}
vector<float> tone(int frames,int hz=rate) {
    vector<float> out(frames);
    for(int i=0;i<frames;i++) out[i]=float(.5*std::sin(2*3.141592653589793*600*i/hz));
    return out;
}
// Independent PCM fixture. Left contains a tone, right is quiet or inverted.
string pcm(int hz,int channels,int frames,bool cancel=false) {
    string data;
    for(float v:tone(frames,hz)) {
        int s=int(std::lround(v*32767));
        data+=le(s,2);
        for(int c=1;c<channels;c++) data+=le(cancel?-s:0,2);
    }
    return "RIFF"+le(36+data.size())+"WAVEfmt "+le(16)+le(1,2)+le(channels,2)+
           le(hz)+le(hz*channels*2)+le(channels*2,2)+le(16,2)+"data"+le(data.size())+data;
}
string floating(const vector<float> &samples) {
    string data;
    for(float v:samples) {
        uint32_t bits;
        std::memcpy(&bits,&v,sizeof(bits));
        data+=le(bits);
    }
    return "RIFF"+le(36+data.size())+"WAVEfmt "+le(16)+le(3,2)+le(1,2)+
           le(rate)+le(rate*4)+le(4,2)+le(32,2)+"data"+le(data.size())+data;
}
vector<float> roundTrip(const fs::path &file,const vector<float> &samples) {
    CHECK(writeWave(file.string(),samples));
    vector<float> out;
    string error="old error";
    CHECK(readWave(file.string(),out,error) && error.empty() && out.size()==samples.size());
    for(size_t j=0;j<out.size();++j) CHECK(std::abs(out[j]-samples[j])<3e-7f);
    return out;
}
void stems(const fs::path &file) {
    vector<float> exact{-1.f,-.5f,-1.f/8388607,0,1.f/8388607,.5f,1.f};
    roundTrip(file,exact);
    auto bytes=read(file);
    auto header="RIFF"+le(58)+"WAVEfmt "+le(16)+le(1,2)+le(1,2)+le(rate)+le(3*rate)+
                le(3,2)+le(24,2)+"data"+le(21);
    auto payload=le(-8388607,3)+le(-4194304,3)+le(-1,3)+le(0,3)+le(1,3)+le(4194304,3)+le(8388607,3);
    CHECK(bytes==header+payload+'\0'); // Odd-sized data chunk, one RIFF pad byte.
    CHECK(!writeWave(file.string(),{}));
    for(float bad:{NAN,INFINITY,-INFINITY,1.01f,-1.1f}) {
        exact[3]=bad;
        CHECK(!writeWave(file.string(),exact) && read(file)==bytes);
    }
    std::set<string> names;
    for(int p=0;p<programs;p++) {
        const auto &cue=describe(p);
        CHECK(program(cue.kind,cue.tone,cue.surface)==p);
        for(int t=0;t<takes;t++) CHECK(names.insert(filename(p,t)).second);
    }
    for(int p:{0,reports,calls,warnings,claws,gear,stormCloud}) {
        auto parts=render(p,2);
        auto reference=roundTrip(file,combine(parts));
        for(auto &layer:parts) layer=roundTrip(file,layer);
        auto mix=combine(parts);
        for(size_t j=0;j<mix.size();++j) CHECK(std::abs(mix[j]-reference[j])<1.2e-6f);
    }
    Layers misaligned;
    misaligned[2].push_back(0);
    bool rejected=false;
    try { combine(misaligned); } catch(const std::runtime_error &) { rejected=true; }
    CHECK(rejected);
}

void conversion(const fs::path &file) {
    string why;
    vector<float> mono;
    for(int hz:{32000,44100,48000,96000}) {
        write(file,pcm(hz,2,hz*65/100));
        CHECK(readWave(file.string(),mono,why));
        auto reference=tone(rate*65/100);
        CHECK(mono.size()==reference.size());
        // Ignore the resampler's edge padding. A missing fold, pitch change
        // or one-frame displacement is audible in this null check.
        for(size_t j=64;j+64<mono.size();++j)
            CHECK(std::abs(mono[j]-.5f*reference[j])<.003f);
    }
    auto valid=pcm(rate,1,rate/10);
    auto annotated=valid;
    annotated.insert(36,"JUNK"+le(3)+"odd"+le(0,1));
    annotated.replace(4,4,le(annotated.size()-8));
    write(file,annotated);
    CHECK(readWave(file.string(),mono,why) && mono.size()==rate/10);
    auto daw=tone(rate/10);
    write(file,floating(daw));
    CHECK(readWave(file.string(),mono,why) && mono==daw);
    auto previous=mono;
    auto reject=[&] {
        why.clear();
        CHECK(!readWave(file.string(),mono,why) && !why.empty() && mono==previous);
    };
    auto bad=[&](string bytes) { write(file,bytes);reject(); };
    fs::remove(file);
    reject();
    bad("RIFF");
    bad(string(80,'!'));
    bad(valid.substr(0,valid.size()-1));
    bad(valid.substr(0,valid.size()-100));
    bad(string(valid).replace(4,4,le(valid.size()+1)));
    bad(string(valid).replace(40,4,le(0xfffffff8u)));
    bad(string(valid).replace(40,4,le(valid.size()-45)));
    bad(string(valid).replace(32,2,le(0,2)));
    bad(pcm(16000,1,4800));
    bad(pcm(192000,1,4800));
    bad(pcm(rate,3,4800));
    bad(pcm(rate,2,4800,true)); // Stereo energy, silent mono.
    bad(pcm(rate,1,0));
    for(float badSample:{NAN,INFINITY,1.25f}) {
        daw[25]=badSample;
        bad(floating(daw));
    }
    for(float flat:{0.f,.0003f,.1f}) {
        CHECK(writeWave(file.string(),vector<float>(4800,flat)));
        reject();
    }
    CHECK(writeWave(file.string(),tone(6*rate+1)));
    reject();
    fs::resize_file(file,6*1024*1024+1);
    reject();
}

void replacements(const fs::path &dir,Bank &bank) {
    vector<string> errors;
    CHECK(bank.replace(dir.string(),errors)==0 && errors.empty());
    CHECK(fs::create_directory(dir));
    auto put=[&](int p,int t,int frames) {
        CHECK(writeWave((dir/filename(p,t)).string(),tone(frames)));
    };
    put(0,0,rate/20);
    put(0,1,rate/20-1);
    put(0,2,2*rate);
    put(0,3,2*rate+1);
    put(calls,0,3*rate);
    put(calls,1,3*rate+1);
    put(reports+1,1,rate/2);
    put(stormCloud,0,6*rate);
    put(stormCloud,1,6*rate+1);
    const int tell=tellTicks[0]*rate/60;
    write(dir/filename(warnings,0),pcm(44100,2,tellTicks[0]*44100/60));
    put(warnings,1,tell-1);
    put(warnings,2,tell+1);
    CHECK(writeWave((dir/filename(gear,0)).string(),vector<float>(rate/10,0)));
    write(dir/filename(gear,1),"partial");
    write(dir/"unrelated.wav","ignored");
    const auto before=bank.clips;
    const auto movements=bank.movements;
    CHECK(bank.replace(dir.string(),errors)==6 && errors.size()==8);
    // A mono override must silence only its own stock mechanism.
    for(size_t k=0;k<std::size(stops);++k)for(int t=0;t<takes;++t) {
        const size_t start=(k*takes+t)*Stop::length;
        const bool overridden=stops[k].tone==1 && t==1;
        for(int s=0;s<Stop::length;++s)
            CHECK(bank.movements[start+s]==(overridden ? 0 : movements[start+s]));
    }
    CHECK(bank.thunderOverride[0] && !bank.thunderOverride[1] && !bank.thunderOverride[2]);
    for(int p=0;p<programs;++p) for(int t=0;t<takes;++t) {
        const auto &clip=bank.clips[p][t];
        if(p==0 && t==0) CHECK(clip.size()==rate/20);
        else if(p==0 && t==2) CHECK(clip.size()==2*rate);
        else if(p==calls && t==0) CHECK(clip.size()==3*rate);
        else if(p==reports+1 && t==1) CHECK(clip.size()==rate/2);
        else if(p==stormCloud && t==0) CHECK(clip.size()==6*rate);
        else if(p==warnings && t==0) CHECK(clip.size()==size_t(tell));
        else CHECK(clip==before[p][t]);
    }
    CHECK(std::any_of(errors.begin(),errors.end(),[&](const string &e) {
        return e.find(filename(warnings,1))!=string::npos && e.find(std::to_string(tell))!=string::npos;
    }));
}

void cache(const fs::path &file,Bank &bank) {
    CHECK(bank.save(file.string()));
    auto valid=read(file);
    CHECK(valid.substr(0,4)=="DCB3");
    Bank decoded;
    CHECK(decoded.load(file.string()) && decoded.bytes()==bank.bytes());
    CHECK(decoded.movements==bank.movements && decoded.movements.size()==stopSamples);
    for(int p=0;p<programs;p++) for(int t=0;t<takes;t++) {
        auto &a=bank.clips[p][t],&b=decoded.clips[p][t];
        CHECK(a.size()==b.size());
        for(size_t i=0;i<a.size();i++) CHECK(std::abs(a[i]-b[i])<1.54e-5f);
    }
    // The application must read the cache and apply a matching mix on top,
    // leaving other takes at the exact cache precision.
    auto folder=file.parent_path()/"audio";
    CHECK(fs::create_directory(folder));
    CHECK(writeWave((folder/filename(0,0)).string(),tone(rate/20)));
    {
        auto live=prepare(file.parent_path().string());
        CHECK(live->clips[0][0].size()==rate/20 && live->clips[0][1]==decoded.clips[0][1]);
    }
    auto &clip=bank.clips[0][0];
    float first=clip.front();
    for(float x:{NAN,INFINITY,1.2f}) {
        clip.front()=x;
        CHECK(!bank.save(file.string()));
    }
    clip.front()=first;
    bank.clips[warnings][0].push_back(0);
    CHECK(!bank.save(file.string()) && read(file)==valid);
    bank.clips[warnings][0].pop_back();

    Bank live;
    live.clips[0][0]={.42f};
    auto reject=[&](const string &bad) {
        write(file,bad);
        CHECK(!live.load(file.string()) && live.bytes()==sizeof(float) && live.clips[0][0][0]==.42f);
    };
    reject("");
    reject(string(valid).replace(0,4,"DCB1"));
    reject(string(valid).replace(0,4,"DCB2"));
    reject(string(valid).replace(4,4,le(1)));
    reject(string(valid).replace(8,4,le(0xffffffffu)));
    reject(valid.substr(0,valid.size()/2));
    reject(valid.substr(0,valid.size()-1));
    reject(valid+"x");
    reject(string(valid).replace(valid.size()-8-stopSamples*2,4,le(0xffff'ffffu)));
    auto corrupted=valid;
    corrupted[corrupted.size()-5]^=1;
    reject(corrupted);
    valid[24]^=1; // A single payload bit, still valid PCM and valid lengths.
    reject(valid);
}
} // namespace

int main(int argc,char **argv) try {
    Scratch scratch(argc>1?fs::path(argv[1]):fs::current_path());
    stems(scratch.dir/"stem.wav");
    conversion(scratch.dir/"convert.wav");
    Bank bank;
    bank.generate();
    cache(scratch.dir/"soundbank.dcb",bank);
    replacements(scratch.dir/"overrides",bank);
    std::cout<<"24-bit stems, SDL conversion, cue overrides and sound bank integrity passed\n";
} catch(const std::exception &e) {
    std::cerr<<"Audio pipeline check failed at "<<e.what()<<'\n';
    return 1;
}
