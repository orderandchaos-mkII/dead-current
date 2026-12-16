#pragma once
#include "catalogue.hpp"
// The last 576 columns of the folio area are shared by the contacts, paper
// and index thumbnails. All offsets are relative to that region of the atlas.
namespace dc::portraits {
constexpr int x = 448, y = folioTop, width = 576, height = 704;
struct Rect {
    int x, y, size, inset;
    constexpr int inner() const { return size - 2 * inset; }
};
constexpr Rect paper{288, 288, 224, 4};
constexpr Rect face(int file) {
    if (file < 3)
        return {(file % 2) * 288, (file / 2) * 288, 288, 4};
    // Six preview files fit beside and below the original paper. Keep
    // existing thumbnails and main portraits at their native resolution.
    if (file>=28) return {480+(file-28)*48,512,48,2};
    if (file>=24) return {512,288+(file-24)*48,48,2};
    const int i = file - 3;
    if (i < 18)
        return {(i % 9) * 64, 576 + (i / 9) * 64, 64, 2};
    return {288 + (i - 18) * 64, 512, 64, 2};
}
} // namespace dc::portraits
