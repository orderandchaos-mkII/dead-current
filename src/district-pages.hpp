#pragma once
#include "asset_error.hpp"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#ifndef DC_WEB
#include <cstdio>
#include <memory>
#endif

namespace dc {
// DCP1 offsets are from the start of the compressed file, including the
// header member. The final entry is the start of the surface / props tail.
struct DistrictPageIndex {
    static constexpr int vertices=8192*3, bytes=vertices*16;
    std::vector<uint32_t> offsets;
    static bool marked(const uint8_t *sky) {return !std::memcmp(sky+13,"DCP",3);}

    template<class Read> void read(const Read &load,int count) {
        uint32_t head[3];load(head,sizeof head);
        if(std::memcmp(head,"DCP1",4) || head[1]!=vertices || head[2]!=uint32_t((count+vertices-1)/vertices))
            assetError("Invalid district page index");
        offsets.resize(head[2]+1);
        load(offsets.data(),offsets.size()*sizeof(uint32_t));
        if(!offsets[0] || offsets.back()>64*1024*1024)assetError("Invalid district page offset");
        for(size_t i=1;i<offsets.size();i++) {
            if(offsets[i]<=offsets[i-1] || offsets[i]-offsets[i-1]>bytes+4096)
                assetError("Invalid district page length");
        }
    }
};

// Logical indices never move. A page contains a whole number of triangles
// so gl_VertexID % 3 still selects the same ink edge after a relocation.
struct DistrictPages : DistrictPageIndex {
    struct Page {int slot=-1;float priority=0;uint64_t last=0;bool wanted=false;};
    std::vector<Page> table;
    std::vector<int> order,owner;
    std::vector<uint8_t> scratch;
    std::string path;
#ifndef DC_WEB
    std::unique_ptr<FILE,decltype(&std::fclose)> file{nullptr,&std::fclose};
    std::vector<uint8_t> compressed;
#endif
    uint64_t clock=0;
    int count=0,fill=0,next=0,misses=0,prefetched=0,evictions=0;
    float x=0,z=0;
    bool active() const {return !table.empty();}
    int capacity() const {return active()?int(owner.size())*vertices:count;}
    void init(int total,int slots) {
        count=total;
        if(slots<=0 || total<=slots*vertices)return;
        table.resize((total+vertices-1)/vertices);
        owner.resize(slots,-1);
    }
    void rank(float cx,float cz) {
        x=cx;z=cz;next=0;
        for(auto &p:table){p.priority=10000;p.wanted=false;}
    }
    void want(int first,int n,float cost) {
        if(!n || cost>28)return;
        for(int j=first/vertices;j<=(first+n-1)/vertices;j++)
            table[j].priority=std::min(table[j].priority,cost);
    }
    void prioritise() {
        order.clear();
        for(int i=0;i<int(table.size());i++)if(table[i].priority<10000)order.push_back(i);
        std::sort(order.begin(),order.end(),[&](int a,int b){
            return table[a].priority<table[b].priority || (table[a].priority==table[b].priority && a<b);
        });
        // Leave slots free for unexpected light / camera requests.
        if(order.size()>owner.size()*7/8)order.resize(owner.size()*7/8);
        for(int i:order)table[i].wanted=true;
    }
    int place(int id) {
        auto &p=table[id];
        p.last=++clock;
        if(p.slot!=-1)return p.slot;
        int slot;
        if(fill<int(owner.size()))slot=fill++;
        else {
            int victim=owner[0];
            for(int i:owner) {
                auto &a=table[i],&b=table[victim];
                if(a.wanted!=b.wanted ? !a.wanted : a.last<b.last)victim=i;
            }
            slot=table[victim].slot;
            table[victim].slot=-1;
            ++evictions;
        }
        owner[slot]=id;
        return p.slot=slot;
    }
    void decode(int id,int length);
};
} // namespace dc
