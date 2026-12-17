#pragma once
#include "game.hpp"
#include "catalogue.hpp"
#include "motion.hpp"
#include "impacts.hpp"
#include "ragdoll.hpp"
#include "hollow.hpp"
#include <SDL3/SDL.h>
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#else
#define GL_GLEXT_PROTOTYPES 1
#include <SDL3/SDL_opengl.h>
#endif
namespace dc {
struct V3 {
    float x, y, z;
    V3 operator*(float s) const { return {x * s, y * s, z * s}; }
    V3 operator-(V3 b) const { return {x-b.x,y-b.y,z-b.z}; }
    V3 operator+(V3 b) const { return {x + b.x, y + b.y, z + b.z}; }
};
using Color = V3;
constexpr Color ink{.047f, .056f, .093f}, steel{.23f, .29f, .32f}, rust{.39f, .17f, .105f},
    gold{1, .47f, .13f}, blue{.15f, .95f, 1}, mint{.42f, .97f, .75f}, pink{1, .1f, .23f},
    white{.9f, .93f, .89f}, gray{.61f, .72f, .73f}, orange{1, .34f, .53f};
struct View {
    float time = 0, yaw = 0, pitch = 0, bob = 0, ads = 0, zoom = 2, flash = 0, flare = 0, hit = 0, hurt = 0;
    int quality = 1, ink = 1;
    bool optic = true, menu = true, lightning = true, film = true;
};
struct Vertex {
    V3 p, c, n;
    float material;
    V3 paint{};
};
struct Batch {
    float start, count, x, z, r, level;
};
// Each state owns two independent LODs. Visible objects share a single
// dynamic draw, including the five UV-painted shells.
constexpr int findCount=surfaceItems+int(Pool::Body);
struct FindArt {
    struct Model { array<vector<Vertex>,2> detail; };
    array<array<Model,2>,findCount> models;
    vector<uint8_t> pixels;
    void read(const string &path,bool comparisons=false);
    void place(vector<Vertex> &out,int index,bool searched,bool far,V3 base,int axis) const;
};
// Reusable closed shells sculpted in Blender. No skinning matrices are
// allocated for a dead animal, the joint palette is its physical pose.
struct Anatomy {
    enum Part { Mantle, Thigh, Tibia, Claw, Skull, Jaw, Palm, Collar, Bladder, Bell, Luggage, Hart, Coat, Cap, Boot, Parts };
    struct Corner { V3 p, n; uint8_t color, shade; };
    array<array<vector<Corner>,2>,Parts> pieces;
    void read(const string &path);
    void fit(vector<Vertex> &out,Part piece,bool close,V3 p,V3 x,V3 y,V3 z,
             Color hide={.43f,.19f,.25f},Color tissue={.86f,.47f,.41f}) const;
    void limb(vector<Vertex> &out,Part piece,bool close,V3 a,V3 b,V3 pole,float w,float depth,
              Color hide={.43f,.19f,.25f}) const;
};
struct Renderer {
    Anatomy anatomy;
    FindArt finds;
    GLuint findMap=0;
    void drawLoot(const Game &g,Vec q,const View &v,float focal);
    MotionBank motions;
    Impacts marks;
    struct Flinch { Vec kick{}; float elapsed=1; };
    array<Flinch,actors> flinches{};
    struct Fallen {
        Ragdoll pose{};
        int index = -2;
        int frame = -1, lastImpact=-1;
        Vec origin{};
        std::shared_ptr<HollowRagdoll> beast;
    };
    array<Fallen,24> fallen{};
    int fxRound = -1, fxArea = -1, fxTick = -1;
    void updateEffects(const Game &g, float dt, int id);
    void touchFallen(const Strike &s,WorldState bits);
    bool hasBody(int index) const;
    void drawFallen(Vec q);
    void hollow(const Actor &a, float seconds, Vec camera, const HollowRagdoll *fallenBody,
                const WorldState *bits=nullptr);
    int displayWidth=0, displayHeight=0;
    GLuint film = 0;
    GLint filmSettings = -1, filmNight = -1, filmWound = -1, printStyle = -1;
    GLuint brushMap = 0, printMap = 0, wallMap = 0, spatterMap = 0;
    GLuint lodgeMap = 0;
    int lodgeTick = -1;
    array<int,actors> tellEnd{};
    int encounterFrame = -1, encounterRound = -1;
    GLint fogCount = -1, fogVolumes = -1;
    struct SlickMask {
        Vec end;
        WorldState bits;
        array<uint16_t,13> rows{};
        bool ready=false, whole=false;
    };
    array<SlickMask,boltCount> slick{};
    int outline=1;
    void finish(int w,int h,float time,int quality,float night,bool preview,V3 injury={});
    GLuint program = 0, vao = 0, mesh = 0, stream = 0, textures[2]{}, fbo = 0, frame = 0, depth = 0;
    int width = 0, height = 0, draws = 0, tris = 0;
    string assetDir;
    int loaded = -1;
    void loadDistrict(int area);
    vector<Batch> batches;
    vector<Vertex> data;
    array<V3, 850> rain;
    struct {
        GLint eye, rot, res, lens, time, mode, flash, torch, flare, lights, coordScale, night, vision, portable, cones, interior, aperture, fall, shaftHue, lodgeLive;
    } u{};
    void init(const string &dir);
    void devicePreview(const Kit &kit, float yaw, float left, float top, float w, float h, int selected = -1);
    void previewMesh(float left, float top, float w, float h);
    void manifestation(int id,int clip,float elapsed);
    void horrorStudy(int id,int clip,float elapsed);
    void horrorPreview(int id,int clip,float elapsed,float yaw,float left,float top,float w,float h);
    void preview(int outfit, Motion clip, float seconds, float yaw, float left, float top, float w, float h);
    void hollowPreview(const Game &game, const View &view, Hollow form, float yaw, float warning,
                       float left, float top, float w, float h);
    void bind(GLuint id);
    void resize(int w, int h);
    void draw(int first, int count, GLenum type = GL_TRIANGLES);
    void flush(GLenum type = GL_TRIANGLES);
    void box(float x, float y, float z, float w, float h, float d, Color c, float mat = 0);
    void beam(V3 a, V3 b, float r, Color c, float mat = 0);
    void organ(V3 c, V3 scale, Color color, float mat, int density);
    void tendon(V3 a, V3 b, V3 c, float width, Color color, int steps);
    void horrors(const Game &g, Vec q);
    void human(const Actor &a, float time, Vec camera, float struggle=0,Vec flinch={});
    void actor(const Actor &a, float time, Vec camera,const WorldState *bits=nullptr);
    void device(const Player &p, const View &v,const Swing &swing);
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
