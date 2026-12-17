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
struct InventoryInput {
    Slot chosen{}, source{};
    Slot paperSlot{};
    Item reading=None;
    int paperSite=-1;
    Item selected = None, held = None;
    int startX = 0, startY = 0, grabX = 0, grabY = 0;
    int copyAnchor = -1;
    // Zero requests a complete stack or as much of it as the target holds.
    uint8_t quantity = 0;
    float wheel = 0;
    bool rotated = false, dragging = false, control = false;
    StackSplit split{};
};
} // namespace dc
