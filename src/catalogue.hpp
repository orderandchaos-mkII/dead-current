#pragma once
#include "gear.hpp"
#include <cstring>
#include "asset_error.hpp"
#include <string>
#include <zlib.h>

namespace dc {
constexpr int iconSide=1024, iconHeight=2048, iconTop=512, folioTop=iconTop+iconHeight, uiAtlasHeight=folioTop+704;
struct IconSprite {
    uint16_t u=0,v=0,w=0,h=0,x=0,y=0;
};
// Each layer is a tight crop, registered to a shared orthographic camera.
// Fit the union once and rotate around the union, never around each part.
struct IconStack {
    std::array<IconSprite,1+partCount> sprites{};
    int used=0, left=512, top=512, right=0, bottom=0;
    void add(const IconSprite &s) {
        if (!s.w) return;
        sprites[used++]=s;
        left=std::min(left,int(s.x));
        top=std::min(top,int(s.y));
        right=std::max(right,s.x+s.w);
        bottom=std::max(bottom,s.y+s.h);
    }
};
struct IconAtlas {
    std::array<IconSprite,Count> items{};
    // The first bank holds loose attachments fitted to this frame, plus
    // the frame without its iron sights. The second bank holds the optics
    // with Glass fitted and the muzzle pieces moved by the long barrel.
    std::array<std::array<IconSprite,2*Count>,frameCount> mounted{};
    static Item paired(int part) {
        if (part==Prism || part==Oracle) return Glass;
        return isItem(part) && dc::items[part].slot==2 ? Lance : None;
    }
    IconStack stack(Item k,const Kit &kit={}) const {
        IconStack result;
        if (!isItem(k)) return result;
        if (!isFrame(k) || k!=kit.frame || !kit.valid()) {
            result.add(items[k]);
            return result;
        }
        const auto &parts=mounted[frameIndex(k)];
        const Item sight=kit.parts[0];
        result.add(sight==None ? items[k] : parts[k]);
        constexpr int order[]={7,8,coilSlot,2,5,6,9,1,0,3,4};
        static_assert(std::size(order)==partCount);
        for (int i : order) {
            Item m=kit.parts[i];
            if (m==None || m==Glass) continue;
            auto enhancement=paired(m);
            result.add(parts[m+(enhancement!=None && kit.has(enhancement) ? Count : 0)]);
        }
        return result;
    }
    static bool allowed(Item host,int slot) {
        if (!isFrame(host) || slot<0 || slot>=2*Count) return false;
        if (slot==host) return true;
        int m=slot%Count;
        return m!=Glass && frameAccepts(host,m) && (slot<Count || frameAccepts(host,paired(m)));
    }
};
// DCI3 contains ordinary cutouts, followed by sparse frame-specific overlays.
// The game needs only fixed rectangles and RGBA, with no per-build textures.
inline IconAtlas inventoryArt(const std::string &dir,uint8_t *pixels) {
    auto path=dir+"items.bin.gz";
    auto file=gzopen(path.c_str(),"rb");
    if (!file) assetError("Missing inventory atlas "+path);
    IconAtlas atlas{};
    auto valid=[&]() {
        uint8_t header[12],r[16];
        auto word=[](const uint8_t *ptr) {return uint16_t(ptr[0]|(ptr[1]<<8));};
        if (gzread(file,header,12)!=12 || std::memcmp(header,"DCI3",4) ||
            word(header+4)!=Count || word(header+8)!=iconSide || word(header+10)!=iconHeight) return false;
        int count=word(header+6);
        if (count<Count || count>Count+frameCount*2*Count) return false;
        for (int i=0;i<count;++i) {
            if (gzread(file,r,16)!=16 || !isItem(r[1]) || r[3]) return false;
            Item host=Item(r[0]),part=Item(r[1]),enhancement=Item(r[2]);
            IconSprite sprite{word(r+4),word(r+6),word(r+8),word(r+10),word(r+12),word(r+14)};
            if (sprite.u<4 || sprite.v<4 || !sprite.w || !sprite.h ||
                sprite.u+sprite.w+4>iconSide || sprite.v+sprite.h+4>iconHeight ||
                sprite.x+sprite.w>512 || sprite.y+sprite.h>512) return false;
            if (i<Count) {
                if (host!=None || part!=i || enhancement!=None) return false;
                atlas.items[part]=sprite;
            } else {
                if (enhancement!=None && enhancement!=IconAtlas::paired(part)) return false;
                int slot=part+(enhancement!=None ? Count : 0);
                if (!IconAtlas::allowed(host,slot) || atlas.mounted[frameIndex(host)][slot].w) return false;
                atlas.mounted[frameIndex(host)][slot]=sprite;
            }
        }
        for (Item k:frames)
            for (int j=0;j<2*Count;++j)
                if (IconAtlas::allowed(k,j) != bool(atlas.mounted[frameIndex(k)][j].w)) return false;
        constexpr int bytes=iconSide*iconHeight*4;
        return gzread(file,pixels,bytes)==bytes && gzgetc(file)==-1 && gzeof(file);
    };
    const bool ok=valid();
    if (gzclose(file)!=Z_OK || !ok) assetError("Invalid inventory atlas "+path);
    return atlas;
}
} // namespace dc
