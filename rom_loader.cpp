#include "rom_loader.h"

#include <windows.h>

#include <cstdio>
#include <fstream>

bool load_rom_file(const char* path, std::vector<uint8_t>& out) {
    if (path == nullptr) {
        return false;
    }

    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        return false;
    }

    const std::streamsize size = file.tellg();
    if (size <= 0 || size > 3584) {
        return false;
    }

    out.resize(static_cast<size_t>(size));
    file.seekg(0, std::ios::beg);
    if (!file.read(reinterpret_cast<char*>(out.data()), size)) {
        out.clear();
        return false;
    }

    return true;
}

bool pick_rom_file(HWND owner, std::string& pathOut) {
    char fileName[MAX_PATH] = {};

    OPENFILENAMEA ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = "CHIP-8 ROM (*.ch8)\0*.ch8\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    ofn.lpstrTitle = "Load CHIP-8 ROM";

    if (!GetOpenFileNameA(&ofn)) {
        return false;
    }

    pathOut = fileName;
    return true;
}
