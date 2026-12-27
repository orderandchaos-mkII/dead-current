#include "gear.hpp"

#include <cstring>
#include <istream>
#include <iterator>
#include <ostream>
#include <string>
#include <type_traits>
#include <utility>

namespace dc {
namespace {
// Development saves are disposable. Change the tag when the data layout
// changes. The local loader creates a new runner if this tag doesn't match.
constexpr char format[]="DC17";

// DC17 stores totals as 16-bit values. Only physical CR can exceed
// that range and those stacks never enter a saved inventory.
template<class T,class F> bool savedCount(T &n,F bytes) {
    uint16_t value=uint16_t(n);
    if (!bytes(value)) return false;
    if constexpr (!std::is_const_v<T>) n=value;
    return true;
}
template<class T,class F> bool fields(T &profile,F bytes) {
    auto &l=profile.gear;
    auto &stash=profile.stash;
    if (!bytes(profile.cash) || !bytes(profile.runs) || !bytes(profile.done) ||
        !bytes(profile.xp)) return false;
    // Raid-only items have no slot in the persistent item tables.
    for(int i=0;i<permanentItems;++i)if(!savedCount(stash[permanentItem(i)],bytes))return false;
    for(int i=0;i<permanentItems;++i)if(!bytes(stash.places[permanentItem(i)]))return false;
    if(!bytes(stash.stacks))return false;
    for (auto &arm:l.arms)
        if (!bytes(arm.frame) || !bytes(arm.parts) || !bytes(arm.charge) ||
            !bytes(arm.payload) || !bytes(arm.mode)) return false;
    // Keep the original byte positions of jobs 0..7. Extra contracts use
    // an optional suffix so unextended DC17 runners round-trip unchanged.
    auto accepted=uint8_t(profile.accepted), secured=uint8_t(profile.secured);
    // A nine-bit field stack is cashed in before saving. Original saves
    // have a single byte for each ordinary stack in the loadout.
    std::array<uint8_t,cellCount> extra{};
    if constexpr (std::is_const_v<T>) std::copy(l.extra.begin(),l.extra.end(),extra.begin());
    bool ok=bytes(l.worn) && bytes(l.helmetMod) && bytes(l.armourMod) && bytes(l.cells) &&
           bytes(l.quick) && bytes(l.active) && bytes(l.turns) &&
           bytes(accepted) && bytes(secured) && bytes(profile.wardrobe.voice) &&
           bytes(l.loss) && bytes(l.wornLoss) && bytes(extra);
    if constexpr (!std::is_const_v<T>) {
        std::copy(extra.begin(),extra.end(),l.extra.begin());
        profile.accepted=accepted;
        profile.secured=secured;
    }
    return ok;
}
// The original SORT record included both relic indices and ended at
// HeelMag. Keep that wire layout independent of the live Bag size.
template<class T,class F> bool tableFields(T &table,F bytes) {
    for (int k=0;k<=HeelMag;++k) if (!savedCount(table[k],bytes)) return false;
    for (int k=0;k<=HeelMag;++k) if (!bytes(table.places[k])) return false;
    return bytes(table.stacks);
}
uint32_t checksum(const std::string &bytes) {
    uint32_t h=2166136261u;
    for (unsigned char c:bytes) h=(h^c)*16777619u;
    return h;
}
}

bool writeProfile(std::ostream &out,const Profile &profile) {
    if (!profile.valid()) return false;
    std::string data(format);
    fields(profile,[&](const auto &field) {
        data.append(reinterpret_cast<const char *>(&field),sizeof(field));
        return true;
    });
    std::vector<uint8_t> grids;
    profile.stored.encode(grids);
    profile.packed.encode(grids);
    data.append(reinterpret_cast<const char *>(grids.data()),grids.size());
    if((profile.accepted | profile.secured) > 255) {
        data.append("JB01",4);
        data.push_back(char(profile.accepted>>8));
        data.push_back(char(profile.secured>>8));
    }
    // Optional and versioned so earlier DC17 saves, including a full
    // sorting table, open with the two issued collections intact.
    if(!profile.wardrobe.untouched()) {
        data.append("WR02",4);
        const auto &w=profile.wardrobe;
        data.append(reinterpret_cast<const char *>(&w.owned),sizeof(w.owned));
        data.append(reinterpret_cast<const char *>(&w.latest),sizeof(w.latest));
        data.append(reinterpret_cast<const char *>(&w.look),sizeof(w.look));
    }
    // An interrupted sorting session is recoverable, including a table
    // which cannot yet be emptied because the stash has filled up.
    if (profile.table.slots()) {
        data.append("SORT",4);
        tableFields(profile.table,[&](const auto &field) {
            data.append(reinterpret_cast<const char *>(&field),sizeof(field));
            return true;
        });
        grids.clear();
        profile.staged.encode(grids);
        data.append(reinterpret_cast<const char *>(grids.data()),grids.size());
    }
    const uint32_t sum=checksum(data);
    out.write(data.data(),data.size());
    out.write(reinterpret_cast<const char *>(&sum),sizeof(sum));
    return bool(out);
}

bool readProfile(std::istream &in,Profile &profile) {
    std::string data(sizeof(format)-1,'\0');
    if (!in.read(data.data(),data.size()) || data!=format) return false;
    data.append(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());
    uint32_t sum;
    if (in.bad() || data.size()<sizeof(format)-1+sizeof(sum)) return false;
    std::memcpy(&sum,data.data()+data.size()-sizeof(sum),sizeof(sum));
    data.resize(data.size()-sizeof(sum));
    if (sum!=checksum(data)) return false;
    Profile next;
    size_t pos=sizeof(format)-1;
    if (!fields(next,[&](auto &field) {
        if (sizeof(field)>data.size()-pos) return false;
        std::memcpy(&field,data.data()+pos,sizeof(field));
        pos+=sizeof(field);
        return true;
    })) return false;
    const auto *bytes=reinterpret_cast<const uint8_t *>(data.data());
    if (!next.stored.decode(bytes,data.size(),pos) || !next.packed.decode(bytes,data.size(),pos)) return false;
    if(data.compare(pos,4,"JB01")==0) {
        if(data.size()-pos<6)return false;
        next.accepted|=uint16_t(bytes[pos+4])<<8;
        next.secured|=uint16_t(bytes[pos+5])<<8;
        pos+=6;
    }
    auto &w=next.wardrobe;
    if(w.voice>=raiderCount)return false;
    w.look=wear::Outfit::issue(w.voice);
    const bool legacy=data.compare(pos,4,"WR01")==0;
    if(legacy || data.compare(pos,4,"WR02")==0) {
        pos+=4;
        if(data.size()-pos<sizeof(w.owned)+sizeof(w.latest))return false;
        std::memcpy(&w.owned,bytes+pos,sizeof(w.owned));pos+=sizeof(w.owned);
        std::memcpy(&w.latest,bytes+pos,sizeof(w.latest));pos+=sizeof(w.latest);
        if(legacy) {
            // WR01 had ten columns and five independent presets. Convert
            // the last active one. The visible coat wins an old double fit.
            constexpr int oldParts=10;
            if(data.size()-pos<raiderCount*oldParts)return false;
            for(auto &mask:w.owned)mask&=wear::whole;
            if(w.latest && wear::partOf(w.latest)<0)w.latest=0;
            for(int i=0;i<wear::Parts;++i) {
                const auto code=bytes[pos+w.voice*oldParts+wear::slotCode[i]];
                if(!code)continue;
                if(!(code&15) || (code&15)>=wear::Lines || (code>>4)>=wear::Dyes)return false;
                w.look.set(i,code&15,code>>4);
            }
            pos+=raiderCount*oldParts;
        } else {
            if(data.size()-pos<sizeof(w.look))return false;
            std::memcpy(&w.look,bytes+pos,sizeof(w.look));pos+=sizeof(w.look);
        }
    }
    if (pos!=data.size()) {
        if (data.compare(pos,4,"SORT")!=0) return false;
        pos+=4;
        if (!tableFields(next.table,[&](auto &field) {
            if (sizeof(field)>data.size()-pos) return false;
            std::memcpy(&field,bytes+pos,sizeof(field));
            pos+=sizeof(field);
            return true;
        })) return false;
        if (!next.table.slots() || !next.staged.decode(bytes,data.size(),pos) || pos!=data.size()) return false;
    }
    next.gear.packedKg=next.packed.weight();
    if (!next.valid()) return false;
    profile=std::move(next);
    return true;
}
} // namespace dc
