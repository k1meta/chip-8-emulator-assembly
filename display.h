#pragma once

#include <windows.h>

void draw_chip8_display(HDC hdc, const bool* pixels, const RECT& area);
