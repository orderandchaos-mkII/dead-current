#pragma once
#include "game.hpp"
#include "atmosphere.hpp"
#include "wardrobe-palette.hpp"
#ifndef DC_WEB
#include "studio-bundle.hpp"
#endif
#include "vec3.hpp"
#include "district-cull.hpp"
#include "district-instances.hpp"
#include "district-pages.hpp"
#include "district-visibility.hpp"
#include "streets-index.hpp"
#include "pole-lights.hpp"
#include "brass.hpp"
#include "gait.hpp"
#include "heave.hpp"
#include "actor-rig.hpp"
#include "breach.hpp"
#include "catalogue.hpp"
#include "motion.hpp"
#include "impacts.hpp"
#include "ragdoll.hpp"
#include "hollow.hpp"
#include "visitor-fall.hpp"
#include <SDL3/SDL.h>
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#else
#define GL_GLEXT_PROTOTYPES 1
#include <SDL3/SDL_opengl.h>
#endif
namespace dc {
using Color = V3;
constexpr Color ink{.047f, .056f, .093f}, steel{.23f, .29f, .32f}, rust{.39f, .17f, .105f},
    gold{1, .47f, .13f}, blue{.15f, .95f, 1}, mint{.42f, .97f, .75f}, pink{1, .1f, .23f},
    white{.9f, .93f, .89f}, gray{.61f, .72f, .73f}, orange{1, .34f, .53f};
struct View {
    static constexpr float deviceFocal=1.28f;
    static float characterScale(float focal) {return std::min(1.f,1.47f/focal);}
    // Tools use camera IDs 3 and 4. Preferences store an index in presets,
    // preserving the 1600 and 1920 budgets of existing players.
    enum Quality { Eco = 0, Low = 1, Medium = 2, Survey = 3, Capture = 4, High = 5, Ultra = 6, Cinematic = 7 };
    struct Profile {
        Quality id;
        const char *name;
        int maxWidth, numerator, denominator, shadowSide, detail, filter;

        constexpr bool canSupersample() const { return numerator > denominator; }
        int sceneWidth(int output, bool supersampling) const {
            if (!maxWidth) return output;
            const int scaled = !supersampling && canSupersample() ? output : output * numerator / denominator;
            return std::min(maxWidth, scaled);
        }
        int sceneWidth(int w, int h, int limit, bool supersampling) const {
            // A tall window can reach the texture limit on the vertical axis first.
            const int cap = h > w ? std::max(1, limit * w / h) : limit;
            return std::min(cap, sceneWidth(w, supersampling));
        }
    };
    static constexpr Profile presets[] = {
        {Eco,       "Eco",        768,  1, 1,    1, 0,  1},
        {Low,       "Low",        960,  1, 1,    1, 0,  1},
        {Medium,    "Medium",    1600,  1, 1,  768, 0,  1},
        {High,      "High",      1920,  1, 1,  960, 1,  4},
        {Ultra,     "Ultra",     2560, 10, 9, 1152, 2,  8},
        {Cinematic, "Cinematic", 3840,  3, 2, 1536, 3, 16},
    };
    static constexpr Profile profileFor(int id) {
        for (auto p : presets)
            if (p.id == id) return p;
        if (id == Survey || id == Capture)
            return {Quality(id), id == Survey ? "Survey" : "Capture", 0, 1, 1, 768, 0, 1};
        return presets[0];
    }
    constexpr int detailTier() const { return profileFor(quality).detail; }
    int sceneWidth(int output) const {
        return profileFor(quality).sceneWidth(output, supersampling);
    }
    int sceneWidth(int w, int h, int limit) const {
        return profileFor(quality).sceneWidth(w, h, limit, supersampling);
    }
    bool showDevice() const { return quality != Survey && !cleanPlate; }
    Gait gait{};
    HeavePose heave{};
    float time = 0, yaw = 0, pitch = 0, ads = 0, zoom = 2, flash = 0, flare = 0, hit = 0, hurt = 0;
    int quality = Low, ink = 1;
    bool optic = true, menu = true, lightning = true, film = true, supersampling = true;
    bool cleanPlate = false; // External film camera, independent of the material preset.
    // Local presentation. The host has already settled this raid.
    float descent=-1, gripAtDeath=0;
    void clearMouth() { descent=-1; gripAtDeath=0; }
    float magnification(const Player &p) const {
        if(cleanPlate || (optic && p.kit().zoom()))return zoom;
        int left=p.diet.left(Benefit::Sight);
        return 1.32f+(!menu && !p.kit().zoom() ? .48f*clamp(left/24.f,0.f,1.f) : 0);
    }
    bool finalBite(const Game &g,int id) const {
        return descent>=0 && descent<Haunting::swallow && g.a[id].hp<=0 &&
               g.reports[id].outcome==End::Consumed;
    }
    bool liveBite(const Game &g,int id) const {
        const auto &h=g.haunt;
        if(menu || g.a[id].hp<=0 || !h.holds(id) || !h.validLeap(g.time))return false;
        const int age=h.heldTicks(g.time);
        // Never attach a previous occupant's bite to a newly deployed player.
        return age>=0 && age<Haunting::spit+Haunting::flight &&
               g.time-age>=g.reports[id].started;
    }
    // Budget mode uses a 768-wide buffer. Shorten the range for a
    // small silhouette, but keep the detailed ribs under magnification.
    float visitorDetail(Visitor kind,int bufferHeight,float focal) const {
        if(kind!=Visitor::Kiln)return 15;
        const float projected=bufferHeight*focal*profile(kind).height*.5f;
        return quality?clamp(projected/128,15.f,45.f):clamp(projected/88,8.f,36.f);
    }
};
struct Vertex {
    V3 p, c, n;
    float material;
    V3 paint{};
    // Only the streamed mesh has a float material. Keep the low byte for
    // shading and shadows and use bit 8 for a rigid surface's rest position.
    static constexpr int anchored=256;
    void slide(V3 motion) {
        paint=p;
        p=p+motion;
        material+=anchored;
    }
};
struct Batch {
    float start, count, x, z, r, level;
    // The upper half of a tower is packed relative to a raised datum.
    // Preserve the two millimetre grid and the original six-float header.
    bool skyline() const {return level==3 || level==5;}
    float originY() const {return mapSize::batchOriginY(level);}
};
// Each state owns two independent LODs. Visible objects share a single
// dynamic draw, including the five UV-painted shells.
constexpr int findCount=surfaceItems+int(Pool::Body);
struct FindArt {
    // Read once from the same mesh as a floor container. A fitted seam
    // and hinge flags are needed only on the three worn luggage types.
    struct Tailoring {
        vector<V3> rim;
        vector<uint8_t> lid;
        void measure(Pool type,const vector<Vertex> &mesh);
    };
    struct Model { array<vector<Vertex>,2> detail; array<Tailoring,2> seams; };
    array<array<Model,2>,findCount> models;
    vector<uint8_t> pixels;
    void read(const string &path,bool comparisons=false);
    array<vector<Vertex>,frameCount> framesOnDisplay;
    void place(vector<Vertex> &out,int index,bool searched,bool far,V3 base,int axis,
               const Site *site=nullptr) const;
};
// Reusable closed shells sculpted in Blender. No skinning matrices are
// allocated for a dead animal, the joint palette is its physical pose.
struct Anatomy {
    enum Part { Mantle, Thigh, Tibia, Claw, Skull, Jaw, Palm, Collar, Bladder, Bell, Luggage, Hart, Coat, Cap, Boot, Cathode, Iris, Blade, Kiln, Ox, Knuckle, Ermine, Cocoon, Reliquary, Clapper, Parts };
    // Keep the Blender topology until drawing. Multiple ink facets
    // share positions and normals but retain independent colour and shade.
    static constexpr int maxPoints=2048;
    struct Point { V3 p, n; };
    struct Face { uint16_t index[3]; uint8_t color, shade; };
    struct Mesh { vector<Point> points; vector<Face> faces; };
    array<array<Mesh,2>,Parts> pieces;
    void read(const string &path);
    void fit(vector<Vertex> &out,Part piece,bool close,V3 p,V3 x,V3 y,V3 z,
             Color hide={.43f,.19f,.25f},Color tissue={.86f,.47f,.41f}) const;
    void limb(vector<Vertex> &out,Part piece,bool close,V3 a,V3 b,V3 pole,float w,float depth,
              Color hide={.43f,.19f,.25f}) const;
};
struct DeviceInspection {
    enum Mode { Assembled, Hands, Exploded };
    static constexpr float startYaw=pi/12, startPitch=pi/15;
    float yaw=startYaw,pitch=startPitch,spread=0;
    float zoom=1,panX=0,panY=0;
    Mode mode=Assembled;
    void reset() { yaw=startYaw; pitch=startPitch; zoom=1; panX=panY=0; }
    // Screen-relative pan keeps the point under the cursor fixed across
    // wheel steps. Returning to the fitted scale always recentres it.
    void pan(float x,float y) {
        const float limit=.5f*(zoom-1);
        panX=clamp(panX+x,-limit,limit);
        panY=clamp(panY+y,-limit,limit);
    }
    void magnify(float steps,float x=0,float y=0) {
        const float next=clamp(zoom*std::pow(1.22f,steps),1.f,3.5f);
        const float delta=next/zoom-1;
        zoom=next;
        pan((panX-x)*delta,(panY-y)*delta);
    }
    void turn(float x,float y) {
        yaw=std::remainder(yaw+x,2*pi);
        pitch=clamp(pitch+y,-1.55f,1.55f);
    }
    void advance(float dt) {
        const float target=mode==Exploded?1.f:0.f;
        spread+=clamp(target-spread,-dt*3.4f,dt*3.4f);
    }
};
struct Renderer {
    // Offsets into each saved body's triangle stream. A cloth panel, its
    // clasp and its lid are a single target even after the bag has fallen.
    using Luggage = array<array<size_t,2>,carriedBags>;
    struct LootFocus {
        V3 eye{}, line{};
        float depth=0;
        int index=-1, piece=-1, round=-1, district=-1;
        void begin(const Game &g,V3 from,V3 aim);
        bool hit(V3 a,V3 b,V3 c);
        void test(int box,const vector<Vertex> &mesh,size_t first,const Luggage *bags=nullptr);
        void test(int box,const vector<V3> &lid);
        int target(const Game &g) const;
    } lootFocus;
    vector<vector<V3>> lids;
#ifdef DC_FULL_DISTRICTS
    struct BootMesh {
        vector<Vertex> faces;
        float closed=-1.f;
        int round=-1;
    };
    vector<BootMesh> boots;
    void drawBoot(const Game &game, int index, const Site &site, const View &v, float distance);
#endif
    struct CoverTriangle {int16_t p[9];};
    struct CoverCell {unsigned begin=0,count=0;};
    vector<CoverCell> cover;
    // Keep one copy of each nearby triangle, even if it spans many cells.
    // Fixed pages are reusable by the web heap across district changes.
    struct SurfaceIndex {
        static constexpr unsigned pageSize=16384;
        vector<vector<CoverTriangle>> pages;
        vector<uint32_t> order;
        void clear() {pages.clear();order.clear();}
        void append(const CoverTriangle &t) {
            if(pages.empty() || pages.back().size()==pageSize)
                pages.emplace_back().reserve(pageSize);
            pages.back().push_back(t);
        }
        const CoverTriangle &operator[](unsigned i) const {
            const auto ref=order[i];
            return pages[ref/pageSize][ref%pageSize];
        }
    } coverData;
    void collectCover(const vector<uint8_t> &,size_t first,size_t total);
    void collectProp(const array<V3,3> &,int material);
    void addCover(const CoverTriangle &t);
    void indexCover(int area);
    void buildCover(const vector<uint8_t> &vertices,int area=-1);
    struct Seam { int site; BreachSurface floor; };
    vector<Seam> ruptures;
    BreachSurface waterCut,unplaced;
    const BreachSurface &breachSurface(Vec origin,WorldState bits,int site=-1);
    void blockOccluded();
    void readLids(int area,const vector<uint8_t> &vertices,size_t first=0,size_t total=0);
    Anatomy anatomy;
    FindArt finds;
    GLuint findMap=0;
    void placeFind(const Site &site,Find find,bool far);
    void placeFreight(const Site &site,bool open,bool stocked,bool far);
    void placeTin(const Site &site,bool open,bool stocked,bool far);
    void drawLoot(const Game &g,Vec q,const View &v,float focal);
    MotionBank motions;
    Impacts marks;
    struct Flinch { Vec kick{}; float elapsed=1; };
    array<Flinch,actors> flinches{};
    array<ActorRig,actors> rigs{};
    // Cosmetic emissions. Replay the two starts from a remote heave frame,
    // then leave each puddle where the stream landed, even after extraction.
    struct Spill {
        int owner=-1,began=0,burst=0,flight=0;
        V3 mouth{},hit{};
        Vec along{};
        static constexpr int sectors=24;
        array<V3,sectors> edge{};
    };
    struct EchoImage {
        int tick=-1, viewer=-1, round=-1;
        vector<Vertex> mesh;
    } echoImage;
    void drawEcho(const Game &g,int viewer,V3 camera);
    array<Spill,24> spills{};
    int spillNext=0,spillRound=0,spillTime=0,spillMap=-1;
    void emesis(const Game &game,int id,const View &view,V3 camera,bool puddles);
    array<WeaponCue,actors> handling{};
    array<SpentCase,40> casings{};
    void weaponEffects(const Game &g,float dt,int id);
    void drawCases(Vec eye);
    Gunfire gunfire(const Game &g,int id,const View &v,V3 eye,float focal,float cant);
    void fieldDevice(struct HumanPose &pose,const WeaponCue &cue,bool laser=false,bool detail=true);
    struct RailLight { V3 lens{},axis{}; int owner=-1; };
    bool railLight(const Game &g,int owner,Vec viewer,RailLight &out) const;
    void lampHaze(const Game &g,V3 camera,const RailLight &light);
    void drawLasers(const Game &g,int id,const View &v,V3 eye,float focal,float cant=0);
    struct Wake { Vec at{}; float elapsed=1, volume=0; bool flood=false; };
    array<Wake,8> wakes{};
    void waterSteps(WorldState bits);
    struct Fallen {
        Ragdoll pose{};
        int index = -2;
        int frame = -1, lastImpact=-1;
        Vec origin{};
        std::shared_ptr<HollowRagdoll> beast;
        std::shared_ptr<VisitorFall> visitor;
        vector<Vertex> rest;
        Luggage bags{};
        bool detailed=false;
        WorldState bits{};
    };
    array<Fallen,24> fallen{};
    atmosphere::Scene airFx;
    int fxRound = -1, fxArea = -1, fxTick = -1;
    void updateEffects(const Game &g, float dt, int id);
    void touchFallen(const Strike &s,WorldState bits);
    bool hasBody(int index) const;
    void drawFallen(Vec q);
    void thrownActor(const Actor &a,WorldState bits,Vec camera,bool firstPerson);
    void hollow(const Actor &a, float seconds, Vec camera, const HollowRagdoll *fallenBody,
                const WorldState *bits=nullptr);
    int displayWidth=0, displayHeight=0;
    // A scaled render target can lose a fractional row. Use the output
    // rectangle for the lens and culling, the actual buffer for texels.
    float displayAspect() const {
        return displayHeight>0 ? float(displayWidth)/displayHeight : float(width)/std::max(1,height);
    }
    GLuint film = 0;
    GLint filmAspect = -1;
    GLint filmSettings = -1, filmNight = -1, filmWound = -1, printStyle = -1, filmFocal = -1, filmUp = -1, filmEdges = -1;
    GLuint litterMap = 0, brushMap = 0, printMap = 0, wallMap = 0, spatterMap = 0;
    GLuint floorMap = 0;
    GLint filmDetail = -1, filmScale = -1;
    int anisotropy = 1, textureLimit = 4096, detailTier = 0;
    void setDetail(const View::Profile &profile);
    GLuint lodgeMap = 0, basinMap = 0;
    int lodgeTick = -1;
    array<int,actors> tellEnd{};
    int encounterFrame = -1, encounterRound = -1;
    GLint industrialFilm = -1;
    struct SlickMask {
        Vec end;
        WorldState bits;
        array<uint16_t,13> rows{};
        bool ready=false, whole=false;
    };
    array<SlickMask,boltCount> slick{};
    int outline=1;
    void finish(int w,int h,float time,int quality,float night,bool preview,V3 injury={},float focal=0,V3 up={},bool useFilm=true,bool industrial=false);
    GLuint program = 0, vao = 0, streamVao = 0, mesh = 0, stream = 0, textures[2]{}, fbo = 0, frame = 0, depth = 0;
    // The largest HUD head is 70 logical pixels at 2x. Keep a clear
    // margin for bilinear filtering and the widest ink stroke.
    struct Portrait {
        static constexpr int side=144;
        GLuint target=0, colour=0, depth=0, shader=0;
        GLint lens=-1;
        static bool fits(int w,int h) { return w<=side-4 && h<=side-4; }
        void init(const string &paint);
    } portrait;
    int width = 0, height = 0, draws = 0, tris = 0;
    string assetDir;
#ifndef DC_WEB
    studio::File studioMesh;
#endif
    struct Shadows {
        static constexpr int unit=11;
        static constexpr int poleUnit=12;
        PoleLights poles;
        LampHandoff handoff;
        GLuint poleDepth=0;
        int poleSide=0;
        float poleShare=0;
        GLuint program=0, depth=0, target=0;
        GLint transform=-1, tile=-1, source=-1, districtFaces=-1;
        int size=0, district=-1;
        Vec centre{}, slope{};
        V3 bulb{}, fixedBulb{};
        float gel=0;
        bool lit=false, moving=false, bulbCached=false;
    } shadows;
    void initShadows();
    void castShadows(const Game &g,const View &v,const DistrictRanges::Frustum &view,Vec strike,float flash,const float *lights,int vertices);
    int loaded = -1;
    void loadDistrict(int area,Vec start={});
    int geometrySlots=256; // 96 MiB, smaller packs stay fully resident.
    int rangeTriangles=512;
    DistrictPages pages;
    static constexpr Vec menuCamera{0,76};
    static constexpr float menuYaw=-.23f;
    void planPages(Vec at,int area,bool loading);
    int fetchPage(int id,bool prefetch);
    void warmPages(Vec at);
    void drawDistrict(int first,int count);
    vector<Batch> batches;
    DistrictRanges ranges;
    DistrictInstances props;
    bool propCutouts=false;
    DistrictVisibility sight;
    StreetIndex streetIndex;
    struct DistrictRun {int cell,first,count;};
    vector<DistrictRun> runs;
    GLuint propVao=0,propMesh=0,placements=0;
    struct Group {int first,count,copies;};
    vector<Group> groups;
    vector<DistrictInstances::Transform> transforms;
    struct BrushTouch { Vec root; float packed; };
    vector<BrushTouch> brushTouches;
    void gatherBrush(const Game &g);
    bool groupProps=true;
    void uploadProps(const vector<DistrictInstances::Vertex> &vertices);
    void submitProps();
    enum class PropPass { Colour, Shadow, NearPlants };
    template<class Inside> void drawProps(const Inside &inside,PropPass pass=PropPass::Colour) {
        groups.clear();
        transforms.clear();
        if(pass!=PropPass::NearPlants)for(const auto &m:props.models) {
            const auto start=transforms.size();
            for(const auto &copy:m.copies)
                if(inside(copy))transforms.push_back(copy.transform);
            const int n=int(transforms.size()-start);
            if(n)groups.push_back({m.first,m.count,n});
        }
        // All six presets submit exactly the same opaque plant silhouettes
        // as far as the district itself. No density limit or eye-relative
        // reseeding. Only large shrubs and long grass need a shadow caster.
        for(const auto &m:props.plants) {
            if(pass!=PropPass::Colour && m.material>155)continue;
            const auto start=transforms.size();
            for(const auto &patch:m.patches) {
                if(groupProps && !inside(patch))continue;
                for(int i=patch.first;i<patch.first+patch.count;++i) {
                    const auto &copy=m.copies[i];
                    if(!inside(copy))continue;
                    transforms.push_back(copy.transform);
                    if(m.material==154 && pass!=PropPass::Shadow) {
                        auto &t=transforms.back();
                        for(const auto &hit:brushTouches) {
                            if(std::abs(hit.root.x-t.at.x)<.002f && std::abs(hit.root.z-t.at.z)<.002f)
                                t.room=std::max(t.room,hit.packed);
                        }
                    }
                }
            }
            const int n=int(transforms.size()-start);
            if(n)groups.push_back({m.first,m.count,n});
        }
        if(!groups.empty())submitProps();
    }
    vector<Vertex> data;
    static constexpr int rainBudget[]{1560, 1728, 2016, 2352};
    array<V3, rainBudget[3]> rain;
    // Both native scene programs use the same texture units. Cache locations
    // per link so a turn across a marking never queries the driver.
    struct SceneInputs {
        GLint eye, rot, cant, res, lens, time, mode, flash, torch, flare, lights, coordScale, coordOrigin, night, vision, portable, cones, interior, aperture, fall, shaftHue, lodgeLive, showroom, thermal;
        GLint floorSampler=-1, floorDetail=-1, sceneDetail=-1, industrialLight=-1;
        GLint rainfallState = -1, floorScar = -1, ruptureRoots = -1, riftRoots = -1;
        GLint windFront=-1, squall=-1, strikeGlow=-1;
        GLint fogClock = -1, fogCount = -1, fogVolumes = -1, blackoutField = -1;
        GLint fogProfile = -1;
        GLint muzzleLight=-1, muzzleAxis=-1, muzzleDye=-1, muzzleCount=-1, muzzleBounds=-1;
        GLint tubeLevels = -1, cableArc = -1, mirrorLights = -1, garden = -1;
        GLint sky=-1, live=-1, direction=-1, lamp=-1, lampMix=-1;
        GLint poleCount=-1, poleBulbs=-1, poleAim=-1, poleOverlap=-1;
        GLuint id=0;
        void init(GLuint shader);
    } u{},complete{},solid{},apertures{};
    bool aperturesReady=false;
    bool splitPines() const {
        return solid.id && program==solid.id && loaded==mapSize::blackpine;
    }
    // Native opaque geometry can reject hidden pixels before shading them.
    // When the pines need the cutout program too, give both programs the
    // same frame inputs without querying the driver or rerunning simulation.
    template<class Set> void sceneUniforms(const Set &set) const {
        if(splitPines()){
            glUseProgram(complete.id);
            set(complete);
            glUseProgram(program);
        }
        set(u);
    }
    void bindScene(bool cutouts);
    void init(const string &dir);
    void devicePreview(const Kit &kit,const DeviceInspection &view,float left,float top,float w,float h,int selected=-1);
    static constexpr float previewLens = .849f;
    void outfitPreview(const Actor &actor,float time,int focus,float left,float top,float w,float h);
    void previewMesh(float left,float top,float w,float h,bool clothing=false);
    void manifestation(int id,int clip,float elapsed);
    void horrorStudy(int id,int clip,float elapsed);
    void visitor(const Actor &a,float t,Vec camera,const VisitorFall *body=nullptr,WorldState bits={},
                 Luggage *bags=nullptr,float detailRange=15);
    void horrorPreview(int id,int clip,float elapsed,float yaw,float left,float top,float w,float h);
    void preview(int outfit, Motion clip, float seconds, float yaw, float left, float top, float w, float h);
    void hollowPreview(const Game &game, const View &view, Hollow form, float yaw, float warning,
                       float left, float top, float w, float h);
    void initGeometry();
    void bind(GLuint id);
    void resize(int w, int h);
    void draw(int first, int count, GLenum type = GL_TRIANGLES);
    void flush(GLenum type = GL_TRIANGLES);
    void box(float x, float y, float z, float w, float h, float d, Color c, float mat = 0);
    void beam(V3 a, V3 b, float r, Color c, float mat = 0);
    void organ(V3 c, V3 scale, Color color, float mat, int density);
    void tendon(V3 a, V3 b, V3 c, float width, Color color, int steps);
    void horrors(const Game &g, Vec q,bool inside=false);
    void human(const Actor &a, float time, Vec camera, float struggle=0,Vec flinch={},float kicking=1,float phone=-1,
               const WeaponCue *weapon=nullptr,const ActorRig *rig=nullptr,bool legsOnly=false,bool fitting=false,vector<GarmentRange> *seams=nullptr,
               const WorldState *scene=nullptr,bool bustOnly=false);
    bool searchActor(const Actor &a,float phase,float base);
    void actor(const Actor &a, float time, Vec camera,const WorldState *bits=nullptr,const ActorRig *rig=nullptr);
    void receiveCall(const View &v,float raise,const struct Receiver &cradle,V3 eye,float focal,const wear::Sleeves &sleeves={});
    void device(const Player &p, const View &v,const Swing &swing,
                const Vault &vault={},V3 eye={},float focal=1.47f,const wear::Sleeves &sleeves={},
                const wear::Outfit &style={});
    void render(const Game &g, int id, View v, int w, int h);
};
void deviceModel(Renderer &r, const Kit &kit, int energy, bool optic, bool light);
GLuint shaders(string vert, string frag);
struct Glyph {
    float u, v, w, h, x, y, advance;
};
struct Typeface {
    array<Glyph, 128> glyph{};
    float sx = 1, sy = 1;
};
struct Flat {
    float x, y, u, v, r, g, b, a;
};
struct Ui {
    GLuint program = 0, buf = 0, vao = 0, atlas = 0;
    bool splitAtlas = false;
    float w = 1280, h = 720;
    Typeface display, body;
    const Typeface &typeface(const string &s) const;
    vector<Flat> data;
    IconAtlas icons{};
    float clipTop = 0, clipBottom = 720;
    void init(const string &dir);
    bool plate(int id, int view, float x, float y, float width, float height);
    int plateIndex=-1;
    string platePath;
    // The full district needs its own mip chain. Only the last sheet viewed
    // stays resident, and it shares the regular HUD vertex buffer.
    GLuint mapTexture=0;
    int mapArea=-1, mapFirst=-1;
    string mapDir;
    void mapSheet(int area,float x,float y,float width,float height,float u,float v,float du,float dv);
    void portrait(int id, float x, float y, float width, float height, float alpha = 1);
    void icon(Item k, float x, float y, float width, float height, bool turn = false, float alpha = 1,
              const Kit &kit = {});
    void quad(float x, float y, float width, float height, Color c, float alpha, float u, float v, float du,
              float dv, bool turn = false);
    void rect(float x, float y, float width, float height, Color c, float alpha = 1) {
        quad(x, y, width, height, c, alpha, 8.f / 1024, 484.f / 1024, 0, 0);
    }
    float measure(const string &s, float size) const;
    void text(float x, float y, const string &s, float size, Color c = white, float align = 0);
    void flush();
};
} // namespace dc
