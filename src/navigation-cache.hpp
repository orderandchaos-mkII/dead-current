// Included in navigation.cpp next to the graph. Store one flag word
// per nearby pair. Cell order supplies both endpoints and deck heights
// supply the cost, so the second direction needs no space in the file.
// Rebuild both graphs if an asset is missing, stale or incomplete.
namespace routesFile {
constexpr uint32_t format=0x31524344; // DCR1
static_assert(sizeof(Node)==16 && sizeof(Block)==28);
std::array<bool,districtCount> checked{};
std::string directory="assets/";

uint32_t geometry(WorldState bits){
    uint32_t hash=0;
    auto bytes=[&](const auto *data,size_t n){
        if(n)hash=uint32_t(crc32(hash,reinterpret_cast<const Bytef *>(data),uInt(sizeof(*data)*n)));
    };
    const auto &d=world(bits);
    for(auto shapes:{&d.blocks,&d.trunks})bytes(shapes->data(),shapes->size());
    for(auto points:{&d.spawns,&d.approaches})bytes(points->data(),points->size());
    for(const auto &door:d.barriers()){auto shape=door.shape();bytes(&shape,1);}
    for(const auto &s:d.sites)bytes(static_cast<const Vec *>(&s),1);
    const auto &layout=trial::layout(bits.district);
    for(auto points:{&layout.aisles,&layout.workplaces})bytes(points->data(),points->size());
    for(int i=0;i<builds;++i){
        const auto hull=buildAt(i);bytes(&hull.radius,1);bytes(&hull.height,1);
    }
    return hash;
}
struct MapHeader {uint32_t version,district,signature;};
struct Counts {uint32_t points,links,words;};

template<class Visit>
void pairs(const Graph &g,NodeId i,Visit visit) {
    const Vec p=g.nodes[i].at;
    for(int z=Index::at(p.z-linkRange);z<=Index::at(p.z+linkRange);++z)
        for(int x=Index::at(p.x-linkRange);x<=Index::at(p.x+linkRange);++x)
            for(NodeId j:g.cells[z*Index::side+x]){
                if(j>=i)break;
                visit(j);
            }
}
uint32_t end(const Graph &g,NodeId i){
    return i+1<g.nodes.size()?g.nodes[i+1].start:uint32_t(g.links.size());
}
uint16_t absent(const Graph &g){
    // A ten-metre walk cannot cross all fourteen gates. Creature masks
    // have a different interpretation and zero always means impassable.
    return g.clearance==creature?0:UINT16_MAX;
}
bool read(gzFile file,Graph &g){
    Counts size{};
    if(gzread(file,&size,sizeof(size))!=sizeof(size) ||
        !size.points || size.points>200000 || size.links>8000000 ||
        size.words>32000000 || size.words<size.links/2 || (size.links&1))return false;
    g.nodes.resize(size.points);
    vector<float> heights(size.points);
    vector<uint16_t> flags(size.words);
    auto fetch=[&](auto &buffer){
        const auto bytes=unsigned(buffer.size()*sizeof(buffer[0]));
        return gzread(file,buffer.data(),bytes)==int(bytes);
    };
    if(!fetch(g.nodes) || !fetch(heights) || !fetch(flags) || g.nodes.front().start)return false;
    vector<NodeId> cursor(size.points);
    for(NodeId i=0;i<size.points;++i){
        const auto &a=g.nodes[i];
        if(!(std::abs(a.at.x)<=mapSize::half && std::abs(a.at.z)<=mapSize::half &&
             std::abs(heights[i])<=1024.f) || a.start>size.links || (i && a.start<cursor[i-1]))return false;
        cursor[i]=a.start;
        g.cells[Index::at(a.at.z)*Index::side+Index::at(a.at.x)].push_back(i);
    }
    g.links.resize(size.links);
    size_t offset=0;
    const uint16_t empty=absent(g);
    for(NodeId i=0;i<size.points;++i){
        bool valid=true;
        pairs(g,i,[&](NodeId j){
            if(offset>=flags.size()){valid=false;return;}
            const uint16_t mask=flags[offset++];
            if(mask==empty)return;
            if(cursor[i]>=end(g,i) || cursor[j]>=end(g,j)){valid=false;return;}
            const auto mm=walkLength(g.nodes[i].at,g.nodes[j].at,heights[j]-heights[i]);
            if(!mm){valid=false;return;}
            g.links[cursor[i]++]={j,mm,mask};
            g.links[cursor[j]++]={i,mm,mask};
        });
        if(!valid)return false;
    }
    for(NodeId i=0;i<size.points;++i)if(cursor[i]!=end(g,i))return false;
    return offset==flags.size();
}
bool load(WorldState bits,const std::string &path,Graphs &people,Graphs &beasts){
    gzFile f=gzopen(path.c_str(),"rb");
    if(!f)return false;
    MapHeader head{};
    auto small=std::make_unique<Graph>(padding);
    auto large=std::make_unique<Graph>(creature);
    const bool ok=gzread(f,&head,sizeof(head))==sizeof(head) && head.version==format &&
        head.district==bits.district && head.signature==geometry(bits) &&
        read(f,*small) && read(f,*large) && gzgetc(f)==-1 && gzeof(f);
    if(gzclose(f)!=Z_OK || !ok)return false;
    people[bits.district]=std::move(small);
    beasts[bits.district]=std::move(large);
    return true;
}
#ifndef DC_WEB
bool write(gzFile f,const Graph &g,WorldState bits){
    vector<float> heights;
    vector<uint16_t> flags;
    const uint16_t empty=absent(g);
    size_t linked=0;
    for(NodeId i=0;i<g.nodes.size();++i){
        heights.push_back(elevation(g.nodes[i].at,bits));
        auto cursor=g.nodes[i].start;
        pairs(g,i,[&](NodeId j){
            if(cursor<end(g,i) && g.links[cursor].to==j){
                flags.push_back(g.links[cursor++].flags);++linked;
            }else flags.push_back(empty);
        });
    }
    if(linked*2!=g.links.size())return false;
    const Counts size{uint32_t(g.nodes.size()),uint32_t(g.links.size()),uint32_t(flags.size())};
    auto put=[&](const auto &buffer){
        auto bytes=unsigned(buffer.size()*sizeof(buffer[0]));
        return gzwrite(f,buffer.data(),bytes)==int(bytes);
    };
    return gzwrite(f,&size,sizeof(size))==sizeof(size) && put(g.nodes) && put(heights) && put(flags);
}
bool same(const Graph &a,const Graph &b){
    return a.nodes.size()==b.nodes.size() && a.links.size()==b.links.size() &&
        !std::memcmp(a.nodes.data(),b.nodes.data(),sizeof(Node)*a.nodes.size()) &&
        !std::memcmp(a.links.data(),b.links.data(),sizeof(Link)*a.links.size()) && a.cells==b.cells;
}
#endif
} // namespace routesFile
