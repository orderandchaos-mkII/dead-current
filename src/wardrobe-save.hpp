#pragma once
#include "gear.hpp"
#include <cstdio>
#include <fstream>
#include <random>

namespace dc::wear {
// A random, per-host bookmark for trusted LAN playtests. It identifies a
// guest wardrobe, never an account or proof of a purchase. No client may
// send item grants, ownership, inventory or a host filename.
using Guest=std::array<uint32_t,4>;
inline Guest bookmark(const std::string &file) {
    if(file.empty())return {};
    Guest key{};
    std::ifstream in(file,std::ios::binary);
    if(in.read(reinterpret_cast<char *>(&key),sizeof(key)) && key!=Guest{})return key;
    in.close();
    std::random_device random;
    for(auto &part:key)part=random();
    std::ofstream out(file,std::ios::binary);
    out.write(reinterpret_cast<const char *>(&key),sizeof(key));
    out.close();
    return out?key:Guest{};
}
inline std::string guestFile(const std::string &root,Guest key) {
    if(root.empty() || key==Guest{})return {};
    std::string path=root+"outfit-";
    for(auto word:key)for(int n=28;n>=0;n-=4)path+="0123456789abcdef"[(word>>n)&15];
    return path+".bin";
}
struct GuestBook {
    std::string path;
    Wardrobe last{};
    void open(std::string file,Wardrobe &dest) {
        path=std::move(file);
        last=dest={};
        if(path.empty())return;
        // Reuse the versioned profile envelope and its checksum. Only
        // wardrobe fields cross this boundary, even if the host replaces
        // a guest file with a regular solo save.
        std::ifstream in(path,std::ios::binary);
        if(!in)return;
        Profile saved;
        if(readProfile(in,saved))last=dest=saved.wardrobe;
        else path.clear(); // preserve a damaged or newer version
    }
    bool flush(const Wardrobe &source) {
        if(path.empty())return true;
        bool same=last.owned==source.owned && last.latest==source.latest;
        for(int i=0;same && i<raiderCount;++i)same=last.looks[i].codes==source.looks[i].codes;
        if(same)return true;
        if(!source.valid())return false;
        Profile saved;
        saved.wardrobe=source;
        const auto temp=path+".tmp";
        std::ofstream out(temp,std::ios::binary);
        if(!writeProfile(out,saved))return false;
        out.close();
        if(!out || std::rename(temp.c_str(),path.c_str()))return false;
        last=source;
        return true;
    }
};
} // namespace dc::wear
