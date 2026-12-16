// Export the public pages of the archive plus the actual game catalogue.
// Never ship the post-contract discoveries as promotional copy.
#include "archive.hpp"
#include "relay.hpp"
#include "field-guide.hpp"
#include <iostream>
#include <iomanip>

int main() {
    using namespace dc;
    using std::cout;
    using std::quoted;
    cout<<"{\"records\":[";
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
        cout<<","<<quoted(r.warning)<<"]";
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
    for(auto d:{None,Glass,Echo}) for(auto e:{None,Torch}) {
        Kit k{frame,{a,b,c,d,e}};
        if (!k.valid()) continue;
        if (!first) cout<<",";
        first=false;
        cout<<"["<<int(frame);
        for(auto part:k.parts) cout<<","<<(part==None ? -1 : int(part));
        cout<<","<<k.power()<<","<<k.capacity()<<","<<k.zoom()<<","<<items[frame].kg+k.extraWeight()<<"]";
    }
    cout<<"]}\n";
}
