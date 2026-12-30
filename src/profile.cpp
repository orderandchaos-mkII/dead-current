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

// The original DC17 item tables end at HeelMag. CR totals can exceed
// 16 bits and are reconstructed from the individual 9-bit stacks.
void indexCredits(Bag &bag) {
    bag[Credits]=0;
    bag.places[Credits]=0;
    for (int p=0;p<storeSize;++p) if (bag.stackAt(p)==Credits) {
        if (!bag.places[Credits]) bag.places[Credits]=uint16_t(p+1);
        bag[Credits]+=bag.unitsAt(p);
    }
}
template<class T,class F> bool savedCount(T &n,F bytes) {
    uint16_t value=uint16_t(n);
    if (!bytes(value)) return false;
    if constexpr (!std::is_const_v<T>) n=value;
    return true;
}
template<class T,class F> bool fields(T &profile,F bytes) {
    auto &l=profile.gear;
    auto &stash=profile.stash;
    if (!bytes(profile.legacyCredits) || !bytes(profile.runs) || !bytes(profile.done) ||
        !bytes(profile.xp)) return false;
    for(int k=0;k<=HeelMag;++k)if(!raidOnly(k) && !savedCount(stash[k],bytes))return false;
    for(int k=0;k<=HeelMag;++k)if(!raidOnly(k) && !bytes(stash.places[k]))return false;
    if(!bytes(stash.stacks))return false;
    for (auto &arm:l.arms) {
        if (!bytes(arm.frame)) return false;
        for(int i=0;i<coilSlot;++i)if(!bytes(arm.parts[i]))return false;
        uint8_t winding=arm.coilRecord();
        if (!bytes(arm.charge) || !bytes(arm.payload) || !bytes(winding))return false;
        if constexpr(!std::is_const_v<T>)if(!arm.restoreCoil(winding))return false;
    }
    // Keep the original byte positions of jobs 0..7. Extra contracts use
    // an optional suffix so unextended DC17 runners round-trip unchanged.
    auto accepted=uint8_t(profile.accepted), secured=uint8_t(profile.secured);
    // Keep the original low byte for each loadout slot. CR01 carries
    // the ninth bit for stacks of 257–500 in the equipped kit.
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
// Only loose non-stackable coils need extra catalogue rows. Packed and
// fitted parts already travel with their own grid or weapon record.
template<class T,class F> bool looseCoils(T &profile,F bytes) {
    for(auto *grid:{&profile.stash,&profile.table})
        for(Item coil:{DuskCoil,RedlineCoil})
            if(!savedCount((*grid)[coil],bytes) || !bytes(grid->places[coil]))return false;
    return true;
}
// Kill totals and loose species parts are optional on DC17.
// Old specimens never imply a past kill. A corpse can have several looters.
bool hasHunts(const Profile &p) {
    if(p.horrorKills!=HuntRecord{} || !(p.tolerance==Tolerance{}))return true;
    for(int k=ChoirLarynx;k<=KilnLung;++k)if(p.stash[k] || p.table[k])return true;
    return false;
}
template<class T,class F> bool huntFields(T &p,F bytes) {
    if(!bytes(p.horrorKills) || !bytes(p.tolerance) || !bytes(p.stash.upper) || !bytes(p.table.upper))return false;
    for(auto *grid:{&p.stash,&p.table})
        for(int k=ChoirLarynx;k<=KilnLung;++k)
            if(!savedCount((*grid)[k],bytes) || !bytes(grid->places[k]))return false;
    return true;
}
// FS01 extends DC17 without changing legacy cell offsets. HT01 already
// carries both ninth-bit maps when there are Hollow records in the save.
bool hasFacilities(const Profile &p) {
    if(!p.facilities.fresh())return true;
    for(int k=MatLoom;k<=GuardKey;++k)if(p.stash[k] || p.table[k])return true;
    return false;
}
template<class T,class F> bool facilityFields(T &p,F bytes) {
    if(!bytes(p.facilities))return false;
    if(!hasHunts(p) && (!bytes(p.stash.upper) || !bytes(p.table.upper)))return false;
    for(auto *grid:{&p.stash,&p.table})
        for(int k=MatLoom;k<=GuardKey;++k)
            if(!savedCount((*grid)[k],bytes) || !bytes(grid->places[k]))return false;
    return true;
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
    static_assert(cellCount<64);
    uint64_t high=0;
    for (int i=0;i<cellCount;++i)
        if (profile.gear.extra[i]>255) high|=uint64_t(1)<<i;
    if (high) {
        data.append("CR01",4);
        data.append(reinterpret_cast<const char *>(&high),sizeof(high));
    }
#ifdef DC_FULL_DISTRICTS
    // Keep empty profiles byte-compatible. JB02 also distinguishes a paid
    // campaign with no active jobs from a retired ten-contract profile.
    if(profile.done || profile.accepted || profile.secured) {
        data.append("JB02",4);
        for(int bits:{profile.accepted,profile.secured})
            for(int i=1;i<4;++i)data.push_back(char(bits>>(8*i)));
    }
#else
    if((profile.accepted | profile.secured) > 255) {
        data.append("JB01",4);
        data.push_back(char(profile.accepted>>8));
        data.push_back(char(profile.secured>>8));
    }
#endif
    // Optional and versioned so earlier DC17 saves, including a full
    // sorting table, open with the two issued collections intact.
    if(!profile.wardrobe.untouched()) {
        data.append("WR02",4);
        const auto &w=profile.wardrobe;
        data.append(reinterpret_cast<const char *>(&w.owned),sizeof(w.owned));
        data.append(reinterpret_cast<const char *>(&w.latest),sizeof(w.latest));
        data.append(reinterpret_cast<const char *>(&w.look),sizeof(w.look));
    }
    if(profile.builds!=BuildBook{}) {
        data.append("WB01",4);
        data.append(reinterpret_cast<const char *>(profile.builds.data()),sizeof(profile.builds));
    }
    if(profile.stash[DuskCoil] || profile.stash[RedlineCoil] ||
       profile.table[DuskCoil] || profile.table[RedlineCoil]) {
        data.append("CL01",4);
        looseCoils(profile,[&](const auto &field) {
            data.append(reinterpret_cast<const char *>(&field),sizeof(field));
            return true;
        });
    }
    if(profile.shelves) {
        data.append("SH01",4);
        data.push_back(char(profile.shelves));
    }
    if(hasHunts(profile)) {
        data.append("HT01",4);
        huntFields(profile,[&](const auto &field) {
            data.append(reinterpret_cast<const char *>(&field),sizeof(field));
            return true;
        });
    }
    if(hasFacilities(profile)) {
        data.append("FS01",4);
        facilityFields(profile,[&](const auto &field) {
            data.append(reinterpret_cast<const char *>(&field),sizeof(field));
            return true;
        });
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
    next.stash={}; // New starter supplies must never appear in an older save.
    size_t pos=sizeof(format)-1;
    if (!fields(next,[&](auto &field) {
        if (sizeof(field)>data.size()-pos) return false;
        std::memcpy(&field,data.data()+pos,sizeof(field));
        pos+=sizeof(field);
        return true;
    })) return false;
    const auto *bytes=reinterpret_cast<const uint8_t *>(data.data());
    if (!next.stored.decode(bytes,data.size(),pos) || !next.packed.decode(bytes,data.size(),pos)) return false;
    if (data.compare(pos,4,"CR01")==0) {
        pos+=4;
        uint64_t high;
        if (data.size()-pos<sizeof(high)) return false;
        std::memcpy(&high,bytes+pos,sizeof(high));
        pos+=sizeof(high);
        if (!high || high>>cellCount) return false;
        for (int i=0;i<cellCount;++i) if (high & (uint64_t(1)<<i)) {
            if (next.gear.cells[i]!=Credits) return false;
            next.gear.extra[i]+=256;
        }
    }
#ifdef DC_FULL_DISTRICTS
    const bool campaign=data.compare(pos,4,"JB02")==0;
    if(campaign) {
        if(data.size()-pos<10)return false;
        pos+=4;
        for(auto *field:{&next.accepted,&next.secured}) {
            if(bytes[pos+2]>=64)return false;
            for(int i=1;i<4;++i)*field|=int(bytes[pos++])<<(8*i);
        }
    } else
#endif
    if(data.compare(pos,4,"JB01")==0) {
        if(data.size()-pos<6)return false;
        next.accepted|=uint16_t(bytes[pos+4])<<8;
        next.secured|=uint16_t(bytes[pos+5])<<8;
        pos+=6;
    }
#ifdef DC_FULL_DISTRICTS
    if(!campaign) {
        // The previous contracts had different objectives. Pay secured
        // hand-ins once, without mapping old bits to unrelated new jobs.
        constexpr int owed[]={140,240,320,340,225,265,255,425,330,395};
        if((next.done|next.accepted|next.secured)&~1023 ||
           (next.done&(next.accepted|next.secured)) || (next.accepted&next.secured))return false;
        for(int i=0;i<int(std::size(owed));++i)if(next.secured&(1<<i)) {
            if(next.legacyCredits<0 || next.legacyCredits>INT32_MAX-owed[i])return false;
            next.legacyCredits+=owed[i];
        }
        next.done=next.accepted=next.secured=0;
    }
#endif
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
    if(data.compare(pos,4,"WB01")==0) {
        pos+=4;
        if(data.size()-pos<sizeof(next.builds))return false;
        std::memcpy(next.builds.data(),bytes+pos,sizeof(next.builds));
        pos+=sizeof(next.builds);
    }
    if(data.compare(pos,4,"CL01")==0) {
        pos+=4;
        if(!looseCoils(next,[&](auto &field) {
            if(sizeof(field)>data.size()-pos)return false;
            std::memcpy(&field,bytes+pos,sizeof(field));
            pos+=sizeof(field);
            return true;
        }))return false;
    }
    if(data.compare(pos,4,"SH01")==0) {
        if(data.size()-pos<5 || !bytes[pos+4] || bytes[pos+4]>paidShelves)return false;
        next.shelves=bytes[pos+4];
        pos+=5;
    }
    next.syncStash();
    if(data.compare(pos,4,"HT01")==0) {
        pos+=4;
        if(!huntFields(next,[&](auto &field) {
            if(sizeof(field)>data.size()-pos)return false;
            std::memcpy(&field,bytes+pos,sizeof(field));
            pos+=sizeof(field);
            return true;
        }) || !hasHunts(next))return false;
    }
    if(data.compare(pos,4,"FS01")==0) {
        pos+=4;
        if(!facilityFields(next,[&](auto &field) {
            if(sizeof(field)>data.size()-pos)return false;
            std::memcpy(&field,bytes+pos,sizeof(field));
            pos+=sizeof(field);
            return true;
        }) || !hasFacilities(next))return false;
    }
    indexCredits(next.stash);
    if(pos==data.size() && next.table.slots())return false;
    if (pos!=data.size()) {
        if (data.compare(pos,4,"SORT")!=0) return false;
        pos+=4;
        if (!tableFields(next.table,[&](auto &field) {
            if (sizeof(field)>data.size()-pos) return false;
            std::memcpy(&field,bytes+pos,sizeof(field));
            pos+=sizeof(field);
            return true;
        })) return false;
        indexCredits(next.table);
        if (!next.table.slots() || !next.staged.decode(bytes,data.size(),pos) || pos!=data.size()) return false;
    }
    next.gear.packedKg=next.packed.weight();
    if (!next.valid()) return false;
    // The old wallet is paid out once. A full stash can receive the rest
    // after the player clears space, without replacing any existing items.
    next.placeLegacyCredits();
    profile=std::move(next);
    return true;
}
} // namespace dc
