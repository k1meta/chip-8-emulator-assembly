#include "display.h"

namespace {

constexpr int kWidth = 64;
constexpr int kHeight = 32;

DisplayColors g_displayColors = {
    RGB(15, 20, 35),
    RGB(80, 250, 123),
};

void fillRect(HDC hdc, int left, int top, int right, int bottom, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color);
    RECT rect = {left, top, right, bottom};
    FillRect(hdc, &rect, brush);
    DeleteObject(brush);
}

}  // namespace

void set_display_colors(const DisplayColors& colors) {
    g_displayColors = colors;
}

void draw_chip8_display(HDC hdc, const bool* pixels, const RECT& area) {
    const int cellW = (area.right - area.left) / kWidth;
    const int cellH = (area.bottom - area.top) / kHeight;
    const int cell = cellW < cellH ? cellW : cellH;
    const int offsetX = area.left + ((area.right - area.left) - cell * kWidth) / 2;
    const int offsetY = area.top + ((area.bottom - area.top) - cell * kHeight) / 2;

    fillRect(hdc, area.left, area.top, area.right, area.bottom, g_displayColors.background);

    for (int y = 0; y < kHeight; y++) {
        for (int x = 0; x < kWidth; x++) {
            if (!pixels[y * kWidth + x]) {
                continue;
            }
            const int left = offsetX + x * cell;
            const int top = offsetY + y * cell;
            fillRect(hdc, left, top, left + cell, top + cell, g_displayColors.pixel);
        }
    }
}
