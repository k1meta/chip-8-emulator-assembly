#pragma once

#include <windows.h>

#include <cstdint>
#include <string>
#include <vector>

bool load_rom_file(const char* path, std::vector<uint8_t>& out);
bool pick_rom_file(HWND owner, std::string& pathOut);
