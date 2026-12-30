#include "render.hpp"
#include "district-fog.hpp"
#include <zlib.h>

namespace dc {
void DistrictPages::decode(int id,int length) {
    scratch.resize(length);
    const unsigned start=offsets[id],end=offsets[id+1];
#ifdef DC_WEB
    if(dc_read_page(path.c_str(),start,end,scratch.data(),length)!=Z_OK)
        assetError("Corrupt district page");
#else
    if(!file)file.reset(std::fopen(path.c_str(),"rb"));
    compressed.resize(end-start);
    if(!file || std::fseek(file.get(),long(start),SEEK_SET) ||
       std::fread(compressed.data(),1,compressed.size(),file.get())!=compressed.size())
        assetError("Missing district page");
    z_stream z{};
    z.next_in=compressed.data();z.avail_in=unsigned(compressed.size());
    z.next_out=scratch.data();z.avail_out=unsigned(scratch.size());
    if(inflateInit2(&z,15+16)!=Z_OK)assetError("Cannot open district page");
    const bool valid=inflate(&z,Z_FINISH)==Z_STREAM_END && !z.avail_out && !z.avail_in;
    inflateEnd(&z);
    if(!valid)assetError("Corrupt district page");
#endif
}

void Renderer::planPages(Vec at,int area,bool loading) {
    // Include the full circle, including silhouettes on the far side of
    // the street. A quick turn should not need to decode anything new.
    pages.rank(at.x,at.z);
    const bool menu=at.x==menuCamera.x && at.z==menuCamera.z;
    const Vec axis=front(menuYaw);
    for(size_t i=0;i<batches.size();i++) {
        const auto &b=batches[i];
        if(!b.count || b.level==4)continue;
        const Vec centre{b.x,b.z},delta=centre-menuCamera;
        const float reach=b.skyline()?300.f:float(fog::draw);
        const auto want=[&](float score){pages.want(int(b.start),int(b.count),score);};
        // The menu camera never turns. Warm its street and offscreen
        // casters in spare slots so extraction can cut directly back to
        // the report. Active gameplay always gets first choice of slots.
        const float ahead=delta.x*axis.x+delta.z*axis.z,side=delta.x*axis.z-delta.z*axis.x;
        const bool facing=ahead>=-b.r && std::abs(side)<=std::max(ahead,0.f)*1.85f+b.r*2.2f;
        const float home=delta.len()-b.r;
        if(home<=42 || (facing && home<=reach))want(menu?-100.f:27.f);
        else if(facing && b.level==0 && home<=fog::treeEnd+1) {
            if(loading)want(28);
            else for(const auto &t:ranges.trees[i])if(!t.timber())pages.want(t.start,t.count,27);
        }
        if(menu) {
#ifdef DC_FULL_DISTRICTS
            // Deployment can choose any insertion. Share the budget
            // between starts instead of filling it with the menu's rear.
            float nearest=10000;
            for(auto start:trial::layout(area).spawns)nearest=std::min(nearest,dist(start,centre)-b.r);
            if(nearest<=reach)want(nearest/reach);
#endif
            continue;
        }
        const float d=dist(at,centre)-b.r;
        want(d-reach);
        if(b.level==0 && d<=fog::treeEnd+28 && d>fog::draw) {
            // During the initial sequential read the tree spans haven't
            // been indexed yet. Once built, retain just the tree pages.
            if(loading)pages.want(int(b.start),int(b.count),d-fog::treeEnd);
            else for(const auto &tree:ranges.trees[i])
                if(!tree.timber())pages.want(tree.start,tree.count,d-fog::treeEnd);
        }
    }
    pages.prioritise();
}

int Renderer::fetchPage(int id,bool prefetch) {
    constexpr auto size=DistrictPages::vertices;
    const int bytes=16*std::min(size,pages.count-id*size);
    pages.decode(id,bytes);
    const int slot=pages.place(id);
    glBindBuffer(GL_ARRAY_BUFFER,mesh);
    glBufferSubData(GL_ARRAY_BUFFER,slot*DistrictPages::bytes,bytes,pages.scratch.data());
    if(prefetch)++pages.prefetched;
    else ++pages.misses;
    return slot;
}

void Renderer::warmPages(Vec at) {
    pages.misses=pages.prefetched=0;
    if(dist(at,{pages.x,pages.z})>4)planPages(at,loaded,false);
    while(pages.next<int(pages.order.size())) {
        const int id=pages.order[pages.next++];
        if(pages.table[id].slot==-1) {
            fetchPage(id,true);
            break;
        }
    }
}

void Renderer::drawDistrict(int first,int count) {
    if(!pages.active()){draw(first,count);return;}
    constexpr int size=DistrictPages::vertices;
    while(count) {
        int id=first/size;
        const int start=first%size;
        const int slot=pages.table[id].slot>=0?pages.place(id):fetchPage(id,false);
        int n=std::min(size-start,count);
        // Consecutive physical slots can keep the original single draw.
        // Submit before fetching a missing page that might evict this run.
        while(n<count && pages.table[id+1].slot==pages.table[id].slot+1) {
            pages.place(++id);
            n+=std::min(size,count-n);
        }
        draw(slot*size+start,n);
        first+=n;
        count-=n;
    }
}

void Renderer::uploadProps(const vector<DistrictInstances::Vertex> &vertices) {
    glBindVertexArray(propVao);
    glBindBuffer(GL_ARRAY_BUFFER,propMesh);
    constexpr int stride=sizeof(DistrictInstances::Vertex);
    glBufferData(GL_ARRAY_BUFFER,vertices.size()*stride,vertices.data(),GL_STATIC_DRAW);
    for(int i=0;i<=6;i++)glEnableVertexAttribArray(i);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,stride,nullptr);
    glVertexAttribPointer(1,3,GL_UNSIGNED_BYTE,GL_TRUE,stride,reinterpret_cast<void*>(18));
    glVertexAttribPointer(2,3,GL_SHORT,GL_TRUE,stride,reinterpret_cast<void*>(12));
    glVertexAttribPointer(3,1,GL_UNSIGNED_BYTE,GL_FALSE,stride,reinterpret_cast<void*>(21));
    glVertexAttribPointer(4,2,GL_UNSIGNED_BYTE,GL_FALSE,stride,reinterpret_cast<void*>(22));
    glVertexAttribDivisor(5,1);
    glVertexAttribDivisor(6,1);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER,mesh);
}

// Move the same sprays for every observer. Use the spare room field of an
// outdoor plant in the draw buffer only. Two local coordinates and strength
// each fit in a byte, so all three survive a float round trip exactly.
void Renderer::gatherBrush(const Game &g) {
    brushTouches.clear();
    if(props.plants.empty())return;
    for(const Actor &a:g.a) {
        if(a.hp<=0 || a.speed<.06f || a.jump>0 || a.deck>.8f || a.vault.active())continue;
        for(const auto *b:spatial(g.bits).get(a.pos).brush) {
            if(!b->thicket() || std::abs(a.deck-b->y)>.48f)continue;
            const auto d=a.pos-*b;
            const float weight=clamp((b->w*.5f+.46f-d.len())/.48f,0.f,1.f);
            const int strength=int(255*weight*clamp(a.speed*.28f,0.f,1.f));
            if(!strength)continue;
            auto local=[](float x){return clamp(int(std::round(64*x))+128,0,255);};
            brushTouches.push_back({*b,float(local(d.x)+256*local(d.z)+65536*strength)});
        }
    }
}

// Compact surviving placements once per light / eye. OpenGL 3.3 and
// WebGL 2 lack baseInstance, so advance the two per-copy attributes.
void Renderer::submitProps() {
    glBindVertexArray(propVao);
    glBindBuffer(GL_ARRAY_BUFFER,placements);
    constexpr int stride=sizeof(DistrictInstances::Transform);
    glBufferData(GL_ARRAY_BUFFER,transforms.size()*stride,transforms.data(),GL_STREAM_DRAW);
    size_t offset=0;
    for(auto group:groups) {
        const int n=groupProps?group.copies:1;
        for(int j=0;j<group.copies;j+=n) {
            glVertexAttribPointer(5,4,GL_FLOAT,GL_FALSE,stride,reinterpret_cast<void*>(offset));
            glVertexAttribPointer(6,4,GL_FLOAT,GL_FALSE,stride,reinterpret_cast<void*>(offset+16));
            glDrawArraysInstanced(GL_TRIANGLES,group.first,group.count,n);
            ++draws;
            tris+=group.count/3*n;
            offset+=stride*n;
        }
    }
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER,mesh);
}
} // namespace dc
