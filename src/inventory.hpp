#pragma once
#include "gear.hpp"
#include <cmath>

namespace dc {
struct Bounds {
    float x = 0, y = 0, w = 0, h = 0;
    bool hit(int mx, int my) const { return mx >= x && my >= y && mx < x + w && my < y + h; }
};
struct InventoryLayout {
    static constexpr int visible = 7;
    float left, mid, right, end, cell, kitWidth;
    explicit InventoryLayout(float width);
    Bounds wear(int slot) const;
    Bounds cash() const { return {end-310,17,136,42}; }
    Bounds window() const { return {left-6,86,kitWidth+12,480}; }
    Bounds pocket(int i) const {
        float s = std::floor((kitWidth-16)/packWidth);
        return {left+kitWidth*.5f-3*s+(i%packWidth)*s,212.f+48*(i/packWidth),s,48};
    }
    Bounds socket(int i) const;
    Bounds carried(int i) const;
    Bounds storage(int index, int scroll) const;
    Bounds key(int index) const;
    Bounds region(Slot s, int scroll) const;
    Slot slotAt(int x, int y, const Loadout &gear, bool store, int scroll) const;
};
struct SortingLayout {
    static constexpr int visible=9;
    static constexpr float top=137,row=39,bottom=top+visible*row;
    Bounds panel,close,dock;
    float cell;
    explicit SortingLayout(const InventoryLayout &l,bool middle) {
        float w=middle ? 6*l.cell : l.kitWidth;
        panel={(middle ? l.mid : l.left)-6,86,w+12,480};
        cell=std::floor((panel.w-26)/storeWidth);
        close={panel.x+panel.w-42,97,31,29};
        dock={close.x-41,97,34,29};
    }
    Bounds square(int pos,int scroll) const {
        return {panel.x+10+cell*(pos%storeWidth),top+row*(pos/storeWidth-scroll),cell,row};
    }
    Slot slotAt(int x,int y,int scroll) const {
        float dx=x-panel.x-10;
        if(dx<0 || dx>=storeWidth*cell || y<top || y>=bottom) return {};
        return {Place::Table,(scroll+int((y-top)/row))*storeWidth+int(dx/cell)};
    }
};
struct OpenBag {
    Slot host, grid;
    Item type = None;
};
struct SplitLayout {
    Bounds panel, number, slider, cancel, accept;
    explicit SplitLayout(float width) {
        float x = std::round(width*.5f)-208;
        panel = {x,215,416,290};
        number = {x+294,277,99,58};
        slider = {x+26,350,364,30};
        cancel = {x+22,441,161,42};
        accept = {x+193,441,201,42};
    }
};
struct StackSplit {
    Slot target{};
    int available = 0, limit = 0, opened = -1;
    bool typing = false, sliding = false;
};
enum class ItemPanel { Closed, Actions, Details, Discard, Buyers, Offer };
struct InventoryInput {
    Slot chosen{}, source{};
    Slot paperSlot{};
    Item reading=None;
    int paperSite=-1;
    ItemPanel panel=ItemPanel::Closed;
    int buyer=-1, quote=0, quoteWear=0;
    Kit quoteKit{};
    int panelX=0, panelY=0, panelSite=-1, panelUnits=0, row=-1;
    Item selected = None, held = None;
    int startX = 0, startY = 0, grabX = 0, grabY = 0;
    int copyAnchor = -1;
    // Zero requests a complete stack or as much of it as the target holds.
    uint16_t quantity = 0;
    float wheel = 0;
    bool rotated = false, dragging = false, control = false, shift = false;
    StackSplit split{};
};
} // namespace dc
