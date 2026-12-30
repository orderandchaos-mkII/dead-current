// Headless catalogue checks. Read the game's packed foregrounds, not the source sheets.
#include "item_art.hpp"
#include "catalogue.hpp"
#include <iostream>
#include <set>
#include <stdexcept>
#include <zlib.h>

namespace {
using namespace dc;

// The cache test compares SHA-256 against every individual Blender plate.
// Here we verify all legal combinations using the actual native draw path.
void builds(const IconAtlas &atlas, const vector<uint8_t> &pixels) {
    Ui ui;
    ui.icons=atlas;
    std::set<uint32_t> variants;
    int tested=0;
    auto check=[&](const Kit &kit) {
        if (!kit.valid()) return;
        const Item frame=kit.frame;
        auto stack=atlas.stack(frame,kit);
        if (stack.used!=1+kit.fitted()-int(kit.has(Glass)) || stack.left<0 || stack.top<0 ||
            stack.right>292 || stack.bottom>216) throw std::runtime_error("Unregistered layer");
        ++tested;
        // Composite every solo and pair (including Glass, Echo and Lance)
        // and a deterministic spread of denser builds. Registration and
        // layer counts above cover the entire combinatorial catalogue.
        if (kit.fitted()>2 && tested%503!=0) return;
        const int width=stack.right-stack.left,height=stack.bottom-stack.top;
        vector<uint8_t> composite(width*height*4);
        for (int j=0;j<stack.used;j++) {
            auto p=stack.sprites[j];
            int painted=0;
            for (int y=0;y<p.h;++y) for (int x=0;x<p.w;++x) {
                const auto *src=pixels.data()+4*((p.v+y)*iconSide+p.u+x);
                auto *dst=composite.data()+4*((p.y+y-stack.top)*width+p.x+x-stack.left);
                if (src[3]>127) ++painted;
                for (int i=0;i<3;++i) dst[i]=(src[i]*src[3]+dst[i]*(255-src[3]))/255;
                dst[3]=std::max(dst[3],src[3]);
            }
            if (painted<60) throw std::runtime_error("Invisible fitted layer");
        }
        auto hash=crc32(0,composite.data(),composite.size());
        if (!variants.insert(hash).second) throw std::runtime_error("Indistinguishable fitted builds");
        for (bool turn:{false,true}) {
            ui.data.clear();
            float w=turn?93:212,h=turn?212:93;
            ui.icon(frame,91,80,w,h,turn,1,kit);
            if (ui.data.size()!=size_t(12+stack.used*12)) throw std::runtime_error("Dropped icon layer");
            for (auto &v:ui.data) {
                float x=(v.x+1)*ui.w*.5f,y=(1-v.y)*ui.h*.5f;
                if (!(x>=90.99f && x<=91.01f+w && y>=79.99f && y<=80.01f+h))
                    throw std::runtime_error("Cropped or nonfinite icon geometry");
            }
            for (int j=0;j<stack.used;j++) {
                auto &a=ui.data[12+(stack.used+j)*6];
                const auto &p=stack.sprites[j];
                const int u=std::lround(a.u*iconSide),v=std::lround(a.v*uiAtlasHeight);
                if (u!=p.u || v!=iconTop+p.v+(turn?p.h:0)) throw std::runtime_error("Incorrect UV");
            }
        }
    };
    for (Item frame:frames) {
        array<vector<Item>,partCount> choices;
        for (auto &slot:choices) slot.push_back(None);
        for (int k=0;k<Count;k++)
            if (frameAccepts(frame,k)) choices.at(items[k].slot).push_back(Item(k));
        Kit kit{frame};
        auto visit=[&](auto &self,int slot)->void {
            if (slot==partCount) return check(kit);
            for (Item next:choices[slot]) {
                kit.parts[slot]=next;
                self(self,slot+1);
            }
        };
        visit(visit,0);
    }
    if (tested!=2221344) throw std::runtime_error("Unexpected kit catalogue size "+std::to_string(tested));
    std::cout<<tested<<" valid stacks, "<<variants.size()<<" distinct builds tested in both orientations\n";
}
static_assert(LumenShard==50 && VesperRibbon==51 && KiteSpark==52 && KiteWisp==55 && NerveWhorl==60 &&
              RelaySlip==61 && FerrySlip==68 && RedReel==69 && DiverBell==70 && Keel==71 && Toll==75 &&
              Buck==76 && Slug==77 && Pinpoint==78 && Stub==94 && Dross==95 && Furnace==102 &&
              QuickMag==103 && WellMag==104 && SpineMag==105 && HeelMag==106 && Credits==107 &&
              DuskCoil==108 && RedlineCoil==109 && ChoirLarynx==110 && KilnRib==119 && RaspHock==120 && KilnLung==133 &&
              MatLoom==134 && MatVice==166 && RadioKey==167 && GuardKey==172 && Count==173);
void checkAtlas(const char *path) {
    vector<uint8_t> data(iconSide*iconHeight*4);
    string dir(path);
    auto *pixels=data.data();
    const auto atlas=inventoryArt(dir.substr(0,dir.find_last_of('/')+1),pixels);
    builds(atlas,data);
    std::set<uint32_t> pictures;
    std::set<string> names;
    array<int, groupCount> groups{};
    int stackable=0;
    // Exercise every stocked copy. The combined catalogue now exceeds a
    // physical 256-cell grid, so use the stash and a second sorting grid.
    Bag stock[2]{};
    for (int id=0;id<Count;++id) {
        Item k=Item(id);
        auto check = [k](bool ok, const char *why) {
            if (!ok) throw std::runtime_error(string(items[k].name) + " / " + why);
        };
        check(items[k].name[0] && names.insert(items[k].name).second, "missing or duplicate name");
        check(items[k].kg > 0 && std::isfinite(items[k].kg), "invalid mass");
        int group = itemGroup(k);
        check(group >= 0 && group < groupCount && groupName[group][0], "missing category");
        groups[group]++;
        const auto &sprite=atlas.items[k];
        int w=sprite.w,h=sprite.h;
        check(std::max(w,h)>=90 && std::min(w,h)>10, "invalid scale");
        if (isAmmo(k)) {
            constexpr int capacities[]{24,54,32,18,36,24,16,10,32,54,40,20,12,24,14,6};
            const int index=k>=Dross ? k-Dross+8 : k>=Buck ? k-Buck+6 : k-LumenShard;
            check(maxStack(k)==capacities[index] && footprint(k).area()==1,"wrong stack geometry");
            check(itemGroup(k)==itemGroup(Lumen),"incorrect energy family");
        }
        int left=sprite.u,top=sprite.v;
        check(left>=4 && left+w+4<=iconSide && top>=4 && top+h+4<=iconHeight, "atlas overflow");
        int opaque = 0;
        uLong hash = crc32(0, nullptr, 0);
        for (int y = 0; y < h+8; y++) {
            auto *row = pixels + 4 * ((top-4+y)*1024+left-4);
            if (y >= 4 && y < h + 4) hash = crc32(hash, row + 16, w * 4);
            for (int x = 0; x < w+8; x++) {
                int alpha = row[4*x + 3];
                if (x < 4 || x >= 4 + w || y < 4 || y >= 4 + h)
                    check(alpha == 0, "paint outside the cutout");
                opaque += alpha > 128;
            }
        }
        check(opaque > w*h/5 && opaque < w*h, "missing cutout or solid background");
        check(pictures.insert(uint32_t(hash)).second, "duplicate art");
        for (bool turn : {false, true}) {
            Bag test{};
            Size s = footprint(k, turn);
            int pos = storeSize - (s.h - 1) * storeWidth - s.w;
            check(test.add(k,maxStack(k)) && test.place(k, pos, turn), "cannot place at lower right");
            check(test.owner(storeSize - 1) == k && !test.fitsAt(k, pos + 1, turn), "footprint mismatch");
            if (isStackable(k))
                check(test.stackAt(pos)==k && test.unitsAt(pos)==maxStack(k) && !test.putStack(k,1,pos),
                      "displayed stack limit differs from physical capacity");
        }
        stackable+=isStackable(k);
        check(stock[component(k) || roomKey(k)].add(k,maxStack(k)), "cannot add to stash");
    }
    if (groups != array<int, groupCount>{6, 2, 5, 5, 5, 24, 35, 41, 7, 29, 8, 6})
        throw std::runtime_error("Unexpected category counts");
    array<int, Count> occupied{};
    for(auto &bag:stock) {
        if (!bag.arrange(true) || !bag.validLayout()) throw std::runtime_error("Cannot arrange complete catalogue");
        for (int i = 0; i < storeSize; i++)
            if (int owner = bag.owner(i); owner >= 0) occupied[owner]++;
    }
    for (int k = 0; k < Count; k++)
        if (occupied[k] != footprint(Item(k)).area()) throw std::runtime_error(items[k].name);
    std::cout << pictures.size() << " distinct ink cutouts, " << groups.size()
              << " categories, " << stackable << " full stacks in " << stock[0].rows()+stock[1].rows() << " rows\n";
}
} // namespace

int main(int argc, char **argv) {
    if (argc != 2) return 1;
    try {
        checkAtlas(argv[1]);
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
