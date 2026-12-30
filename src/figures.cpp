#include "render.hpp"
#include "human-pose.hpp"
#include "coat-sleeve.hpp"

// The standalone bind exporter records the start of each garment or rigid
// fitting. A live fall can also request these ranges for its own gear.
#ifndef DC_BIND_OUTFITS
#define DC_ZONE(label, arg) do { if(seams)seams->push_back({GarmentRange::label,float(arg),data.size()}); } while(false)
#endif

namespace dc {
namespace {
// Pose in actor-local metres. X is across, Y is up, positive Z is forward.
// The complete silhouette joins the existing dynamic batch in one pass.
constexpr V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
constexpr Color tar{.035f, .031f, .063f}, rubber{.115f, .102f, .148f}, enamel{.9f, .84f, .68f},
    canvas{.57f, .38f, .225f}, tape{1, .055f, .31f}, teal=wear::issueCloth[0], navy{.215f, .239f, .43f};
constexpr Color berry{.677f, .071f, .167f}, brass{.89f, .507f, .183f};
V3 sub(V3 a, V3 b) {
    return a + b * -1;
}
V3 cross(V3 a, V3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
V3 unit(V3 v) {
    return v * (1 / std::sqrt(std::max(1e-16f, v.x * v.x + v.y * v.y + v.z * v.z)));
}
V3 between(V3 a, V3 b, float t) {
    return a * (1 - t) + b * t;
}

struct Figure {
    Renderer &out;
    vector<GarmentRange> *seams=nullptr;
    int finish=0;
    void headPart(GarmentRange::Part part) {
        if(seams)seams->push_back({part,0,out.data.size()});
    }
    // The frame can tuck under a cuff or brim. The crown and the ear
    // pads stay attached to the skull when the glasses are swapped.
    struct FaceFit {
        int lens;
        float radius() const {
            return lens==wear::Dock?.054f:lens==wear::Furnace?.047f:lens==wear::Courier?.041f:0;
        }
        float frame() const {return lens==wear::Dispatch?.047f:.04f;}
        float seal() const {return -(lens?std::max(frame(),radius()*.97f):.051f)-.005f;}
    };
    void tri(V3 a, V3 b, V3 c, V3 n, Color col, float mat = 0) {
        for (auto v : {a, b, c})
            out.data.push_back({v, col, n, mat});
    }
    void panel(V3 a, V3 b, V3 c, V3 d, Color col, float mat = 0) {
        V3 n = unit(cross(sub(b, a), sub(d, a)));
        tri(a, b, c, n, col, mat);
        tri(c, d, a, n, col, mat);
    }
    void patch(V3 p, V3 side, V3 up, Color col, float mat = 0) {
        panel(sub(sub(p, side), up), sub(p + side, up), p + side + up, sub(p, side) + up, col, mat);
    }
    // A tapered section with either a bevelled or a square profile. Overlapping
    // joints hide the ends of the cloth. Exposed ends get explicit caps.
    void wrap(V3 a, V3 b, float wa, float wb, float depth, Color col, bool bevel, int caps = 0) {
        const V3 axis = unit(sub(b, a));
        const V3 f = unit(cross(std::abs(axis.x) < .91f ? X : Z, axis)), s = cross(axis, f);
        constexpr Vec edges[] = {{-.5f, 1}, {.5f, 1},   {1, .5f},   {1, -.5f},
                                 {.5f, -1}, {-.5f, -1}, {-1, -.5f}, {-1, .5f}};
        constexpr Vec square[] = {{-1, 1}, {1, 1}, {1, -1}, {-1, -1}};
        const Vec *points = bevel ? edges : square;
        const int count = bevel ? 8 : 4;
        auto offset = [&](Vec p) { return s * p.x + f * (p.z * depth); };
        const V3 pivot = offset(points[count - 1]);
        V3 last = pivot;
        for (int i = 0; i < count; i++) {
            V3 next = offset(points[i]);
            const float light = std::min(1.12f, .83f + .23f * next.z - .18f * next.x);
#ifdef DC_BIND_OUTFITS
            // Extra rings let the cloth interpolate across shoulders, ribs and knees.
            const V3 d = sub(b, a);
            const int n = author::rings(std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z));
            const V3 l = a + last * wa, r = a + next * wa, endL = b + last * wb, endR = b + next * wb;
            for (int j = 0; j < n; ++j) {
                const float t = float(j) / n, u = float(j + 1) / n;
                panel(between(l, endL, t), between(r, endR, t), between(r, endR, u), between(l, endL, u),
                      col * light);
            }
#else
            panel(a + last * wa, a + next * wa, b + next * wb, b + last * wb, col * light);
#endif
            if (i > 0 && i < count - 1) {
                if (caps & 1)
                    tri(a + pivot * wa, a + next * wa, a + last * wa, axis * -1, col * .5f);
                if (caps & 2)
                    tri(b + pivot * wb, b + last * wb, b + next * wb, axis, col * 1.13f);
            }
            last = next;
        }
    }
    void block(V3 p, V3 s, V3 u, V3 f, Color col) {
        patch(p + f, s, u, col);
        patch(sub(p, f), s * -1, u, col * .68f);
        patch(p + s, f * -1, u, col * .75f);
        patch(sub(p, s), f, u, col * .63f);
        patch(p + u, s, f * -1, col * 1.1f);
        patch(sub(p, u), s, f, col * .42f);
    }

    // Loft an asymmetric section in metres. Offset and cant push the folds
    // away from perfect rotational symmetry. Only the close model uses it.
    struct Band {
        float height, width, depth;
        float shift = 0, lean = 0, cant = 0, tone = 1, lift = 0;
    };
    // Eight stations keep the side seams and the centres of the front and
    // back in place. The diagonals sit slightly proud to keep the cloth full
    // between them. Reserve the finer rim for the face, brim and goggles.
    static constexpr Vec octagon[] = {
        {0, 1}, {.73f, .73f}, {1, 0}, {.73f, -.73f},
        {0, -1}, {-.73f, -.73f}, {-1, 0}, {-.73f, .73f}};
    static constexpr Vec rim[] = {
        {0, 1},  {.5f, .8660254f},   {.8660254f, .5f},   {1, 0},  {.8660254f, -.5f}, {.5f, -.8660254f},
        {0, -1}, {-.5f, -.8660254f}, {-.8660254f, -.5f}, {-1, 0}, {-.8660254f, .5f}, {-.5f, .8660254f}};
    template <int sides = std::size(octagon)>
    void mould(V3 p, V3 across, V3 up, Color col, std::initializer_list<Band> rings, int caps = 0,
               const Vec (&profile)[sides] = octagon) {
        const V3 front = cross(across, up);
        V3 start[sides], prev[sides], row[sides], radial[sides];
        int r = 0;
        float shade = 1;
        for (const Band &band : rings) {
            const V3 center = p + up * band.height + across * band.lean + front * band.shift;
            for (int i = 0; i < sides; i++) {
                const auto t = profile[i];
                row[i] = center + across * (band.width * t.x) + front * (band.depth * t.z) +
                         up * (band.cant * t.x + band.lift * clamp(t.z * 1.42f, 0.f, 1.f));
                if (!r) {
                    start[i] = row[i];
                    radial[i] = across * t.x + front * t.z;
                }
            }
            if (r) {
                for (int i = 0, j = sides - 1; i < sides; j = i++) {
                    V3 a = prev[j], b = prev[i], c = row[i], d = row[j];
                    const V3 n = unit(cross(sub(b, a), sub(d, a)));
                    // Preserve the broad light breaks, but soften their borders.
                    const V3 left = unit(n + radial[j] * .85f), right = unit(n + radial[i] * .85f);
                    const Color dye = col * (.89f + .118f * profile[i].z - .086f * profile[j].x);
                    const Vertex A{a, dye * shade, left, 0}, B{b, dye * shade, right, 0},
                        C{c, dye * band.tone, right, 0}, D{d, dye * band.tone, left, 0};
                    out.data.insert(out.data.end(), {A, B, C, C, D, A});
                }
            }
            std::copy_n(row, sides, prev);
            shade = band.tone;
            ++r;
        }
        for (int i = 1; i < sides - 1; ++i) {
            if (caps & 1)
                tri(start[0], start[i + 1], start[i], up * -1, col * .51f);
            if (caps & 2)
                tri(prev[0], prev[i], prev[i + 1], up, col * shade);
        }
    }

    // A broken patch of undercoat with an exposed lip on one edge.
    void chip(V3 p, V3 s, V3 u, Color dark = tar) {
        const V3 n = unit(cross(s, u));
        tri(p + s * -1, p + u * -.35f, p + s * .58f + u, n, dark);
        tri(p + u * -.35f, p + s, p + s * .58f + u, n, dark * .73f);
        tri(p + s * -1, p + s * -.27f + u * .14f, p + s * .25f + u * .91f, n, enamel * .94f);
        tri(p + u * -.55f, p + u * -.72f + s * .44f, p + u * -1 + s * .16f, n, dark);
    }

    // Cut a tapered fold into a triangle of the garment itself. Using
    // its own edges keeps the two strokes registered through a deep bend.
    void crease(V3 tip,V3 across,V3 along,Color dye,float length) {
        const V3 x=across-tip,y=along-tip,n=unit(cross(x,y));
        auto at=[&](float u,float v){return tip+x*u+y*v+n*.0014f;};
        tri(at(.014f,.042f),at(length,.108f),at(.08f,.18f),n,dye*.67f+tar*.09f);
        if(finish>=2)
            tri(at(.03f,.218f),at(length*.86f,.13f),at(.1f,.26f),n,dye*.97f+enamel*.095f);
        if(finish>=3)
            tri(at(.02f,.342f),at(.048f,.292f),at(.418f,.194f),n,dye*.71f);
    }

    // A folded black gasket, painted bezel, smoked glass and a hard reflection.
    void optic(V3 p, V3 across, V3 up, Color glaze, Color edging, float radius, float aspect) {
        const V3 front = cross(across, up);
        const float w = radius, h = w * aspect;
        mould(p, across, front, edging,
              {{-.061f, w * .93f, h * .91f, 0, 0, 0, .31f},
               {-.004f, w, h, 0, 0, 0, 1.18f},
               {0, w * .81f, h * .83f}}, 0, rim);
        const V3 center = p + front * .003f;
        for (int i = 0, j = 11; i < 12; j = i++) {
            auto edge = [&](int k, float scale) {
                return center + across * (rim[k].x * w * scale) + up * (rim[k].z * h * scale);
            };
            V3 a = edge(j, .82f), b = edge(i, .82f), c = edge(i, .68f), d = edge(j, .68f);
            panel(b, a, d, c, tar);
            tri(center, d, c, front, glaze, 1);
        }
        const V3 mark = center + front * .002f + up * (h * .16f) + across * (-.22f * w);
        tri(mark + across * (w * .12f), mark + across * (-.19f * w), mark + up * (h * .344f), front, white,
            1);
        patch(mark + across * (w * .31f) + up * (h * .18f), across * (w * .044f), up * (h * .071f), white,
              1);
    }

    // Follow the curved visor in four broad segments. Keep its outline
    // continuous even when the face is seen in profile.
    void visor(V3 p, V3 up, V3 facing, float width, float halfHeight, float inset, Color color,
               float mat = 0, float depth = 0, float corner = 0,bool glass=false) {
        auto point = [&](float x) { return p + X * (width * x) + facing * (-x * x * inset); };
        const V3 rear=facing*depth;
        V3 prev=point(-1),a=up*(halfHeight-corner);
        for(int j=1;j<=4;++j) {
            const V3 next=point(-1+j*.5f);
            const V3 b=up*(j==4?halfHeight-corner:halfHeight);
            panel(prev-a,next-b,next+b,prev+a,color,mat);
            if(glass && finish) {
                // The skyline reflection crosses all four facets. Break
                // its edges into hard steps towards the temples.
                auto reflection=[&](float t,float h) {
                    return between(prev,next,t)+between(a,b,t)*h+facing*.00123f;
                };
                const Color dark=color*.53f+ink*.16f;
                panel(reflection(0,-.96f),reflection(1,-.96f),reflection(1,-.44f+.08f*j),
                      reflection(0,-.52f+.08f*j),dark);
                if(j==2 || j==4) {
                    const auto light=white*.71f+color*.25f;
                    panel(reflection(.09f,-.24f),reflection(.24f,-.24f),
                          reflection(.69f,.91f),reflection(.34f,.91f),light);
                    if(finish>=2)panel(reflection(.36f,-.23f),reflection(.424f,-.23f),
                          reflection(.862f,.91f),reflection(.77f,.91f),light*.87f);
                }
                if(finish>=3) {
                    const V3 lip=facing*.0006f;
                    tri(reflection(.07f,-.81f)+lip,reflection(.76f,-.77f)+lip,
                        reflection(.14f,-.67f)+lip,facing,gray);
                }
            }
            if(depth>0) {
                panel(prev+a,next+b,next+b-rear,prev+a-rear,color*.86f);
                panel(next-b,prev-a,prev-a-rear,next-b-rear,color*.58f);
                if(j==1)panel(prev-a,prev+a,prev+a-rear,prev-a-rear,color*.7f);
                if(j==4)panel(next+b,next-b,next-b-rear,next+b-rear,color*.7f);
            }
            prev=next;
            a=b;
        }
    }

    void pressureCap(V3 head, V3 up, V3 front) {
        const V3 axis = head + front * .01f;
        mould(axis, X, up, enamel,
              {{-.133f, .146f, .145f, 0, 0, 0, .54f},
               {-.107f, .174f, .174f, 0, 0, 0, .81f},
               {-.084f, .172f, .168f},
               {.076f, .166f, .165f},
               {.103f, .164f, .164f, 0, 0, 0, 1.16f},
               {.136f, .135f, .135f, -.003f, 0, 0, 1.04f},
               {.151f, .09f, .091f, -.005f}},
              3, rim);
        const V3 plate = axis + front * .174f + up * -.004f;
        visor(plate + front * -.003f, up, front, .128f, .04f, .051f, steel);
        visor(plate, up, front, .12f, .031f, .047f, tar);
        visor(plate + front * .003f, up, front, .095f, .007f, .03f, tape, 1);
        for (float s : {-1.f, 1.f}) {
            const V3 rim = axis + X * (s * .123f) + front * .108f;
            const V3 tang = X * .013f + front * (-.019f * s);
            patch(rim, tang * .213f, up * .092f, canvas * .62f);
            for (float h : {-.086f, .078f}) {
                const V3 stud = rim + up * h + front * .009f;
                patch(stud, tang * .58f, up * .012f, tar);
                patch(stud + front * .003f + up * .002f, tang * .35f, up * .007f, steel);
            }
            V3 post = axis + X * (.052f * s) + up * .153f;
            wrap(post + up * -.018f, post + up * .027f, .013f, .011f, 1, rubber, false, 2);
            const V3 stud = axis + front * .162f + up * .114f + X * (s * .046f);
            patch(stud, X * .008f, up * .008f, rubber);
        }
        wrap(axis + up * .178f + X * -.056f, axis + up * .178f + X * .056f, .012f, .012f, 1, tar, true, 3);
        chip(plate + up * .066f + X * -.047f + front * -.013f, X * .017f + front * .005f, up * .023f,
             rust * .62f);
        chip(plate + up * -.069f + X * .077f + front * -.024f, X * .012f + front * -.008f, up * .013f);
        chip(plate + up * .047f + X * .012f, X * .008f, up * .014f);
    }

    // One continuous shell from cheek to crown. The front arc closes at the
    // brow, leaving the optics and respirator clear. A returned fabric edge
    // joins the mask inside the hood so the temple stays covered in profile.
    void rainHood(V3 head, V3 sight, V3 crown, Color coat, bool close) {
        struct Row { float y, radius, rear, edge, reach, shift, tint; };
        constexpr Row rows[] = {
            {-.16f,.212f,.223f,.129f,.094f,-.009f,.68f},
            {-.115f,.216f,.213f,.151f,.106f,-.004f,.94f},
            { .003f,.189f,.206f,.141f,.132f,-.002f,.80f},
            { .038f,.184f,.198f,.129f,.149f, .002f,1.04f},
            { .062f,.174f,.188f,.074f,.176f, .006f,1.14f},
            { .081f,.167f,.181f,    0,.185f, .01f,.88f},
            { .154f,.132f,.149f,    0,.14f, .016f,1.10f},
            { .212f,.065f,.092f,    0,.074f, .012f,1.18f}
        };
        const int n=close?7:4;
        const V3 apex=head+crown*.224f+X*.01f+sight*-.02f;
        auto face=[&](V3 a,V3 b,V3 c,Color color,float sign){
            if(sign<0)std::swap(b,c);
            tri(a,b,c,unit(cross(sub(b,a),sub(c,a))),color);
        };
        for(float s:{1.f,-1.f}){
            V3 prev[8],edge{},lining{};
            for(int j=0;j<8;++j){
                const auto &r=rows[j];
                if(!close && j==7)continue;
                const float start=std::asin(r.edge/r.radius);
                V3 row[8];
                for(int i=0;i<=n;++i){
                    float t=start+(pi-start)*float(i)/n;
                    float dx=i==n?0.f:std::sin(t);
                    float dz=std::cos(t);
                    float z=dz*(dz>0?r.reach/std::cos(start):r.rear);
                    float wrinkle=close?.008f*std::sin(t*6.f+j*.31f)*dx:0.f;
                    row[i]=head+X*(r.shift+s*dx*(r.radius+wrinkle))+
                           crown*(r.y+.009f*s*dx)+sight*z;
                    if(j&&i){
                        Color paint=coat*(r.tint*(i==1?.92f:1.f-.058f*i));
                        face(prev[i-1],prev[i],row[i],paint,s);
                        face(row[i],row[i-1],prev[i-1],paint,s);
                        if(finish && i==1 && j<6) {
                            const V3 lift=sight*.002f+X*(.0015f*s);
                            const V3 a=prev[0]+lift,b=row[0]+lift;
                            const V3 c=between(prev[0],prev[1],.15f)+lift;
                            const V3 d=between(row[0],row[1],.15f)+lift;
                            face(a,c,d,coat*.51f,s);
                            face(d,b,a,coat*.6f,s);
                            if(finish>=2)
                                face(between(a,b,.22f),between(c,d,.18f),between(a,b,.41f),enamel*.84f,s);
                        }
                    }
                }
                if(j<=5){
                    // Roll the opening back behind the temple and filter
                    // before returning it to the face liner.
                    const V3 lip=row[0]+sight*(j<2?.007f:.011f)+X*(-s*r.edge*.031f);
                    const V3 inner=row[0]-sight*.092f-X*(s*r.edge*(j<4?.047f:.29f))-crown*(j>3?.012f:0);
                    if(j){
                        if (close) {
                            face(edge,prev[0],row[0],coat*1.21f,s);
                            face(edge,row[0],lip,coat*1.13f,s);
                        }
                        face(lining,close?edge:prev[0],close?lip:row[0],coat*.36f,s);
                        face(lining,close?lip:row[0],inner,coat*.43f,s);
                    }
                    edge=lip;
                    lining=inner;
                }
                if(!j){
                    const V3 bottom=head+crown*rows[0].y;
                    for(int i=1;i<=n;++i)face(bottom,row[i],row[i-1],coat*.38f,s);
                    face(bottom,row[0],bottom+sight*.107f+X*r.shift,coat*.38f,s);
                }
                std::copy_n(row,n+1,prev);
            }
            for(int i=1;i<=n;++i)face(prev[i-1],prev[i],apex,coat*1.19f,s);
        }
    }

    void rainHat(V3 head,V3 sight,V3 crown,Color coat) {
        // The sou'wester hangs over the ears and neck. Only the front
        // rolls back over the brow, with a lower drip edge on one side.
        const V3 hat=head-sight*.012f;
        mould(hat,X,crown,coat,
              {{.018f,.129f,.141f, .004f,-.004f,-.004f,.46f,.041f},
               {.004f,.264f,.216f, .006f,-.012f,-.024f,.45f,.037f},
               {.017f,.263f,.218f, .005f,-.012f,-.023f,1.06f,.037f},
               {.043f,.228f,.209f,     0,-.006f,-.014f,.76f,.03f},
               {.081f,.146f,.154f,     0, .011f, .004f,1.14f,.012f},
               {.106f,.139f,.143f,-.014f, .007f, .006f,.61f},
               {.164f,.101f,.117f,-.018f, .025f, .006f,1.17f},
               {.187f,.047f,.058f,-.011f, .034f,     0,.9f}},2,rim);
        const V3 peak=hat+crown*.073f+sight*.207f;
        chip(peak-X*.049f-sight*.007f,X*.019f+sight*.005f,crown*.007f-sight*.012f,rust);
        chip(peak+X*.086f-sight*.018f-crown*.011f,X*.022f-sight*.006f,crown*.008f-sight*.009f);
        const V3 span=hat+crown*.127f+sight*.119f;
        patch(span,X*.018f,crown*.027f-sight*.015f,coat*.6f);
        patch(span+X*.004f+sight*.003f,X*.003f,crown*.027f-sight*.015f,enamel);
    }

    // Keep the Lamplighter's paired optics and the Mire Runner's rose pane
    // independently replaceable. The same seats drive the distant silhouettes.
    void rainMask(V3 head,V3 sight,V3 crown,bool mire,bool lenses,bool mask,bool close,bool detail,bool liner=true) {
        const V3 face=head+sight*.141f;
        if(liner && close)
            mould(head,X,crown,rubber,{{-.135f,.079f,.117f,.013f},{-.079f,.126f,.139f},
                  {.009f,.136f,.138f},{.102f,.098f,.097f,-.006f}},1);
        else if(liner)
            wrap(head-crown*.132f,head+crown*.097f,.101f,.104f,1,rubber,true,1);
        const V3 eye=face;
        headPart(GarmentRange::Eyewear);
        if(lenses && mire) {
            const V3 pane=eye+sight*.019f;
            visor(pane,crown,sight,.13f,.048f,.054f,tar,0,detail?.028f:0,.013f);
            visor(pane+sight*.004f,crown,sight,.119f,.041f,.046f,tape*.72f,1,0,.012f,true);
            if(close) {
                for(float s:{-1.f,1.f}) {
                    const V3 glass=pane+X*(s*.052f)-sight*.003f;
                    const V3 side=X*.006f-sight*(.003f*s);
                    patch(glass,side,crown*.04f-X*.014f+sight*(.006f*s),berry);
                    patch(glass+X*.017f+sight*(.002f-.007f*s),side*.4f,
                          crown*.038f-X*.014f+sight*(.006f*s),orange,1);
                }
                tri(pane+sight*.009f,pane+sight*.009f-crown*.044f+X*.026f,
                    pane+sight*.009f-crown*.044f-X*.026f,sight,rubber);
            }
        } else if(lenses) {
            for(float s:{-1.f,1.f}) {
                const V3 x=unit(X+crown*(.15f*s)),y=cross(sight,x);
                const V3 lens=eye+X*(s*.061f)+sight*.029f;
                const Color glow{.313f,.91f,.398f};
                if(close)optic(lens,x,y,glow,steel*1.39f,.056f,.79f);
                else {
                    wrap(lens-sight*.061f,lens,.056f,.052f,.84f,tar,true,2);
                    patch(lens+sight*.002f,x*.036f,y*.028f,glow,1);
                }
            }
        }
        if(!mask)return;
        headPart(GarmentRange::Respirator);
        const V3 valve=face-crown*.102f;
        if(close)
            mould(valve,X,sight,tar,{{-.064f,.105f,.045f},{.011f,.076f,.044f},{.053f,.041f,.038f}},2);
        else
            wrap(valve-sight*.062f,valve+sight*.043f,.078f,.045f,.57f,tar,detail,2);
        // Preserve the offset, oversized cartridge on the marsh respirator.
        for(float s:{-1.f,1.f}) {
            const bool big=mire && s<0;
            const float r=big?.045f:.035f;
            const V3 tip=valve+X*(s*(big?.089f:.078f))+sight*(big?.061f:.043f);
            const V3 axis=unit(sight+X*(s*.44f));
            if(!close) {
                wrap(tip-axis*.086f,tip,.032f,r,1,big?canvas:steel,detail,2);
                continue;
            }
            const V3 across=cross(crown,axis);
            mould(tip,across,axis,big?canvas:steel,
                  {{-.093f,.034f,.034f},{-.052f,r,r},{-.021f,r*1.07f,r*1.07f,0,0,0,1.52f},
                   {0,r*.92f,r*.92f}},2);
            for(int i=-1;i<=1;++i)
                patch(tip+axis*.003f+across*(i*r*.36f),across*(r*.094f),crown*(r*(i?.51f:.69f)),tar);
        }
        if(close)for(int i=-1;i<=1;++i)
            patch(valve+sight*.055f+crown*(i*.016f),X*.028f,crown*.003f,canvas);
    }

    void dome(V3 head, V3 sight, V3 crown, float radius, Color fabric, bool helmet, bool patrol,
              bool marsh) {
        mould(head, X, crown, rubber,
              {{-.135f, .084f, .101f},
               {-.064f, radius * .91f, radius * .99f},
               {.03f, radius, radius}},
              1);
        const float brim = radius * (marsh ? 1.56f : patrol ? 1.315f : 1.17f);
        const V3 cap = head + sight * -.012f;
        mould(cap, X, crown, fabric,
              {{.018f, brim, brim * 1.06f, 0, -.005f, .008f, .49f},
               {.034f, brim, brim * 1.06f, 0, -.005f, .008f, 1.17f},
               {.061f, radius * 1.025f, radius * 1.124f, 0, 0, .003f, .76f},
               {.114f, radius * .889f, radius * .946f},
               {.154f, radius * .598f, radius * .698f, 0, .005f},
               {.171f, radius * .248f, radius * .39f, -.003f, .008f}},
              3, rim);
        const V3 peak = cap + sight * (brim * 1.06f) + crown * .032f;
        if (helmet && !patrol) {
            const V3 stripe = peak + X * -.039f + sight * -.005f;
            const V3 ridge = cap + X * -.037f + crown * .112f + sight * (radius * .933f);
            const V3 tip = cap + X * -.026f + crown * .158f + sight * (radius * .62f);
            const V3 trim = X * .015f + sight * .004f;
            const V3 mid = cap + X * -.04f + crown * .065f + sight * (radius * 1.105f);
            panel(sub(stripe, trim), stripe + trim, mid + trim, sub(mid, trim), tape);
            panel(sub(mid, trim), mid + trim, ridge + trim, sub(ridge, trim), tape);
            panel(sub(ridge, trim), ridge + trim, tip + trim, sub(tip, trim), tape * .93f);
            chip(ridge + sight * .005f, X * .009f, crown * .011f + sight * -.007f, rust);
        }
        chip(cap + X * .065f + sight * (radius * .925f) + crown * .088f, X * .016f + sight * -.004f,
             crown * .012f + sight * -.007f);
        const V3 band = head + sight * (radius + .018f) + crown * -.011f;
        visor(band, crown, sight, .122f, .054f, .058f, tar);
        for (float side : {-1.f, 1.f}) {
            V3 ear = head + X * (radius * side) + crown * -.035f;
            wrap(ear + X * (-.036f * side), ear + X * (.019f * side), .068f, .057f, 1.08f, steel, true, 2);
            patch(ear + X * (.021f * side), sight * (-side * .021f), crown * .029f, tar);
            optic(band + X * (side * .053f) + sight * .022f, X, crown, patrol ? tape * .78f : mint, steel,
                  .049f, .93f);
        }
    }

    // The sleeve bunches just above the elbow, tapering back into a round
    // shoulder. A staggered cuff gives the silhouettes a relaxed weight.
    void sleeve(V3 elbow,V3 shoulder,Color coat,float side,bool bulky,bool cape,int armDetail) {
        const V3 d=shoulder-elbow,up=unit(d),across=unit(cross(up,cross(X,up)));
        const float length=std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
        const float r=bulky?.124f:.105f;
        // Cut the stripe from the same two sloped rings as the outside
        // of the sleeve. A uniform cylinder floats off a tapered sleeve.
        auto stripe=[&](V3 root,Band a,Band b) {
            auto edge=[&](float t) {
                auto mix=[&](float u,float v){return u+(v-u)*t;};
                return Band{mix(a.height,b.height),mix(a.width,b.width)+.002f,
                            mix(a.depth,b.depth)+.002f,mix(a.shift,b.shift),
                            mix(a.lean,b.lean),mix(a.cant,b.cant)};
            };
            if(armDetail==wear::Armband && side<0)
                mould(root,across,up,tape,{edge(.253f),edge(.556f)});
            if(armDetail==wear::RescueBand) {
                mould(root,across,up,enamel,{edge(.034f),edge(.103f)});
                mould(root,across,up,tape,{edge(.146f),edge(.315f)});
            }
            if(!finish || side>0 || b.height-a.height<.067f)return;
            // A woven service patch curves from the front to the side
            // of the upper arm, just above the optional armband.
            const V3 front=cross(across,up);
            auto patchPoint=[&](float u,float v,float lift=.002f) {
                const Band band=edge(.59f+.344f*v);
                const float x=(u-1)*.73f,z=.73f+.27f*u;
                return root+up*(band.height+band.cant*x)+across*(band.lean+band.width*x)+
                       front*(band.shift+band.depth*z+lift);
            };
            auto badge=[&](float from,float to,Color dye,float lift) {
                panel(patchPoint(.13f,from,lift),patchPoint(.86f,from,lift),
                      patchPoint(.86f,to,lift),patchPoint(.13f,to,lift),dye);
            };
            badge(0,1,coat*.33f+tar*.46f,.001f);
            badge(.81f,.94f,brass,.0022f);
            for(int j=0;j<(finish>=2?2:1);++j) {
                const float h=.08f+.33f*j;
                for(float s:{-1.f,1.f}) {
                    const float end=.5f+s*.266f;
                    panel(patchPoint(end,h,.0026f),patchPoint(.5f,h+.18f,.0026f),
                          patchPoint(.5f,h+.312f,.0026f),patchPoint(end,h+.13f,.0026f),enamel);
                }
            }
            if(finish>=3)for(int i=0;i<4;++i) {
                const float x=.176f+i*.168f;
                panel(patchPoint(x,.036f,.0026f),patchPoint(x+.084f,.036f,.0026f),
                      patchPoint(x+.084f,.079f,.0026f),patchPoint(x,.079f,.0026f),gray);
            }
        };
        const Band joint{.107f,r*1.03f,r*.97f,-.009f,.004f,-side*.013f,1.09f};
        const Band top{length,r*.919f,r*.89f,-.015f,0,-side*.022f,1.12f};
        mould(elbow,across,up,coat,
              {{-.012f,.089f,.087f,0,0,0,.55f},
               {.037f,r*.99f,r,0,side*.006f,side*.018f,.91f},
               {.069f,r*.81f,r*.87f,.007f,-side*.003f,side*.023f,.66f},
               joint,top,{length+.043f,r*.62f,r*.68f,-.016f,-side*.013f}},2);
        if(cape) {
            const V3 edge=elbow+up*(length*.283f);
            const Band seam{.058f,.137f,.154f,-.019f,0,-side*.02f,.79f};
            const Band shoulderSeam{length*.7f,.122f,.132f,-.027f};
            mould(edge,across,up,coat,
                  {{0,.151f,.158f,-.014f,0,-side*.041f,.5f},
                   {.016f,.155f,.161f,-.014f,0,-side*.04f,1.21f},
                   seam,shoulderSeam,{length*.918f,.072f,.087f,-.023f}},3);
            stripe(edge,seam,shoulderSeam);
        } else stripe(elbow,joint,top);
    }

    void pauldron(V3 pad, V3 shoulder, float side, bool stripes) {
        const V3 d = sub(shoulder, pad), up = unit(d), across = unit(cross(up, cross(X, up)));
        const float h = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        const V3 front = cross(across, up);
        mould(pad, across, up, enamel,
              {{-.009f, .139f, .146f, 0, 0, 0, .26f},
               {.009f, .143f, .153f, 0, 0, 0, .91f},
               {h * .65f, .137f, .146f},
               {h + .029f, .113f, .121f, -.005f, 0, -side * .009f, 1.16f},
               {h + .055f, .073f, .076f, -.012f}},
              3);
        if (stripes) {
            for (float y : {.044f, .097f}) {
                auto mark = [&](float x) {
                    return pad + across * x + up * (y + x * .31f) + front * (.159f - std::abs(x) * .255f);
                };
                for (int i = -1; i < 1; ++i) {
                    const V3 a = mark(.071f * i), b = mark(.071f * (i + 1));
                    patch(between(a, b, .5f), sub(b, a) * .5f, up * .016f, tape);
                }
            }
        }
        const V3 rim = pad + front * .155f + up * .017f;
        chip(rim + across * (.016f * side), across * .014f, up * .011f);
        for (float x : {-.064f, .064f}) {
            const V3 rivet = rim + across * x + front * -.017f;
            patch(rivet, across * .008f, up * .008f, tar);
            patch(rivet + front * .001f + up * .001f, across * .004f, up * .005f, steel);
        }
    }

    void scarf(V3 neck, V3 up, V3 front, float width, Color color, bool warden) {
        if (warden) {
            mould(neck, X, up, rubber,
                  {{-.108f, .224f, .195f, -.008f, 0, 0, .6f},
                   {-.069f, .261f, .217f},
                   {-.032f, .247f, .236f},
                   {.018f, .235f, .222f},
                   {.034f, .243f, .231f, 0, 0, 0, 1.7f},
                   {.063f, .238f, .224f},
                   {.079f, .196f, .181f}},
                  2);
            return;
        }
        const float w = width * 1.056f;
        mould(neck, X, up, color,
              {{-.083f, w * .84f, .174f, .003f, 0, 0, .62f},
               {-.026f, w * 1.012f, .186f, 0, -.01f, .027f, .91f},
               {.002f, w * .97f, .196f, .006f, 0, .033f, 1.26f},
               {.019f, w * .89f, .182f, .01f, 0, .026f, .69f},
               {.068f, w * 1.101f, .187f, .009f, 0, -.029f, 1.03f},
               {.082f, w * 1.064f, .174f, .006f, 0, -.026f, 1.29f},
               {.055f, w * .56f, .106f, .004f, 0, -.009f, .81f}},
              2);
        const V3 base = neck + front * .209f + X * .01f;
        const V3 flap = base + X * -.117f + up * .085f + front * -.028f;
        const V3 seam = base + X * .132f + up * .044f + front * -.025f;
        tri(base + up * -.073f, flap, base + X * -.015f + up * .023f, front, color * 1.2f);
        tri(base + up * -.061f, seam, base + up * .021f, front, color * .7f);
        patch(base + up * -.013f + front * .002f, X * .012f, up * .017f, canvas);
        patch(base + up * -.009f + front * .004f, X * .006f, up * .007f, enamel);
    }

    // Cloth rings share their vertices and normals across each seam. This keeps
    // the illustrated light boundary continuous as a knee passes through it.
    // For a leg the heights are measured along the bone, not world-up.
    template <int rows>
    void cloth(V3 p, V3 across, V3 up, Color tint, const Band (&bands)[rows], bool leather = false,
               bool reinforced = false, int caps = 3) {
        const V3 front = cross(across, up);
        constexpr int sides = std::size(octagon);
        Vertex rings[rows][sides]{};
        int k = 0;
        for (const auto &b : bands) {
            V3 centre = p + up * b.height + across * b.lean + front * b.shift;
            for (int i = 0; i < sides; i++) {
                float x = octagon[i].x, z = octagon[i].z;
                if (leather) {
                    // Broad toe with a narrower heel and a rolled sole.
                    x *= 1.f + .31f * (1 - std::abs(x)) + .065f * z;
                    z *= 1.f + .23f * (1 - std::abs(z));
                }
                auto &v = rings[k][i];
                v.p = centre + across * (x * b.width) + front * (z * b.depth) + up * (b.cant * x);
                v.c = (reinforced && z > .74f && k < 3 ? enamel * .69f : tint) *
                      (b.tone * (.914f + .071f * z - .024f * x));
            }
            k++;
        }
        for (int j = 0; j < rows; j++)
            for (int i = 0; i < sides; i++) {
                auto &v = rings[j][i];
                const V3 tangent = sub(rings[j][(i + 1) % sides].p, rings[j][(i + sides - 1) % sides].p);
                V3 along{};
                if (j)
                    along = unit(sub(v.p, rings[j - 1][i].p));
                if (j + 1 < rows)
                    along = along + unit(sub(rings[j + 1][i].p, v.p));
                v.n = unit(unit(cross(tangent, along)) +
                           (across * octagon[i].x + front * octagon[i].z) * (leather ? .13f : .21f));
            }
        for (int j = 1; j < rows; j++)
            for (int i = 0, q = sides - 1; i < sides; q = i++) {
                auto &a = rings[j - 1][q], &b = rings[j - 1][i], &c = rings[j][i], &d = rings[j][q];
                out.data.insert(out.data.end(), {a, b, c, c, d, a});
                if(finish && !leather && (i==1 || i==4 || i==5 || !i) && (j==2 || j==3)) {
                    if((j+i)%2)crease(a.p,b.p,c.p,a.c,.712f);
                    else crease(c.p,d.p,a.p,c.c,.85f);
                }
                if(finish>=2 && leather && j==2 && (i==0 || i==1 || i==4 || i==5)) {
                    const auto n=unit(a.n+b.n)*.001f;
                    panel(between(a.p,d.p,.63f)+n,between(b.p,c.p,.63f)+n,
                          between(b.p,c.p,.76f)+n,between(a.p,d.p,.76f)+n,steel*.74f);
                }
            }
        for (int i = 1; i < sides - 1; i++) {
            if (caps & 1)
                tri(rings[0][0].p, rings[0][i + 1].p, rings[0][i].p, up * (-1), tint * .49f);
            if (caps & 2)
                tri(rings[rows - 1][0].p, rings[rows - 1][i].p, rings[rows - 1][i + 1].p, up, tint * .66f);
        }
    }

    void trousers(V3 knee, V3 socket, Color fabric, float side, bool pocketed) {
        const V3 d = sub(socket, knee), up = unit(d), across = unit(cross(up, cross(X, up)));
        const float h = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        // Beneath the long coats, keep the knee and seat and leave out the
        // folded pocket area. Both cuts meet the same padded knee gusset.
        const Band cuff{-.048f, .078f, .084f, -.009f, 0, 0, .54f};
        const Band seam{h * .017f, .091f, .094f, -.008f, 0, side * .004f, .67f};
        const Band fold{h * .197f, .116f, .118f, -.005f, .003f * side, side * .012f, 1.04f};
        const Band thigh{h * .69f, .116f, .133f, .003f, 0, side * .003f, .967f};
        const Band seat{h + .012f, .102f, .117f, 0, 0, 0, .56f};
        if (!pocketed) {
            cloth(knee, across, up, fabric, {cuff, seam, fold, thigh, seat});
            return;
        }
        // The maximum difference in cant between two seams is smaller than
        // their spacing on the shortest thigh. No overlaid wedge decals.
        cloth(knee, across, up, fabric,
              {cuff, seam, fold,
               {h * .263f, .109f, .113f, -.005f, 0, side * .005f, .78f},
               {h * .34f, .118f, .122f, .001f, 0, -side * .011f, 1.02f},
               thigh,
               {h * .864f, .112f, .131f, 0, 0, side * .007f, .83f},
               seat});
        const V3 f = cross(across, up), outer = across * side;
        // A tailored side seam and a stitched bellows pocket. Large cloth
        // folds come from the cut, small scuffs from the paint shader.
        const V3 pocket = knee + d * .578f + outer * .111f + f * .008f;
        const V3 tangent = f * (-side);
        block(pocket, tangent * .073f, up * .084f, outer * .017f, fabric * .78f);
        patch(pocket + outer * .018f + up * .044f, tangent * .076f, up * .032f, fabric * .99f);
        patch(pocket + outer * .02f + up * .008f, tangent * .017f, up * .026f, rubber);
        patch(pocket + outer * .021f + up * .001f, tangent * .009f, up * .007f, canvas);
    }

    void boot(V3 foot, float side, bool pale, bool guard, float pitch = 0.f, float yaw = 0.f,
              const wear::Outfit *style=nullptr) {
        // The sole rolls heel-to-toe around the ankle pitch and follows legsYawDelta.
#ifdef DC_BIND_OUTFITS
        const V3 right = X;
        const V3 up = Y;
        (void)side;
        (void)pitch;
        (void)yaw;
#else
        V3 right = unit(X + Z * (-.157f * side));
        if (std::abs(yaw) > 1e-4f) {
            const float cy = std::cos(yaw), sy = std::sin(yaw);
            right = unit({right.x * cy + right.z * sy, 0.f, right.z * cy - right.x * sy});
        }
        const V3 fwd = unit(cross(right, Y));
        const V3 up = std::abs(pitch) > 1e-4f ? unit(Y * std::cos(pitch) + fwd * std::sin(pitch)) : Y;
#endif
        const float floor = -.104f;
        const V3 start = foot + up * floor;
        // Match the two welt rings exactly, including when the toes flex.
        // Only the floor and ankle need end caps.
        Band welt{.036f, .081f, .146f, .056f};
        cloth(start, right, up, tar, {{0, .076f, .14f, .055f}, {.013f, .082f, .148f, .056f}, welt},
              true, false, 1);
        welt.tone = .53f;
        const bool styled=style && style->line(wear::Boots);
        cloth(start, right, up, styled?wear::dyed(*style,wear::Boots):style?wear::bootCloth[style->original(wear::Boots)]:
              pale ? canvas * .88f : rubber * 1.21f,
              {welt,
               {.064f, .078f, .141f, .056f},
               {.083f, .073f, .132f, .049f, 0, 0, 1.09f},
               {.113f, .071f, .098f, .018f},
               {.144f, .068f, .079f, .002f, 0, 0, .75f},
               {.175f, .069f, .076f, 0, 0, 0, .85f}},
              true, pale || guard, 2);
        if(styled) {
            const int boot=style->line(wear::Boots);
            const V3 forward=unit(cross(right,up));
            const V3 toe=start+forward*.137f+up*.072f;
            const V3 tread=boot==wear::Furnace?steel:wear::palettes[boot].contrast;
            mould(toe,right,up,tread,{{-.032f,.074f,.076f},{.003f,.072f,.072f},
                  {.022f,.056f,.053f,-.011f,0,0,1.12f}},3);
            for(int j=0;j<4;++j) {
                V3 p=start+forward*(.153f-.074f*j)+up*.023f+right*(.071f*side);
                patch(p,forward*.018f,up*.009f,steel*.63f);
            }
        }
    }

    void gaiter(V3 foot, V3 knee, Color fabric, bool climber, float side, int trousers) {
        auto &data=out.data;
        const V3 d = sub(knee, foot), up = unit(d), across = unit(cross(up, cross(X, up))),
                 f = cross(across, up);
        const float h = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        DC_ZONE(Shin, side);
        cloth(foot, across, up, fabric,
              {{-.01f, .064f, .074f, 0, 0, 0, .63f},
               {.058f, .067f, .077f, .002f},
               {h * .314f, .064f, .073f, 0, 0, .005f * side, .79f},
               {h * .425f, .074f, .083f, -.005f, 0, .005f * side, 1.08f},
               {h * .61f, .086f, .096f, -.013f, 0, 0, .96f},
               {h * .852f, .076f, .082f, -.004f, 0, .004f * side, .68f},
               {h, .081f, .082f, -.003f, 0, 0, .61f}});
        DC_ZONE(Calf, side);
        const V3 strap = foot + d * .456f + f * (-.007f);
        const auto webbing=trousers?wear::palettes[trousers].trim*.76f:climber?tape*.73f:tar;
        wrap(strap, strap + up * .04f, .079f, .084f, 1.11f, webbing, true);
        V3 buckle = strap + up * .021f + f * .089f + across * (side * .023f);
        patch(buckle, across * .023f, up * .014f, canvas);
        patch(buckle + f * .002f, across * .015f, up * .007f, rubber);
        // Each tie follows the surface of the shin instead of floating in a
        // fixed world plane when the ankle bends.
        for (int j = 0; j < 4; j++)
            for (float sign : {-1.f, 1.f}) {
                V3 lace = foot + d * (.175f + .061f * j) + f * (.077f + sign * .0008f);
                patch(lace, across * .032f + up * (sign * .011f), up * .0038f,
                      climber ? berry : steel * .91f);
            }
    }

    void kneecap(V3 knee, V3 foot, V3 socket, Color guard, bool covered, float side) {
        auto &data=out.data;
        const V3 up = unit(unit(sub(knee, foot)) + unit(sub(socket, knee)));
        const V3 across = unit(cross(up, cross(X, up))), f = cross(across, up);
        const V3 centre = knee + f * .066f;
        DC_ZONE(Knee, side);
        (void)side;
        // A padded gusset fills the bend between the two limbs even at the
        // deepest crouch. The hard shell follows their angle bisector.
        cloth(
            knee, across, up, rubber,
            {{-.083f, .077f, .08f}, {-.048f, .091f, .089f}, {.029f, .096f, .093f}, {.076f, .089f, .084f}});
        if (covered)
            return;
        mould(centre, across, up, guard,
              {{-.079f, .047f, .025f, 0, 0, 0, .56f},
               {-.05f, .074f, .044f, .006f},
               {.024f, .079f, .048f, .008f},
               {.066f, .064f, .039f, .002f},
               {.077f, .041f, .022f, 0}},
              3);
        const V3 front = centre + f * .057f;
        for (int i = -1; i <= 1; i++)
            patch(front + across * (i * .022f) + f * (-.0055f * std::abs(i)),
                  across * .004f + f * (-.002f * i), up * (i ? .018f : .026f), rubber);
    }

    // The split centre front travels with the leg. The back seam has identical
    // positions on both sides, so the tails can move without a gap at the spine.
    V3 greatcoat(const HumanPose &pose, V3 belt, V3 knee, V3 foot, float side, Color fabric, bool warden,
                 float drift, float reach,int cut,bool player) {
        constexpr int segments = 10, rows = 6;
        constexpr float path[segments + 1] = {0, .12f, .335f, .526f, .788f, 1.16f, 1.54f,
                                              1.87f, 2.21f, 2.66f, pi};
        constexpr float dye[segments + 1] = {.51f, .92f, .84f, 1.043f, .97f, .85f, .69f,
                                             .86f, .925f, .83f, .82f};
        constexpr float fall[rows] = {0, .124f, .348f, .544f, .716f, 1};
        Vertex section[rows][segments + 1]{};
        const V3 hip = pose.hip;
        constexpr float hemDepth[wear::Lines]={.62f,.558f,.68f,.471f,.314f,.396f,.595f};
        const float width = pose.width, drop = warden ? .543f : hemDepth[cut];
        // A braced actor raises the knee before reaching a full crouch.
        const float drape = std::min(1.f, pose.duck * 1.8f);
        const float heel=clamp(hip.z-foot.z-.04f,0.f,.22f)*(1-drape);
        const float widthAtKnee = std::max(width + .067f, std::abs(knee.x) + .123f);
        const float shiftLeg = clamp((knee.y - .505f) * .95f, -.05f, .285f);
        const float fwd = std::max(knee.z + .155f, hip.z + .271f);
        for (int row = 0; row < rows; row++) {
            float v = fall[row], ease = v * v * (3.f - 2.f * v);
            const float front = std::max(.15f, width * .86f) +
                                (fwd - hip.z - std::max(.15f, width * .86f)) * std::min(1.f, v * 1.42f);
            const float towardKnee = std::min(1.f, v * 1.51f);
            // A high step pulls the outer pleat up over the thigh.
            const float fold = reach * (1 - drape) * std::min(1.f, v * 4.5f);
            float raised = knee.y + .137f;
            if (pose.ready) {
                // A sideways step puts one thigh right under the outer pleat.
                raised += (hip.y - knee.y) * (1 - towardKnee);
                if (row == rows - 1)
                    raised = foot.y + .115f;
            } else {
                // Leave room for a lowered forearm on the knee.
                raised -= (raised - foot.y - .115f) * std::max(0.f, v - .663f) * 2.97f;
            }
            for (int i = 0; i <= segments; i++) {
                float a = path[i], s = i == segments ? 0.f : std::sin(a), c = std::cos(a);
                float face = std::max(0.f, c), rear = std::max(-c, 0.f);
                float ridge = .014f * std::sin(a * 9.f + side * .7f + v * .752f) * s * v;
                float shift = (.016f + .059f * ease) * face * face;
                // The arc widens below the belt. Keep the front moving with
                // the raised thigh, and let the back hang from the spine.
                float half =
                    width + .012f + (widthAtKnee - width) * std::min(1.f, v * 1.8f) + v * v * .017f + ridge;
                if(!warden) half+=.029f*std::min(1.f,v*7.f);
                // The waistband travels with the pelvis through a limp.
                float x = side * (half * s + shift) + hip.x * (1 - ease);
                float z = hip.z + (belt.z - hip.z) * (1 - v) + face * front -
                          rear * (.151f + .074f * v + drift * v * s) + c * ridge + .032f * face * s -
                          .012f * face * face * face * face;
                float length = drop + (.035f + .014f * side) * s - .045f * face;
                if(cut==wear::Wraith)length+=.19f*(rear-face)+.069f*side*s;
                float y = belt.y - length * v;
                x += side * s * .063f * fold;
                z += face * .09f * fold;
                y += .103f * std::min(1.f, face * 2.36f) * fold * (1 - ease);
                if (drape > 0) {
                    // Drape over a bent knee before turning down towards the boot.
                    float frontLift = std::min(1.f, face * (pose.ready ? 2.36f : 1.666f));
                    frontLift *= pose.ready ? std::min(1.f, v * 3.1f) : towardKnee;
                    float bent = belt.y - v * .398f + (raised - (belt.y - v * .398f)) * frontLift;
                    y = (y + shiftLeg * face * ease) * (1 - drape) + bent * drape;
                    z += face * .052f * towardKnee * drape;
                    x += side * face * ease * .046f * drape;
                } else if (pose.cautious) {
                    // Ease the coat over the forward knee and draw the hem
                    // back underneath it. A full crouch would square it off.
                    float belly=clamp((v-.1f)*2.18f,0.f,1.f);
                    float lower=clamp((v-.72f)/.28f,0.f,1.f);
                    float support=std::min(1.f,face*1.78f);
                    y+=support*belly*(.048f+shiftLeg*(1-lower))-.022f*lower*face;
                    z+=face*belly*(.074f-.061f*lower);
                    x+=side*(.037f*face+.02f*s)*belly;
                } else
                    y += shiftLeg * face * ease;
                if(player) {
                    // A running stride pulls the cloth around the back of
                    // the hip while the torso pitches forward. Leave the
                    // back seam shared and let the lower pleats trail.
                    const float seat=std::max(pose.walk,drape)*(1-ease);
                    // Each heel can kick its own tail back without
                    // pulling apart the shared centre seam.
                    z-=rear*(.047f*seat+ease*(2.35f*s*heel+.085f*pose.run));
                    y+=rear*ease*(.022f*pose.walk+.045f*pose.run)*(1-drape);
                    z+=face*towardKnee*(.022f*pose.walk+.053f*drape);
                    x+=side*s*rear*.032f*seat;
                    if(drape>0 && !pose.sideVault) {
                        // Lift the waist over the bent thigh before turning
                        // the front panels down past the kneecap.
                        const float support=clamp((c+.4f)*1.65f,0.f,1.f);
                        const float above=std::max(hip.y,knee.y)+.144f;
                        const float fold=clamp((v-.56f)*4.8f,0.f,1.f);
                        const float lift=(1-fold)*support;
                        y+=drape*(lift*std::max(0.f,above-y)+.058f*(1-support)*(1-v));
                    }
                }
                float hem = v * v * v;
                y += .014f * std::sin(11 * a + side) * hem * s;
                float tint =
                    dye[i] * (.968f + .053f * face - .126f * hem + .079f * std::sin(a * 6 + v * 2.f) * s);
                V3 point{x,y,z};
                if(pose.sideVault) {
                    // The back seam trails the roll. Both panels follow
                    // the same rotating waist, opening at the front slit.
                    const float roll=clamp(1.55f*pose.bank,0.f,1.f);
                    const float turn=roll*(1.28f+.18f*ease);
                    const V3 down{std::sin(turn),-std::cos(turn),0};
                    const V3 rim{-down.y,down.x,0};
                    const float flare=width+.019f+v*.05f+ridge;
                    const V3 swept=belt+down*(v*(drop*.73f-.045f*face))+
                        rim*(side*(flare*s+shift))+Z*(c*(.151f+v*.07f)-v*v*.238f);
                    point=between(point,swept,roll);
                }
                const bool piping=cut && (i==0 || (row==rows-1 && (cut==wear::Dock || cut==wear::Signal)));
                section[row][i] = {point, (piping?wear::palettes[cut].trim:fabric)*tint, {}, 0};
            }
        }
        for (int j = 0; j < rows; j++)
            for (int i = 0; i <= segments; i++) {
                V3 along = sub(section[std::max(0, j - 1)][i].p, section[std::min(rows - 1, j + 1)][i].p);
                V3 wide = sub(section[j][std::min(segments, i + 1)].p, section[j][std::max(i - 1, 0)].p);
                V3 n = unit(cross(wide, along)) * side;
                if (i == segments)
                    n = unit({0, n.y, -.99f});
                section[j][i].n = n;
            }
        for (int j = 1; j < rows; j++)
            for (int i = 0; i < segments; i++) {
                auto &a = section[j][i], &b = section[j][i + 1], &c = section[j - 1][i + 1],
                     &d = section[j - 1][i];
                if (side > 0)
                    out.data.insert(out.data.end(), {a, b, c, c, d, a});
                else
                    out.data.insert(out.data.end(), {b, a, d, d, c, b});
                if(finish && (i==2 || i==5 || i==8) && (j==2 || j==4))
                    crease(side>0?c.p:d.p,side>0?a.p:b.p,side>0?b.p:a.p,a.c,.81f);
                if(finish && j==rows-1) {
                    const V3 edge=a.n*.002f,lip=b.n*.002f;
                    const V3 p=a.p+edge,q=b.p+lip;
                    const V3 l=between(p,d.p,.092f),r=between(q,c.p,.092f);
                    panel(p,q,r,l,fabric*.49f);
                    if(finish>=2)panel(l,r,between(q,c.p,.12f),between(p,d.p,.12f),fabric*.86f+enamel*.21f);
                }
            }
        for (int j = 1; j <= 4; j++) {
            auto &a = section[j][0], &b = section[j][1];
            V3 n = unit(a.n + b.n);
            patch(between(a.p, b.p, .54f) + n * .0027f, unit(sub(b.p, a.p)) * (side * .006f), Y * .007f,
                  canvas);
        }
        return section[4][1].p + Z * .04f;
    }

    void utility(V3 p, V3 up, V3 front, float side) {
        const V3 flap = p + front * .051f;
        block(p, X * .069f, up * .078f, front * .048f, canvas * .83f);
        const V3 edge = flap + up * .006f + X * (side * .004f);
        const V3 lip = flap + up * .072f;
        panel(edge + X * -.062f, edge + X * .067f, lip + X * .069f, lip + X * -.069f, canvas * 1.21f);
        tri(edge + X * -.061f, edge + X * .066f, edge + up * -.023f, front, canvas * 1.13f);
        patch(flap + front * .003f, X * .014f, up * .042f, tar);
        patch(flap + front * .005f + up * -.018f, X * .019f, up * .017f, enamel * .87f);
        patch(flap + front * .007f + up * -.018f, X * .012f, up * .011f, rubber);
        patch(flap + front * .008f + up * -.017f, X * .004f, up * .012f, enamel);
        chip(flap + front * .002f + X * (.043f * side) + up * .023f, X * .011f, up * .007f, rust);
    }

    void oilskin(V3 edge, V3 neck, V3 up, V3 front, Color coat, float lift) {
        const V3 d = sub(neck, edge);
        const float h = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        // Fold the front of the cape back over the thighs as they rise.
        mould(edge, X, up, coat,
              {{-.045f, .337f, .335f, 0, -.015f, .061f, .56f, lift},
               {-.012f, .363f, .337f, .012f, -.008f, .071f, 1.16f, lift},
               {.064f, .315f, .305f, .027f, 0, .013f, .91f, lift * .87f},
               {h * .34f, .279f, .291f, .01f, .013f, -.017f, .83f, lift * .56f},
               {h * .393f, .247f, .249f, .004f, .01f, -.026f, .68f, lift * .48f},
               {h * .483f, .265f, .259f, 0, -.007f, .029f, 1.08f, lift * .37f},
               {h, .193f, .177f}}, 0, rim);
        for (int j = -4; j <= 4; ++j) {
            const float x = j * .052f;
            const V3 tip =
                edge + X * x + front * (.364f - std::abs(x) * .27f) + up * (x * .203f - .011f + lift);
            const float length = .052f + (j % 3) * .028f;
            tri(tip, tip + X * .048f + up * .011f, tip + X * .007f + up * (-length), front,
                coat * (j % 2 ? .72f : .93f));
            if (j % 2 == 0)
                tri(tip, tip + X * .023f, tip + up * (.154f + length) + front * -.047f + X * (-x * .33f),
                    front, coat * .54f);
        }
        const V3 seam = edge + front * .36f + X * -.014f + up * lift;
        const V3 buckle = seam + up * (h * .36f - .45f * lift) + front * -.064f + X * .041f;
        panel(seam + X * -.019f, seam + X * .019f, buckle + X * .019f, buckle + X * -.019f, coat * .71f);
        for (float t : {.13f, .40f, .67f})
            patch(between(seam, buckle, t) + front * .003f, X * .008f, up * .009f, rubber);
    }

    // Contrasting silhouettes do most of the work beyond the detail radius.
    // The electrician carries a cylindrical utility battery. The reed picker
    // has a produce crate and a battered landing net hanging behind it.
    void civilianPack(V3 chest, V3 up, V3 front, bool mire, bool detail, bool close) {
        const V3 bag = chest + front * -.261f + up * .048f;
        if (!mire) {
            if (close) {
                mould(bag, X, up, steel,
                      {{-.216f, .131f, .114f},
                       {-.18f, .173f, .141f},
                       {.16f, .179f, .142f},
                       {.192f, .169f, .136f, 0, 0, 0, 1.44f},
                       {.248f, .144f, .098f},
                       {.283f, .077f, .064f}},
                      3);
                const V3 plate = bag + up * .189f + front * -.142f;
                for (float side : {-1.f, 1.f}) {
                    patch(plate + X * (side * .053f), X * -.011f, up * .019f, canvas);
                    patch(plate + X * (side * .053f) + front * -.002f, X * -.006f, up * .007f, enamel);
                }
                for (int i = 0; i < 4; ++i)
                    patch(bag + front * -.155f + up * (.113f - i * .024f) + X * .069f, X * -.011f,
                          up * .005f, tape);
            } else {
                const V3 seam = bag + up * .216f;
                wrap(bag + up * -.216f, seam, .172f, .172f, .81f, steel, detail, 1);
                wrap(seam, bag + up * .288f, .172f, .083f, .81f, steel, detail, 2);
            }
            if (detail) {
                wrap(bag + up * -.012f, bag + up * .149f, .18f, .18f, .84f, rubber, close);
                for (float x : {-.034f, .034f})
                    patch(bag + X * x + up * .071f + front * -.154f, X * -.012f, up * .054f, mint, 1);
                const V3 roll = bag + up * -.142f + front * -.131f;
                wrap(roll + X * -.222f, roll + X * .222f, .089f, .089f, 1, canvas, close, 3);
                if (close)
                    for (float x : {-.109f, .109f})
                        wrap(roll + X * (x - .021f), roll + X * (x + .021f), .094f, .094f, 1, tar, true);
            }
        } else {
            const V3 crate = bag + up * .107f;
            block(bag + up * -.088f, X * .189f, up * .123f, front * .099f, canvas);
            block(crate, X * .229f, up * .126f, front * .139f, tape * .73f);
            if (close) {
                for (float side : {-1.f, 1.f}) {
                    block(crate + up * (side * .112f), X * .238f, up * .016f, front * .147f, tape * .54f);
                    const V3 strap = bag + X * (.119f * side) + front * -.107f;
                    patch(strap + up * -.138f, X * -.026f, up * .089f, canvas * .54f);
                    patch(strap + up * -.096f + front * -.002f, X * -.031f, up * .031f, enamel * .73f);
                    patch(strap + up * -.096f + front * -.004f, X * -.02f, up * .018f, rubber);
                }
            }
            if (detail) {
                const V3 grate = crate + front * -.143f;
                patch(grate, X * -.21f, up * .081f, tar);
                for (int i = -2; i <= 2; ++i)
                    for (float side : {-1.f, 1.f})
                        patch(grate + X * (i * .072f) + front * -.003f, X * -.007f,
                              up * .081f + X * (.055f * side), tape * .66f);
                for (float s : {-1.f, 1.f})
                    patch(grate + X * (s * .15f) + up * -.091f + front * -.005f, X * -.019f, up * .198f,
                          canvas);
                landingNet(crate,up,front,close);
            }
        }
    }

    // These two travel without a sealed face mask. Switchback carries rescue
    // poles and a coil of line. Linekeeper has a folding copper loop aerial.
    void fieldPack(V3 chest, V3 up, V3 front, bool keeper, bool detail, bool close) {
        const V3 bag = chest + front * -.244f;
        const V3 rear = bag + front * -.123f;
        block(bag, X * .177f, up * .207f, front * .121f, keeper ? canvas : navy);
        if (keeper) {
            loopAerial(bag,up,front,detail,close);
        } else {
            climbingPoles(bag,up,detail);
            rescueLine(bag,up,front,close);
        }
        if (detail) {
            const V3 meter = rear + up * .049f;
            block(meter, X * .139f, up * .105f, front * .034f, rubber);
            patch(meter + front * -.036f, X * -.111f, up * .072f, enamel);
            patch(meter + front * -.039f, X * -.089f, up * .056f, tar);
            patch(meter + front * -.041f, X * -.008f, up * .053f + X * .042f, keeper ? tape : mint, 1);
            if (close) {
                for (int i = -3; i <= 3; ++i)
                    patch(meter + front * -.041f + up * .04f + X * (i * .023f), X * -.003f, up * .009f,
                          enamel);
                for (float s : {-1.f, 1.f})
                    patch(rear + X * (s * .154f), X * -.017f, up * .189f, canvas);
                block(rear + up * -.121f, X * .144f, up * .055f, front * .04f, canvas * .72f);
            }
        }
    }

    void fieldHead(V3 head, V3 sight, V3 crown, V3 neck, V3 up, V3 front, bool keeper, bool detail,
                   bool close,bool covered=false,bool goggles=false,bool masked=false) {
        const Color skin = keeper ? Color{.8f, .557f, .415f} : Color{.671f, .374f, .253f};
        const Color hair = keeper ? Color{.791f, .812f, .772f} : tar;
        const Color glass = keeper ? Color{1, .428f, .045f} : mint;
        const V3 face = head + sight * .105f;
        const V3 brow = head + crown * .068f;
        const V3 back = head + sight * -.058f;
        if (close) {
            mould(head, X, crown, skin,
                  {{-.127f, .054f, .065f, .019f},
                   {-.094f, .082f, .091f, .006f},
                   {-.057f, .101f, .097f, .003f, 0, .004f, 1.13f},
                   {-.011f, .115f, .108f},
                   {.035f, .109f, .113f},
                   {.075f, .119f, .118f}},
                  1, rim);
            const V3 temple = head + sight * .091f + crown * -.041f;
            for (float side : {-1.f, 1.f}) {
                const V3 cheek = temple + X * (side * .068f);
                tri(cheek + X * (side * .015f), cheek + X * (-side * .016f) + sight * .012f,
                    cheek + crown * -.023f, sight, skin * .71f);
            }
        } else
            wrap(head + crown * -.127f, brow, .079f, .118f, 1, skin, detail || covered, 3);
        wrap(back-crown*.095f,back+crown*(covered?.064f:.083f),.101f,covered?.11f:.129f,
             covered?.69f:.756f,hair,detail || covered,1);
        if(covered)
            wrap(head+crown*.054f,head+crown*.099f,.117f,.094f,.95f,hair,true,2);
        if(!covered)wrap(brow + sight * -.009f, head + crown * .164f + sight * -.035f, .138f, .091f, 1, hair, detail,
             3);
        if (detail) {
            if(!covered)for (int i = -3; i <= 3; ++i) {
                const V3 base = brow + X * (i * .035f) + sight * (.134f - .012f * std::abs(i));
                const V3 peak = base + X * (keeper ? -.065f : .046f) + crown * (.118f + .014f * (i % 3)) +
                                sight * -.069f;
                const V3 edge = base + X * .042f;
                tri(base, edge, peak, sight, hair * (i % 2 ? .72f : 1.f));
                tri(edge, peak, peak + sight * -.11f, crown, hair * .92f);
            }
        }
        if(detail && !masked) {
            patch(face + crown * -.078f + sight * -.006f, X * .031f + crown * .003f, crown * .004f, tar);
            const V3 tip = face + crown * -.039f + sight * .031f;
            for (float s : {-1.f, 1.f})
                tri(tip, face + X * (s * .019f) + crown * -.039f, face + crown * .02f, sight,
                    skin * (s > 0 ? .76f : 1.08f));
            if (close)
                patch(face + crown * -.091f + X * .031f + sight * -.012f, X * .003f,
                      crown * .013f + X * .009f, enamel);
        }
        for (float s : {-1.f, 1.f}) {
            const bool glasses=!goggles && (keeper || !covered);
            const V3 lens = face + X * (s * .055f) + crown * (keeper ? 0.f : .094f) +
                            sight * (keeper ? .04f : .061f);
            if (detail) {
                const V3 eye = face + X * (s * .046f);
                if (!keeper && !goggles) {
                    patch(eye + sight * .008f, X * .032f, crown * .009f + X * (s * .005f), tar);
                    if (close) {
                        patch(eye + sight * .009f, X * .024f, crown * .005f + X * (s * .004f), enamel);
                        patch(eye + sight * .01f + X * (s * -.004f), X * .009f, crown * .007f, tar);
                    }
                    patch(eye + crown * .022f + sight * .013f, X * .036f, crown * .008f + X * (s * .009f),
                          tar);
                }
                if (!keeper && !covered) {
                    const V3 ear=head+X*(s*.132f)-sight*.009f;
                    mould(ear,crown,X*s,enamel,{{-.032f,.081f,.081f},{.033f,.069f,.069f}},2);
                    if (close)
                        mould(ear,crown,X*s,canvas,{{.033f,.047f,.047f},{.048f,.037f,.037f}},2);
                } else if (close && keeper && !masked) {
                    for (float h : {-.058f, -.069f})
                        patch(eye + crown * h + sight * -.001f, X * .017f, crown * .002f + X * (s * .005f),
                              skin * .57f);
                }
            }
            if(!glasses)continue;
            headPart(GarmentRange::Eyewear);
            const V3 centre=lens+sight*.002f;
            if(close)
                optic(centre,X,crown,glass*.81f,keeper?rubber*1.4f:brass,.052f,.971f);
            else {
                wrap(lens-sight*.062f,lens,.052f,.048f,.96f,keeper?tar:brass,true,2);
                patch(centre,X*.036f,crown*.036f,glass*.8f,1);
            }
            headPart(GarmentRange::Head);
        }
        if (keeper) {
#ifdef DC_BIND_OUTFITS
            author::mark("Plait", 0, out.data.size());
#endif
            braid(back,crown,neck,up,front,hair,detail,close);
        } else if (close && !masked && !covered) {
            const V3 earpiece = head + X * .157f;
            const V3 mic = face + X * .044f + crown * -.074f + sight * .053f;
            wrap(earpiece, mic, .009f, .007f, 1, rubber, false);
            block(mic, X * .026f, crown * .014f, sight * .014f, tar);
        }
    }
#include "wardrobe-draw.inc"
#include "field-kit.inc"
#include "raider-face.inc"

    void valveGrille(V3 valve,V3 sight,V3 crown,bool patrol,bool near,bool detail) {
        headPart(GarmentRange::Respirator);
        wrap(valve-sight*.074f,valve+sight*.042f,patrol?.071f:.045f,.046f,1,rubber,detail,3);
        if(near)for(int i=-2;i<=2;i++)
            patch(valve+sight*.044f+X*(.013f*i),X*.003f,crown*.026f,canvas);
    }

    // Build the equipped seal, cartridge and valve in their own frame. The
    // same geometry and dyes travel with the hand in both projections.
    void releasedMask(const wear::Outfit &style,const WeaponJoint &joint,
                      bool helmet,bool near,bool detail) {
        const auto first=out.data.size();
        const V3 h{0,.102f,-.137f};
        const int original=style.original(wear::Mask);
        if(original)rainMask(h,Z,Y,original==2,false,true,near,detail,false);
        lowerMask(style,h,Y,Z,near,detail,true);
        if(!style.choice(wear::Mask))
            valveGrille(Z*(helmet?.007f:-.007f),Z,Y,false,near,detail);
        if(near) {
            // The inside is visible to the wearer. Seat a rubber gasket,
            // perforated backing and two strap buckles against the liner.
            const V3 rear{0,-.002f,-.103f};
            mould(rear,X,Z*-1,tar,{{-.018f,.096f,.034f},{.002f,.1f,.039f},
                  {.011f,.093f,.037f},{.012f,.081f,.029f,0,0,0,1.83f}},2,rim);
            mould(rear,X,Z*-1,rubber,{{.012f,.038f,.024f},{.016f,.035f,.022f}},2);
            for(int k=-2;k<=2;++k)
                patch(rear-Z*.017f+X*(k*.011f),X*.0028f,Y*(.016f-.002f*std::abs(k)),tar);
            for(float s:{-1.f,1.f}) {
                const V3 latch=rear+X*(s*.1f)+Y*.008f;
                block(latch,X*.011f,Y*.026f,Z*.009f,steel);
                block(latch-Z*.011f,X*.008f,Y*.013f,Z*.004f,canvas);
            }
        }
        for(auto i=first;i<out.data.size();++i) {
            auto &v=out.data[i];
            v.paint=v.p;
            v.p=joint.at(v.p);
            v.n=joint.turn(v.n);
        }
    }
};
} // namespace

void maskPose::firstPerson(Renderer &r,const wear::Outfit &style,bool helmet,const WeaponJoint &joint,float release) {
    Figure g{r};
    g.releasedMask(style,joint,helmet,true,true);
    if(!style.choice(wear::Mask) && style.choice(wear::Accessory)==wear::Radio) {
        const auto socket=joint.at({0,0,helmet?.035f:.021f});
        auto p=socket;
        for(int i=1;i<=9;++i) {
            const float t=i/9.f;
            const auto q=socket+joint.z*(.079f*t)+V3{-.036f*release,-.52f,-.104f}*(t*t);
            g.wrap(p,q,.022f,.023f,1,i%2?rubber:tar,true,3);
            p=q;
        }
    }
}

void Renderer::human(const Actor &a, float time, Vec camera,float struggle,Vec flinch,float kicking,float phone,const WeaponCue *weapon,const ActorRig *rig,bool legsOnly,bool fitting,vector<GarmentRange> *seams,const WorldState *scene,bool bustOnly) {
    const auto start = data.size();
    const float distance = dist(camera, a.pos);
    const bool near = distance < 10, detail = distance < 24, patrol = a.faction == 1;
    const bool player=!a.faction;
    const auto &style=a.outfit;
    // A voice never chooses a mesh. Only non-player characters retain
    // the old fixed combinations of clothing and tools.
    const int issued=player?style.torso():a.raider();
    const int outfit=patrol?(a.look>>4)&3:a.costume();
    const bool scav=issued!=0,electrician=issued==1,mire=issued==2;
    const bool climber=issued==3,keeper=issued==4;
    const int legs=player?style.original(wear::Trousers):issued;
    const int shoes=player?style.original(wear::Boots):issued;
    const int extra=style.choice(wear::Accessory);
    const int tool=style.choice(wear::BackTool),armDetail=style.choice(wear::Armwear);
    const bool constable = patrol && outfit == 1, marsh = patrol && outfit == 2;
    const bool warden = patrol && !constable && !marsh;
    const bool armed=(player || (detail && isFrame(a.weapon.frame))) && a.hp>0 &&
                     !fitting && !seams && phone<0 && !struggle && a.swing.grip!=Grip::Fists;
    WeaponCue carried;
    if(armed) {
        carried=(weapon?*weapon:WeaponCue{}).carriedBy(a);
        weapon=&carried;
    }
    const Item issuedVest=policeVest(a);
    const bool helmet = patrol || (a.look & 1), vest = patrol ? issuedVest!=None : (a.look & 2), pack = a.look & 4,
               lit = (a.look & 8) && !(weapon && weapon->railTorch);
    HumanPose pose(a,time,near,struggle*kicking,flinch,rig);
#ifndef DC_BIND_OUTFITS
    if(scene && pose.heave.release>0)
        maskPose::clearance(pose.filter,a,pose.bodyYaw(a,rig),*scene,pose.heave.release);
#endif
    const wear::Sleeves sleeves{style,issued};
    const int cut=sleeves.cut;
    pose.fitting=fitting;
    const bool low = pose.low, crawl = pose.crawl, cautious = pose.cautious;
    pose.phone=phone;
    const Creep &creep=pose.creep;
    const Color coat = marsh       ? Color{.285f, .375f, .28f}
                       : constable ? Color{.172f, .18f, .305f}
                       : patrol    ? navy
                                   : sleeves.cloth,
                plate = issuedVest==Carapace ? Color{.23f,.27f,.32f} :
                        patrol ? Color{.42f, .36f, .37f} : Color{.24f, .38f, .35f};
    const float width=pose.width, run=pose.run;
    const V3 hip=pose.hip, neck=pose.neck, up=pose.up, front=pose.front;
    const V3 belt = hip + up * .072f, chest = between(hip, neck, .62f);
    // Reserve small seams for close inspection. Long lenses already pass
    // a projected camera distance, so the same cut holds up under zoom.
    const int finish=near?std::min(detailTier,distance<4?3:distance<7?2:1):0;
    Figure g{*this,seams,finish};
    V3 apron[2]{}, leftTail{}, leftRear{};
    const float travel = cautious ? 1.f : std::max({pose.walk, pose.tucked, pose.duck});
    float capeLift = 0;
    // Bellows pockets compress beneath long outerwear. A short jacket
    // and the isolated trouser view expose the original full pockets.
    const bool tucked=player && !legsOnly && !crawl && style.outerPart()==wear::Coat;
    const int trousers=style.line(wear::Trousers);
    const Color trouserCloth=trousers?wear::dyed(style,wear::Trousers):wear::trouserCloth[legs];

    // A weighted split hem follows each leg. The lifted knee pushes the front
    // folds out, and the coat tails trail the pelvis when the wearer runs.
    if(!bustOnly)for (float side : {-1.f, 1.f}) {
        const V3 across = X * side;
#ifdef DC_BIND_OUTFITS
        const V3 socket = author::joint("Thigh", side), knee = author::joint("Shin", side),
                 foot = author::joint("Foot", side);
#else
        const auto [socket,knee,foot]=pose.leg(side);
#endif
        const V3 shin = sub(knee, foot);
        if (near && !crawl) {
            const Color fabric = player?trouserCloth:
                                 climber?Color{.478f,.428f,.329f}:keeper?coat*.71f:
                                 electrician?Color{.386f,.284f,.451f}:marsh?Color{.216f,.175f,.201f}:
                                 mire?rubber:navy*.57f;
            DC_ZONE(Boot, side);
#ifdef DC_BIND_OUTFITS
            g.boot(foot, side, climber, patrol);
#else
            g.boot(foot, side, shoes==3, patrol, pose.bootPitch(side), pose.bootYaw(side),player?&style:nullptr);
#endif
            g.gaiter(foot, knee, patrol ? steel * .66f : rubber * 1.38f, shoes==3, side, trousers);
            DC_ZONE(Thigh, side);
            g.trousers(knee, socket, fabric, side, !tucked && ((legs && legs!=2) || marsh));
            g.kneecap(knee, foot, socket, legs==1 ? canvas : steel,
                      (!legs && !marsh) || (tucked && cut==wear::Dock), side);
        } else {
#ifdef DC_BIND_OUTFITS
            const V3 boot = crawl ? Z * -1 : Z, sole = Y;
#else
            const float bp = crawl ? 0.f : pose.bootPitch(side);
            const float by = crawl ? 0.f : pose.bootYaw(side);
            const V3 flatFwd = crawl ? Z * -1 : V3{std::sin(by), 0.f, std::cos(by)};
            const V3 sole = std::abs(bp) > 1e-4f ? unit(Y * std::cos(bp) + flatFwd * std::sin(bp)) : Y;
            const V3 boot = std::abs(bp) > 1e-4f ? unit(flatFwd * std::cos(bp) - Y * std::sin(bp)) : flatFwd;
#endif
            DC_ZONE(Boot, side);
#ifdef DC_BIND_OUTFITS
            // The clip pivots 92 mm behind the ankle and 204 mm in front.
            const V3 heel = foot + boot * .056f + Y * -.005f;
            constexpr float soleDepth = .148f / .084f;
#else
            const V3 heel = foot + boot * .039f;
            constexpr float soleDepth = 1.83f;
#endif
            g.wrap(heel + sole * -.093f, heel + sole * .045f, .081f, .069f, 1.82f,
                   style.line(wear::Boots)?wear::dyed(style,wear::Boots):player?wear::bootCloth[shoes]:climber?enamel:rubber,near,3);
            DC_ZONE(Shin, side);
            // At range the shin overlaps the trouser cuff even through a
            // bend. The upper leg needs just one shell under the kneepad.
            const bool padded = detail && !tucked && (near || legs || marsh);
            g.wrap(foot, padded ? knee : knee + shin * .08f, .071f, tucked?.078f:.098f, .98f,
                   patrol ? steel * .69f : rubber, near, padded ? 0 : 2);
            DC_ZONE(Thigh, side);
            if(tucked) {
                g.wrap(knee,socket,.09f,.088f,1,trouserCloth,false,3);
            } else if (legs || marsh) {
                const Color fabric = style.line(wear::Trousers)?wear::dyed(style,wear::Trousers):
                                     player?wear::trouserCloth[legs]:climber ? Color{.481f, .438f, .334f}
                                     : keeper      ? coat * .68f
                                     : electrician ? Color{.355f, .277f, .4f}
                                                   : rubber;
                g.wrap(socket, between(knee, socket, .02f), .116f, .125f, 1, fabric, near, 3);
                if (detail && !crawl) {
                    DC_ZONE(Knee, side);
                    g.block(knee + Z * .103f, X * .067f, Y * .062f, Z * .025f,
                            legs==1 ? canvas : steel);
                }
            } else
                g.wrap(knee, socket, .102f, .105f, 1, style.line(wear::Trousers)?wear::dyed(style,wear::Trousers):navy*.67f, near);
            if (padded) {
                if (near || shoes==3) {
                    DC_ZONE(Calf, side);
                    g.wrap(foot + shin * .48f, foot + shin * .59f, .095f, .101f, 1, shoes==3 ? tape : tar, near);
                }
                DC_ZONE(Knee, side);
                g.wrap(foot + shin * .81f, knee + shin * .07f, .105f, .103f, .98f, patrol ? plate : rubber,
                       near, 2);
                if (near) {
                    DC_ZONE(Boot, side);
                    g.wrap(heel + sole * -.099f, heel + sole * -.062f, .084f, .084f, soleDepth, tar, true,
                           1);
                }
            }
        }
        if(trousers || style.line(wear::Boots))g.uniformLeg(style,socket,knee,foot,side,detail,tucked);
        if (mire && !crawl) {
            // Measure the forward knee in the cape's own tilted plane.
            const V3 d = sub(knee, hip);
            const float reach = d.y * front.y + d.z * front.z;
            capeLift = std::max(capeLift, clamp((reach - .2f) * 1.6f + .067f * travel, 0.f, .31f));
        }
        if (((scav || marsh || sleeves.jacket) && !cut) || legsOnly)
            continue;
        DC_ZONE(Hem, side);
        const float reach = clamp((knee.z - hip.z - .14f) * 5.f, 0.f, 1.f) * travel;
        V3 hem = between(knee, foot, low ? .48f : warden ? .21f : .39f);
        const float drift = .027f * std::sin(time * 3.9f + side) + .086f * run;
        if ((near || pose.sideVault || cut || (tucked && pose.duck>0)) && !crawl) {
            apron[side > 0] = g.greatcoat(pose,belt,knee,foot,side,coat,
                                         warden,drift,reach,cut,player);
            continue;
        }
        const V3 seam = belt + front * .163f + across * .008f;
        const V3 ridge = belt + front * .111f + across * (width + .019f);
        const V3 rear = belt + front * -.126f + across * (width + .019f);
        auto cloth = [&](V3 l, V3 r, V3 topR, V3 topL, Color col) {
            if (side > 0)
                g.panel(l, r, topR, topL, col);
            else
                g.panel(r, l, topL, topR, col);
        };
        // Keep the knee fold even on a distant standing coat. A single
        // diagonal across the front can cut through the forward thigh.
        V3 outer = hem + across * .125f + front * (crawl ? .104f : .123f);
        V3 split = hem + across * -.082f + front * (crawl ? .104f : .136f);
        V3 tail = hem + across * .126f + front * (-.14f - drift);
        if (crawl) {
            // The knees move out to the sides as the wearer crawls.
            outer.x = tail.x = knee.x + side * .195f;
            cloth(split, outer, ridge, seam, coat);
            cloth(outer, tail, rear, ridge, coat * .61f);
        } else {
            const V3 bend = knee + Y * (.137f * reach) + Z * (.049f * reach);
            const V3 pleat = bend + across * -.10f + front * .154f;
            const V3 fold = bend + across * (.123f + .028f * reach) + front * .143f;
            outer.z = std::max(outer.z, fold.z + .004f);
            split.z = std::max(split.z, pleat.z + .014f);
            tail.z = std::min(tail.z, hip.z - .135f - drift);
            cloth(pleat, fold, ridge, seam, coat);
            cloth(split, outer, fold, pleat, coat * .89f);
            cloth(outer, tail, rear, fold, coat * .52f);
            g.tri(fold, rear, ridge, across, coat * .7f);
        }
        // Share the centre line. Either leg may be higher during a stride.
        if (side < 0) {
            leftTail = tail;
            leftRear = rear;
        } else {
            const V3 bottom = between(leftTail, tail, .5f), top = belt + front * -.161f;
            g.panel(bottom, leftTail, leftRear, top, coat * .77f);
            g.panel(tail, bottom, top, rear, coat * .77f);
        }
    }

    if(legsOnly) {
        if(fitting) {
            // Close the waist for the isolated trouser and boot previews.
            g.wrap(hip-up*.102f,hip+up*.038f,.206f,.194f,.68f,trouserCloth,true,1);
            g.wrap(hip+up*.015f,hip+up*.061f,.2f,.193f,.714f,rubber,true,1);
            g.block(hip+up*.037f+front*.142f,X*.039f,up*.024f,front*.009f,steel);
        }
        // First-person boots live in the same depth buffer as the wall.
        // The camera can look down or away independently of the crossing.
        const Vec r=right(a.travelYaw()),f=dc::front(a.travelYaw());
        const V3 base{a.pos.x,a.jump,a.pos.z};
        auto rotate=[&](V3 v){return V3{r.x*v.x+f.x*v.z,v.y,r.z*v.x+f.z*v.z};};
        for(auto i=start;i<data.size();++i) {
            auto &v=data[i];
            v.paint=v.p;
            pose.clearTrim(v.p);
            v.p=base+rotate(v.p);
            v.n=rotate(v.n);
        }
        return;
    }
    // The shoulder line, satchel and breather all share the torso's pitch.
    // The extra hip yoke conceals the independently flexing trouser tops.
    if (near && !crawl && (player || (!keeper && !climber))) {
        DC_ZONE(Belt, 0);
        g.wrap(hip + up * -.076f, hip + up * .024f, width * .9f, width * .97f, player?.707f:.83f, rubber, true, 1);
    }
    const float depth = vest ? width * .93f : width * .77f;
    V3 radio = chest + front * (depth + .007f) + X * -.072f;
    if(player) {
        const Figure::Trunk torso(pose,belt);
        const Item body=a.fit.body(a.look),bag=a.fit.pack(a.look);
        DC_ZONE(Torso,0);
        g.garment(torso,style,coat,near,detail);
        if(mire && !crawl) {
            DC_ZONE(Cape,0);
            const V3 hem=hip-up*(.223f-.093f*pose.duck);
            if(near)g.oilskin(hem,belt+up*.044f,up,front,coat,capeLift);
            else g.wrap(hem,belt+up*.047f,.331f,.19f,.91f,coat,detail,1);
        }
        DC_ZONE(Chest,0);
        if(body!=None)g.protection(torso,body,near,detail);
        if(a.fit.rig())g.webbing(torso,body,near,detail);
        if(pack) {
            DC_ZONE(Pack,0);
            g.backpack(torso,bag,body,a.fit.rig(),near,detail);
        }
        if(tool) {
            DC_ZONE(Chest,0);
            g.backTool(torso,tool,bag,body,detail,near);
        }
        if(extra) {
            DC_ZONE(Chest,0);
            radio=Figure::utilityMount(torso,body,a.fit.rig());
            g.accessory(torso,extra,body,a.fit.rig(),detail,near);
        }
    } else {
        // At range the vest, jacket or closed oilskin is already the
        // silhouette. Meet its lower edge with the belt instead of building a
        // second complete torso inside it.
        const bool covered = !near && mire && !crawl;
        const bool jacket = !near && (vest || electrician || climber);
        if (!detail && !scav && !marsh) {
            // The closed coat already reaches above the belt at this distance.
            g.wrap(hip, neck, width * 1.06f, width * (vest ? 1.13f : 1.08f), vest ? .86f : .76f,
                   vest ? plate : coat, false, 1);
        } else if (!covered) {
            if (!jacket) {
                DC_ZONE(Torso, 0);
                g.wrap(hip, neck, width * .88f, width * 1.08f, .76f, coat, detail, 1);
            }
            DC_ZONE(Belt, 0);
            g.wrap(hip, belt, width * 1.06f, width * 1.06f, .79f, tar, near, jacket ? 3 : 0);
            DC_ZONE(Torso, 0);
            if (vest) {
                const bool heavy=issuedVest==Carapace;
                g.wrap(belt + up * (heavy ? -.044f : jacket ? -.008f : .028f), neck,
                       width * (heavy ? 1.08f : .99f), width * 1.13f,
                       heavy ? .93f : .86f, plate, near, jacket ? 1 : 0);
            }
        }
        if (marsh) {
            for (int j = 0; j < 3; j++) {
                const V3 layer = belt + up * (.013f + .132f * j);
                g.wrap(layer, layer + up * .117f, .232f, .25f, .83f, {.83f, .247f, .094f}, near, 3);
                if (detail)
                    g.wrap(layer + up * .088f, layer + up * .11f, .253f, .253f, .84f, tape, near);
            }
            if (near) {
                // Anchor the reeds in the vest so they stay put as the head turns.
                DC_ZONE(Chest, 0);
                const V3 rush = neck + X * .162f - up * .098f - front * .097f;
                const V3 fan = neck + X * .238f + Z * -.136f;
                for (int i = -2; i <= 2; i++) {
                    const V3 blade = fan + X * (.065f * i) + Y * (.231f - .033f * std::abs(i));
                    g.tri(rush, rush + X * .021f, blade, front, canvas);
                    if (i == 1 || i == -1)
                        g.wrap(blade, blade + Y * .071f, .016f, .01f, 1, rust, false, 2);
                }
            }
        }
        if (electrician) {
            if (near)
                g.mould(belt, X, up, coat,
                        {{0, .181f, .146f},
                         {.052f, .236f, .189f, 0, -.012f, .018f, 1.16f},
                         {.082f, .197f, .153f, 0, 0, .025f, .68f},
                         {.139f, .222f, .177f, .005f, .004f, -.014f},
                         {.34f, .208f, .163f, 0, -.005f},
                         {.4f, .186f, .151f}},
                        2);
            else
                g.wrap(belt + up * -.008f, neck, .213f, .2f, .83f, coat, detail, 1);
        }
        if (mire && !crawl && !cut) {
            DC_ZONE(Cape, 0);
            const V3 edge = hip + up * (-.223f + .093f * pose.duck + (near ? 0.f : .94f * capeLift));
            if (near)
                g.oilskin(edge, neck, up, front, coat, capeLift);
            else
                g.wrap(edge, neck, .34f, .192f, .94f, coat, detail, 1);
            if (detail && !near)
                for (int i = -5; i <= 5; i++) {
                    const V3 torn = edge + X * (i * .047f) + front * (.321f - .016f * std::abs(i));
                    g.tri(torn, torn + X * .056f, torn + Y * (-.045f - .026f * (i % 3)), front, coat * .72f);
                }
        }
        DC_ZONE(Pack, 0);
        if (climber || keeper) {
            DC_ZONE(Belt, 0);
            g.wrap(hip + up * -.079f, hip + up * .014f, .184f, .197f, .836f, rubber, near, 1);
            DC_ZONE(Pack, 0);
            g.fieldPack(chest, up, front, keeper, detail, near);
            if (climber) {
                DC_ZONE(Torso, 0);
                g.wrap(belt + up * (near ? .047f : -.008f), neck, .218f, .228f, .825f, coat, detail, 1);
                if (detail)
                    g.wrap(belt + up * .052f, belt + up * .081f, .223f, .223f, .844f, tape, near);
            } else if (detail) {
                DC_ZONE(Belt, 0);
                const V3 pouch = belt + X * -.257f + up * -.063f;
                g.block(pouch, X * .089f, up * .107f, front * .091f, canvas);
                if (near) {
                    g.block(pouch + up * .067f, X * .094f, up * .048f, front * .106f, canvas * .69f);
                    g.patch(pouch + up * .044f + front * .109f, X * .017f, up * .021f, brass);
                }
            }
        } else if (scav)
            g.civilianPack(chest, up, front, mire, detail, near);
        if (near && !crawl) {
            for (float side : {-1.f, 1.f}) {
                DC_ZONE(Belt, 0);
                V3 p = belt + X * (side * width * .71f) + front * (depth + .01f);
                if (!mire)
                    g.utility(p, up, front, side);
                DC_ZONE(Torso, 0);
                const float across = side * width * .646f;
                const V3 strap = chest + X * across +
                                 front * (mire          ? .229f
                                          : electrician ? .177f
                                                        : depth + .005f);
                const V3 lowEnd = strap + up * -.181f + front * (mire ? .073f : .018f);
                const V3 highEnd = strap + up * .201f + front * (mire ? -.061f : -.013f) + X * (side * .027f);
                const V3 trim = X * .026f;
                g.panel(sub(lowEnd, trim), lowEnd + trim, strap + trim, sub(strap, trim), rubber);
                g.panel(sub(strap, trim), strap + trim, highEnd + trim, sub(highEnd, trim), rubber);
                const V3 buckle = between(strap, highEnd, .438f) + front * .012f;
                g.patch(buckle, X * .032f, up * .023f, enamel * .79f);
                g.patch(buckle + front * .002f, X * .023f, up * .015f, tar);
                g.patch(buckle + front * .004f, X * .024f, up * .004f, canvas);
            }
            DC_ZONE(Chest, 0);
            if (scav || marsh) {
                const V3 lanyard = chest + front * (mire ? .249f : .197f) + up * .016f;
                if (electrician) {
                    g.block(lanyard + front * -.034f, X * .14f, up * .104f, front * .044f, steel * .55f);
                    g.patch(lanyard + front * .034f + up * .013f, X * .036f, up * .006f, mint * .83f, 1);
                }
                g.block(lanyard, X * .075f, up * .069f, front * .029f, rubber);
                g.patch(lanyard + front * .032f, X * .057f, up * .044f, mire ? canvas : steel);
                DC_ZONE(Belt, 0);
                for (float s : {-1.f, 1.f}) {
                    const V3 tag = belt + X * (s * .181f) + up * -.084f + front * (mire ? .297f : .191f);
                    if (mire) {
                        DC_ZONE(Lantern, s);
                        const V3 hook = tag + front * (.32f * capeLift) + up * (.54f * capeLift);
                        const V3 lantern = hook + front * .019f + up * (-.091f + s * .042f);
                        const V3 clasp = hook + up * .092f;
                        g.wrap(clasp, tag + up * .092f - front * .16f, .012f, .018f, 1, rubber, false, 1);
                        g.wrap(lantern, clasp, .01f, .012f, 1, rubber, false);
                        g.wrap(lantern, lantern + up * .114f, .038f, .032f, 1, rubber, true, 3);
                        g.patch(lantern + front * .04f + up * .058f, X * .024f, up * .04f, {.48f, 1, .38f}, 1);
                        for (float y : {.035f, .08f})
                            g.patch(lantern + front * .042f + up * y, X * .027f, up * .004f, tar);
                    } else {
                        g.wrap(tag, tag + up * .092f, .03f, .026f, 1, steel, false, 3);
                        g.patch(tag + front * .033f + up * .044f, X * .021f, up * .031f, mint, 1);
                    }
                }
            } else if (warden) {
                const V3 badge = chest + front * depth;
                g.block(badge, X * .154f, up * .083f, front * .02f, enamel * .85f);
                for (float x : {-.06f, -.003f})
                    g.patch(badge + front * .022f + X * x, X * .018f, up * .081f + X * -.064f, navy);
                g.block(badge + X * -.147f, X * .031f, up * .04f, front * .038f, tar);
                g.patch(badge + X * -.147f + front * .039f, X * .019f, up * .03f, mint, 1);
                DC_ZONE(Hem, 0);
                const V3 sash = hip + front * .238f;
                V3 tip = between(apron[0], apron[1], .56f) + front * .02f + up * -.011f;
                // Let the forward fold carry the centre of the pennant.
                tip.z += travel * (std::max(apron[0].z, apron[1].z) + .046f - tip.z);
                g.panel(apron[0], tip, sash, sash + X * -.094f, berry * .77f);
                g.panel(tip, apron[1], sash + X * .094f, sash, berry);
                for (float side : {-1.f, 1.f}) {
                    const V3 end = between(tip, apron[side > 0], .73f) + up * .033f + front * .007f;
                    g.patch(end, X * .008f, up * .008f, enamel);
                    g.tri(tip + up * .027f + front * .004f, end, between(tip, sash, .51f) + front * .006f,
                          front, berry * .58f);
                }
            }
        }
    }
    // A heavy analogue field unit slung across the body. Keep the elbows
    // tucked in while standing and planted against the ground when crawling.
    const float pitch=pose.pitch;
#ifndef DC_BIND_OUTFITS
    // Keep the unit above the raised knee in a low walk.
    if (low && !pose.ready && !pose.struggle && !scav && !marsh && phone < 0 &&
        pose.grip == Grip::Long && !a.swing.frame)
        pose.hand.y += .125f;
    const auto weaponStart=data.size();
    if(armed) {
        fieldDevice(pose,carried,a.laser,detail);
    } else if(weapon && detail && phone<0 && !struggle && !a.swing.frame && isFrame(weapon->frame)) {
        const Grip required=isSidearm(weapon->frame)?Grip::Short:Grip::Long;
        if(a.faction)pose.grip=required;
        if(pose.grip==required)fieldDevice(pose,*weapon);
    }
    const auto weaponEnd=data.size();
    const V3 aim=pose.aim, hand=pose.hand;
#else
    (void)weapon;
#endif
    for (float side : {-1.f, 1.f}) {
#ifdef DC_BIND_OUTFITS
        const V3 shoulder = author::joint("UpperArm", side), elbow = author::joint("Forearm", side),
                 glove = author::joint("Hand", side);
#else
        const auto [shoulder,elbow,glove]=pose.arm(side);
#endif
        DC_ZONE(Upper, side);
        const int tailored=cut?cut:sleeves.jacket;
        const bool loose=tailored?tailored==wear::Dock || tailored==wear::Furnace:electrician || climber;
        const bool mantle=cut ? cut==wear::Signal : mire;
        const bool cape=mantle || (constable && side > 0);
        if (near && !crawl)
            g.sleeve(elbow,shoulder,coat,side,loose,cape,armDetail);
        else
            g.wrap(elbow, shoulder, .093f, .106f, 1, coat, near, 2);
        const bool prosthesis=side>0 && (player?armDetail==wear::Prosthesis:!cut && keeper);
        DC_ZONE(Sleeve, side);
        const bool supporting=side<0 && near && pose.heave.masked && pose.heave.reach>0;
        const bool fittedHand=pose.gloved || supporting;
        if (player && near)
            wear::garmentSleeve(*this,sleeves,fittedHand?glove:between(elbow,glove,.81f),elbow,
                                fittedHand?.051f:.073f,.097f,side,finish,pose.swing);
        else
            g.wrap(elbow, glove, .097f, .066f, 1, prosthesis ? brass : coat * .76f, near, detail ? 1 : 3);
        DC_ZONE(Upper, side);
        if (detail && !player && climber && !cut) {
            g.wrap(between(shoulder, elbow, .52f), shoulder + up * .043f, .121f, .113f, 1.04f, coat, near,
                   3);
            g.wrap(between(shoulder, elbow, .21f), between(shoulder, elbow, .36f),
                              .128f, .129f, 1, tape, near);
        }
        if (detail) {
            const bool shell = (vest && (patrol || side > 0)) || (constable && side < 0);
            if (cape && (!near || crawl)) {
                const V3 edge = between(shoulder, elbow, .71f);
                g.wrap(edge, shoulder + up * .056f, crawl ? .132f : .155f, .103f, 1.19f, coat * .85f, near,
                       3);
            }
            if (shell && !(near && !crawl && mantle)) {
                const V3 pad = between(shoulder, elbow, .409f);
                if (near && !crawl) {
                    DC_ZONE(Pauldron, side);
                    g.pauldron(pad, shoulder, side, patrol && side < 0);
                    DC_ZONE(Upper, side);
                } else
                    g.wrap(pad, shoulder + up * .058f, .132f, .116f, 1, enamel * .85f, near, 3);
                if (!near && patrol && side < 0 && !crawl) {
                    for (float d : {.025f, .094f})
                        g.patch(pad + Z * .133f + Y * d, X * .07f + Y * .039f, Y * .018f, tape);
                }
            }
            if(player && (!near || crawl)) {
                const float size=mantle?.144f:.107f;
                if(armDetail==wear::RescueBand || (side<0 && armDetail==wear::Armband))
                    g.wrap(between(shoulder,elbow,.463f),between(shoulder,elbow,.611f),
                           size,size*.98f,1,tape,near,3);
            } else if(!player && side<0 && !patrol && !mire && !climber && !keeper)
                g.wrap(between(shoulder,elbow,.351f),between(shoulder,elbow,.546f),
                       near && electrician?.133f:.115f,near && electrician?.131f:.112f,1,tape,near);
            if (near) DC_ZONE(Sleeve, side);
            if (near && !player) {
                g.wrap(between(elbow, glove, .44f), between(elbow, glove, .72f), .101f, .089f, 1,
                       prosthesis ? enamel
                       : patrol   ? enamel * .72f
                       : style.line(wear::Jacket)?wear::palettes[style.line(wear::Jacket)].contrast:rubber,
                       true);
                g.wrap(between(elbow, glove, .231f), between(elbow, glove, .29f), .103f, .094f, 1,
                       prosthesis ? rubber : style.line(wear::Jacket)?
                       wear::palettes[style.line(wear::Jacket)].trim:coat * .44f, true);
            }
#ifdef DC_BIND_OUTFITS
            author::hand(g, side);
#endif
        }
#ifndef DC_BIND_OUTFITS
        if(!pose.gloved && supporting) {
            auto grip=pose.filter;
            grip.origin=grip.origin+(glove-pose.bracingWrist());
            maskPose::emptyHand(*this,grip,pose.heave.grasp);
        } else if(!pose.gloved && (detail || armed))
            g.wrap(between(elbow, glove, .76f), glove + aim * .046f, .077f, .068f, 1, rubber, near, 2);
#endif
    }
#ifndef DC_BIND_OUTFITS
    const V3 axis = unit(cross(Y, aim)), vertical = cross(aim, axis);
    if (!pose.handling && phone<0 && pose.grip==Grip::Short) {
        g.block(hand+aim*.033f+vertical*.068f,axis*.042f,vertical*.052f,aim*.131f,teal);
        g.block(hand+aim*.119f+vertical*.068f,axis*.043f,vertical*.053f,aim*.019f,canvas);
        g.block(hand-vertical*.027f,axis*.031f,vertical*.094f,aim*.05f,tar);
        g.patch(hand-aim*.099f+vertical*.068f,axis*.021f,vertical*.014f,mint,1);
    } else if (!pose.handling && phone<0 && pose.grip==Grip::Long) {
        g.wrap(hand + aim * -.166f, hand + aim * .433f, detail ? .058f : .068f, .044f, 1.28f, tar, near, 3);
        if (!a.faction) {
            if (near) {
                g.block(hand - aim * .208f, axis * .046f, vertical * .067f, aim * .104f, steel);
                g.block(hand - aim * .31f, axis * .051f, vertical * .082f, aim * .022f, tar);
                g.block(hand - aim * .284f, axis * .047f, vertical * .073f, aim * .009f, canvas);
            } else
                g.block(hand - aim * .218f, axis * .05f, vertical * .076f, aim * .114f, steel);
        }
        if (detail)
            g.block(hand + aim * .089f, axis * .06f, vertical * .068f, aim * .164f,
                    keeper    ? enamel
                    : climber ? canvas
                              : steel);
        if (near) {
            g.block(hand + aim * .224f, axis * .066f, vertical * .079f, aim * .021f, canvas);
            if (keeper || climber) {
                const V3 gauge = hand + aim * .066f + axis * .062f;
                g.patch(gauge, aim * -.091f, vertical * .054f, tar);
                if (keeper) {
                    g.patch(gauge + axis * .002f, aim * -.077f, vertical * .041f, enamel);
                    g.patch(gauge + axis * .003f, aim * -.007f, vertical * .039f + aim * .029f, tape, 1);
                } else {
                    for (int j = 0; j < 3; j++)
                        g.patch(gauge + axis * .002f + vertical * (j * .017f), aim * -.074f, vertical * .004f,
                                steel);
                    g.patch(gauge + axis * .003f + vertical * -.026f, aim * -.054f, vertical * .008f, mint, 1);
                }
            } else
                for (int i = 0; i < 5; i++)
                    g.patch(hand + aim * (.026f * i) + axis * .061f, aim * -.008f, vertical * .048f, tar);
        }
        g.patch(hand + aim * .434f, axis * .028f, vertical * .009f, patrol ? tape : mint, 1);
    }
#endif

    // A glazed hood or enamel cap for the courier. Patrols use a squat
    // municipal pressure mask with a lifting handle and a single pink slit.
    const V3 head=pose.head;
    const V3 sight = {0, std::sin(pitch * .78f), std::cos(pitch * .78f)};
    const V3 crown = cross(sight, X);
    const float radius = patrol ? .156f : helmet ? .144f : .13f;
    const V3 mask = head + sight * radius;
    const bool removed=pose.heave.masked && pose.heave.release>0;
    const size_t collarBegin=data.size();
    const int collar=player?style.choice(wear::Collar):issued;
    const auto colour=collar==4?berry:collar==3?navy:collar==2 || constable?teal*.65f:
                      warden?tar:collar==1?Color{.572f,.182f,.252f}:coat*.82f;
    DC_ZONE(Collar, 0);
    if(player) {
        const auto skin=Figure::skinTone[style.choice(wear::Face)];
        g.wrap(neck-up*.053f,head-crown*.087f,.087f,.071f,.91f,skin*.74f,detail,3);
    }
    const size_t scarfBegin=data.size();
    if(collar!=raiderCount) {
        if(near && !crawl)g.scarf(neck,up,front,width,colour,warden);
        else g.wrap(neck-up*.061f,neck+up*.079f,width*1.02f,width*.96f,.94f,colour,detail,2);
        if(player && detail && collar==4) {
            for(float s:{-1.f,1.f}) {
                const V3 tassel=neck+X*(-.187f+s*.044f)+front*.146f;
                g.wrap(tassel,tassel-up*.183f,.034f,.039f,1.1f,berry,false,3);
                g.wrap(tassel-up*.151f,tassel-up*.176f,.038f,.041f,1,berry*.51f,false);
            }
        }
    }
    const auto headwear=player?style.headwear(helmet):wear::Outfit::issue(issued).headwear(helmet);
    if(player && headwear.cover==wear::Cover::Hood) {
        // The folded rear of the scarf sits inside the raised rain hood.
        for(size_t i=scarfBegin;i<data.size();++i) {
            auto &p=data[i].p;
            const auto d=p-neck;
            const float rear=-(d.x*front.x+d.y*front.y+d.z*front.z);
            if(rear>0)p=p+front*(rear*.42f)-X*(d.x*clamp(rear*2,0.f,.3f));
        }
    }
    const auto lining=headwear.hood==wear::Hat && style.choice(wear::Hat)>=wear::Classic?
                      wear::issueCloth[style.original(wear::Hat)]:
                      headwear.hood>=0 && headwear.hood<wear::Parts?wear::dyed(style,headwear.hood):coat;
    if(!patrol && headwear.folded())
        g.foldedHood(neck,up,front,lining,pack || a.faction==scavFaction,near);
    const size_t headBegin=data.size();
    size_t detachedBegin=0,detachedEnd=0;
    const float headYaw=(cautious ? creep.scan : 0.f) + pose.headYawDelta;
    const bool swivelHead=std::abs(headYaw)>1e-4f;
    const float cs=std::cos(headYaw), sn=std::sin(headYaw);
    auto swivel=[&](V3 v) {return V3{cs*v.x+sn*v.z,v.y,cs*v.z-sn*v.x};};
    auto turnHead=[&](V3 v) {return head+swivel(sub(v,head));};
    if(!patrol && !crawl && (player || (!keeper && !climber))) {
        // Compress the scarf under the moving chin. Keep the folds behind
        // the jaw upright, even when the wearer is looking down.
        const auto axis=swivel(crown),forward=swivel(sight);
        const float depth=a.fit.shield()?.19f:style.off(wear::Mask)?.126f:.158f-.032f*pose.heave.release;
        for(size_t i=collarBegin;i<headBegin;++i) {
            auto &p=data[i].p;
            const V3 d=p-head;
            const float reach=d.x*forward.x+d.y*forward.y+d.z*forward.z;
            const float fold=clamp((reach+.091f)*12.f,0.f,1.f);
            const float overlap=d.x*axis.x+d.y*axis.y+d.z*axis.z+depth+.031f;
            if(overlap>0)p=p-axis*(fold*overlap*overlap/(overlap+.031f));
        }
    }
    DC_ZONE(Head, 0);
    // Check the physical head slot before any role-specific art. Even
    // an unstyled shell must replace hair, caps and raised rain hoods.
    if(!patrol) {
        if(player) {
            const bool covered=headwear.cover!=wear::Cover::Bare;
            const auto faceBegin=data.size();
            auto faceStyle=style;
            if(removed)faceStyle.set(wear::Mask,wear::Off);
            g.features(head,crown,sight,faceStyle,covered,near,detail,time,pose.heave.gape);
            for(size_t i=faceBegin;i<data.size();++i)
                if(data[i].material==0)data[i].material=110; // skin and facial ink, scene.frag
            g.hairStyle(head,crown,sight,style,headwear.cover,near,detail);
            if(style.choice(wear::Hair)==4 && headwear.cover!=wear::Cover::Hood)
                g.braid(head-sight*.109f,crown,neck,up,front,Figure::hairTone[4],detail,near);
            const int eyes=style.original(wear::Goggles),mouth=faceStyle.original(wear::Mask);
            for(int i=1;i<=2;++i)if(eyes==i || mouth==i)
                g.rainMask(head,sight,crown,i==2,eyes==i,mouth==i,near,detail,false);
            if(eyes>=3) {
                g.headPart(GarmentRange::Eyewear);
                for(float s:{-1.f,1.f}) {
                    const auto centre=head+X*(s*.057f)+sight*.161f;
                    const auto glass=eyes==3?mint:Color{.952f,.408f,.082f};
                    if(near)g.optic(centre,X,crown,glass,eyes==3?brass:rubber,.052f,.948f);
                    else {
                        g.wrap(centre-sight*.054f,centre,.052f,.049f,.968f,tar,true,2);
                        g.patch(centre+sight*.002f,X*.032f,crown*.033f,glass,1);
                    }
                }
            }
        } else if(climber || keeper)
            g.fieldHead(head,sight,crown,neck,up,front,keeper,detail,near,
                        headwear.cover!=wear::Cover::Bare,style.line(wear::Goggles),style.line(wear::Mask));
        else if(scav)
            g.rainMask(head,sight,crown,mire,!style.line(wear::Goggles),!style.line(wear::Mask),near,detail);
        DC_ZONE(Head, 0);
        g.headgear(style,head,crown,sight,headwear,lining,a.fit.shield(),near,detail,
                   player?style.original(wear::Goggles):a.raider(),player,pose.heave.guardLift,removed);
        if(removed) {
            detachedBegin=data.size();
            g.releasedMask(style,pose.filter,helmet,near,detail);
            detachedEnd=data.size();
        }
        const bool originalCollar=!player && (keeper || climber) && headwear.cover==wear::Cover::Bare &&
                                  !style.line(wear::Mask) && !style.line(wear::Goggles);
        if (detail && originalCollar) {
            DC_ZONE(Collar, 0);
            g.wrap(neck + up * .045f, neck + up * .093f, .199f, .213f, .906f, keeper ? berry * .81f : tape,
                   near, 2);
            if (near && keeper) {
                const V3 fold = neck + front * .203f + up * .026f;
                g.patch(fold, X * .136f + up * .038f, up * .026f, berry);
                g.patch(fold + front * .003f + up * -.029f, X * .103f + up * -.028f, up * .016f,
                        berry * .72f);
                for (float s : {-1.f, 1.f}) {
                    const V3 cord = neck + X * (-.2f + s * .052f) + front * .156f + up * -.028f;
                    g.wrap(cord, cord + up * -.141f, .036f, .046f, 1.05f, berry, false, 3);
                    g.wrap(cord, cord + up * -.038f, .042f, .043f, 1, berry * 1.27f, false);
                    for (int i = -1; i <= 1; i++)
                        g.patch(cord + front * .047f + up * -.11f + X * (i * .022f), X * .003f, up * .031f,
                                berry * .47f);
                    g.wrap(cord + up * -.095f, cord + up * -.146f + X * .058f, .019f, .016f, 1, berry,
                           false, 2);
                }
            }
        }
    } else if (warden) {
        if (!near) {
            g.wrap(head + crown * -.12f, head + crown * .104f, radius, radius, 1, enamel, detail, 3);
            g.patch(mask + sight * .004f, X * .112f, crown * .029f, tar);
            g.patch(mask + sight * .005f, X * .087f, crown * .013f, tape, 1);
        } else {
            g.pressureCap(head, crown, sight);
            DC_ZONE(Collar, 0);
            g.wrap(neck + up * .036f, neck + up * .057f, width, width, .95f, steel, true);
            for (float side : {-1.f, 1.f}) {
                const V3 clip = neck + front * .202f + X * (side * .118f);
                const V3 across = X * .024f + front * (side * -.013f);
                g.patch(clip, across, up * .042f, steel);
                g.patch(clip + front * .003f, across * .52f, up * .027f, rubber);
                g.patch(clip + front * .005f, across * .33f, up * .007f, canvas);
            }
            const V3 grille = neck + front * .228f;
            g.block(grille, X * .074f, up * .042f, front * .018f, steel);
            for (int i = -2; i <= 2; i++)
                g.patch(grille + front * .02f + X * (.023f * i), X * .007f, up * .028f, tar);
        }
    } else if (near) {
        g.dome(head, sight, crown, radius, helmet ? enamel : coat, helmet, patrol, marsh);
        if (marsh) {
            g.block(head + crown * .094f + sight * .135f, X * .046f, crown * .048f, sight * .016f, canvas);
            g.patch(head + crown * .094f + sight * .153f, X * .032f, crown * .031f, steel);
        }
    } else {
        g.wrap(head + crown * -.137f, head + crown * .049f, radius * .79f, radius, 1,
               helmet ? rubber : coat * .75f, detail, 1);
        const Color fabric = helmet ? enamel : coat;
        const V3 rim = head + crown * .036f;
        g.wrap(rim, head + crown * .126f, radius * 1.1f, radius * .83f, 1, fabric, detail, patrol ? 0 : 1);
        g.wrap(head + crown * .125f, head + crown * .161f, radius * .84f, radius * .45f, 1, fabric, detail,
               2);
        if (patrol)
            g.wrap(rim + crown * -.027f, rim + crown * .034f, radius * (marsh ? 1.53f : 1.29f),
                   radius * 1.04f, 1, enamel, detail, 1);
        g.visor(mask + sight * .006f, crown, sight, .094f, .051f, .03f, tar);
        for (float side : {-1.f, 1.f}) {
            const V3 lens = mask + X * (side * .052f) + sight * .011f;
            const V3 centre = lens + sight * .012f;
            const Color glass = patrol ? tape * .78f : mint;
            g.patch(centre, X * .03f, crown * .025f, glass, 1);
        }
    }

    DC_ZONE(Head, 0);
    size_t hoseBegin=data.size();
    if ((near && patrol) || (player && !removed && !style.choice(wear::Mask))) {
        const V3 valve=mask-crown*(patrol?.086f:.102f);
        if(!warden)g.valveGrille(valve,sight,crown,patrol,near,detail);
        hoseBegin=data.size();
    }
    if(near && (patrol || (player && !style.choice(wear::Mask) && extra==wear::Radio))) {
        const V3 valve=mask-crown*(patrol?.086f:.102f);
        V3 outlet = warden ? head + X * .138f : valve + sight * .028f;
        if(removed)outlet=pose.filter.at({0,0,helmet?.035f:.021f});
        else if (swivelHead) outlet=turnHead(outlet);
        const V3 plug = warden ? neck + X * .213f + front * .103f : radio + front * (player?.047f:.022f);
        const V3 slack=V3{-.194f,crawl?-.05f:-.247f,.042f}*pose.heave.aside;
        const V3 loop = warden ? head + X * .415f + sight * .132f : neck + X * -.094f + Z * .386f + slack;
        V3 point = outlet;
        constexpr int segments = 7;
        const float hose = warden ? .043f : .023f;
        for (int j = 1; j <= segments; j++) {
            const float t = float(j) / segments;
            DC_ZONE(Hose, t - .5f / segments);
            const V3 next = between(between(outlet, loop, t), between(loop, plug, t), t);
            const V3 overlap = unit(sub(next, point)) * .009f;
            g.wrap(sub(point, overlap), next + overlap, hose, hose, 1, j % 2 ? rubber : tar, warden);
            g.wrap(point, point + overlap, hose * 1.09f, hose * 1.09f, 1, patrol ? steel : canvas * .79f,
                   false);
            point = next;
        }
    }
    const size_t hoseEnd=data.size();
    DC_ZONE(Head, 0);
    if (lit && patrol) {
        const V3 lamp = mask + X * (radius * .81f) + crown * .082f;
        g.block(lamp, X * .036f, crown * .036f, sight * .044f, tar);
        g.patch(lamp + sight * .046f, X * .027f, crown * .026f, white, 1);
    } else if(lit) {
        // Seat the mount in the crown, with its lens forward of the
        // folded fabric or bill. Keep the climber's raised glasses free.
        const bool hood=headwear.cover==wear::Cover::Hood;
        const bool rain=headwear.cover==wear::Cover::Hat && (player?style.original(wear::Hat)==2:mire);
        const bool bare=headwear.cover==wear::Cover::Bare;
        const bool raised=bare && !player && climber;
        const float level=helmet?.116f:hood?.13f:rain?.124f:raised?.079f:bare?.122f:.108f;
        const V3 mount=head+X*(raised?.168f:bare?.084f:.066f)+crown*level;
        const float depth=hood?.177f:raised?.126f:bare?.131f:rain?.146f:.174f;
        g.mould(mount,X,sight,tar,{{depth-.102f,.033f,.033f},{depth-.012f,.032f,.03f},
                                  {depth,.028f,.028f,0,0,0,1.31f}},3);
        g.headPart(GarmentRange::Headlamp);
        const V3 lens=mount+sight*(depth+.002f);
        g.wrap(lens-sight*.003f,lens+sight*.006f,.026f,.023f,1,steel,true,2);
        g.patch(lens+sight*.007f,X*.016f,crown*.016f,white,1);
    }
    if(seams)return; // Skin the local pose with the current fall joints.
    const float bodyYaw=pose.bodyYaw(a,rig);
    const Vec rightAxis = right(bodyYaw), forward = dc::front(bodyYaw);
    const V3 origin{a.pos.x, a.jump, a.pos.z};
    const float flip=struggle*(1.29f+.078f*std::sin(time*13));
    const float ca=std::cos(flip),sa=std::sin(flip);
    const bool tiltProne = pose.hasRig && pose.proneFrac>.02f &&
                           (std::abs(pose.slopePitch)>1e-4f || std::abs(pose.slopeRoll)>1e-4f);
    const float spx=std::sin(pose.slopePitch*pose.proneFrac), cpx=std::cos(pose.slopePitch*pose.proneFrac);
    const float srz=std::sin(pose.slopeRoll*pose.proneFrac), crz=std::cos(pose.slopeRoll*pose.proneFrac);
    auto tiltSlope = [&](V3 v, bool point) {
        if (!tiltProne) return v;
        const V3 pivot{0,.14f,-.28f};
        V3 r = point ? sub(v, pivot) : v;
        V3 p{r.x, cpx*r.y+spx*r.z, -spx*r.y+cpx*r.z};
        V3 q{crz*p.x-srz*p.y, srz*p.x+crz*p.y, p.z};
        return point ? q+pivot : q;
    };
    auto rotate = [&](V3 v) {
        if (struggle>0) v=V3{v.x,ca*v.y-sa*v.z,sa*v.y+ca*v.z};
        return V3{v.x * rightAxis.x + v.z * forward.x, v.y, v.x * rightAxis.z + v.z * forward.z};
    };
    for (auto i = start; i < data.size(); ++i) {
        auto &v = data[i];
        // The released mask already carries its own surface coordinates.
        if(i<detachedBegin || i>=detachedEnd)v.paint=v.p;
        if (swivelHead && i>=headBegin && (i<hoseBegin || i>=hoseEnd)) {
            // Rotate the entire mask as a rigid object. The hose was
            // rebuilt between its moving socket and fixed chest joint.
            v.p=turnHead(v.p);
            v.n=swivel(v.n);
        }
        // The body bends around the pelvis along a circular spine arc (or rolls onto an
        // elbow when prone). The held weapon rotates rigidly with the upper chest.
#ifndef DC_BIND_OUTFITS
        const bool weaponPart=i>=weaponStart && i<weaponEnd;
        if(!weaponPart)pose.clearTrim(v.p);
        const auto &anchor=weaponPart?hand:v.p;
#else
        const auto &anchor=v.p;
#endif
        const float activeLean = pose.bodyLean;
        if (std::abs(activeLean) > 1e-4f) {
            v.p = pose.leanPoint(v.p, anchor, activeLean);
            v.n = pose.leanNormal(v.n, anchor, activeLean);
        }
        v.p = tiltSlope(v.p, true);
        v.n = tiltSlope(v.n, false);
        v.p = struggle>0 ? origin+rotate(v.p-hip)+V3{0,.91f+.163f*struggle,0}
              - V3{forward.x,0,forward.z}*(.32f*struggle) : origin + rotate(v.p);
        v.n = rotate(v.n);
    }
}
} // namespace dc
#undef DC_ZONE
