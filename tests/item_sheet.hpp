#pragma once
// --items captures the production inventory shader, including the real item plates.
// The larger framebuffer is local to this optional offscreen test.
#include "item_art.hpp"
#include "stills.hpp"
#include <cstdio>

namespace dc {
inline void itemSheet(Ui &ui, const string &folder) {
    constexpr int width = 1920;
    constexpr float left = 54, right = width - left, gap = 10, gutter = 30;
    constexpr Color paper{.95f,.93f,.84f}, dark{.032f,.042f,.073f}, label{.071f,.104f,.13f};
    constexpr Item rows[][2] = {
        {Patch, Flare}, {Satchel, Shell}, {Cell, None}, {Water, RadioKey},
        {Cable, None}, {Lumen, None}, {Recording, None}, {HaloEye, None}, {RelaySlip, None}
    };
    array<vector<Item>, groupCount> groups;
    for (int n = 0; n < Count; n++) {
        Item k = Item(n);
        int group = itemGroup(k);
        if (group < 0 || group >= groupCount) throw std::runtime_error(items[k].name);
        groups[group].push_back(k);
    }
    // Preserve the category headings on each line. A full row of more
    // than twelve cards would collide with the physical stack labels.
    auto &weapons=groups[itemGroup(Lumen)];
    weapons.assign(frames.begin(),frames.end());
    for (Item family:{Lumen,Vesper,Kite,Breaker})
        for (auto ammo:ammoTypes(family)) weapons.push_back(ammo);
    // Catalogue IDs stay stable for saves. Present the two potential finds
    // from one kill together and leave the shared bonus at the end.
    auto &salvage=groups[itemGroup(HaloEye)];
    salvage.clear();
    for(auto &s:salvageTable) {
        salvage.push_back(s.common);
        salvage.push_back(s.uncommon);
    }
    salvage.push_back(NerveWhorl);
    auto bands=[&](int group) {
        const int page=group==itemGroup(Lumen) ? frameCount : 12;
        return (int(groups[group].size())+page-1)/page;
    };
    int lines=0;
    for (auto &row:rows) lines+=bands(itemGroup(row[0]));
    const int height=220+244*lines;

    GLuint framebuffer, target;
    glGenFramebuffers(1, &framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glGenRenderbuffers(1, &target);
    glBindRenderbuffer(GL_RENDERBUFFER, target);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, width, height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, target);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Cannot allocate inventory sheet");
    glViewport(0, 0, width, height);
    glDisable(GL_DEPTH_TEST);
    glClearColor(dark.x, dark.y, dark.z, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    ui.w = width;
    ui.h = ui.clipBottom = height;
    ui.clipTop = 0;
    ui.data.clear();

    // Match the displaced title inks and three-stroke tag on the safehouse menu.
    for (int i = 0; i < 3; i++) ui.rect(left + i*10, 29, 6, 25, orange);
    ui.text(left+45, 31, "DEAD CURRENT     /     SAFEHOUSE", 21, white);
    ui.text(right, 31, "DISTRICT 09     /     1991", 21, mint, 1);
    auto begin = ui.data.size();
    ui.text(left-5, 66, "STASH INDEX", 62, {.04f,.50f,.50f});
    ui.text(left-1, 64, "STASH INDEX", 62, {.86f,.105f,.35f});
    ui.text(left-3, 64, "STASH INDEX", 62, paper);
    for (auto i = begin; i < ui.data.size(); i++) {
        auto &v = ui.data[i];
        v.x += 2 * (114 - (1-v.y)*height*.5f)*.115f / width;
    }
    ui.text(right, 69, std::to_string(Count) + " ITEMS     /     " + std::to_string(groupCount) +
            " TYPES     /     " + std::to_string(int(maxLoad)) + " KG BASE LIMIT", 23, white, 1);
    ui.text(right, 102, "WIDTH x HEIGHT IN CELLS     /     MAX STACK     /     WEIGHT PER ITEM", 16, gray, 1);

    array<bool, Count> drawn{};
    auto card = [&](Item k, float x, float y, float w) {
        if (drawn[k]) throw std::runtime_error("Repeated item on inventory sheet");
        drawn[k] = true;
        auto s = footprint(k);
        auto c = itemColour(k);
        ui.rect(x, y, w, 190, label);
        auto first = ui.data.size();
        ui.icon(k, x, y, w, 121);
        // The white foreground must sample the labelled ID, even if a shadow
        // or a paper layer is drawn first. The headless test checks its bytes.
        bool painted = false;
        for (auto i = first; i < ui.data.size(); i += 6) {
            const auto &v = ui.data[i];
            if (v.r == 1 && v.g == 1 && v.b == 1 &&
                std::lround(v.u * 1024) == ui.icons.items[k].u &&
                std::lround(v.v * uiAtlasHeight) == iconTop + ui.icons.items[k].v)
                painted = true;
        }
        if (!painted) throw std::runtime_error(string("Wrong icon for ") + items[k].name);
        string name = items[k].name;
        float type = std::min(23.f, (w-14)/ui.measure(name, 1));
        ui.text(x+w*.5f, y+128, name, type, white, .5f);
        // Leave the middle column for the capacity of a single stack.
        float glyph=x+(w<146 ? 12 : 18);
        for (int i = 0; i < s.w; i++)
            for (int j = 0; j < s.h; j++)
                ui.rect(glyph-s.w*3+i*6, y+169-s.h*3+j*6, 5, 5, c);
        float labelSize=w<160 ? 15.f : 17.f;
        string cells=std::to_string(s.w)+" x "+std::to_string(s.h);
        float origin=glyph+10+3*(s.w-1);
        char mass[24];
        if (items[k].kg>0 && items[k].kg<.001f)
            std::snprintf(mass,sizeof(mass),"%.1f g",double(items[k].kg)*1000);
        else if (items[k].kg<1)
            std::snprintf(mass,sizeof(mass),"%ld g",std::lround(items[k].kg*1000));
        else
            std::snprintf(mass,sizeof(mass),"%.2f kg",double(items[k].kg));
        if (isStackable(k)) {
            string cap="x"+std::to_string(maxStack(k));
            // A three-digit capacity and sub-gram mass need more room.
            // Reserve the badge padding and both gutters before sizing.
            const float width=ui.measure(cells,1)+ui.measure(cap,1)+ui.measure(mass,1);
            labelSize=std::min(labelSize,(x+w-9-origin-16)/width);
            float a=origin+ui.measure(cells,labelSize), b=x+w-9-ui.measure(mass,labelSize);
            float badge=std::ceil(ui.measure(cap,labelSize))+8, mid=std::round((a+b)*.5f);
            if (mid-badge*.5f<a+3 || mid+badge*.5f>b-3)
                throw std::runtime_error("Capacity label overlaps "+name);
            ui.rect(mid-badge*.5f,y+158,badge,21,c);
            ui.text(mid,y+160,cap,labelSize,label,.5f);
        }
        ui.text(origin, y+160, cells, labelSize, gray);
        ui.text(x+w-9, y+160, mass, labelSize, gray, 1);
    };
    float y = 148;
    for (auto &row : rows) {
        int a = itemGroup(row[0]), b = itemGroup(row[1]);
        int count=bands(a);
        int perLine=(int(groups[a].size())+count-1)/count;
        for (int line=0;line<count;line++) {
            int first=line*perLine,last=std::min(first+perLine,int(groups[a].size()));
            float n = float(last-first + (b < 0 ? 0 : groups[b].size()));
            float space = right-left-(n-1)*gap-(b < 0 ? 0 : gutter-gap);
            float w = space / n;
            float x = left;
            for (int group : {a,b}) {
                if (group < 0) continue;
                auto colour = groupColour(group);
                const int begin=group==a ? first : 0, endIndex=group==a ? last : int(groups[group].size());
                float end = x+(w+gap)*(endIndex-begin)-gap;
                ui.rect(x, y+2, 5, 18, colour);
                ui.text(x+14, y, groupName[group], 21, colour);
                float rule = x+30+ui.measure(groupName[group], 21);
                ui.rect(rule, y+10, end-rule, 2, colour, .34f);
                for (int i=begin;i<endIndex;i++) {
                    float start = std::round(x);
                    card(groups[group][i], start, y+31, std::round(x+w)-start);
                    x += w+gap;
                }
                x += gutter-gap;
            }
            y += 244;
        }
    }
    if (std::find(drawn.begin(), drawn.end(), false) != drawn.end())
        throw std::runtime_error("Incomplete inventory sheet");
    ui.rect(left, height-67, right-left, 1, gray, .4f);
    float x = left;
    auto hint = [&](const string &key, const string &action) {
        ui.text(x, height-45, key, 18, mint);
        x += ui.measure(key, 18)+13;
        ui.text(x, height-45, action, 18, white);
        x += ui.measure(action, 18)+42;
    };
    hint("CTRL + CLICK", "Transfer");
    hint("ALT + CLICK", "Equip");
    hint("R", "Rotate");
    hint("4 - 0", "Quick use");
    ui.text(right, height-45, std::to_string(storeWidth)+" x "+std::to_string(storeRows)+"     /     STASH", 18, gray, 1);
    // Render both sizes directly from the same normalized UI geometry.
    auto geometry=ui.data;
    auto capture=[&](int w,int h,const char *name) {
        glViewport(0,0,w,h);
        glClear(GL_COLOR_BUFFER_BIT);
        ui.flush();
        Sheet sheet(w,h);
        sheet.take(0,0,w,h);
        sheet.save(folder+name);
    };
    capture(width,height,"stash-items");
    ui.data=std::move(geometry);
    capture(1280,height*2/3,"stash-items-preview");
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteRenderbuffers(1, &target);
    glDeleteFramebuffers(1, &framebuffer);
}
} // namespace dc
