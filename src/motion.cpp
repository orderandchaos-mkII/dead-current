#include "render.hpp"
#include "render-trace.hpp"
#include "device-inspection.hpp"
#include "encounter-fx.hpp"
#include "archive.hpp"
#include <zlib.h>

namespace dc {
namespace {
struct Stream {
    gzFile f;
    ~Stream() {
        if (f)
            gzclose(f);
    }
    bool read(void *p, int size) const { return f && gzread(f, p, size) == size; }
    uint16_t count() const {
        uint16_t value = 0;
        return read(&value, 2) ? value : 0;
    }
    bool finish() {
        char sentinel = 0;
        bool done = gzread(f, &sentinel, 1) == 0 && gzeof(f);
        bool valid = gzclose(f) == Z_OK;
        f = nullptr;
        return done && valid;
    }
};
int16_t word(const uint8_t *p) {
    int16_t v;
    std::memcpy(&v, p, sizeof(v));
    return v;
}
} // namespace

bool MotionBank::load(const std::string &path) {
    ready = false;
    Stream in{gzopen(path.c_str(), "rb")};
    char header[4];
    if (!in.read(header, 4) || std::memcmp(header, "DCM1", 4))
        return false;
    for (unsigned i = 0; i < clips.size(); ++i) {
        size_t n = in.count();
        if (n != size_t(frameCount[i]))
            return false;
        clips[i].resize(n);
        if (!in.read(clips[i].data(), int(n * sizeof(Frame))))
            return false;
    }
    size_t bytes = 0;
    for (auto &m : meshes) {
        int n = in.count(), k = in.count();
        if (n <= 0 || n >= 8192 || k <= 0 || k >= 20000 || k % 3)
            return false;
        bytes += stride * n + 2 * k;
        if (bytes > 2u * 1024 * 1024)
            return false;
        m.vertices.resize(stride * n);
        m.indices.resize(k);
        if (!in.read(m.vertices.data(), stride * n) || !in.read(m.indices.data(), 2 * k))
            return false;
        for (int i = 0; i < n; i++) {
            auto p = &m.vertices[i * stride];
            if (p[12] > 1 || p[17] + p[18] + p[19] + p[20] != 255 || !(p[6] | p[7] | p[8]))
                return false;
            for (int j = 13; j <= 16; j++)
                if (p[j] >= 26)
                    return false;
        }
        for (auto ix : m.indices)
            if (ix >= n)
                return false;
    }
    ready = in.finish();
    return ready;
}

bool MotionBank::append(std::vector<Vertex> &out, int outfit, Motion clip, float seconds, float yaw,
                        V3 base) {
    V3 matrices[26*4];
    return unsigned(outfit)<outfits && sample(clip,seconds,yaw,matrices) && skin(out,outfit,matrices,base);
}
bool MotionBank::sample(Motion clip,float seconds,float yaw,V3 *matrices) const {
    if (!ready || !matrices || unsigned(clip) >= clips.size() ||
        !std::isfinite(seconds) || !std::isfinite(yaw))
        return false;
    const auto &frames = clips[unsigned(clip)];
    float f = std::fmod(std::max(0.f, seconds), duration(clip)) * 30.f;
    size_t index = size_t(f) % frames.size();
    float weight = f - std::floor(f);
    const auto &a = frames[index];
    const auto &b = frames[(index + 1) % frames.size()];
    float c = std::cos(yaw), s = std::sin(yaw);
    // Skin in model space. Turn all 26 matrices once, not each vertex.
    for (int i = 0; i < 26; i++) {
        for (int col = 0; col < 4; col++) {
            auto sample = [&](int row) {
                int j = col * 3 + row;
                return (a.joints[i].m[j] * (1 - weight) + b.joints[i].m[j] * weight) / 8192.f;
            };
            float x = sample(0), y = sample(1), z = sample(2);
            matrices[4*i+col] = {x * c + z * s, y, z * c - x * s};
        }
    }
    return true;
}
namespace {
void orthonormalize(V3 *m) {
    V3 x = V3::unit(m[0]);
    V3 z = V3::unit(V3::cross(x, m[1]));
    V3 y = V3::unit(V3::cross(z, x));
    m[0] = x;
    m[1] = y;
    m[2] = z;
}
V3 applyAffine(const V3 *m, V3 p) {
    return m[0] * p.x + m[1] * p.y + m[2] * p.z + m[3];
}
void blendJoint(const V3 *a, const V3 *b, float w, V3 *out) {
    for (int col = 0; col < 4; ++col)
        out[col] = a[col] * (1.f - w) + b[col] * w;
    orthonormalize(out);
}
} // namespace

bool MotionBank::blend(Motion a, float tA, Motion b, float tB, float alpha, float yaw, V3 *matrices) const {
    if (!ready || !matrices || !std::isfinite(alpha)) return false;
    const float w = clamp(alpha, 0.f, 1.f);
    if (w <= 0.f) return sample(a, tA, yaw, matrices);
    if (w >= 1.f) return sample(b, tB, yaw, matrices);
    V3 ma[26 * 4], mb[26 * 4];
    if (!sample(a, tA, yaw, ma) || !sample(b, tB, yaw, mb)) return false;
    for (int i = 0; i < 26; ++i)
        blendJoint(ma + 4 * i, mb + 4 * i, w, matrices + 4 * i);
    return true;
}

bool MotionBank::layer(Motion lower, float tLower, float legsYaw, Motion upper, float tUpper,
                       float torsoYaw, float headYaw, V3 *matrices) const {
    if (!ready || !matrices || !std::isfinite(legsYaw) || !std::isfinite(torsoYaw) || !std::isfinite(headYaw))
        return false;
    V3 lo[26 * 4], up[26 * 4], hd[26 * 4];
    if (!sample(lower, tLower, legsYaw, lo) || !sample(upper, tUpper, torsoYaw, up) ||
        !sample(upper, tUpper, headYaw, hd))
        return false;
    // Anchor upper body onto the lower clip's pelvis so waist/arms never detach.
    const V3 bindHip{0, .900f, -.068f};
    const V3 hipShift = applyAffine(lo + 4 * 1, bindHip) - applyAffine(up + 4 * 1, bindHip);
    const V3 bindHead{0, 1.531f, -.012f};
    const V3 headAnchor = applyAffine(up + 4 * 5, bindHead) + hipShift;
    const V3 headShift = headAnchor - applyAffine(hd + 4 * 5, bindHead);

    auto isUpper = [](int i) { return i == 3 || (i >= 10 && i <= 15) || (i >= 20 && i <= 25); };
    for (int i = 0; i < 26; ++i) {
        V3 *dst = matrices + 4 * i;
        if (i == 2) {
            // Spine bridges legsYaw and torsoYaw smoothly.
            V3 shifted[4]{up[4*i], up[4*i+1], up[4*i+2], up[4*i+3] + hipShift};
            blendJoint(lo + 4 * i, shifted, .5f, dst);
        } else if (i == 4) {
            // Neck bridges torsoYaw and headYaw smoothly.
            V3 tJoint[4]{up[4*i], up[4*i+1], up[4*i+2], up[4*i+3] + hipShift};
            V3 hJoint[4]{hd[4*i], hd[4*i+1], hd[4*i+2], hd[4*i+3] + headShift};
            blendJoint(tJoint, hJoint, .5f, dst);
        } else if (i == 5) {
            for (int col = 0; col < 3; ++col) dst[col] = hd[4*i+col];
            dst[3] = hd[4*i+3] + headShift;
        } else if (isUpper(i)) {
            for (int col = 0; col < 3; ++col) dst[col] = up[4*i+col];
            dst[3] = up[4*i+3] + hipShift;
        } else {
            for (int col = 0; col < 4; ++col) dst[col] = lo[4*i+col];
        }
    }
    return true;
}

V3 MotionBank::cameraAnchor(const V3 *matrices) {
    // Pelvis-stabilized eye anchor (Arma OFP2_ManSkeleton camera bone pattern):
    // vertical eye tracks Head height, horizontal sway damps toward Pelvis.
    const V3 headEye = applyAffine(matrices + 4 * 5, {0, 1.62f, 0});
    const V3 pelvis = applyAffine(matrices + 4 * 1, {0, .900f, -.068f});
    return {pelvis.x * .65f + headEye.x * .35f, headEye.y, pelvis.z * .65f + headEye.z * .35f};
}
bool MotionBank::skin(std::vector<Vertex> &out,int outfit,const V3 *matrices,V3 base){
    if(!ready || unsigned(outfit)>=outfits || !matrices || !std::isfinite(base.x) || !std::isfinite(base.y) || !std::isfinite(base.z))
        return false;
    for(int i=0;i<26*4;i++){
        V3 m=matrices[i];
        if(!std::isfinite(m.x)||!std::isfinite(m.y)||!std::isfinite(m.z))return false;
    }
    const auto &mesh=meshes[outfit];
    scratch.resize(mesh.vertices.size() / stride);
    for (size_t i = 0; i < scratch.size(); ++i) {
        auto p = &mesh.vertices[i * stride];
        float x = word(p) / 8192.f, y = word(p + 2) / 8192.f, z = word(p + 4) / 8192.f;
        float nx = int8_t(p[6]) / 127.f, ny = int8_t(p[7]) / 127.f, nz = int8_t(p[8]) / 127.f;
        V3 point = base, normal{};
        for (int j = 0; j < 4; ++j) {
            if (!p[j + 17])
                continue;
            const V3 *m=matrices+4*p[j+13];
            float w = p[j + 17] / 255.f;
            point = point + (m[0] * x + m[1] * y + m[2] * z + m[3]) * w;
            normal = normal + (m[0] * nx + m[1] * ny + m[2] * nz) * w;
            if (p[j + 17] == 255)
                break;
        }
        float rr = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z;
        normal = normal * (1 / std::sqrt(std::max(.000001f, rr)));
        scratch[i] = {point, {p[9] / 255.f, p[10] / 255.f, p[11] / 255.f}, normal, float(p[12]),{x,y,z}};
    }
    const size_t start = out.size();
    out.resize(start + mesh.indices.size());
    for (size_t i = 0; i < mesh.indices.size(); i++)
        out[start + i] = scratch[mesh.indices[i]];
    return true;
}
} // namespace dc

namespace dc {
namespace {
constexpr float previewLens = Renderer::previewLens;
struct DeviceBounds {
    float left = 1.e6f, right = -1.e6f, top = -1.e6f, bottom = 1.e6f;
    void include(V3 p) {
        left = std::min(left, p.x);
        right = std::max(right, p.x);
        bottom = std::min(bottom, p.y);
        top = std::max(top, p.y);
    }
};
// Device meshes use +Z along the body and +Y up. Orbit the same assembled
// geometry that is drawn in the field, leaving the pigment in local space.
DeviceBounds prepareDevice(Renderer &r,const Kit &kit,const DeviceInspection &view,float w,float h,int selected) {
    auto &data=r.data;
    const bool held=view.mode==DeviceInspection::Hands && view.spread==0;
    const auto parts=fit::inspect(r,kit,{},{},held);
    if(data.empty())return {};
    fit::separate(data,kit,parts,view.spread);

    // Match the web inspector's left-facing home view, including its
    // underside rotation. The native depth buffer faces the other way.
    const float up=std::cos(view.pitch),tilt=std::sin(view.pitch);
    const float c=std::cos(view.yaw),s=std::sin(view.yaw);
    const auto turn=[&](V3 p) {
        float z=p.z*s-p.x*c;
        return V3{-p.z*c-p.x*s,up*p.y-tilt*z,tilt*p.y+up*z};
    };
    // A Glass lens is part of its optic. An unmodified magazine is still
    // a physical part even when the extension socket in the kit is empty.
    const bool active=selected>=0 && selected<partCount && frameSlot(kit.frame,selected);
    fit::Range chosen{};
    if(active) {
        if(selected==3 && kit.has(Glass))chosen=parts[0];
        else if(selected==coilSlot || kit.parts[selected]!=None)chosen=parts[selected];
        else if(selected==9)chosen=parts[fit::Feed];
    }
    V3 low=data.front().p,high=low;
    for(const auto &v:data) {
        low={std::min(low.x,v.p.x),std::min(low.y,v.p.y),std::min(low.z,v.p.z)};
        high={std::max(high.x,v.p.x),std::max(high.y,v.p.y),std::max(high.z,v.p.z)};
    }
    const V3 shift=(low+high)*-.5f;
    float radius=.001f,height=.001f,depth=.001f;
    DeviceBounds focus;
    for(size_t i=0;i<data.size();i++) {
        auto &v=data[i];
        const V3 p=v.p+shift;
        const float d=std::hypot(p.x,p.z);
        v.p=turn(p);
        v.n=turn(v.n);
        radius=std::max(radius,d);
        height=std::max({height,std::abs(v.p.y),std::abs(p.y)*.98f+d*.21f});
        depth=std::max(depth,std::abs(v.p.z));
        if(chosen.first<chosen.last) {
            const bool highlight=i>=chosen.first && i<chosen.last;
            if(highlight)focus.include(v.p);
            if(v.material!=1)v.c=highlight?v.c*.66f+mint*.47f:v.c*.81f;
        }
    }
    // A bare socket gets a small locator on the actual mounting surface.
    if(active && chosen.first==chosen.last) {
        V3 anchor=fit::pin(kit.frame,selected);
        if(selected==2 && kit.has(Lance))anchor.z+=fit::extension;
        const auto centre=turn(anchor*.001f+shift);
        constexpr V3 marker{.024f,.024f,0};
        focus.include(centre-marker);
        focus.include(centre+marker);
    }
    // Keep a fixed yaw envelope and make room for the selection corners.
    const float scale=view.zoom*std::min((w-18)/radius,(h-18)/height)/(previewLens*h);
    const float zScale=std::min(scale,1.93f/depth);
    const float origin=2*view.panX*w/(previewLens*h);
    const float baseline=1.04f+(.072f-2*view.panY)/previewLens;
    for(auto &v:data)v.p={v.p.x*scale+origin,v.p.y*scale+baseline,v.p.z*zScale};
    if(focus.left>focus.right)return {};
    return {focus.left*scale+origin,focus.right*scale+origin,focus.top*scale+baseline,focus.bottom*scale+baseline};
}

// Bracket the selected module even while it turns behind the casing.
void moduleCorners(vector<Vertex> &out, DeviceBounds bounds, float h) {
    if (bounds.left > bounds.right)
        return;
    float px = 2.f / (previewLens * h);
    auto bar = [&](float x, float y, float w, float d) {
        float z = 1.97f;
        V3 a{x, y, z}, b{x + w, y, z}, c{x + w, y + d, z}, e{x, y + d, z};
        for (auto p : {a, b, c, c, e, a})
            out.push_back({p, mint * .86f, {0, 0, 1}, 1});
    };
    for (float x : {-1.f, 1.f})
        for (float y : {-1.f, 1.f}) {
            float l = (x < 0 ? bounds.left : bounds.right) + x * px * 4;
            float t = (y < 0 ? bounds.bottom : bounds.top) + y * px * 4;
            bar(l, t, -x * px * 8, -y * px * 2);
            bar(l, t, -x * px * 2, -y * px * 8);
        }
}
} // namespace

void Renderer::devicePreview(const Kit &kit,const DeviceInspection &view,float left,float top,float w,float h,int selected) {
    if(!program || displayWidth<=0 || displayHeight<=0 || w<=18 || h<=18 ||
       !std::isfinite(view.yaw+view.pitch+view.spread+view.zoom+view.panX+view.panY) ||
       !isFrame(kit.frame) || !kit.valid() || !data.empty())
        return;
    auto focus=prepareDevice(*this,kit,view,w,h,selected);
    moduleCorners(data, focus, h);
    previewMesh(left, top, w, h);
}

void Renderer::preview(int outfit, Motion clip, float seconds, float yaw, float left, float top, float w,
                       float h) {
    if (!program || displayWidth <= 0 || displayHeight <= 0 || w <= 0 || h <= 0 || !motions.available())
        return;
    if (!motions.append(data, outfit, clip, seconds, yaw, {}))
        return;
    previewMesh(left, top, w, h);
}

void Renderer::hollowPreview(const Game &game, const View &view, Hollow form, float yaw, float warning,
                             float left, float top, float w, float h) {
    if (!program || displayWidth<=0 || displayHeight<=0 || w<=0 || h<=0 || !data.empty() ||
        form>Canker || !std::isfinite(yaw+view.time+warning))
        return;
    const int frame=int(std::fmod(std::max(0.f,view.time),86400.f)/tick);
    Actor subject{};
    subject.faction=2;
    subject.look=uint8_t((form<<4) | (warning>=0 ? 4 : 0));
    subject.yaw=pi+yaw;
    if (warning>=0) {
        subject.look|=quarrySeen;
        subject.animate(Gesture::Coil,warning);
    } else {
        subject.speed=gaitTable[form].roam;
        subject.stride=uint8_t(int(64*(frame*tick)*subject.speed/gaitTable[form].stride)&63);
    }
    constexpr Vec eye{0,4};
    hollow(subject,frame*tick,eye,nullptr);
    if (warning>=0)
        EncounterFx(*this,game,view,eye).signalAt(subject,frame,clamp(warning,0.f,1.f),false);

    // A constant fit for the entire stride and all rotations prevents the
    // frame from breathing with the tendrils. Leave space above Halo's crown.
    float centre=form==Halo ? 1.56f : 1.35f;
    float halfHeight=form==Halo ? 1.74f : 1.52f;
    float scale=.92f/previewLens*std::min(w/(h*1.53f),1/halfHeight);
    auto tilt=[](V3 p){ return V3{p.x,.99281f*p.y-.11971f*p.z,.11971f*p.y+.99281f*p.z}; };
    for (auto &v:data) {
        v.p=tilt(v.p+V3{0,-centre,0})*scale;
        v.p.y+=1.04f+.072f/previewLens;
        v.n=tilt(v.n);
    }
    previewMesh(left,top,w,h);
}

void Renderer::horrorPreview(int id,int clip,float elapsed,float yaw,float left,float top,float w,float h) {
    if (!program || !data.empty() || !folio::creature(id) || !std::isfinite(elapsed+yaw) ||
        clip<0 || clip>3 || w<=0 || h<=0) return;
    horrorStudy(id,clip,std::max(0.f,elapsed));
    // Fixed framing. A long arm, an antenna or a trailing ticket must not
    // make the entire animal jump in size as it enters the foreground.
    constexpr float full[]={4.91f,5.1f,2.55f,3.43f,2.47f,3.37f,0,4.32f,2.66f,2.62f,4.1f,2.93f};
    constexpr float width[]={3.46f,5.53f,2.18f,3.43f,2.15f,3.34f,0,5.94f,2.17f,2.06f,3.41f,3.22f};
    const float half=full[id-9]*.5f;
    const float scale=.89f/previewLens*std::min(w/(h*.5f*width[id-9]),1/half);
    if (id==12) yaw-=.64f;
    const float c=std::cos(yaw), s=std::sin(yaw);
    auto rotate=[&](V3 v) {
        float z=v.z*c-v.x*s;
        return V3{v.x*c+v.z*s,v.y*.9968f-z*.08f,z*.9968f+v.y*.08f};
    };
    for (auto &v:data) {
        V3 p=rotate(v.p-V3{0,half,0});
        v.p={p.x*scale,p.y*scale+1.04f+.072f/previewLens,p.z*scale*.73f};
        v.n=rotate(v.n);
    }
    previewMesh(left,top,w,h);
}

void Renderer::outfitPreview(const Actor &actor,float time,int focus,float left,float top,float w,float h) {
    if(!program || displayWidth<=0 || displayHeight<=0 || !data.empty() || w<=0 || h<=0)return;
    trace::next(trace::Pose);
    // Draw the very same procedural pieces as a remote player. The
    // neutral fitting pose exposes the chest, cuffs and front pockets.
    const bool lower=focus==wear::Boots || focus==wear::Trousers;
    const bool full=focus<0;
    const bool head=!full && (focus<=wear::Mask || focus==wear::Face || focus==wear::Hair);
    const bool face=focus==wear::Face || focus==wear::Hair;
    // A square face crop starts above 1.31 m in the standing fitting
    // pose. Keep the torso, sleeves, straps and head fully animated.
    const bool bust=face && w>=h && !actor.pose && !actor.jump && !actor.speed;
    human(actor,time,{},0,{},1,-1,nullptr,nullptr,lower,true,nullptr,nullptr,bust);
    const float centre=full?.96f:face?1.613f:head?1.59f:focus==wear::Boots?.264f:
                       focus==wear::Trousers?.49f:focus==wear::Coat?.967f:focus==wear::BackTool?1.395f:1.238f;
    const float height=full?1.024f:face?.283f:head?.389f:focus==wear::Boots?.412f:
                       focus==wear::Trousers?.544f:focus==wear::Coat?.777f:focus==wear::BackTool?.652f:.487f;
    const float halfWidth=full?.52f:face?.222f:head?.269f:focus==wear::Boots?.398f:.459f;
    const float scale=.966f/previewLens*std::min(w/(h*halfWidth),1/height);
    if(!full) {
        // The portrait camera is orthographic. Skip whole triangles
        // outside the crop before uploading the stream. A face picker
        // otherwise sends six complete bodies to GL every frame.
        const float extent=1.001f/(scale*previewLens),half=extent*w/h;
        size_t kept=0;
        for(size_t i=0;i<data.size();i+=3) {
            const V3 a=data[i].p,b=data[i+1].p,c=data[i+2].p;
            if(std::max({a.y,b.y,c.y})<centre-extent || std::min({a.y,b.y,c.y})>centre+extent ||
               std::max({a.x,b.x,c.x})<-half || std::min({a.x,b.x,c.x})>half)continue;
            if(kept!=i)std::copy_n(data.data()+i,3,data.data()+kept);
            kept+=3;
        }
        data.resize(kept);
    }
    bool clothing=true;
    for(auto &v:data) {
        const int m=int(v.material+.1f);
        clothing&=m==0 || m==1 || m==3 || m==13 || m==14 || m==110;
        V3 p=v.p-V3{0,centre,0};
        v.p={p.x*scale,p.y*scale+1.04f+.072f/previewLens,p.z*std::min(2.5f,scale)};
    }
    previewMesh(left,top,w,h,clothing);
}

void Renderer::previewMesh(float left,float top,float w,float h,bool clothing) {
    if (!program || displayWidth <= 0 || displayHeight <= 0 || w <= 0 || h <= 0 || data.empty())
        return;
    trace::next(trace::Portrait);
    float scale = displayHeight / 720.f;
    // Keep the same sampling rate on every preset. Only large inspections
    // borrow the resolved scene. A head never reopens the full raid target.
    float supersample = std::min({float(width) / w, float(height) / h, 2.f});
    int pw = std::max(1, int(w * supersample)), ph = std::max(1, int(h * supersample));
    const bool small=Portrait::fits(pw,ph);
    glBindFramebuffer(GL_FRAMEBUFFER,small ? portrait.target : fbo);
    glViewport(0, 0, pw, ph);
    if(small)glDisable(GL_SCISSOR_TEST);
    else {
        glEnable(GL_SCISSOR_TEST);
        glScissor(0, 0, pw, ph);
    }
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if(!small)glDisable(GL_SCISSOR_TEST);
    if(clothing){
        glUseProgram(portrait.shader);
        glBindVertexArray(streamVao);
        glBindBuffer(GL_ARRAY_BUFFER,stream);
        glUniform2f(portrait.lens,previewLens*h/w,previewLens);
    }else{
        glUseProgram(program);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D,textures[0]);
        bind(stream);
        glUniform1i(u.mode,4);
        glUniform2f(u.lens,previewLens*h/w,previewLens);
    }
    flush();
    glDisable(GL_DEPTH_TEST);
    glViewport(int(left * scale), int((720 - top - h) * scale), int(w * scale), int(h * scale));
    finish(pw, ph, 0, -1, 0, true);
    glViewport(0, 0, displayWidth, displayHeight);
    trace::next(trace::Hud);
}
} // namespace dc
