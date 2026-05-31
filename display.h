#pragma once

#include <windows.h>

struct DisplayColors {
    COLORREF background;
    COLORREF pixel;
};

void set_display_colors(const DisplayColors& colors);
void draw_chip8_display(HDC hdc, const bool* pixels, const RECT& area);
