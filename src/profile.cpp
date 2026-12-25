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

template<class T,class F> bool fields(T &profile,F bytes) {
    auto &l=profile.gear;
    auto &stash=profile.stash;
    if (!bytes(profile.cash) || !bytes(profile.runs) || !bytes(profile.done) ||
        !bytes(profile.xp)) return false;
    // Leave the two raid-only IDs out of the persistent item tables.
    for(int i=0;i<permanentItems;++i)if(!bytes(stash[permanentItem(i)]))return false;
    for(int i=0;i<permanentItems;++i)if(!bytes(stash.places[permanentItem(i)]))return false;
    if(!bytes(stash.stacks))return false;
    for (auto &arm:l.arms)
        if (!bytes(arm.frame) || !bytes(arm.parts) || !bytes(arm.charge) ||
            !bytes(arm.payload) || !bytes(arm.mode)) return false;
    return bytes(l.worn) && bytes(l.helmetMod) && bytes(l.armourMod) && bytes(l.cells) &&
           bytes(l.quick) && bytes(l.active) && bytes(l.turns) &&
           bytes(profile.accepted) && bytes(profile.secured) && bytes(profile.raider) &&
           bytes(l.loss) && bytes(l.wornLoss) && bytes(l.extra);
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
    // Optional and versioned so earlier DC17 saves, including a full
    // sorting table, open with the two issued collections intact.
    if(!profile.wardrobe.untouched()) {
        data.append("WR01",4);
        const auto &w=profile.wardrobe;
        data.append(reinterpret_cast<const char *>(&w.owned),sizeof(w.owned));
        data.append(reinterpret_cast<const char *>(&w.latest),sizeof(w.latest));
        data.append(reinterpret_cast<const char *>(w.looks.data()),sizeof(w.looks));
    }
    // An interrupted sorting session is recoverable, including a table
    // which cannot yet be emptied because the stash has filled up.
    if (profile.table.slots()) {
        static_assert(std::is_trivially_copyable_v<Bag>);
        data.append("SORT",4);
        data.append(reinterpret_cast<const char *>(&profile.table),sizeof(Bag));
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
    if(pos<=data.size() && data.compare(pos,4,"WR01")==0) {
        auto &w=next.wardrobe;
        pos+=4;
        if(data.size()-pos<sizeof(w.owned)+sizeof(w.latest)+sizeof(w.looks))return false;
        std::memcpy(&w.owned,bytes+pos,sizeof(w.owned));pos+=sizeof(w.owned);
        std::memcpy(&w.latest,bytes+pos,sizeof(w.latest));pos+=sizeof(w.latest);
        std::memcpy(w.looks.data(),bytes+pos,sizeof(w.looks));pos+=sizeof(w.looks);
    }
    if (pos!=data.size()) {
        if (pos>data.size() || data.size()-pos<4+sizeof(Bag) || data.compare(pos,4,"SORT")!=0) return false;
        pos+=4;
        std::memcpy(&next.table,bytes+pos,sizeof(Bag));
        pos+=sizeof(Bag);
        if (!next.table.slots() || !next.staged.decode(bytes,data.size(),pos) || pos!=data.size()) return false;
    }
    next.gear.packedKg=next.packed.weight();
    if (!next.valid()) return false;
    profile=std::move(next);
    return true;
}
} // namespace dc
