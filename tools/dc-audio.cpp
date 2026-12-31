#include "foley.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace fs=std::filesystem;
using namespace dc;
using namespace dc::foley;

namespace {
using Clock=std::chrono::steady_clock;
double ms(Clock::time_point start) {
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}
// Only this offline tool needs the editable performance. Reject a missing
// layer or an out-of-date bounce instead of shipping a synthetic fallback.
Layers recordedBreath(int take) {
    const auto root=fs::path(DC_BREATH_ROOT)/std::to_string(take+1);
    auto read=[&](const string &name) {
        const auto path=(root/name).string();
        string why;
        vector<float> v;
        if(!readWave(path,v,why)) throw std::runtime_error(path+" "+why);
        return v;
    };
    Layers layers;
    for(size_t i=0;i<layers.size();i++)
        layers[i]=read(std::to_string(i+1)+"-"+describe(fatigue).stems[i]+".wav");
    const auto mix=combine(layers), reference=read(filename(fatigue,take));
    if(mix.size()!=reference.size() || !std::equal(mix.begin(),mix.end(),reference.begin(),
        [](float a,float b){return std::abs(a-b)<1.2e-6f;}))
        throw std::runtime_error("Mismatched layers for "+filename(fatigue,take));
    return layers;
}
void bake(const fs::path &path) {
    Bank bank;
    auto start=Clock::now();
    bank.generate();
    for(int t=0;t<takes;t++)bank.clips[fatigue][t]=combine(recordedBreath(t));
    double bakeTime=ms(start);
    if(!path.parent_path().empty()) fs::create_directories(path.parent_path());
    if(!bank.save(path.string())) throw std::runtime_error("Could not write sound bank");
    Bank check;
    start=Clock::now();
    if(!check.load(path.string())) throw std::runtime_error("Could not reopen sound bank");
    if(check.movements!=bank.movements) throw std::runtime_error("Bank changed mechanical stops");
    double loadTime=ms(start);
    float worst=0;
    for(int p=0;p<programs;p++) for(int t=0;t<takes;t++) {
        const auto &a=bank.clips[p][t],&b=check.clips[p][t];
        if(a.size()!=b.size()) throw std::runtime_error("Bank changed duration");
        for(size_t j=0;j<a.size();j++) worst=std::max(worst,std::abs(a[j]-b[j]));
    }
    if(worst>1.54e-5f) throw std::runtime_error("Bank lost precision");
    std::cout<<programs*takes<<" dry mono takes / "<<fs::file_size(path)<<" bytes on disk / "<<bank.bytes()
             <<" bytes decoded / "<<bakeTime<<" ms generation / "<<loadTime<<" ms reload\n";
}
void stems(const fs::path &root) {
    fs::create_directories(root);
    std::ofstream index(root/"index.csv");
    index<<"filename,folder,frames,sample_rate,seconds,layer_1,layer_2,layer_3\n";
    int clips=0;
    float peak=0,error=0;
    for(int p=0;p<programs;p++) for(int t=0;t<takes;t++) {
        const auto &def=describe(p);
        string file=filename(p,t);
        auto group=fs::path(def.name)/std::to_string(t+1);
        fs::create_directories(root/group);
        auto data=p==fatigue ? recordedBreath(t) : render(p,t);
        auto sum=combine(data);
        auto roundTrip=[&](const string &file,const vector<float> &v) {
            string path=(root/group/file).string();
            vector<float> result;
            string why;
            if(!writeWave(path,v) || !readWave(path,result,why) || result.size()!=v.size())
                throw std::runtime_error("WAV check failed for "+path+" "+why);
            return result;
        };
        Layers test;
        for(int j=0;j<3;j++) test[j]=roundTrip(std::to_string(j+1)+"-"+def.stems[j]+".wav",data[j]);
        auto reference=roundTrip(file,sum);
        auto nullTest=combine(test);
        for(size_t i=0;i<sum.size();i++) {
            error=std::max({error,std::abs(nullTest[i]-reference[i]),std::abs(reference[i]-sum[i])});
            peak=std::max(peak,std::abs(sum[i]));
        }
        index<<file<<","<<group.generic_string()<<","<<sum.size()<<","<<rate<<","<<double(sum.size())/rate;
        for(auto &label:def.stems) index<<","<<label;
        index<<"\n";
        clips++;
    }
    if(!index.flush() || error>1.2e-6f) throw std::runtime_error("Stem round trip failed");
    std::cout<<clips*3<<" aligned stems / "<<clips<<" reference bounces / peak "<<peak
             <<" / maximum reconstruction error "<<error<<"\n";
}
int validate(const string &folder) {
    Bank bank;
    vector<string> errors;
    if(!fs::is_directory(folder)) throw std::runtime_error("Select the folder containing the exported dry WAV mixes");
    auto count=bank.replace(folder,errors);
    for(auto &entry:fs::directory_iterator(folder)) {
        string filename=entry.path().filename().string();
        if(!entry.is_regular_file() || entry.path().extension()!=".wav") continue;
        bool found=false;
        for(int p=0;p<programs;p++) for(int t=0;t<takes;t++)
            found|=filename==dc::foley::filename(p,t);
        if(!found) errors.push_back("Unrecognised take "+filename);
    }
    for(auto &msg:errors) std::cerr<<msg<<"\n";
    std::cout<<count<<" replacement WAVs accepted, "<<errors.size()<<" problems\n";
    return errors.empty()?0:1;
}
}
int main(int argc,char **argv) try {
    if(argc==3) {
        string mode=argv[1];
        if(mode=="--bake") { bake(argv[2]);return 0; }
        if(mode=="--stems") { stems(argv[2]);return 0; }
        if(mode=="--check") return validate(argv[2]);
    }
    std::cerr<<"dc-audio --bake file.dcb | --stems export-folder | --check replacement-folder\n";
    return 1;
} catch(const std::exception &e) { std::cerr<<e.what()<<"\n";return 1; }
