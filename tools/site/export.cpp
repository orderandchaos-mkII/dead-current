// Export the public pages of the archive plus the actual game catalogue.
// Never ship the post-contract discoveries as promotional copy.
#include "archive.hpp"
#include "audio.hpp"
#include "foley.hpp"
#include "relay.hpp"
#include "field-guide.hpp"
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
    cout<<"],\"catalogue\":[";
    for(int i=0;i<Count;i++) {
        if(i) cout<<",";
        auto &it=items[i];
        cout<<"["<<quoted(it.name)<<","<<it.kg<<","<<it.value<<","<<quoted(it.desc)<<","<<maxStack(i)<<"]";
    }
    cout<<"],\"fits\":[";
    bool first=true;
    for(auto frame:{Lumen,Vesper,Kite}) for(auto a:{None,Prism,Oracle})
    for(auto b:{None,Flux,Reservoir}) for(auto c:{None,Hush,Surge})
    for(auto d:{None,Glass,Echo}) for(auto e:{None,Torch})
    for(auto charge:{ammoFor(frame),rareAmmo(frame)}) {
        Kit k{frame,{a,b,c,d,e}};
        k.choose(charge);
        k.charge=uint8_t(k.capacity());
        if (!k.valid()) continue;
        if (!first) cout<<",";
        first=false;
        cout<<"["<<int(frame);
        for(auto part:k.parts) cout<<","<<(part==None ? -1 : int(part));
        const auto pulse=k.pulse();
        cout<<","<<int(k.ammo())<<","<<pulse.power<<","<<k.capacity()<<","<<k.zoom()
            <<","<<items[frame].kg+k.extraWeight()<<","<<std::lround(pulse.range)<<",[";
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
