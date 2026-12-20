#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

// The editor publishes two files by rename, then releases the revision tag.
// Retain the validated mesh handle so changing districts later cannot pick
// up a newer mesh than the collision data currently installed.
namespace dc::studio {
using File=std::shared_ptr<std::FILE>;

inline std::vector<uint8_t> readLayout(const std::string &path) {
    std::ifstream in(path,std::ios::binary|std::ios::ate);
    if(!in)return {};
    const auto size=in.tellg();
    if(size<16 || size>64*1024*1024)return {};
    std::vector<uint8_t> data(static_cast<size_t>(size));
    in.seekg(0);
    if(!in.read(reinterpret_cast<char *>(data.data()),size))return {};
    return data;
}

inline uint64_t revision(const uint8_t *footer) {
    if(std::memcmp(footer,"DCPAIR01",8)!=0)return 0;
    uint64_t rev=0;
    for(int i=0;i<8;i++)rev|=uint64_t(footer[8+i])<<(8*i);
    return rev;
}

struct Bundle {
    File mesh;
    std::vector<uint8_t> layout;
    bool load(const std::string &directory,uint64_t expected) {
        auto raw=std::fopen((directory+"kestrel2.live.bin").c_str(),"rb");
        if(!raw)return false;
        File file(raw,std::fclose);
        float header[2];
        if(std::fread(header,sizeof(float),2,file.get())!=2 ||
           !(header[0]>=1 && header[0]<=4096 && header[1]>=3 && header[1]<20000000) ||
           header[0]!=int(header[0]) || header[1]!=int(header[1]) || int(header[1])%3)return false;
        // Packed vertex format and 2048² RGBA ground map (game_export.rs).
        const long bytes=8+24*long(header[0])+16*long(header[1])+2048*2048*4;
        if(std::fseek(file.get(),0,SEEK_END))return false;
        const auto length=std::ftell(file.get());
        if(length!=bytes && length!=bytes+16)return false;
        auto data=readLayout(directory+"kestrel2.layout.bin");
        if(data.size()<16 || std::memcmp(data.data(),"DCLY",4))return false;
        const auto layoutRev=revision(data.data()+data.size()-16);
        if(length==bytes+16) {
            uint8_t footer[16];
            if(!expected || layoutRev!=expected || std::fseek(file.get(),bytes,SEEK_SET) ||
               std::fread(footer,1,16,file.get())!=16 || revision(footer)!=expected)return false;
            data.resize(data.size()-16);
        } else if(layoutRev) return false;  // legacy exports must be untagged on both sides
        std::rewind(file.get());
        layout=std::move(data);
        mesh=std::move(file);
        return true;
    }
};
} // namespace dc::studio
