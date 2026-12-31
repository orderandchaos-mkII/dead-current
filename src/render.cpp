#include "render.hpp"
#include "render-trace.hpp"
#include "muzzle-cover.hpp"
#include "horror-contact.hpp"
#include "map-sheet.hpp"
#include "highcross-prints.hpp"
#include "district-fog.hpp"
#include "mist-fx.hpp"
#include "puddles.hpp"
#include "gates.hpp"
#include "exchange-fx.hpp"
#include "portal-fx.hpp"
#include "particle-fx.hpp"
#include "human-pose.hpp"
#include "undertide-fx.hpp"
#include "choir-pose.hpp"
#include "spatter.hpp"
#include "ferry.hpp"
#include "streets-detail.hpp"
#include "encounter-fx.hpp"
#include "utility-fx.hpp"
#include "lodge-tv.hpp"
#include "item_art.hpp"
#include "archive.hpp"
#include "portrait_atlas.hpp"
#include <fstream>
#include <stdexcept>
#include <zlib.h>
#ifndef DC_WEB
#include "type_bake.hpp"
#endif
namespace dc {
#ifdef DC_WEB
extern "C" int webAnisotropy();
extern "C" int webTextureLimit();
#endif
static int textureSizeLimit() {
#ifdef DC_WEB
    return webTextureLimit();
#else
    GLint limit = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &limit);
    return limit;
#endif
}
#ifdef DC_OFFSCREEN
constexpr auto prefix = "#version 300 es\nprecision highp float;precision highp int;\n";
#else
constexpr auto prefix = "#version 330 core\n";
#endif
GLuint shaders(string vert, string frag) {
    GLuint prog = glCreateProgram();
    char log[4096];
    GLint ok;
    for (int i = 0; i < 2; i++) {
        auto shader = glCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
        string code = prefix + (i ? frag : vert);
        const char *src = code.c_str();
        glShaderSource(shader, 1, &src, nullptr);
        glCompileShader(shader);
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
            assetError(log);
        }
        glAttachShader(prog, shader);
        glDeleteShader(shader);
    }
    glLinkProgram(prog);
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
        assetError(log);
    }
    return prog;
}
void Renderer::bind(GLuint id) {
    glBindVertexArray(id==mesh ? vao : streamVao);
    glBindBuffer(GL_ARRAY_BUFFER, id);
    glUniform1f(u.coordScale, id == mesh ? 1.f / mapSize::units : 1.f);
    glUniform3f(u.coordOrigin, 0.f, 0.f, 0.f);
}
void Renderer::initGeometry() {
    // Replacing the buffer contents never changes the attribute layout.
    // Keep camera, shadow and portrait passes on the same two layouts.
    glGenVertexArrays(1,&vao);
    glGenVertexArrays(1,&streamVao);
    glGenBuffers(1,&mesh);
    glGenBuffers(1,&stream);
    {
        bind(mesh);
        for(int i=0;i<5;++i)glEnableVertexAttribArray(i);
        glVertexAttribPointer(4, 3, GL_UNSIGNED_BYTE, GL_FALSE, 16, reinterpret_cast<void *>(13));
        glVertexAttribPointer(0, 3, GL_SHORT, GL_FALSE, 16, nullptr);
        glVertexAttribPointer(1, 3, GL_UNSIGNED_BYTE, GL_TRUE, 16, reinterpret_cast<void *>(6));
        glVertexAttribPointer(2, 3, GL_BYTE, GL_TRUE, 16, reinterpret_cast<void *>(9));
        glVertexAttribPointer(3, 1, GL_UNSIGNED_BYTE, GL_FALSE, 16, reinterpret_cast<void *>(12));
    }
    {
        bind(stream);
        for(int i=0;i<5;++i)glEnableVertexAttribArray(i);
        glVertexAttribPointer(4,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),
                              reinterpret_cast<void *>(offsetof(Vertex,paint)));
        for (int i = 0; i < 4; i++)
            glVertexAttribPointer(i, i == 3 ? 1 : 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                                  reinterpret_cast<void *>(12L * i));
    }
    bind(mesh);
}
void Renderer::SceneInputs::init(GLuint shader) {
    glUseProgram(shader);
    auto uniform = [&](const char *key) {  return glGetUniformLocation(shader,key); };
    *this = {uniform("eye"),   uniform("rot"),    uniform("cant"), uniform("res"),       uniform("lens"),
         uniform("time"),  uniform("mode"),   uniform("flash"),     uniform("torch"),
         uniform("flare"), uniform("lights"), uniform("coordScale"), uniform("coordOrigin"), uniform("night"),
         uniform("vision"), uniform("portable"), uniform("cones"), uniform("interior"),
         uniform("aperture"), uniform("fall"), uniform("shaftHue"), uniform("lodgeLive"), uniform("showroom"), uniform("thermal")};
    id=shader;
    muzzleLight=uniform("muzzleLight");
    muzzleAxis=uniform("muzzleAxis");
    muzzleDye=uniform("muzzleDye");
    muzzleCount=uniform("muzzleCount");
    muzzleBounds=uniform("muzzleBounds[0]");
    blackoutField = uniform("blackoutField");
    tubeLevels = uniform("tubeLevels[0]");
    cableArc = uniform("cableArc");
    mirrorLights=uniform("mirrorLights[0]");
    garden=uniform("garden[0]");
    industrialLight = uniform("industrial");
    fogClock = uniform("fogClock");
    if constexpr(mapSize::full) {
        fogProfile=uniform("fogProfile");
    }
    fogCount = uniform("fogCount");
    fogVolumes = uniform("fogVolumes");
    glUniform1i(uniform("shade"), 1);
    glUniform1i(uniform("basins"),8);
    rainfallState=uniform("rainfall");
    windFront=uniform("windFront");
    squall=uniform("squall");
    strikeGlow=uniform("strikeGlow");
    floorScar=uniform("floorScar");
    ruptureRoots=uniform("ruptureRoots");riftRoots=uniform("riftRoots");
    glUniform1i(uniform("bristles"),2);
    glUniform1i(uniform("prints"),3);
    glUniform1i(uniform("scraps"),13);
    glUniform1i(uniform("lootPaint"),5);
    glUniform1i(uniform("spatter"),6);
    glUniform1i(uniform("wallInk"),7);
    floorSampler=uniform("floorFinish");
    floorDetail=uniform("floorDetail");
    sceneDetail=uniform("detailTier");
    glUniform1i(uniform("lodgeSignal"),4);
    // Use an existing complete array until a detailed preset needs its own texture.
    glUniform1i(floorSampler,7);
    sky=uniform("skyTile");
    live=uniform("liveTile");
    direction=uniform("castSlope");
    lamp=uniform("castLamp");
    lampMix=uniform("castMix");
    glUniform4f(lamp,0,0,0,-1);
    glUniform1i(uniform("casterDepth"),Shadows::unit);
    poleCount=uniform("poleCount");
    poleBulbs=uniform("poleBulbs");
    poleAim=uniform("poleAim");
    poleOverlap=uniform("poleOverlap");
    glUniform1i(uniform("poleDepth"),Shadows::poleUnit);
}
void Renderer::bindScene(bool cutouts) {
    const auto &target=solid.id && !cutouts ? solid : complete;
    if(target.id==program)return;
    u=target;
    program=u.id;
    glUseProgram(program);
}
void Renderer::init(const string &dir) {
    auto read = [&](string name) {
        std::ifstream f(dir + name);
        if (!f)
            assetError("Missing " + dir + name);
        return string(std::istreambuf_iterator<char>(f), {});
    };
    auto filmSource=read("tape.frag");
#ifdef DC_FRAME_SURVEY
    if(trace::studyFilm())filmSource="#define DC_FILM_TRACE\n"+filmSource;
#endif
    film = shaders(R"(
        out vec2 coord;
        void main(){
            coord=vec2(gl_VertexID==1?2.:0.,gl_VertexID==2?2.:0.);
            gl_Position=vec4(coord*2.-1.,0.,1.);
        })", filmSource);
    glUseProgram(film);
    filmSettings = glGetUniformLocation(film, "settings");
    filmEdges = glGetUniformLocation(film, "smoothEdges");
    filmDetail = glGetUniformLocation(film, "detailTier");
    filmScale = glGetUniformLocation(film, "sceneScale");
    glUniform1i(glGetUniformLocation(film,"shaftDepth"),Shadows::unit);
    glUniform1i(glGetUniformLocation(film,"poleDepth"),Shadows::poleUnit);
    industrialFilm = glGetUniformLocation(film,"industrial");
    filmNight = glGetUniformLocation(film, "blackout");
    filmWound = glGetUniformLocation(film,"wound");
    printStyle = glGetUniformLocation(film, "printStyle");
    glUniform1i(glGetUniformLocation(film, "dust"), 1);
    filmFocal = glGetUniformLocation(film,"focalLength");
    filmAspect = glGetUniformLocation(film,"displayAspect");
    filmUp = glGetUniformLocation(film,"worldUp");
    glUniform1i(glGetUniformLocation(film,"sceneDepth"),9);
    string constants="#define GROUND_SPAN "+std::to_string(2*mapSize::half)+".0\n";
    if(mapSize::full){
        constants+="#define DISTRICT_TRIAL\n";
        constants+="#define FOG_REACH "+std::to_string(fog::horizon)+".0\n";
        constants+="#define FOG_SHOULDER "+std::to_string(fog::shoulder)+".0\n";
        constants+="#define TREE_FADE "+std::to_string(fog::treeFade)+".0\n";
        constants+="#define TREE_END "+std::to_string(fog::treeEnd)+".0\n";
    }
#ifdef DC_HIGHCROSS
    constants+="#define WORKS_FIRST "+std::to_string(20+hcPrints::count)+".0\n";
    constants+=read("highcross.glsl")+"\n";
#endif
#ifdef DC_BLACKPINE
    constants+="#define BLACKPINE 1\n";
#endif
    auto paint=read("paint.glsl");
    const auto vertex=read("scene.vert");
    const auto fragment=constants+paint+"\n"+read("scene.frag");
    complete.init(shaders(vertex,fragment));
    apertures.init(shaders(vertex,"#define DC_APERTURE\n"+fragment));
    aperturesReady=false;
#if defined(DC_FULL_DISTRICTS) && !defined(DC_OFFSCREEN)
    solid.init(shaders(vertex,"#define DC_SOLID\n"+fragment));
#endif
    program=complete.id;
    u=complete;
    glUseProgram(program);
    assetDir = dir;
    motions.load(dir+"motions.bin.gz");
    anatomy.read(dir+"horrors.bin.gz");
    initGeometry();
    if constexpr(mapSize::full) {
        glGenVertexArrays(1,&propVao);
        glGenBuffers(1,&propMesh);
        glGenBuffers(1,&placements);
    }
    std::mt19937 rng(1986);
    const auto &noise=fog::field();
    rng.discard(noise.size()); // preserve the sequence used for rain
    for (auto &v : rain)
        v = {float(rng() % 2600) / 100, float(rng() % 1100) / 100, float(rng() % 2600) / 100};
    glGenTextures(2, textures);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textures[0]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8,128,128,0,GL_RED,GL_UNSIGNED_BYTE,noise.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glGenTextures(1,&basinMap);
    glGenTextures(1,&brushMap);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D,brushMap);
    {
        vector<uint8_t> masks(512*512*4);
        auto f=gzopen((dir+"brush.bin.gz").c_str(),"rb");
        if(!f)assetError("Missing pigment masks");
        int n=gzread(f,masks.data(),int(masks.size()));
        if(gzclose(f)!=Z_OK||n!=int(masks.size()))assetError("Incomplete pigment masks");
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,512,512,0,GL_RGBA,GL_UNSIGNED_BYTE,masks.data());
    }
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    // Small prints in independent layers. Each one gets its own
    // mip chain, preventing the edge of another poster from bleeding in.
    glActiveTexture(GL_TEXTURE3);
    glGenTextures(1, &printMap);
    glBindTexture(GL_TEXTURE_2D_ARRAY,printMap);
    {
        auto f=gzopen((dir+"prints.bin.gz").c_str(),"rb");
        if(!f)assetError("Missing print atlas");
        vector<uint8_t> pixels(256*256*24*3);
        int n=gzread(f,pixels.data(),int(pixels.size()));
        if(gzclose(f)!=Z_OK||n!=int(pixels.size()))assetError("Invalid print atlas");
        glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGB8,256,256,24,0,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
    }
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    // Torn fragments use two coordinate sets, one for the paper itself
    // and another for a crop from the existing full-size print array.
    glActiveTexture(GL_TEXTURE0+13);
    glGenTextures(1,&litterMap);
    glBindTexture(GL_TEXTURE_2D_ARRAY,litterMap);
    {
        auto f=gzopen((dir+"litter.bin.gz").c_str(),"rb");
        if(!f)assetError("Missing litter atlas");
        vector<uint8_t> pixels(128*128*40*4);
        int n=gzread(f,pixels.data(),int(pixels.size()));
        if(gzclose(f)!=Z_OK || n!=int(pixels.size()))assetError("Invalid litter atlas");
        glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,128,128,40,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    }
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glActiveTexture(GL_TEXTURE0+5);
    glGenTextures(1,&findMap);
    glBindTexture(GL_TEXTURE_2D_ARRAY,findMap);
    finds.read(dir+"finds.bin.gz");
    glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGB8,512,512,5,0,GL_RGB,GL_UNSIGNED_BYTE,finds.pixels.data());
    vector<uint8_t>().swap(finds.pixels);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glActiveTexture(GL_TEXTURE0+6);
    glGenTextures(1,&spatterMap);
    glBindTexture(GL_TEXTURE_2D_ARRAY,spatterMap);
    glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_R8,Spatter::edge,Spatter::edge,Spatter::planes,
                 0,GL_RED,GL_UNSIGNED_BYTE,Spatter().ink.data());
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    // Six repeatable, inked relief maps. Independent mips keep fine seams
    // stable in distant views. RGB stores value, lost paint and dampness.
    glActiveTexture(GL_TEXTURE0+7);
    glGenTextures(1,&wallMap);
    glBindTexture(GL_TEXTURE_2D_ARRAY,wallMap);
    textureLimit=textureSizeLimit();
#if defined(DC_WEB)
    anisotropy=webAnisotropy();
#elif !defined(DC_OFFSCREEN)
    if(SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic")){
        constexpr GLenum maxAnisotropy=0x84ff;
        glGetIntegerv(maxAnisotropy,&anisotropy);
    }
#endif
    {
        // Eight engraved building materials and twelve sheets of posters.
        // Sharing the array keeps the shader's sampler budget unchanged.
        constexpr int edge=hcPrints::edge,bytes=edge*edge*3,layers=20+
            (mapSize::highcross==3?hcPrints::count:0)+(mapSize::blackpine==4?hcPrints::works:0);
        // Upload four plates per pass to limit the temporary WebAssembly allocation.
        constexpr int chunk=4;
        vector<uint8_t> pixels(bytes*chunk);
        glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGB8,edge,edge,layers,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);
        auto read=[&](const char *name,int start,int length){
            auto f=gzopen((dir+name).c_str(),"rb");
            if(!f)assetError("Missing print atlas "+string(name));
            int offset=0;
            while(offset<length){
                const int n=std::min(chunk,length-offset);
                if(gzread(f,pixels.data(),bytes*n)!=bytes*n)break;
                glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,start+offset,edge,edge,n,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
                offset+=n;
            }
            const bool valid=offset==length && gzgetc(f)==-1;
            if(gzclose(f)!=Z_OK || !valid)assetError("Invalid print atlas "+string(name));
        };
        read("walls.bin.gz",0,8);
        read("interiors.bin.gz",8,12);
#ifdef DC_HIGHCROSS
        read("highcross-art.bin.gz",20,hcPrints::count);
#endif
#ifdef DC_BLACKPINE
        read("blackpine-art.bin.gz",20+hcPrints::count,hcPrints::works);
#endif
    }
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D,textures[0]); // Valid placeholder until first arrival at the lodge.
    glActiveTexture(GL_TEXTURE0);
    glGenFramebuffers(1, &fbo);
    glGenTextures(1, &frame);
    glGenTextures(1, &depth);
    portrait.init(paint);
    glUseProgram(program);
    initShadows();
    data.reserve(32768);
}
// The detailed floors cost about 4.5 MiB with mipmaps. Keep one copy as
// filtering changes across the upper presets, release it on Medium or below.
void Renderer::setDetail(const View::Profile &profile) {
    constexpr int unit = 10;
    const bool enabled = profile.detail > 0;
    glActiveTexture(GL_TEXTURE0 + unit);
    if (enabled && !floorMap) {
        constexpr int edge = 768, layers = 2;
        vector<uint8_t> rgb(edge * edge * layers * 3);
        auto f = gzopen((assetDir + "floors.bin.gz").c_str(), "rb");
        if (!f) assetError("Missing floor textures");
        const bool ok = gzread(f, rgb.data(), int(rgb.size())) == int(rgb.size()) &&
                        gzgetc(f) == -1 && gzeof(f);
        if (gzclose(f) != Z_OK || !ok) assetError("Invalid floor textures");
        glGenTextures(1, &floorMap);
        glBindTexture(GL_TEXTURE_2D_ARRAY, floorMap);
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGB8, edge, edge, layers, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    } else if (!enabled && floorMap) {
        glDeleteTextures(1, &floorMap);
        floorMap = 0;
    }
    detailTier = profile.detail;
    // A preset can change before either program is selected for the frame.
    auto detail=[&](const SceneInputs &s){
        glUniform1i(s.sceneDetail,detailTier);
        glUniform1i(s.floorSampler,enabled ? unit : 7);
        glUniform1i(s.floorDetail,enabled);
    };
    if(solid.id){
        const auto &other=program==solid.id ? complete : solid;
        glUseProgram(other.id);
        detail(other);
        glUseProgram(program);
    }
    detail(u);
    if (anisotropy > 1) {
        constexpr GLenum filter = 0x84fe; // GL_TEXTURE_MAX_ANISOTROPY_EXT
        const int taps = std::min(profile.filter, anisotropy);
        for (GLuint texture : {wallMap, printMap, findMap, floorMap}) {
            glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
            if (texture) glTexParameteri(GL_TEXTURE_2D_ARRAY, filter, taps);
        }
        glBindTexture(GL_TEXTURE_2D, brushMap);
        glTexParameteri(GL_TEXTURE_2D, filter, taps);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    glActiveTexture(GL_TEXTURE0);
}
// Share buffers between districts. Keep just the current map in GPU memory.
void Renderer::loadDistrict(int area,Vec start) {
    shadows.district=-1;
    // Never switch to an arbitrary live mesh when a matching layout was
    // not installed, e.g. a benchmark or an interrupted editor update.
#ifdef DC_WEB
    constexpr bool live=false;
#else
    auto live=area==2 ? studioMesh.get() : nullptr;
    if(live)std::rewind(live);
#endif
#ifdef DC_FULL_DISTRICTS
    if(!live && !mapSize::playable(area))assetError("Unavailable district");
    const auto meshPath=assetDir+mapSize::slug(area)+".bin.gz";
#else
    const auto meshPath=assetDir+(area?"silt.bin.gz":"kestrel.bin.gz");
#endif
    auto file=live?nullptr:gzopen(meshPath.c_str(),"rb");
    if (!file && !live)
        assetError("Missing district mesh in " + assetDir);
    auto bytes = [&](void *to, int n) {
#ifdef DC_WEB
        if (gzread(file,to,n)!=n)
#else
        if ((live ? int(std::fread(to,1,n,live)) : gzread(file,to,n)) != n)
#endif
            assetError("Incomplete district mesh");
    };
    float header[2];
    bytes(header, 8);
    if (!(header[0] > 0 && header[0] <= mapSize::batches && header[1] > 0 && header[1] < 20000000))
        assetError("Invalid district mesh");
    batches.resize(int(header[0]));
    bytes(batches.data(), int(batches.size() * sizeof(Batch)));
    // Keep uploads triangle-aligned. The largest district used to require
    // a contiguous 235 MiB allocation alongside the previous area's cover.
    const size_t count=size_t(header[1]);
    if(count%3 || header[1]!=float(count))assetError("Invalid district triangles");
    for(const auto &b:batches) {
        if(!(b.start>=0 && b.count>=0 && b.start+b.count<=count &&
             b.start==float(int(b.start)) && b.count==float(int(b.count)) &&
             int(b.start)%3==0 && int(b.count)%3==0))
            assetError("Invalid district draw range");
    }
    ranges.reset(batches.size());
    streetIndex.reset(area);
    sight.reset(batches.size());
    props={};
    propCutouts=false;
    pages=DistrictPages{};
    bool shared=false,paged=false;
    glBindBuffer(GL_ARRAY_BUFFER,mesh);
    {
        constexpr size_t block=65536*3;
        vector<uint8_t> vertices;
        for(size_t first=0;first<count;first+=block) {
            vertices.resize(std::min(count-first,block)*16);
            bytes(vertices.data(),int(vertices.size()));
            if(!first) {
                if constexpr(mapSize::full)if(!live) {
                    shared=DistrictInstances::marked(vertices.data());
                    paged=DistrictPages::marked(vertices.data());
                }
                pages.init(int(count),paged?geometrySlots:0);
                if(pages.active()){
                    pages.path=meshPath;
                    planPages(start,area,true);
                }
                glBufferData(GL_ARRAY_BUFFER,pages.capacity()*16,nullptr,pages.active()?GL_DYNAMIC_DRAW:GL_STATIC_DRAW);
            }
            if constexpr(mapSize::full)for(const auto &b:batches) {
                const size_t from=std::max(first,size_t(b.start));
                const size_t to=std::min(first+vertices.size()/16,size_t(b.start+b.count));
                if(from>=to || b.level==4)continue;
                ranges.append(&b-batches.data(),int(from),int(to-from),vertices.data()+(from-first)*16,
                              {b.x,b.originY(),b.z},1.f/mapSize::localUnits,rangeTriangles);
                if(b.level==0) {
                    auto *base=vertices.data()+(from-first)*16;
                    sight.scan(&b-batches.data(),base,int(to-from),{b.x,0,b.z});
                    streetIndex.scan(base,int(to-from),{b.x,0,b.z});
                }
            }
            if(!pages.active())glBufferSubData(GL_ARRAY_BUFFER,first*16,vertices.size(),vertices.data());
            else {
                static_assert(block%DistrictPages::vertices==0);
                for(size_t j=0;j<vertices.size();j+=DistrictPages::bytes) {
                    const int id=int((first*16+j)/DistrictPages::bytes);
                    if(!pages.table[id].wanted)continue;
                    const size_t size=std::min(size_t(DistrictPages::bytes),vertices.size()-j);
                    glBufferSubData(GL_ARRAY_BUFFER,pages.place(id)*DistrictPages::bytes,size,vertices.data()+j);
                }
            }
            readLids(area,vertices,first,count);
            collectCover(vertices,first,count);
        }
    }
    vector<uint8_t> shadow(mapSize::surface * mapSize::surface * 4);
    bytes(shadow.data(), int(shadow.size()));
    if(shared)uploadProps(props.read(bytes,[&](const auto &points,const auto &v,const auto &){
        propCutouts|=DistrictRanges::cutout(v.material) || v.material==148;
        collectProp(points,v.material);
    }));
    sight.buildRooms(props);
    if(paged)pages.read(bytes,int(count));
    indexCover(area);
    if(file && gzclose(file)!=Z_OK)assetError("Corrupt district mesh");
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D,textures[1]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,mapSize::surface,mapSize::surface,0,GL_RGBA,GL_UNSIGNED_BYTE,shadow.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glActiveTexture(GL_TEXTURE0+8);
    glBindTexture(GL_TEXTURE_2D,basinMap);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RG8,rainfall::side,rainfall::side,0,GL_RG,
                 GL_UNSIGNED_BYTE,rainfall::weatherMap(area).data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glActiveTexture(GL_TEXTURE0);
    loaded = area;
}
void Renderer::Portrait::init(const string &paint) {
    // The fitting pose already carries local paint coordinates. No world,
    // light-list, weather or alpha-cutout evaluation on the thumbnail.
    shader=shaders(R"(
        layout(location=0)in vec3 pos;
        layout(location=1)in vec3 rgb;
        layout(location=2)in vec3 normal;
        layout(location=3)in float mat;
        layout(location=4)in vec3 rest;
        uniform vec2 lens;
        out vec3 N,inkRGB,Fibre;
        flat out int M;
        void main(){
            N=normal;inkRGB=rgb;Fibre=rest;M=int(mat+.1);
            gl_Position=vec4(pos.x*lens.x,(pos.y-1.04)*lens.y-.072,-pos.z*.49,1.);
        })",paint+R"(
        in vec3 N,inkRGB;
        flat in int M;
        out vec4 color;
        void main(){
            vec3 n=N*inversesqrt(max(.00001,dot(N,N)));
            color=lightbox(inkRGB,n,Fibre,M,false,M==1);
        })");
    glUseProgram(shader);
    glUniform1i(glGetUniformLocation(shader,"bristles"),2);
    lens=glGetUniformLocation(shader,"lens");
    glGenFramebuffers(1,&target);
    glBindFramebuffer(GL_FRAMEBUFFER,target);
    glGenTextures(1,&colour);
    glBindTexture(GL_TEXTURE_2D,colour);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,side,side,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,colour,0);
    // No post-process samples portrait depth.
    glGenRenderbuffers(1,&depth);
    glBindRenderbuffer(GL_RENDERBUFFER,depth);
    glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,side,side);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
        assetError("Incomplete portrait target");
    glBindRenderbuffer(GL_RENDERBUFFER,0);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
}
void Renderer::resize(int w, int h) {
    if (width == w && height == h)
        return;
    width = w;
    height = h;
    glBindTexture(GL_TEXTURE_2D, frame);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 5);
    // The film pass can read the existing depth surface directly. Keep
    // the 24-bit format and one allocation per size on both clients.
    glBindTexture(GL_TEXTURE_2D, depth);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,w,h,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, frame, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        assetError("Incomplete render target");
}
void Renderer::draw(int first, int count, GLenum type) {
    glDrawArrays(type, first, count);
    draws++;
    if (type == GL_TRIANGLES)
        tris += count / 3;
}
void Renderer::flush(GLenum type) {
    if (data.empty())
        return;
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(Vertex), data.data(), GL_STREAM_DRAW);
    draw(0, int(data.size()), type);
    data.clear();
}
void Renderer::box(float x, float y, float z, float w, float h, float d, Color col, float mat) {
    float a = x - w / 2, b = x + w / 2, c = z - d / 2, e = z + d / 2, t = y + h;
    auto face = [&](V3 p, V3 q, V3 r, V3 s, V3 n, float brightness) {
        for (auto v : {p, q, r, r, s, p})
            data.push_back({v, col * brightness, n, mat});
    };
    face({a, y, c}, {b, y, c}, {b, t, c}, {a, t, c}, {0, 0, -1}, .69f);
    face({a, y, e}, {b, y, e}, {b, t, e}, {a, t, e}, {0, 0, 1}, .86f);
    face({a, y, c}, {a, y, e}, {a, t, e}, {a, t, c}, {-1, 0, 0}, .56f);
    face({b, y, c}, {b, y, e}, {b, t, e}, {b, t, c}, {1, 0, 0}, .74f);
    face({a, t, c}, {b, t, c}, {b, t, e}, {a, t, e}, {0, 1, 0}, 1.15f);
    face({a, y, c}, {b, y, c}, {b, y, e}, {a, y, e}, {0, -1, 0}, .45f);
}
void Renderer::beam(V3 a, V3 b, float r, Color c, float mat) {
    for (V3 off : {V3{r, 0, 0}, V3{0, r, r}}) {
        V3 m = off * -1;
        for (auto p : {a + m, a + off, b + off, b + off, b + m, a + m})
            data.push_back({p, c, {0, 1, 0}, mat});
    }
}
void Renderer::organ(V3 c, V3 scale, Color color, float mat, int density) {
    auto point = [&](V3 n) {
        V3 p{scale.x * n.x, scale.y * n.y, scale.z * n.z};
        return Vertex{c + p, color * (.78f + .2f * n.y - .1f * n.x), n, mat};
    };
    // Share the rim samples of adjacent strips. Each pole is a single
    // point, so the end bands need one triangle per strip.
    const auto low=point({0,-1,0}),high=point({0,1,0});
    auto ring=[&](float x,float z) {
        constexpr float k=.70710678f;
        return array<Vertex,3>{point({x*k,-k,z*k}),point({x,0,z}),point({x*k,k,z*k})};
    };
    const auto seam=ring(1,0);
    auto a=seam;
    for (int i=1; i<=density; ++i) {
        float theta=2*pi*i/density;
        auto b=i==density?seam:ring(std::cos(theta),std::sin(theta));
        data.insert(data.end(),{b[0],a[0],low,
                                a[0],b[0],b[1],b[1],a[1],a[0],
                                a[1],b[1],b[2],b[2],a[2],a[1],
                                a[2],b[2],high});
        a=b;
    }
}
void Renderer::tendon(V3 a, V3 b, V3 c, float width, Color color, int steps) {
    auto point = [&](float t) {  return a  *  ((1  -  t)  *  (1  -  t))  +  b  *  (2  *  t  *  (1  -  t))  +  c  *  (t  *  t); };
    for (int i = 0; i < steps; i++) {
        float t = float(i) / steps;
        beam(point(t), point(float(i + 1) / steps), width * (1 - .92f * t),
             color * (.8f + .15f * std::sin(i * 3.f)));
    }
}
void Renderer::render(const Game &g, int id, View v, int w, int h) {
    outline=clamp(v.ink,0,2);
    displayWidth=w;
    displayHeight=h;
    const float aspect=displayAspect();
    lootFocus={};
    if (loaded != g.bits.district) loadDistrict(g.bits.district,v.menu?menuCamera:g.a[id].view());
    gatherBrush(g);
    const auto &doors = world(g.bits).barriers();
    const auto &exits = world(g.bits).exits;
    const auto &lamps = world(g.bits).lamps;
#ifdef DC_OFFLINE_STILLS
    // The field recorder can expose a full print-sized negative while
    // retaining Ultra's ground pass. Player display limits stay in View.
    const int rw = std::max(w, v.sceneWidth(w));
#else
    const int rw = v.sceneWidth(w,h,textureLimit);
#endif
    resize(rw, std::max(1, rw * h / w));
    // Preserve the Kiln's mesh transition distance when only pixel sampling changes.
    const int modelHeight = v.supersampling ? height : std::max(height,
        View::profileFor(v.quality).sceneWidth(w, h, textureLimit, true) * h / w);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, width, height);
    glUseProgram(program);
    if (detailTier != v.detailTier()) setDetail(View::profileFor(v.quality));
    glBindVertexArray(vao);
    for (int i = 1; i >= 0; i--) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, textures[i]);
    }
    const bool consumed=v.finalBite(g,id);
    if(!consumed)v.clearMouth();
    if(consumed)v.menu=false;
    if(consumed && v.gripAtDeath+v.descent>=24) {
        // No world draw while the eye is inside the throat. The final
        // tenth of a second is black, even with the film pass disabled.
        draws=tris=0;
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
        glClearColor(0,0,0,1);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        if(v.descent<101) {
            bind(stream);
            glUniform1i(u.mode,2);
            glUniform2f(u.lens,View::deviceFocal/aspect,View::deviceFocal);
            glUniform1f(u.time,v.time);
            tide::swallowed(*this,v.gripAtDeath+v.descent,v.descent);
            flush();
        }
        glDisable(GL_DEPTH_TEST);
        glViewport(0,0,w,h);
        finish(width,height,v.time,v.quality,0,false,{},0,{},v.film);
        return;
    }
    const auto &p = g.p[id];
    const int sceneDistrict=g.bits.district;
    const bool industrial=!v.menu && !p.vision &&
        (sceneDistrict==mapSize::highcross || sceneDistrict==mapSize::blackpine);
    const auto &player = g.a[id];
    Vec q = v.menu ? menuCamera : player.view();
    const bool tideHeld=consumed || v.liveBite(g,id);
    const bool choirHeld=!v.menu && g.choir.holds(id);
    const bool down=!v.menu && player.fall.active();
    const bool held=tideHeld || choirHeld || down;
    const auto strike=v.lightning && !v.menu && !held ?
        storm::latest(g.bits,g.time) : storm::StormStrike{};
    float pulse=storm::flash(strike,g.time);
    v.flash=v.lightning?std::max(v.flash,pulse):0;
    if (!v.menu && !held) {
        Vec aim=shooterAngles(g.p[id],g.time,player.pose);
        v.yaw+=aim.x;
        v.pitch+=aim.z;
    }
    const int heldAge=consumed?int(v.gripAtDeath+v.descent):g.haunt.heldTicks(g.time);
    if (choirHeld) {
        const auto &c=g.choir;
        ChoirPose pose(c,g.time,g.bits);
        const float age=pose.age;
        const float f=c.stage==Choir::Hold ? Haunting::curve(age/11) : 1-Haunting::curve((age-2)/30);
        Vec towards=c.pos-q+c.forward()*pose.lead(0)+c.side()*pose.sway;
        const float high=pose.height(0)+pose.floor-player.eye(g.bits)-.118f;
        const float shudder=(.006f+.014f*pose.sing)*f;
        v.yaw+=std::remainder(std::atan2(towards.x,-towards.z)-v.yaw,2*pi)*f+shudder*std::sin(.643f*age);
        v.pitch+=f*(std::atan2(high,std::max(.27f,towards.len()))-v.pitch)+shudder*std::sin(.491f*age);
        v.ads=v.flash=v.flare=0;
    }
    if (tideHeld) {
        float f=Haunting::curve(heldAge/14.f)*(1-Haunting::curve((heldAge-Haunting::spit-13)/23.f));
        const auto towards=g.haunt.direction();
        v.yaw+=std::remainder(std::atan2(-towards.x,towards.z)-v.yaw,2*pi)*f;
        v.pitch+=(.073f-v.pitch)*f;
        v.ads=v.flash=v.flare=0;
    }
    // Stay with the head, but never inherit a full-body roll. A shoulder
    // hitting concrete produces one short kick and a low view of the floor.
    float cant=0;
    if(down) {
        const auto &fall=player.fall;
        const float age=fall.age(),rest=age-Tumble::flight;
        const float push=Haunting::curve((rest-Tumble::ground)/Tumble::brace);
        const float up=Haunting::curve((rest-Tumble::ground-Tumble::brace)/Tumble::rise);
        const float low=Haunting::curve((age-18)/19.f)*(1-up);
        const float take=Haunting::curve(age/12.f)*(1-up);
        const auto across=fall.point(rig::ShoulderL)-fall.point(rig::ShoulderR);
        const auto forward=fall.point(rig::Front)-fall.point(rig::SpinePad);
        const float knock=fall.wall?std::exp(-.192f*(age-fall.wall))*std::sin((age-fall.wall)*.623f):0;
        const float ground=rest>0?std::exp(-.23f*rest)*std::sin(rest*.68f):0;
        const float tilt=clamp(3.6f*forward.y,-.84f,.84f);
        const float brace=Haunting::curve((rest-Tumble::ground+3)/18.f);
        const V3 l=fall.point(rig::HandL),r=fall.point(rig::HandR);
        V3 reach=(l.y<r.y?l:r)-fall.point(rig::Skull);
        const Vec bearing=front(player.yaw);
        const float lateral=bearing.x*reach.z-bearing.z*reach.x;
        float pitch=(1-brace)*(.531f*tilt-.139f*low)-brace*(.804f+.412f*push);
        v.yaw+=std::remainder(player.yaw-v.yaw,2*pi)*take+clamp(lateral,-.6f,.6f)*brace*(1-up)*.37f;
        v.pitch=clamp(v.pitch+(pitch-v.pitch)*take+.09f*knock-.077f*ground,-1.36f,1.36f);
        const float shoulder=clamp(across.y*3.f,-1.f,1.f);
        cant=clamp((.291f*shoulder+.109f*knock+.058f*ground)*take,-.341f,.341f);
        v.hurt=std::max(v.hurt,.34f*std::abs(knock)+.21f*std::abs(ground));
        v.ads=v.flash=v.flare=0;
    }
    if (v.menu) {
        v.yaw = menuYaw;
        v.pitch = .13f;
        v.ads = v.flash = v.flare = 0;
    }
    float lurch=0;
    if(!v.menu && !held && player.limp && player.speed>.04f && !player.jump && player.pose!=2) {
        const float phase=player.stride*(2*pi/64.f);
        float left=HumanPose::load(player.limp),right=HumanPose::load(player.limp>>2);
        lurch=.017f*(left+right)*std::sin(phase*2)+.031f*(left-right)*std::cos(phase);
    }
    // The landing shakes every nearby observer, including spectators,
    // without changing their authoritative aim. Stone dulls the vibration.
    if(!v.menu && !held)for(int j=firstVisitor;j<firstScav;j++) {
        int age=porterAftershock(g.a[j]);
        if(age<0 || age>34)continue;
        Vec p=porterImpact(g.a[j],g.bits);
        float amp=porterShake(age,dist(p,q));
        if(amp<=0)continue;
        if(!visitorPath(p,q,g.bits))amp*=.32f;
        float beat=age+.24f;
        lurch+=amp*(-.103f*std::cos(1.13f*beat)+.033f*std::sin(2.36f*beat));
        v.pitch+=amp*(.053f*std::cos(.912f*beat)-.014f*std::sin(1.86f*beat));
        v.yaw+=amp*.018f*std::sin(1.27f*beat);
        cant+=amp*.026f*std::sin(.818f*beat);
    }
    if (!v.menu && !held && !down) {
        cant += v.gait.roll(v.ads);
        v.pitch = clamp(v.pitch + v.gait.pitch(v.ads), -1.48f, 1.48f);
    }
    float eye = v.menu ? 1.62f + elevation(q,g.bits) : player.eye(g.bits) + lurch + (held?0.f:v.gait.eye(v.ads));
    if(player.heave && !v.menu && !v.cleanPlate && !held) {
        v.heave=HeavePose(player.heave,!player.outfit.off(wear::Mask));
        v.ads=v.flash=0;
        v.pitch=v.heave.cameraPitch(v.pitch);
        eye-=v.heave.headDrop(player.pose==2);
        cant+=.042f*v.heave.brace-.069f*v.heave.squeeze;
    }
    const float sy = std::sin(v.yaw), cy = std::cos(v.yaw), sp = std::sin(v.pitch), cp = std::cos(v.pitch);
    if(!v.menu)lootFocus.begin(g,{q.x,eye,q.z},{sy*cp,sp,-cy*cp});
    int here = shelterRoom(q, g.bits);
    float t = v.time;
    if (player.swing.frame || player.vault.active() || p.holstered || g.switchboard.carried(id,g.time))v.ads=0;
    const float zoom=v.magnification(p);
    float focal = 1.47f * (1 + (zoom - 1) * v.ads);
    const float lensX=focal/aspect;
    const DistrictRanges::Frustum frustum({q.x,eye,q.z},sy,cy,sp,cp,cant,lensX,focal);
    trace::next(trace::Visibility);
    // Echoes and plot cutouts require the complete shader for this view.
    // The pine stands can switch individually on otherwise opaque streets.
    bool cutouts=propCutouts || p.diet.has(Benefit::Echo);
    // Cull cells on the CPU, then submit nearer opaque geometry first for early Z.
    array<std::pair<float, const Batch *>, mapSize::batches> visible{};
    array<int,mapSize::batches> treeline;
    int count = 0, distant = 0;
    for (const auto &b : batches) {
        if (mapSize::full && b.level==4) continue; // articulated boot surfaces
        float dx = b.x - q.x, dz = b.z - q.z, d = std::hypot(dx, dz), f = sy * dx - cy * dz;
        const float slope = aspect/focal;
        if (d > b.r + (b.skyline()?300.f:fog::draw)) {
            if constexpr(mapSize::full) {
                const int index=int(&b-batches.data());
                if(b.level==0 && d<=b.r+fog::treeEnd+1 && !ranges.trees[index].empty())
                    treeline[distant++]=index;
            }
            continue;
        }
        // The packed district has 3D bounds below. A horizontal cone can
        // cut through tall crowns when the camera is tilted or leaning.
        if (!mapSize::full && !b.skyline() && std::abs(sp) < .65f &&
             (f < -b.r - 6 || std::abs(cy * dx + sy * dz) > std::max(0.f, f) * slope +
                                                                b.r * std::sqrt(1 + slope * slope) +
                                                                std::abs(sp) * 25))
            continue;
        if ((b.level == 1 || b.level == 2) && (d > (mapSize::full?fog::horizon+b.r:79.f) || b.level != (d < 39 ? 1 : 2)))
            continue;
        if (b.count)
            visible[count++] = {b.r > 100 ? 1000.f : d, &b};
    }
    std::sort(visible.begin(), visible.begin() + count);
    size_t nearRuns=0;
    if constexpr(mapSize::full) {
        sight.begin(frustum);
        if(sight.hierarchical || sight.portals)for(int i=0;i<count;i++) {
            auto b=visible[i].second;
            if(b->level==0)sight.visit(b-batches.data(),visible[i].first-b->r);
        }
        sight.end();
        // Resolve the camera once. Both passes keep the same spatial
        // ordering and the shadow tiles retain their own light frusta.
        runs.clear();
        const auto inside=[&](const auto &box){return frustum(box) && !sight.hidden(box);};
        for(int i=0;i<count;i++) {
            auto b=visible[i].second;
            const int index=int(b-batches.data());
            cutouts|=ranges.submit(index,inside,[&](int start,int n){runs.push_back({index,start,n});});
            if(visible[i].first<=40)nearRuns=runs.size();
        }
    }
    trace::next(trace::Setup);
    bindScene(cutouts);
    const auto weather=storm::cell(g.bits,g.time);
    const auto air=storm::sample(weather,g.time,q);
    Vec bearing=strike.origin-q;
    bearing=bearing*(1.f/std::max(1.f,bearing.len()));
    array<float,4> scar{},rupture{},rift{};
    if (!v.menu && g.bags.active()) {
        const auto &site=world(g.bits).sites[g.bags.site];
        const auto &cut=breachSurface(g.bags.center(site),g.bits,g.bags.site);
        const Vec c=cut.centre;
        const float size=std::min(.323f,cut.nearest*.86f)*std::min(1.f,g.bags.seal(g.time)*1.26f);
        scar={c.x,cut.height(c),c.z,size};
        float spread=Haunting::curve((g.time-g.bags.began-8)/11.f)*(1-g.bags.seal(g.time));
        rupture={c.x,scar[1],c.z,1.22f*spread+size};
    }
    const int tideAge=g.time-g.haunt.breachAt;
    const float riftAge=g.haunt.riftTime(tideAge);
    const float opening=Haunting::curve((riftAge-.13f)/2.38f)*(1-Haunting::curve((riftAge-3.71f)/1.58f));
    if(!v.menu && g.haunt.present(tideAge) && opening>.01f && dist(q,g.haunt.breach)<42) {
        const auto &cut=breachSurface(g.haunt.breach,g.bits);
        rift={cut.centre.x,cut.height(cut.centre),cut.centre.z,std::min(2.7f,cut.nearest+.4f)*opening};
    }
    const float interior=here<0 && underCanopy(q,g.bits) ? 1.f : float(here+1);
    // Preserve silhouettes at the flash peak, including in night vision.
    const float exposure=g.night && !p.vision?.72f:.31f;
    sceneUniforms([&](const SceneInputs &s){
        glUniform1i(s.industrialLight,industrial);
        glUniform4f(s.windFront,air.wind.x,air.wind.z,air.leading,air.width);
        glUniform4f(s.squall,air.fromCover,air.toCover,air.glass,air.aurora);
        glUniform4f(s.strikeGlow,bearing.x,bearing.z,pulse,air.gust);
        glUniform2f(s.rainfallState,rainfall::threshold(air.level),v.quality>0 ? air.rain : 0.f);
        glUniform4fv(s.floorScar,1,scar.data());
        glUniform4fv(s.ruptureRoots,1,rupture.data());
        glUniform4fv(s.riftRoots,1,rift.data());
        glUniform1f(s.time,t);
        glUniform1f(s.fogClock,g.time*tick);
        glUniform1f(s.interior,interior);
        glUniform1f(s.flash,v.flash*exposure*(here>=0 ? .24f : 1));
        glUniform4f(s.aperture,0,0,0,0);
#ifdef DC_FULL_DISTRICTS
        const auto front=fog::forecast(weather,g.time);
        glUniform2f(s.fogProfile,front.ground,front.dense);
        const auto &banks=trial::layout(g.bits.district).receivers;
        if(!banks.empty()){
            const auto &rack=banks.front();
            glUniform4f(s.showroom,rack.pos.x,rack.pos.z,rack.facing.x,rack.facing.z);
        }else glUniform4f(s.showroom,0,0,0,0);
#endif
    });
    // A single slanted light volume for the visible hall, clipped against
    // actual scene depth. Its footprint also lights the wet floor. Window
    // rows share one interval test. The low profile skips the volume.
    if (!mapSize::full && here >= 0 && here < int(world(g.bits).rooms.size()) && v.quality) {
        const auto &hall = world(g.bits).rooms[here];
        auto shaft = [&](float x,float y,float z,float w,float d,float dx,float dz,Color hue,float pitch=0) {
            glUniform4f(u.aperture, hall.x+x, y, hall.z+z, w);
            glUniform4f(u.fall, dx, dz, d, pitch);
            glUniform3f(u.shaftHue, hue.x, hue.y, hue.z);
        };
        const Color glass{.43f,.84f,.614f}, pinkGlass{.95f,.18f,.426f};
        if (g.bits.district == 1) {
            if (here == 0) shaft(-.55f,3.3f,-7.26f,1.41f,.635f,0,1.85f,pinkGlass);
            if (here == 1) shaft(0,9.4f,-3.2f,3.82f,1.605f,-.197f,.61f,glass,1.548f);
            if (here == 2) shaft(0,5.4f,-.16f,1.04f,.89f,.36f,.31f,glass);
            if (here == 4) shaft(1.1f,2.95f,6.52f,1.1f,.594f,-.45f,-1.35f,glass);
            if (here == 5) shaft(-3.1f,4.23f,7.47f,4.07f,.7f,.47f,-1.63f,glass,2.02f);
            if (here == 6) shaft(3.18f,3.36f,6.5f,1.563f,.699f,-.63f,-1.21f,glass);
        } else if (g.bits.district == 0) {
            if (here == 0) shaft(.19f,2.83f,6.5f,1.38f,.68f,-.72f,-1.6f,glass);
            if (here == 1) shaft(0,7.6f,12.48f,12.23f,1.43f,-.34f,-1.48f,glass,5.2f);
            if (here == 2) shaft(.41f,6.41f,3,5.037f,1.91f,-.21f,-.424f,glass,1.26f);
            if (here == 4) shaft(-.7f,5.6f,-1,1.08f,1.076f,-.69f,.48f,glass);
            if (here == 5) shaft(4.19f,3.25f,6.48f,3.11f,1.026f,-1.21f,-1.563f,glass);
        }
    }
    constexpr float throwDistance=mapSize::full?53.f:36.f;
    array<float, 4> near{throwDistance,throwDistance,throwDistance,throwDistance};
    auto order=near;
    array<const Light *, 4> selected{};
    auto visibleLight=[&](Vec pos,float height) {
        // Probe from the eye to the lamp, ending just before its shade.
        // Handles internal partitions and the current door aperture too.
        Vec delta=pos-q;
        float t=1-std::min(.48f,.27f/std::max(.01f,delta.len()));
        return Ray{q,q+delta*t,eye,eye+(height-eye)*t}.loss(g.bits)<.48f;
    };
#ifdef DC_FULL_DISTRICTS
    array<float,4*16> mirrors{};
    array<float,16> planting{};
    int reflecting=0,bed=0;
    if(v.quality && !v.menu){
        for(const auto &s:trial::layout(g.bits.district).sources) {
            // Ground lenses are tightly masked in the shader and can be
            // seen through the Exchange glazing, even from inside.
            if(s.kind==16 && bed<16 && dist(s.pos,q)<45.f && !g.outage(s.pos)){
                planting[bed++]=s.pos.x;
                planting[bed++]=s.height;
                planting[bed++]=s.pos.z;
                planting[bed++]=1.f;
            }
            if(s.kind!=15 || reflecting==int(mirrors.size()) || dist(s.pos,q)>30.f || g.outage(s.pos))continue;
            if(sy*(s.pos.x-q.x)-cy*(s.pos.z-q.z)<-1.1f || !visibleLight(s.pos,s.height))continue;
            mirrors[reflecting++]=s.pos.x;
            mirrors[reflecting++]=s.height;
            mirrors[reflecting++]=s.pos.z;
            mirrors[reflecting++]=float(s.seed);
        }
    }
#endif
    for (auto &l : lamps) {
        if(std::abs(l.x-q.x)>order[3] || std::abs(l.z-q.z)>order[3])continue;
        float d = dist(q, l);
        // Reserve the same four shader slots. Past the immediate pool,
        // favour the street the player sees over lamps behind the camera.
        const float along=sy*(l.x-q.x)-cy*(l.z-q.z);
        float priority=d;
        if(mapSize::full) {
            float dy=l.y-eye;
            priority=std::sqrt(d*d+dy*dy);
            // Favour at least one visible light down the room.
            priority+=std::min(4.f,std::max(0.f,d-along)*.62f);
        }
        if(mapSize::full&&d>5.f)
            priority+=std::min(1.f,(d-5.f)*.18f)*std::min(27.f,(d-along)*.92f);
        if (priority >= order[3] || (mapSize::full ? !visibleLight(l,l.y) :
                                      here != shelterRoom(l, g.bits) && !clear(l, q, g.bits)))
            continue;
        int n = 3;
        while (n > 0 && priority < order[n - 1]) {
            order[n] = order[n - 1];
            near[n] = near[n - 1];
            selected[n] = selected[n - 1];
            --n;
        }
        order[n] = priority;
        near[n] = d;
        selected[n] = &l;
    }
    const utility::Supply supply(g,v,q);
    float ls[16]{};
    for (int i = 0; i < 4; i++)
        if (auto l = selected[i]) {
            ls[i * 4] = l->x;
            ls[i * 4 + 1] = l->y;
            ls[i * 4 + 2] = l->z;
            // Each colour occupies a disjoint interval. Keep the fade in
            // the same slot so four lamps still fit in four vec4 uniforms.
            float fade = std::min(1.f, (throwDistance - near[i]) / (mapSize::full?13.f:8.f));
            fade*=supply.gain(*l);
            ls[i * 4 + 3] = l->tint == 0 ? -fade : 2.f * (l->tint - 1) + fade;
        }
#ifdef DC_FULL_DISTRICTS
    // This fitting has its own service relay. It does not belong to the
    // static fluorescent starter table. Use the last local-light slot.
    const LiftSignal lift(g);
    const float range=dist(q,lift.bulb);
    if(!v.menu && lift.lit && range<27 && range<near[3] && visibleLight(lift.bulb,lift.bulb.y)) {
        const float gain=(lift.service?.9f:.56f)*clamp((27-range)*.1f,0.f,1.f);
        ls[12]=lift.bulb.x;ls[13]=lift.bulb.y;ls[14]=lift.bulb.z;
        ls[15]=2.f*(lift.bulb.tint-1)+gain;
        near[3]=range;
    }
#endif
    mist::Lights weatherLights{*this,g,v,{q.x,eye,q.z},strike};
    if(!v.menu)weatherLights.collect(ls,near[3]);
    if(!v.menu && g.particle.active(g.time)){
        const auto site=g.particle.site;
        const float y=elevation(site,g.bits)+1.3f;
        const int age=g.particle.age(g.time)-ParticleFall::impact;
        float gain=storm::ease(-12,1,age)*(1-storm::ease(3,24,age));
        gain+=.79f*particle_fx::opening(age);
        gain*=1-storm::ease(18,29,dist(q,site));
        if(gain>.01f && visibleLight(site,y)){
            ls[12]=site.x;ls[13]=y;ls[14]=site.z;
            ls[15]=6.f+gain*(v.lightning?1.12f:.64f);
        }
    }
    const ReturnArrays returns(g,id,q);
    if(!v.menu)for(const auto &field:returns.fields){
        if(!field.luminous() || field.range>=22 || !visibleLight(field.centre,field.floor+1.24f))continue;
        const float gain=(.47f+.89f*std::abs(field.phase()))*clamp((22-field.range)*.13f,0.f,1.f);
        ls[12]=field.centre.x;ls[13]=field.floor+1.24f;ls[14]=field.centre.z;
        ls[15]=field.pulse.open()?2.f+gain:gain;
        break;
    }
    const auto &cantor=g.choir;
    if (!v.menu && cantor.present() && dist(q,cantor.pos)<24 &&
        (shelterRoom(cantor.pos,g.bits)==here || clear(q,cantor.pos,g.bits))) {
        const ChoirPose pose(cantor,g.time,g.bits);
        const auto lamp=cantor.pos+cantor.forward()*(pose.lead(0)+.76f);
        const float fade=1-Haunting::curve((dist(q,cantor.pos)-14)/10);
        ls[0]=lamp.x;
        ls[1]=pose.floor+pose.height(0)-.41f-pose.drop;
        ls[2]=lamp.z;
        ls[3]=(.37f+.58f*pose.sing)*fade;
        if(pose.sleep>.12f)ls[3]=-(.32f+.12f*pose.sleep)*fade;
    } else if (!v.menu && cantor.stage==Choir::Quiet && here == 0 && g.time - g.haunt.choirAt < 600) {
        const auto &room = world(g.bits).rooms[0];
        const Vec choir=Haunting::choir(room);
        ls[0] = choir.x;
        ls[1] = 3.14f;
        ls[2] = choir.z - .94f;
        ls[3] = .72f + (v.lightning ? .20f * std::sin(g.time * .081f) : 0.f);
    }
    if (!v.menu && g.haunt.present(tideAge) && dist(q,g.haunt.breach)<28) {
        Vec centre=g.haunt.shell(tideAge);
        ls[12]=centre.x;ls[13]=elevation(centre,g.bits)+.76f+g.haunt.crossing.height();ls[14]=centre.z;
        ls[15]=(.71f+.17f*std::sin(tideAge*.087f))*(tideAge<180?-1.f:1.f);
    }
    for(int i=0;i<4;i++) if(ls[4*i+3] && g.outage({ls[4*i],ls[4*i+2]}))ls[4*i+3]=0;

    // Limit the fragment work to the nearest two visible portable sources.
    // All 12 ground markers remain visible geometry, even outside this budget.
    struct Source {
        float distance = 30;
        array<float, 4> pos{}, cone{};
        RailLight rail{};
    };
    array<Source, 2> sources;
    EncounterFx encounters{*this,g,v,q};
    encounters.prepare();
    encounters.power(ls);
    auto offer = [&](Vec pos, float y, float gain, array<float, 4> cone, RailLight rail={}) {
        float d = dist(pos, q);
        if (d >= sources[1].distance || Ray{q,pos,eye,y+elevation(pos,g.bits)}.loss(g.bits,true)) return;
        sources[1] = {d, {pos.x, y + elevation(pos,g.bits), pos.z, gain}, cone, rail};
        if (sources[1].distance < sources[0].distance) std::swap(sources[0], sources[1]);
    };
    if (!v.menu) {
        for (auto &s : g.beacons) {
            int left = s.until - g.time;
            if (left <= 0) continue;
            if (s.kind == FlareBulb) {
                offer(s.pos,s.deck+.34f,encounters.flash(left)*1.76f,{0,0,0,-1});
                continue;
            }
            if (s.kind != Flare && s.kind != Glowstick) continue;
            bool red = s.kind == Flare;
            float shimmer = v.lightning ? .06f * std::sin(g.time * .47f) : 0;
            offer(s.pos, s.deck+(red ? .52f : .27f), (red ? 1.15f + shimmer : -.73f) * std::min(1.f, left / 180.f), {});
        }
        for (int j = 0; j < actors; j++) {
            auto &other = g.a[j];
            if (j == id || other.hp <= 0 || other.faction==2 || g.outage(other.pos) || !(other.look & 8)) continue;
            if(handling[j].railTorch) {
                RailLight lamp;
                if(railLight(g,j,q,lamp)) {
                    const Vec at{lamp.lens.x,lamp.lens.z};
                    offer(at,lamp.lens.y-elevation(at,g.bits),1,
                          {lamp.axis.x,lamp.axis.y,lamp.axis.z,1},lamp);
                }
                continue;
            }
            Vec dir = front(other.yaw) * std::cos(other.pitch);
            offer(other.view(), other.eye(g.bits)-elevation(other.view(),g.bits), 1, {dir.x, std::sin(other.pitch), dir.z, 1});
        }
    }
    float positions[8], cones[8];
    for (int j = 0; j < 2; j++) {
        std::copy_n(sources[j].pos.data(), 4, positions + 4 * j);
        std::copy_n(sources[j].cone.data(), 4, cones + 4 * j);
    }
    draws = tris = 0;
    bind(mesh);
    if(pages.active())warmPages(q);
    glDisable(GL_BLEND);
    if (!v.menu && g.bits.district == 1 && here == 4 && player.hp > 0 && width >= 192 && height >= 144)
        lodgeTelevision(*this, player, g.time, t);
    else if (lodgeTick >= 0) {
        lodgeTick = -1;
        glUniform4f(u.lodgeLive, 0, 0, 0, 0);
    }
    const float heat=!v.menu && !v.cleanPlate && !held ?
        clamp(p.diet.left(Benefit::Heat)/36.f,0.f,1.f) : 0.f;
    const bool power=!v.menu && !g.outage(q);
    auto cameraInputs=[&](const SceneInputs &s){
        glUniform3f(s.eye,q.x,eye,q.z);
        glUniform4f(s.rot,sy,cy,sp,cp);
        glUniform2f(s.cant,std::cos(cant)-1,std::sin(cant));
        glUniform2f(s.res,width,height);
        glUniform2f(s.lens,lensX,focal);
        glUniform1f(s.vision,power && p.vision ? 1 : 0);
    };
    sceneUniforms([&](const SceneInputs &s){
#ifdef DC_FULL_DISTRICTS
        glUniform4fv(s.mirrorLights,16,mirrors.data());
        glUniform4fv(s.garden,4,planting.data());
        glUniform4fv(s.tubeLevels,32,supply.starters.data());
        glUniform4fv(s.cableArc,1,supply.arc.data());
#endif
        glUniform4fv(s.lights,4,ls);
        glUniform4fv(s.portable,2,positions);
        glUniform4fv(s.cones,2,cones);
        cameraInputs(s);
        glUniform1f(s.torch,power && p.torch ? (p.gear.helmetMod==Torch ? 1.25f : 1.f) : 0);
        glUniform1f(s.night,g.night && !v.menu ? 1 : 0);
        glUniform1f(s.thermal,heat);
    });
    const V3 camera{q.x,eye,q.z}, across{cy,0,sy}, above{-sy*sp,cp,cy*sp};
    const auto firing=gunfire(g,id,v,camera,focal,cant);
    if(firing.source>=0) {
        const auto &f=firing.flashes[firing.source];
        const V3 c=f.style.print().dye;
        static_assert(MuzzleCover::limit==16 && MuzzleCover::radius==8,"scene.frag light bounds");
        const MuzzleCover cover(g.bits,f.at);
        sceneUniforms([&](const SceneInputs &s){
            glUniform4f(s.muzzleLight,f.at.x,f.at.y,f.at.z,f.light);
            glUniform3f(s.muzzleAxis,f.axis.x,f.axis.y,f.axis.z);
            glUniform3f(s.muzzleDye,c.x,c.y,c.z);
            glUniform1i(s.muzzleCount,cover.count);
            if(cover.count)glUniform3fv(s.muzzleBounds,2*cover.count,cover.bounds.data());
            glUniform1f(s.flare,f.local?f.light*(1-.49f*f.aim):0);
        });
    }else sceneUniforms([](const SceneInputs &s){
        glUniform4f(s.muzzleLight,0,0,0,0);
        glUniform1f(s.flare,0);
    });
    trace::next(trace::Models);
    // Build opaque objects and actors once. Both the light and the eye
    // use these same posed vertices, including animated gates and loot.
    if (g.bits.district == 1) ferryDrips(*this,q,g.time*tick,v.quality);
    if (detailTier && !v.menu) streetDetails(*this,g,v,camera,focal);
    for (int j=0;j<int(doors.size());++j) {
        const size_t start=data.size();
        gateLeaves(*this,g.bits,j,q);
        if(!v.menu && dist(doors[j],q)<6.5f)lootFocus.test(-1,data,start);
    }
    if (!v.menu) {
        for (auto &s : g.beacons)
            if (s.until > g.time && (s.kind == Flare || s.kind == Glowstick))
                box(s.pos.x, s.floor(g.bits) + .065f, s.pos.z, .36f, .07f, .08f, s.kind == Flare ? pink : mint, 1);
        encounters.worldObjects();
    }
    drawLoot(g,q,v,focal);
    if(!v.menu)drawCases(q);
    // A small glass lens in the physical fitting. Green for a standing
    // assignment, amber when the player can call for a pickup.
    for (int j=0;j<4;++j) {
        const auto &gate=exits[j];
        if (dist(q,gate)>65) continue;
        const bool assigned=p.exits&(1<<j), extra=g.bonuses()&(1<<j);
        const bool urgent=j==serviceExit(g.bits) && g.conditions.serviceUntil>g.time &&
                          g.conditions.serviceUntil-g.time<15*60;
        const bool on=assigned || (extra && (!urgent || (g.time%48<27)));
        if (on) box(gate.lampX,gate.lampY-.124f,gate.lampZ,.275f,.224f,.275f,assigned?mint:gold,1);
    }
    for (int k=0;k<2;++k) {
        auto &cab=cabinets[g.bits.district][k];
        if (dist(q,cab.centre)>50) continue;
        const bool active=g.conditions.breakers&(1<<k);
        const int beat=g.time%164;
        if (!active && beat>=21 && (k==g.conditions.first || beat<40 || beat>=61)) continue;
        Vec lens=cab.lens();
        box(lens.x,elevation(cab.centre,g.bits)+1.374f,lens.z,std::abs(cab.facing.x)>.5f?.016f:.414f,
            .092f,std::abs(cab.facing.x)>.5f?.414f:.016f,active?mint:gold,1);
    }
    exchangeDetails(*this,g,q,id);
    if(!v.menu)returns.fittings(*this,g,id);
    const auto watch=g.conditions.watch;
    const Vec check=passages(g.bits)[watch];
    if (dist(q,check)<53) {
#ifndef DC_FULL_DISTRICTS
        float width=(g.bits.district ? silt::crossingWidths : crossingWidths)[watch];
        const bool road=g.bits.district ? watch==3 : watch>=2 && watch<=4;
#endif
        const bool alarm=g.conditions.sounded && g.time-g.conditions.sounded<210;
        for (int side:{-1,1}) {
#ifdef DC_FULL_DISTRICTS
            Vec post=trial::layout(g.bits.district).crossingPosts[watch*2+(side>0)];
            float y=elevation(post,g.bits)+2.77f;
#else
            Vec post={check.x+side*width*.5f,check.z};
            float y=road ? elevation(check,g.bits)+3.83f : elevation(post,g.bits)+2.66f;
#endif
            box(post.x,y+.026f,post.z,.29f,.14f,.29f,ink);
            box(post.x,y+.155f,post.z,.203f,.19f,.21f,alarm ? pink:gold,alarm ? (g.time%36<22) : 1);
        }
    }
    const int objects=int(data.size());
    if (!v.menu) {
        const float slope = aspect/focal;
        for (int j = 0; j < actors; ++j) {
            const auto &a = g.a[j];
            if(a.hp<=0)continue;
            if(a.fall.active()) {
                thrownActor(a,g.bits,q,j==id);
                continue;
            }
            if(j==id) {
                if(a.vault.sideVault() && !v.cleanPlate) {
                    const size_t start=data.size();
                    human(a,g.time*tick,q,0,{},1,-1,nullptr,&rigs[j],true);
                    const float base=a.floor(g.bits);
                    for(size_t k=start;k<data.size();++k)data[k].p.y+=base;
                }
                continue;
            }
            Vec d = a.pos - q;
            // Distant actors use their low-detail silhouette, including
            // across the full length of an open causeway.
            float f = sy * d.x - cy * d.z;
            float radius = a.faction == 2 ? (a.visitor()==Visitor::Moth?3.67f:2.9f) : 1.8f;
            if (mapSize::full && d.len()>fog::draw+radius)continue;
            if (std::abs(sp)<.7f && (f < -radius - 2.f ||
                std::abs(cy*d.x + sy*d.z) > std::max(0.f,f)*slope +
                radius*std::sqrt(1+slope*slope) + std::abs(sp)*4.f*slope)) continue;
            const float base=a.floor(g.bits);
            const size_t start=data.size();
            // Keep the remote gun and fingers detailed when viewed through
            // a scope. Visibility tests still use the real camera distance.
            const Vec observer=a.faction?q:a.pos-d*View::characterScale(focal);
            if(a.faction==scavFaction && (a.look & scavSearch) && d.x*d.x+d.z*d.z<144) {
                // Keep the short discovery loop at the bottom of the reach.
                // Dropping this cosmetic cue never changes a loot transfer.
                float phase=HumanPose::searchTime(g.time,j);
                if(searchActor(a,phase,base+a.jump)) {
                    if(d.len()<6.f)lootFocus.test(-1,data,start);
                    continue;
                }
            }
            if (a.named()) {
                visitor(a,g.time*tick,q,nullptr,g.bits,nullptr,v.visitorDetail(a.visitor(),modelHeight,focal));
            } else if (g.choir.holds(j)) {
                const int age=g.choir.age(g.time);
                float tilt=.28f*Haunting::curve(age/18.f);
                human(a,g.time*tick,q,tilt,{},1,-1,nullptr,&rigs[j]);
            } else if (g.haunt.holds(j)) {
                float tilt=Haunting::curve(heldAge/float(Haunting::draw));
                human(a,g.time*tick,q,tilt,{},1,-1,nullptr,&rigs[j]);
            } else if(const auto *phone=g.switchboard.carried(j,g.time)) {
                human(a,g.time*tick,q,0,{},1,Haunting::curve(phone->raised(g.time)),nullptr,&rigs[j]);
            } else if(a.faction!=2 && flinches[j].elapsed<.31f) {
                const auto &f=flinches[j];
                const float response=std::sin(f.elapsed*27.6f)*std::exp(-f.elapsed*10.f)*1.66f;
                human(a,g.time*tick,observer,0,f.kick*response,1,-1,&handling[j],&rigs[j],false,false,nullptr,&g.bits);
            } else if(handling[j].frame!=None && a.faction!=2) {
                human(a,g.time*tick,observer,0,{},1,-1,&handling[j],&rigs[j],false,false,nullptr,&g.bits);
            } else actor(a,g.time*tick,observer,&g.bits,&rigs[j]);
            if(a.faction==2) {
                if(!a.named() && !a.leap && (a.look&7))encounters.signal(a,j);
                containReach(data,start,a.pos,g.bits,nav::body(a).lifted(a.jump));
            }
            for (size_t k=start;k<data.size();++k) {
                data[k].p.y+=base;
                if(heat>0)data[k].material+=512; // Only live actors, using normal world depth.
            }
            if(d.len()<6.f && lootFocus.depth>0)lootFocus.test(-1,data,start);
        }
        emesis(g,id,v,camera,false);
        drawFallen(q);
        blockOccluded();
        horrors(g,q,consumed);
    }
    const int opaque=int(data.size());
    if(opaque) {
        glBindBuffer(GL_ARRAY_BUFFER,stream);
        glBufferData(GL_ARRAY_BUFFER,opaque*sizeof(Vertex),data.data(),GL_STREAM_DRAW);
        data.clear();
    }
    glEnable(GL_DEPTH_TEST);
    trace::next(trace::FixedShadows);
    castShadows(g,v,frustum,bearing,pulse,ls,opaque);
    glClear(GL_DEPTH_BUFFER_BIT);
    const bool split=splitPines();
    sceneUniforms([&](const SceneInputs &s){
        glUniform1i(s.mode,0);
        if constexpr(mapSize::full)glUniform1f(s.coordScale,1.f/mapSize::localUnits);
    });
    auto district=[&](bool depthOnly) {
        if constexpr(mapSize::full) {
            const SceneInputs *bound=&u;
            int last=-1;
            for(size_t i=0;i<(depthOnly?nearRuns:runs.size());i++) {
                const auto &run=runs[i];
                const auto &b=batches[run.cell];
                if(depthOnly && b.skyline())continue;
                auto part=[&](int first,int n,bool needles) {
                    const auto *next=needles ? &complete : &u;
                    if(bound!=next){
                        bound=next;
                        glUseProgram(bound->id);
                        last=-1;
                    }
                    if(last!=run.cell)glUniform3f(bound->coordOrigin,b.x,b.originY(),b.z);
                    last=run.cell;
                    drawDistrict(first,n);
                };
                if(split)ranges.splitPines(run.cell,run.first,run.count,part);
                else part(run.first,run.count,false);
            }
            if(bound!=&u)glUseProgram(program);
        } else for(int i=0;i<count;i++) {
            auto b=visible[i].second;
            draw(int(b->start),int(b->count));
        }
    };
    auto visibleProp=[&](const auto &copy,float limit) {
        const auto &b=copy.box;
        const float dx=std::max(0.f,std::abs(b.centre.x-q.x)-b.half.x);
        const float dz=std::max(0.f,std::abs(b.centre.z-q.z)-b.half.z);
        return dx*dx+dz*dz<=limit*limit && frustum(b) && !sight.hidden(copy);
    };
    trace::next(trace::Prepass);
    if constexpr(mapSize::full) {
        // The nearest walls can hide a whole street of expensive lighting.
        // Bias this depth away so the colour pass keeps its normal LESS
        // ordering even where two faces are exactly coplanar.
        glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.f,4.f);
        sceneUniforms([](const SceneInputs &s){glUniform1i(s.mode,6);});
        district(true);
        // Crossing a thicket puts several overlapping leaves over most of
        // the frame. Reuse the wall prepass to reject the hidden layers.
        if(groupProps && !props.plants.empty()) {
            glUniform1f(u.coordScale,0);
            drawProps([&](const auto &c){return visibleProp(c,6.f);},PropPass::NearPlants);
            glUniform1f(u.coordScale,1.f/mapSize::localUnits);
        }
        glDisable(GL_POLYGON_OFFSET_FILL);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        sceneUniforms([](const SceneInputs &s){glUniform1i(s.mode,0);});
    }
    trace::next(trace::District);
    district(false);
    if constexpr(mapSize::full) {
        glUniform1f(u.coordScale,0);
        drawProps([&](const auto &copy){return visibleProp(copy,fog::draw);});
        glUniform1f(u.coordScale,1.f/mapSize::localUnits);
    }
    trace::next(trace::Sky);
    // The procedural sky is expensive. Shade only pixels left uncovered
    // by the opaque district, keeping the clear depth for the film pass.
    glUniform1i(u.mode, 1);
    glDepthFunc(GL_LEQUAL);
    draw(0,3);
    glDepthFunc(GL_LESS);
    // A fully fogged tree still occludes brighter sky and distant ridges.
    // Keep its silhouette past the street cutoff, fading over the actual
    // background. Leave the ink channel and gameplay depth untouched.
    if constexpr(mapSize::full) if(distant) {
        const auto &trees=split ? complete : u;
        if(split)glUseProgram(trees.id);
        glUniform1i(trees.mode,7);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        for(int i=0;i<distant;i++) {
            int index=treeline[i];
            const auto &b=batches[index];
            bool first=true;
            ranges.silhouettes(index,frustum,fog::treeEnd,[&](int start,int n) {
                if(first)glUniform3f(trees.coordOrigin,b.x,b.originY(),b.z);
                first=false;
                drawDistrict(start,n);
            },[&](const auto &box){return sight.hidden(box);});
        }
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        if(split)glUseProgram(program);
    }
    trace::next(trace::Actors);
    bind(stream);
    glUniform1i(u.mode,0);
    if(objects)draw(0,objects);
    if(opaque>objects) {
        glUniform1i(u.mode,3);
        draw(objects,opaque-objects);
        glUniform1i(u.mode,0);
    }
    if(!v.menu && !v.cleanPlate && !held && p.diet.has(Benefit::Echo))
        drawEcho(g,id,camera);
    else if(!echoImage.mesh.empty())echoImage.mesh.clear();
    trace::next(trace::Effects);
    airFx.expose(*this,g,id,v,camera,focal,cant,firing,air);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    if (!v.menu) {
        marks.windows(*this,g,{q.x,eye,q.z},front(v.yaw),v.quality);
        marks.draw(*this,q,g.bits,v.quality);
        emesis(g,id,v,camera,true);
        if(!data.empty()) {
            glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            glUniform1i(u.mode,5);
            flush();
            glUniform1i(u.mode,0);
        }
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    if(!v.menu)weatherLights.glow();
    if(!v.menu)particle_fx::drawFall(*this,g,camera,across,above,v);
    firing.glow(*this,camera,across,above,v.quality);
    if(!v.menu)marks.phosphor(*this,camera,across,above,v.quality,v.lightning);
    if(!v.menu)drawLasers(g,id,v,{q.x,eye,q.z},focal,cant);
    for(const auto &s:sources)if(s.rail.owner>=0)lampHaze(g,camera,s.rail);
    auto haze = [&](float x, float y, float z, float radius, Color c) {
        auto point = [&](float a, float b) {
            data.push_back({{x + cy * a * radius, y + b * radius, z + sy * a * radius}, c, {a, b, 0}, 7});
        };
        point(-1, -1);
        point(1, -1);
        point(1, 1);
        point(1, 1);
        point(-1, 1);
        point(-1, -1);
    };
    supply.sparks(*this,{q.x,eye,q.z},v.quality,haze);
    if (!v.menu)
        for (auto &s : g.beacons) {
            if (s.until <= g.time || (s.kind != Glowstick && s.kind != Flare) || dist(q, s.pos) > 42) continue;
            float f = std::min(1.f, (s.until - g.time) / 180.f);
            float base=s.floor(g.bits);
            haze(s.pos.x, base+.15f, s.pos.z, s.kind == Flare ? 1.8f : .65f, (s.kind == Flare ? pink : mint) * (.65f * f));
            if (s.kind == Flare)
                for (int j = 0; j < 7; j++) {
                    float age = std::fmod(j / 7.f + g.time * .007f, 1.f);
                    haze(s.pos.x + age * age * 1.4f, base + .21f + age * 2.9f, s.pos.z + age * .24f,
                         .18f + age * .69f, Color{.45f,.064f,.033f} * ((1 - age) * f));
                }
        }
    if (!v.menu && g.haunt.present(tideAge)) {
        const float age=riftAge,open=opening;
        const auto at=g.haunt.breach;
        if (open>.06f && dist(q,at)<31.f) for (int j=0;j<(v.quality?14:7);++j) {
            const float u=std::fmod(age*.78f+.62f*j,1.f);
            const auto &cut=breachSurface(at,g.bits);
            const Vec d=front(j*2.39f+age*.83f);
            const float span=std::min(.69f+u*.78f,cut.limit(d)*.45f);
            if(span<.16f)continue;
            const Vec p=cut.trim(cut.centre+d*(open*2.38f),span*.64f);
            const auto tint=j%2 ? Color{.052f,.493f,.475f} : Color{.67f,.04f,.24f};
            haze(p.x,cut.height(p)+.16f+u*.98f,p.z,span,tint*(open*.55f*(1-u)));
        }
    }
    if(!v.menu)encounters.radiance();
    encounters.halos(haze);
    if(!v.menu)marks.halos(*this,q,v.yaw,g.bits,v.quality);
    const Color gels[]{Color{.24f,.47f,1}, Color{1,.19f,.53f}, Color{.46f,.95f,.695f}, gold};
    for (auto &l : lamps)
        if (std::abs(l.x-q.x)<42 && std::abs(l.z-q.z)<42 &&
            sy*(l.x-q.x)-cy*(l.z-q.z)>-.15f && dist(q,l)<42 && !g.outage(l) && visibleLight(l,l.y))
            haze(l.x, l.y, l.z, 1.94f, gels[l.tint] * (supply.gain(l)*(here < 0 ? .138f : .085f)));
#ifdef DC_HIGHCROSS
    // Long views of the avenue pick up the traffic lights between the kerbs.
    if (g.bits.district==mapSize::highcross && !v.menu && v.quality) {
        const auto &district=trial::layout(g.bits.district);
        for(const auto &s:district.sources) {
            if(s.kind!=trial::trafficSignal)continue;
            const Vec delta=s.pos-q;
            const float side=s.seed?1.f:-1.f;
            if(delta.z*side>-.4f || sy*delta.x-cy*delta.z<2.f)continue;
            float d=delta.len();
            if(d>74.f || d<1.f || g.outage(s.pos) || !visibleLight(s.pos,s.height))continue;
            float strength=clamp(-delta.z*side/d*1.65f-.35f,0.f,1.f);
            auto red=Color{1.f,.079f,.037f}*strength;
            haze(s.pos.x,s.height,s.pos.z+side*.04f,.205f+.012f*d,red*.824f);
            haze(s.pos.x,s.height,s.pos.z+side*.09f,.91f+.021f*d,red*(.16f+.11f*air.rain));
        }
    }
#endif
#ifdef DC_FULL_DISTRICTS
    // Lens cores and halation stay attached to the fittings. The scene
    // and film passes handle light on surfaces and suspended moisture.
    if (!v.menu && v.quality && (g.bits.district==mapSize::highcross || (detailTier && industrial))) {
        const auto &district=trial::layout(g.bits.district);
        for (auto index:district.streetlights) {
            const auto &l=lamps[index];
            const Vec delta=l-q;
            const float along=sy*delta.x-cy*delta.z;
            if (along<2.f || along>73.f || std::abs(cy*delta.x+sy*delta.z)>along*1.45f+3.f)
                continue;
            float d=delta.len();
            if(d>73.f || g.outage(l) || !visibleLight(l,l.y-.08f))continue;
            const auto col=l.tint==3?Color{1.f,.55f,.19f}:Color{.39f,.72f,1.f};
            const auto centre=l-delta*(.27f/d);
            float gain=supply.gain(l)*(.74f+.26f*air.rain)*std::min(1.f,d*.136f);
            if(detailTier)gain*=1.18f*(1-storm::ease(55.f,73.f,d));
            haze(centre.x,l.y-.09f,centre.z,.57f+.016f*d,col*(.58f*gain));
            haze(centre.x,l.y-.26f,centre.z,1.47f+.034f*d,col*((.11f+.095f*air.rain)*gain));
        }
    }
#endif
    // Small, depth-tested particulate highlights in the nearest pools of light.
    for (int k = 0; k < 3; k++)
        if (auto l = selected[k]; l && near[k] < 13 && !g.outage(*l)) {
            if(detailTier){
                // Key the slow eddies to the fixture, independent of which
                // light slot it occupies as the player turns. Rain knocks
                // down exposed dust. Indoor beams keep their suspended grit.
                const unsigned seed=storm::mix(uint32_t(int(l->x*23))^uint32_t(int(l->z*41)));
                const float base=std::max(elevation(*l,g.bits),l->y-3.9f);
                const float span=l->y-base-.12f;
                if(span<.4f)continue;
                const float outside=sheltered(*l,g.bits)?0.f:1.f;
                const float breeze=outside*air.gust;
                const float gain=supply.gain(*l)*(1-storm::ease(9.f,13.f,near[k]))*
                                 (1-.71f*air.rain*outside);
                if(gain<=0)continue;
                for(int j=0;j<32+detailTier*14;j++){
                    const auto &d=rain[(seed+j)%rain.size()];
                    float phase=t*(.163f+.007f*d.z)+d.x;
                    float u=std::fmod(.09f*d.y+t*(.031f+.019f*breeze),1.f);
                    float angle=d.z+phase*.71f+.49f*std::sin(phase);
                    float radius=(.29f+.43f*(1-u)*span)*(.55f+.42f*std::sin(d.y+.55f*phase));
                    Vec at=*l+front(angle)*radius+air.wind*(breeze*(u-.52f));
                    float glint=gain*(.09f+.19f*u)*storm::ease(0,.19f,u)*(1-storm::ease(.87f,1,u));
                    float size=.008f+.007f*std::sin(.33f*d.z)+.004f*u;
                    haze(at.x,base+span*u,at.z,size,gels[l->tint]*(glint*(.68f+.3f*std::sin(4*phase))));
                }
                continue;
            }
            for (int j = 0; j < (v.quality >= View::Medium ? 32 : 14); j++) {
                auto r = rain[k * 40 + j];
                float y = std::fmod(r.y + t * .17f, 3.f), x = l->x + std::sin(.54f * t + r.x) * 1.2f;
                float z = l->z + std::cos(.48f * t + r.z) * 1.47f;
                haze(x, y+elevation(*l,g.bits), z, .021f, gels[l->tint] * (supply.gain(*l)*(.2f + .09f * std::sin(t + r.x))));
            }
        }
    flush();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if(!v.menu) {
        encounters.pools();
        encounters.kilnSmoke();
        waterSteps(g.bits);
        marks.vapour(*this,camera,across,above,v.quality);
        // The footprint follows the grade at each corner.
        auto shadow=[&](Vec p,float yaw,float halfW,float halfD,float opacity){
            float y=room(p,g.bits)<0?.011f:.041f;
            Vec side=right(yaw)*halfW,f=front(yaw)*halfD;
            for(Vec uv:{Vec{-1,-1},Vec{1,-1},Vec{1,1},Vec{1,1},Vec{-1,1},Vec{-1,-1}}) {
                Vec pt=p+side*uv.x+f*uv.z;
                data.push_back({{pt.x,y+elevation(pt,g.bits),pt.z},ink,{uv.x,uv.z,opacity},15});
            }
        };
        for(int j=0;j<actors;j++){
            const auto&a=g.a[j];
            float d=dist(q,a.pos);
            if(a.hp<=0||d>27 || (a.emerging() && a.focusHeight>-30))continue;
            if(a.fall.active()) {
                for(int k:{rig::Skull,rig::Front,rig::HipL,rig::KneeR,rig::AnkleL,rig::AnkleR}) {
                    auto p=a.fall.point(k);
                    if(p.y<.87f)shadow(a.pos+Vec{p.x,p.z},a.yaw,.434f,.52f,.47f*(1-p.y/.87f));
                }
                continue;
            }
            if(j==id)continue;
            bool beast=a.faction==2;
            float fade=clamp((27-d)*.16f,0.f,1.f);
            shadow(a.pos,a.yaw,beast?1.5f:.64f,beast?1.5f:a.pose==2?1.26f:.62f,
                   (.7f-.33f*a.jump)*fade);
            if(a.visitor()==Visitor::Kiln && d<22 && a.jump<.24f) {
                VisitorPose ox(profile(Visitor::Kiln).folio,g.time*tick);
                ox.sample(a);
                for(float side:{-1.f,1.f})for(bool fore:{false,true}) {
                    V3 sole=ox.kilnStep(side,fore).sole;
                    float load=fade*(1-VisitorPose::smooth((sole.y+a.jump)/.239f));
                    Vec p=a.pos+front(a.yaw)*(sole.z+(fore?.037f:0))-right(a.yaw)*sole.x;
                    if(load>0)shadow(p,a.yaw,fore?.507f:.281f,fore?.548f:.332f,.971f*load);
                }
            }
            if (beast && !a.named() && d<15 && v.quality && a.jump<.08f) {
                const HollowRagdoll::Gait stance(a,g.time*tick);
                for (int leg=0;leg<HollowRagdoll::legs;leg++) {
                    auto pt=stance.frame.place(stance.plant(leg,&g.bits)[4]);
                    float air=pt.y+a.floor(g.bits)-elevation({pt.x,pt.z},g.bits);
                    if (air<.19f)
                        shadow({pt.x,pt.z},a.yaw,.139f,.207f,fade*.88f*(1-std::max(0.f,air)*5));
                }
            }
        }
        if (tideAge>144 && g.haunt.present(tideAge)) {
            const float sinking=g.haunt.retreatAt?Haunting::curve((tideAge-g.haunt.retreatAt-63)/56.f):0;
            const float flight=g.haunt.airborne(tideAge);
            shadow(g.haunt.shell(tideAge),0,2.28f,2.07f,
                   (.73f-1.76f*flight*(1-flight))*(1-sinking)/(1+g.haunt.crossing.height()));
        }
        int elapsed=g.time-g.haunt.choirAt;
        if(cantor.present() && dist(q,cantor.pos)<47)
            shadow(cantor.pos,cantor.yaw(),1.32f,1.04f,(cantor.alive()?.74f:.34f)/(1+cantor.crossing.height()));
        else if(cantor.stage==Choir::Quiet && elapsed>=0&&elapsed<600)
            shadow(Haunting::choir(world(g.bits).rooms[0]),0,1.42f,1.1f,.71f);
        flush();
        // An opaque part of the aperture must also cover the outline
        // stored in scene alpha. Leave untouched pixels exactly as drawn.
        returns.draw(*this,g,t,v.quality>=2);
        particle_fx::drawTear(*this,g,camera,across);
    }
    if(!aperturesReady || !data.empty()) {
        // ANGLE creates a Metal pipeline on its first draw with this
        // blend/write mask, even for a tear hidden behind a building.
        // Exercise it with a zero-area triangle on the first scene frame.
        if(data.empty())data.resize(3);
        aperturesReady=true;
        glUseProgram(apertures.id);
        cameraInputs(apertures);
        encounters.fogInputs(apertures);
        glUniform1f(apertures.coordScale,1);
        glUniform1f(apertures.time,t);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        flush();
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);
        glUseProgram(program);
    }
    const int drops=int((v.quality>=View::Medium?rainBudget[detailTier]:v.quality==View::Low?725:435)*air.rain);
    const Vec push=air.wind*air.drift;
    const float trail=(.36f+.13f*air.glass)*(.75f+.36f*air.gust);
    const Vec velocity=air.wind*air.speed;
    const Color tint=Color{.408f,.504f,.658f}*(1-air.glass)+Color{.315f,.752f,.81f}*air.glass;
    for (int i = 0; i < drops; i++) {
        auto d = rain[i];
        auto wrap = [](float x, float n) {  return x  -  n  *  std::floor(x  /  n); };
        float x=wrap(d.x+push.x-q.x,26)+q.x-13,z=wrap(d.z+push.z-q.z,26)+q.z-13;
        if(std::abs(sp)<.45f && (x-q.x)*sy-(z-q.z)*cy < -3.f)continue;
        float speed=14.f+(i%7)*.63f, height=wrap(d.y-g.time*tick*speed,11);
        Color c=tint*(.64f+.054f*(i%12))+Color{.8f,.09f,.302f}*pulse;
        if(!sheltered({x,z},g.bits)){
            float y=height+elevation({x,z},g.bits);
            const float length=detailTier?trail*(.45f+.031f*d.x):trail;
            auto slant=velocity*(length/speed);
            data.push_back({{x,y,z}, c, ink, 8,{1,0,0}});
            data.push_back({{x-slant.x,y+length,z-slant.z}, c*.55f, ink, 8});
        }
        // When a streak wraps, its last impact stays on the pavement.
        // Rewind the horizontal drift before throwing two small beads.
        float age=(11-height)/speed;
        if(v.quality<View::Medium || age>.117f || dist({x,z},q)>10)continue;
        Vec at=Vec{x,z}-velocity*age;
        if(sheltered(at,g.bits))continue;
        float y=elevation(at,g.bits)+.009f;
        for(float side:{-1.f,1.f}){
            float u=side*age*(.325f+.09f*(i%5));
            float h=age*(.78f+.11f*side-6.9f*age);
            if(h<=0)continue;
            V3 tip=mist::point(at+Vec{air.wind.z,-air.wind.x}*u+velocity*(age*.035f),y+h);
            data.push_back({tip,c,ink,8,{1,0,0}});
            data.push_back({tip*.66f+mist::point(at,y)*.34f,c*.68f,ink,8});
        }
        // Only close impacts in standing water get a spray crown. Each
        // bead follows its own arc from the same wind-corrected impact.
        if(detailTier<2 || age>.102f || dist(at,q)>6 || (i%3 && detailTier==2) ||
           rainfall::depth(at,g.bits.district)<=rainfall::threshold(air.level))continue;
        for(int j=0;j<detailTier+1;j++){
            const V3 b=rain[(i*11+j*17)%rain.size()];
            const float lift=.42f+b.y*.057f;
            const float h=age*(lift-7.1f*age);
            if(h<=0)continue;
            const Vec spread=front(d.z+2.4f*j)*(.36f+.019f*b.x)+velocity*.019f;
            const V3 tip=mist::point(at+spread*age,y+h);
            const V3 tail=tip-V3{spread.x,lift-14.2f*age,spread.z}*.012f;
            data.push_back({tip,c*1.4f,ink,8,{1,0,0}});
            data.push_back({tail,c,ink,8});
        }
    }
    flush(GL_LINES);
    airFx.composite(*this,v,camera,focal,cant);
    trace::next(trace::Weapon);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    if (!v.menu) {
        // The device occupies its own clip-depth interval in scene.vert.
        // Preserve world depth through the foreground draw.
        glUniform1i(u.mode, 2);
        glUniform2f(u.lens, View::deviceFocal/aspect, View::deviceFocal);
        const wear::Sleeves sleeves{player.outfit};
        if (held) {
            if (tideHeld && heldAge<Haunting::spit+14) tide::swallowed(*this,float(heldAge),v.descent);
        } else if(const auto *phone=g.switchboard.carried(id,g.time)) {
            const int k=int(phone-g.switchboard.lines.data());
            auto cradle=Receiver::cradle(g.bits.district,k,g.bits);
            receiveCall(v,phone->raised(g.time),cradle,{q.x,eye,q.z},focal,sleeves);
        } else {
            if (v.showDevice()) device(p,v,player.swing,player.vault,{q.x,eye,q.z},focal,sleeves,player.outfit);
        }
        flush();
    }
    glDisable(GL_DEPTH_TEST);
    glViewport(0, 0, w, h);
    V3 wound{};
    if((!held || down) && !v.menu) {
        const int heavy=p.health.wounds(Bleed::Heavy), light=p.health.wounds(Bleed::Light);
        const float beat=std::max(0.f,std::cos(g.time*(heavy?.20944f:.10472f)));
        wound.x=std::min(1.f,v.hurt);
        wound.y=std::min(.52f,(heavy?.26f+.05f*heavy:light?.11f:0.f)*(.83f+.50f*beat*beat*beat));
        wound.z=float((p.hitTick+17*int(p.lastZone))%193);
    }
    // The archive and equipment inspections share the scene program.
    glUniform4f(u.sky,0,0,0,0);
    glUniform4f(u.lamp,0,0,0,-1);
    glUniform1i(u.poleCount,0);
    glUniform4f(u.poleOverlap,0,0,0,0);
    finish(width,height,t,v.quality,g.night&&!v.menu&&(!p.vision || g.outage(q))?1.f:0.f,false,wound,focal,
           {-cp*std::sin(cant),cp*std::cos(cant),sp},v.film,industrial);
}
void Renderer::finish(int w,int h,float time,int quality,float blackout,bool preview,V3 injury,float focal,V3 up,bool useFilm,bool industrial) {
    trace::next(preview ? trace::Ink : trace::Mips);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    glUseProgram(film);
    glUniform1i(industrialFilm,industrial);
    glUniform1f(filmFocal,focal);
    glUniform1f(filmAspect,displayAspect());
    glUniform3f(filmUp,up.x,up.y,up.z);
    glActiveTexture(GL_TEXTURE0+9);
    glBindTexture(GL_TEXTURE_2D,depth);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D,textures[0]);
    glActiveTexture(GL_TEXTURE0);
    const bool small=preview && Portrait::fits(w,h);
    glBindTexture(GL_TEXTURE_2D,small ? portrait.colour : frame);
    bool bloom=useFilm && quality>0;
    if(!small)glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,bloom?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);
    if(bloom)glGenerateMipmap(GL_TEXTURE_2D);
    if(!preview)trace::next(trace::Film);
    glUniform4f(filmSettings,float(width),float(height),time,useFilm?float(quality):-1.f);
    glUniform1i(filmEdges,!preview && quality>=View::Medium);
    glUniform1i(filmDetail,preview || focal<=0 ? 0 : detailTier);
    glUniform1f(filmScale,preview ? 1.f : float(width)/std::max(1,displayWidth));
    glUniform1f(filmNight,blackout);
    glUniform3f(filmWound,injury.x,injury.y,injury.z);
    glUniform4f(printStyle,float(outline),preview?1.f:0.f,
                float(w)/(small ? Portrait::side : width),float(h)/(small ? Portrait::side : height));
    draw(0,3);
}
void Ui::init(const string &dir) {
    platePath = dir + "folio.bin";
    mapDir = dir;
    program = shaders(R"(
 layout(location=0)in vec2 pos;
 layout(location=1)in vec2 uv;
 layout(location=2)in vec4 tint;
 out vec2 coord;out vec4 col;
 void main(){coord=uv;col=tint;gl_Position=vec4(pos,0.,1.);})",
                      R"(in vec2 coord;in vec4 col;uniform sampler2D tex;out vec4 frag;
 void main(){
   vec4 sampleInk=texture(tex,coord);
   // Restore contrast on downsampled type without affecting icons or artwork.
   vec2 pixel=coord*vec2(textureSize(tex,0));
   if(pixel.y<464. && pixel.x<1024.)sampleInk.a=clamp((sampleInk.a-.39)*1.3+.39,0.,1.);
   frag=col*sampleInk;
 })");
    vector<uint8_t> pixels(1024 * uiAtlasHeight * 4, 255);
    for (int i = 0; i < 1024 * 512; i++) pixels[i * 4 + 3] = 0;
    icons=inventoryArt(dir,pixels.data()+1024*iconTop*4);
    char magic[4];
    bool ok;
    auto file = gzopen((dir + "traders.bin.gz").c_str(), "rb");
    if (!file) assetError("Missing trader portraits in " + dir);
    // The headshots and ink paper occupy space already reserved beside the folio.
    constexpr int rowBytes=portraits::width * 4;
    ok=gzread(file,magic,4)==4 && !std::memcmp(magic,"DCT3",4);
    for(int j=0;j<portraits::height && ok;j++){
        auto *dst=pixels.data()+((portraits::y+j)*1024+portraits::x)*4;
        ok=gzread(file,dst,rowBytes)==rowBytes;
    }
    ok=ok && gzgetc(file)==-1 && gzeof(file);
    if(gzclose(file)!=Z_OK || !ok)assetError("Invalid headshot atlas");
    for (int x = 0; x < 16; x++)
        for (int y = 476; y < 492; y++)
            pixels[(y * 1024 + x) * 4 + 3] = 255;
#ifdef DC_WEB
    // The web build bakes the same two strips with the native FreeType tool.
    auto type = gzopen((dir + "type.bin.gz").c_str(), "rb");
    if (!type) assetError("Missing type atlas");
    static_assert(sizeof(Typeface)==128*28+8, "unexpected glyph layout");
    ok = gzread(type,&display,sizeof(display))==sizeof(display) &&
         gzread(type,&body,sizeof(body))==sizeof(body) &&
         gzread(type,pixels.data(),1024*464*4)==1024*464*4;
    if (gzclose(type)!=Z_OK || !ok) assetError("Incomplete type atlas");
#else
    bakeType(pixels,display,body,dir);
#endif
    glGenTextures(1, &atlas);
    glBindTexture(GL_TEXTURE_2D, atlas);
    splitAtlas = textureSizeLimit() < uiAtlasHeight;
    if (splitAtlas) {
        // WebGL 2 may provide only 2048 texels per axis. Put the full icon
        // sheet beside the type and portraits, keeping their native texels.
        static_assert(iconHeight == 2 * iconSide && uiAtlasHeight - iconHeight <= iconHeight);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 2 * iconSide, iconHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        auto strip = [&](int x, int y, int row, int rows) {
            glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, iconSide, rows, GL_RGBA, GL_UNSIGNED_BYTE,
                            pixels.data() + row * iconSide * 4);
        };
        strip(0, 0, 0, iconTop);
        strip(iconSide, 0, iconTop, iconHeight);
        strip(0, iconTop, folioTop, uiAtlasHeight - folioTop);
    } else {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, iconSide, uiAtlasHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    }
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &buf);
    glBindBuffer(GL_ARRAY_BUFFER, buf);
    for (int i = 0; i < 3; i++) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, i == 2 ? 4 : 2, GL_FLOAT, GL_FALSE, sizeof(Flat),
                              reinterpret_cast<void *>(8L * i));
    }
    data.reserve(24000);
}
void Ui::portrait(int id,float x,float y,float width,float height,float alpha) {
    if(id<0 || id>=folio::count || width<=0 || height<=0)return;
    auto r=portraits::face(id);
    float scale=std::max(width/r.inner(),height/r.inner());
    float dx=width/scale,dy=height/scale;
    float sx=portraits::x+r.x+r.inset+(r.inner()-dx)*.5f;
    float sy=portraits::y+r.y+r.inset+(r.inner()-dy)*.37f;
    quad(x,y,width,height,{1,1,1},alpha,sx/1024,sy/1024,dx/1024,dy/1024);
}
void Ui::icon(Item k, float x, float y, float width, float height, bool turn, float alpha, const Kit &kit) {
    if(!isItem(k) || width<=0 || height<=0 || alpha<=0) return;
    const Color type=itemColour(k);
    // Tint only the paper. Keep the painted colour, the portrait framing
    // and the cutout separate, so a rotated item keeps an upright field.
    if(alpha>.15f){
        constexpr auto paper=portraits::paper;
        constexpr float u=(portraits::x+paper.x+paper.inset)/1024.f;
        constexpr float v=(portraits::y+paper.y+paper.inset)/1024.f;
        constexpr float edge=paper.inner()/1024.f;
        const Color wash=type*.85f+Color{.276f,.265f,.215f};
        quad(x,y,width,height,wash,alpha*.91f,u,v,edge,edge);
        // A high-saturation edge stays legible on a one-slot icon at 720p.
        float key=std::clamp(height*.045f,1.6f,3.4f);
        rect(x,y+height-key,width,key,type,.985f*alpha);
    }
    const auto layers=icons.stack(k,kit);
    if (!layers.used) return;
    const float iw=layers.right-layers.left, ih=layers.bottom-layers.top;
    const float pad=std::clamp(.062f*std::min(width,height),1.5f,6.f);
    const float scale=std::min((width-2*pad)/(turn?ih:iw),(height-2*pad)/(turn?iw:ih));
    const float x0=x+(width-(turn?ih:iw)*scale)*.5f, y0=y+(height-(turn?iw:ih)*scale)*.5f-.38f;
    // Draw all shadows before the foreground. The bake already includes
    // occlusion and contact shade between a fitted component and its host.
    for (int shadow=alpha>.5f;shadow>=0;--shadow) {
        Color tint=shadow ? Color{.04f,.025f,.11f} : Color{1,1,1};
        for (int i=0;i<layers.used;i++) {
            const auto &p=layers.sprites[i];
            float dx=turn ? layers.bottom-p.y-p.h : p.x-layers.left;
            float dy=turn ? p.x-layers.left : p.y-layers.top;
            quad(x0+scale*dx+.84f*shadow, y0+scale*dy+1.13f*shadow,
                 (turn?p.h:p.w)*scale, (turn?p.w:p.h)*scale, tint, (shadow?.59f:1)*alpha,
                 p.u/1024.f, (iconTop+p.v)/1024.f,p.w/1024.f,p.h/1024.f,turn);
        }
    }
}
void Ui::mapSheet(int area,float x,float y,float width,float height,float u,float v,float du,float dv) {
    if (!atlas || width<=0 || height<=0) return;
    if (area!=mapArea) {
        if (area<0 || area>=int(std::size(sheet::files))) assetError("Unknown map sheet");
        if(!sheet::files[area])return; // A live studio import has no baked chart.
        const string path=mapDir+sheet::files[area];
        auto file=gzopen(path.c_str(),"rb");
        if (!file) assetError("Missing district map " + path);
        constexpr int pixels=sheet::cols*sheet::rows;
        vector<uint8_t> print(sheet::palette+pixels);
        bool ok=gzread(file,print.data(),print.size())==int(print.size()) && gzgetc(file)==-1 && gzeof(file);
        if (gzclose(file)!=Z_OK || !ok) assetError("Invalid district map " + path);
        vector<uint8_t> rgba(4*pixels,255);
        for(int i=0;i<pixels;++i)
            std::memcpy(&rgba[i*4],&print[print[sheet::palette+i]*3],3);
        if(!mapTexture) glGenTextures(1,&mapTexture);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D,mapTexture);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,sheet::cols,sheet::rows,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glGenerateMipmap(GL_TEXTURE_2D);
        mapArea=area;
    }
    // Convert normalized sheet coordinates to the type atlas units used by quad.
    constexpr float unit=uiAtlasHeight/1024.f;
    mapFirst=int(data.size());
    quad(x,y,width,height,{1,1,1},1,u,v*unit,du,dv*unit);
    if(int(data.size())==mapFirst)mapFirst=-1;
}
void Ui::quad(float x, float y, float width, float height, Color c, float alpha, float u, float v, float du,
              float dv, bool turn) {
    if (width <= 0 || height <= 0 || y >= clipBottom || y + height <= clipTop)
        return;
    float top = std::max(0.f, (clipTop - y) / height);
    float bottom = std::min(1.f, (clipBottom - y) / height);
    auto add = [&](float a, float b) {
        data.push_back({(x + width * a) * 2 / w - 1, 1 - (y + height * b) * 2 / h,
                        u + du * (turn ? b : a), (v + dv * (turn ? 1 - a : b)) * (1024.f/uiAtlasHeight), c.x, c.y, c.z, alpha});
    };
    add(0, top);
    add(1, top);
    add(1, bottom);
    add(1, bottom);
    add(0, bottom);
    add(0, top);
}
const Typeface &Ui::typeface(const string &s) const {
    // Headings, codes and numeric instruments share the condensed face.
    // Select by text so size-to-fit callers measuring at 1 em get the same face.
    for (unsigned char k : s)
        if (k >= 'a' && k <= 'z')
            return body;
    return display;
}
float Ui::measure(const string &s, float size) const {
    const auto &face = typeface(s);
    float x = 0;
    for (unsigned char k : s)
        if (k < 127)
            x += face.glyph[k].advance;
    return x * size * face.sx;
}
void Ui::text(float x, float y, const string &s, float size, Color c, float align) {
    if (align)
        x -= measure(s, size) * align;
    const auto &face = typeface(s);
    float sx = size * face.sx, sy = size * face.sy;
    y += size * .827f;
    for (unsigned char k : s)
        if (k < 127) {
            const auto &g = face.glyph[k];
            if (g.w)
                quad(x + g.x * sx, y - g.y * sy, g.w * sx, g.h * sy, c, 1, g.u, g.v,
                     g.w / 1024, g.h / 1024);
            x += g.advance * sx;
        }
}
void Ui::flush() {
    glUseProgram(program);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, buf);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, atlas);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if (splitAtlas) {
        // Ink polygons and glyphs use the same logical sheet as quads.
        // The map uses a separate texture and its own normalised coordinates.
        for (int i = 0; i < int(data.size()); ++i) {
            if (mapFirst >= 0 && i >= mapFirst && i < mapFirst + 6) continue;
            auto &p = data[i];
            float row = p.v * uiAtlasHeight;
            if (row >= folioTop) row -= iconHeight;
            else if (row >= iconTop) {
                p.u += 1;
                row -= iconTop;
            }
            p.u *= .5f;
            p.v = row / iconHeight;
        }
    }
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(Flat), data.data(), GL_STREAM_DRAW);
    int start=0;
    if (mapFirst>=0) {
        glDrawArrays(GL_TRIANGLES,0,mapFirst);
        glBindTexture(GL_TEXTURE_2D,mapTexture);
        glDrawArrays(GL_TRIANGLES,mapFirst,6);
        glBindTexture(GL_TEXTURE_2D,atlas);
        start=mapFirst+6;
        mapFirst=-1;
    }
    glDrawArrays(GL_TRIANGLES,start,int(data.size())-start);
    glDisable(GL_BLEND);
    data.clear();
}
} // namespace dc
