#include "dialogue.hpp"
#ifndef DC_WEB
#include <fstream>
#include <stdexcept>
#include <opus.h>
#include <zlib.h>
#endif

namespace dc::dialogue {
const Reading *Library::action(int role,int call) const {
    if(role<0 || role>=roles || call<=0 || call>limitFor(role))return nullptr;
    const auto index=byAction[role][call];
    return index && index<=entries.size() ? &entries[index-1] : nullptr;
}
const Reading *Library::find(uint32_t key) const {
    if (!key) return nullptr;
    auto it = std::lower_bound(sorted.begin(),sorted.end(),key,
        [&](uint16_t i,uint32_t n){return entries[i].key<n;});
    return it!=sorted.end() && entries[*it].key==key ? &entries[*it] : nullptr;
}
int Library::count(int role,int tone) const {
    if (role<0 || role>=roles || tone<0 || tone>=slots) return 0;
    return int(byTone[role][tone].size());
}
const Reading *Library::wheel(int role,int tone,int index) const {
    int n=count(role,tone);
    return n ? &entries[byTone[role][tone][(index%n+n)%n]] : nullptr;
}
const Reading *Library::select(int role,Cue cue,unsigned sequence,int beat) const {
    if (role<0 || role>=roles || cue>=Cue::Count) return nullptr;
    const auto &list=byCue[role][int(cue)];
    if (list.empty()) return nullptr;
    if (beat<0) return &entries[list[sequence%list.size()]];
    // Questions, answers and signals have semantic ordinals. Removing one
    // answer should produce silence, never an answer to another question.
    unsigned n=0;
    for (auto i:list) if (entries[i].beat==beat) ++n;
    if (!n) return nullptr;
    unsigned wanted=sequence%n;
    for (auto i:list) if (entries[i].beat==beat && !wanted--) return &entries[i];
    return nullptr;
}
// A review can remove the last mouth performance for one role. In
// that case only the terminal breath may use a procedurally voiced event.
// A zero key never selects a removed reading, or a different role's clip.
bool Library::accepts(const Event &e) const {
    if(e.bearing)return valid(e) && action(e.take,e.bearing);
    if(e.recording)return matches(e);
    if(!valid(e) || e.swallowed!=2)return false;
    auto &pool=byCue[e.take][int(Cue::Terror)];
    return std::none_of(pool.begin(),pool.end(),[&](auto i){return entries[i].mouth;});
}
bool Library::matches(const Event &e) const {
    const auto *entry=find(e.recording);
    return entry && valid(e) && entry->role==e.take && entry->tone==e.tone && (!e.swallowed || entry->mouth);
}

#ifndef DC_WEB
namespace {
constexpr size_t header=20, record=256, frame=480;
uint16_t u16(const uint8_t *p) {
    return uint16_t(p[0]) | (uint16_t(p[1])<<8);
}
uint32_t u32(const uint8_t *p) {
    return uint32_t(u16(p)) | (uint32_t(u16(p+2))<<16);
}
bool text(const uint8_t *p,size_t n,string &out,bool id) {
    const auto *end=std::find(p,p+n,0);
    if (p==end || end==p+n) return false;
    for (const uint8_t *q=p;q<end;++q) {
        if (*q<32 || *q==127) return false;
        if (id && !((*q>='0' && *q<='9') || *q=='-' || (*q>='a' && *q<='z'))) return false;
    }
    out.assign(reinterpret_cast<const char *>(p),size_t(end-p));
    return true;
}
bool check(const Reading &t,const vector<uint8_t> &data) {
    if (t.offset>data.size() || t.bytes>data.size()-t.offset || !t.bytes) return false;
    unsigned pos=t.offset,end=t.offset+t.bytes;
    for (unsigned i=0; i<t.samples+t.delay; i+=frame) {
        if (end-pos<2) return false;
        const auto bytes=u16(data.data()+pos);
        pos+=2;
        if (!bytes || bytes>1275 || bytes>end-pos ||
            opus_packet_get_nb_samples(data.data()+pos,bytes,rate)!=int(frame)) return false;
        pos+=bytes;
    }
    return pos==end;
}
}
std::shared_ptr<const Library> readLibrary(const string &path,bool server) {
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if (!file) return {}; // Clean source checkouts have just the 33 pilots.
    auto fail=[&]{throw std::runtime_error("Invalid voice bank "+path);};
    const auto length=file.tellg();
    if (length<std::streamoff(header) || length>256*1024*1024) fail();
    file.seekg(0);
    uint8_t meta[header]{};
    if (!file.read(reinterpret_cast<char *>(meta),header) || std::memcmp(meta,"DCV3",4)) fail();
    const unsigned n=u32(meta+4), size=u32(meta+8), data=u32(meta+12);
    if (n>8192 || size!=record*n || data!=size_t(length)-header-size || header+size>size_t(length)) fail();
    auto pack=std::make_shared<Library>();
    vector<uint8_t> table(size);
    pack->packets.resize(data);
    if (size && !file.read(reinterpret_cast<char *>(table.data()),size)) fail();
    if (data && !file.read(reinterpret_cast<char *>(pack->packets.data()),data)) fail();
    pack->fingerprint=u32(meta+16);
    if (crc32(crc32(0,table.data(),size),pack->packets.data(),data)!=pack->fingerprint) fail();
    pack->entries.resize(n);
    unsigned next=0;
    vector<string> ids;
    for (unsigned i=0;i<n;++i) {
        const auto *p=table.data()+i*record;
        auto &t=pack->entries[i];
        t.key=u32(p);
        t.offset=u32(p+4);
        t.bytes=u32(p+8);
        t.samples=u32(p+12);
        t.delay=u16(p+16);
        t.beat=u16(p+18);
        t.role=p[20];
        t.tone=p[21];
        t.cue=Cue(p[22]);
        t.pilot=(p[23]&1)!=0;
        t.mouth=(p[23]&2)!=0;
        if (!t.key || t.key>0x7fffffff || t.offset!=next || t.samples<2400 || t.samples>8*rate ||
            t.delay>frame || t.role>=roles || t.tone>=slots || t.cue>=Cue::Count || (t.mouth && t.cue!=Cue::Terror) ||
            !text(p+24,64,t.id,true) || !text(p+88,168,t.words,false) || !check(t,pack->packets)) fail();
        next+=t.bytes;
        ids.push_back(t.id);
        pack->sorted.push_back(uint16_t(i));
        // An event-specific line must never be drawn as a random variation
        // from a whole category or assigned to the player's manual wheel.
        const int command=p[23]>>2;
        if(command) {
            if(t.pilot || command>limitFor(t.role) || pack->byAction[t.role][command] ||
               t.tone!=toneFor(Bark(command)) || t.mouth!=(command<=wheelEnd))fail();
            pack->byAction[t.role][command]=uint16_t(i+1);
            continue;
        }
        pack->byCue[t.role][int(t.cue)].push_back(uint16_t(i));
        pack->byTone[t.role][t.tone].push_back(uint16_t(i));
    }
    if (next!=data) fail();
    std::sort(ids.begin(),ids.end());
    if (std::adjacent_find(ids.begin(),ids.end())!=ids.end()) fail();
    auto &order=pack->sorted;
    auto key=[&](uint16_t i){return pack->entries[i].key;};
    std::sort(order.begin(),order.end(),[&](auto a,auto b){return key(a)<key(b);});
    for (size_t i=1;i<order.size();++i) if (key(order[i-1])==key(order[i])) fail();
    // Preserve the familiar preview for each ring position, then group
    // variants by intent. File order never travels over the network.
    for (auto &who:pack->byTone) for (auto &items:who) {
        std::stable_sort(items.begin(),items.end(),[&](auto i,auto j){
            const auto &a=pack->entries[i], &b=pack->entries[j];
            return a.pilot!=b.pilot ? a.pilot : a.cue<b.cue;
        });
    }
    if (server) vector<uint8_t>().swap(pack->packets);
    return pack;
}

std::shared_ptr<const vector<float>> Library::decode(uint32_t key) const {
    const auto *t=find(key);
    if (!t || packets.empty() || t->samples>8*rate || t->delay>frame || !check(*t,packets)) return {};
    int error=0;
    auto decoder=std::unique_ptr<OpusDecoder,decltype(&opus_decoder_destroy)>(
        opus_decoder_create(rate,1,&error),opus_decoder_destroy);
    if (!decoder || error!=OPUS_OK) return {};
    auto out=std::make_shared<vector<float>>(t->samples);
    unsigned at=0,skip=t->delay;
    for (unsigned p=t->offset;p<t->offset+t->bytes;) {
        const int bytes=u16(packets.data()+p);
        p+=2;
        float tmp[frame];
        if (opus_decode_float(decoder.get(),packets.data()+p,bytes,tmp,frame,0)!=int(frame)) return {};
        p+=bytes;
        for (unsigned j=skip;j<frame && at<t->samples;++j) {
            if (!std::isfinite(tmp[j])) return {};
            (*out)[at++]=clamp(tmp[j],-1.f,1.f);
        }
        skip=0;
    }
    if (at!=t->samples) return {};
    return out;
}
#else
// The public web preview uses the existing pilot PCM from its own manifest.
std::shared_ptr<const Library> readLibrary(const string &,bool) { return {}; }
std::shared_ptr<const vector<float>> Library::decode(uint32_t) const { return {}; }
#endif
} // namespace dc::dialogue
