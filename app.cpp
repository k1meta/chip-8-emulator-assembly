#include "app.h"

#include "chip8.h"
#include "display.h"
#include "rom_loader.h"
#include "rom_manual.h"

#include <cstdio>
#include <string>
#include <vector>

#include <commctrl.h>
#include <windowsx.h>

namespace {

const char* kWindowClass = "Chip8EmulatorWindow";

enum ControlId {
    IDC_BTN_LOAD = 2001,
    IDC_BTN_RUN,
    IDC_BTN_PAUSE,
    IDC_BTN_STEP,
    IDC_BTN_RESET,
    IDC_BTN_QUIT,
    IDC_EDIT_LOG,
    IDC_EDIT_MEMORY,
    IDC_EDIT_ROM_PATH,
    IDC_STATIC_ROM_LABEL,
    IDC_STATIC_RUN_STATE,
    IDC_STATIC_REGS_LABEL,
    IDC_STATIC_MEMORY_LABEL,
    IDC_STATIC_REGS,
    IDC_STATIC_KEYS,
};

enum TimerId {
    TIMER_CPU = 1,
    TIMER_60HZ = 2,
};

struct UiTheme {
    COLORREF windowBg = RGB(232, 236, 244);
    COLORREF panelBg = RGB(255, 255, 255);
    COLORREF labelText = RGB(45, 55, 72);
    COLORREF accent = RGB(0, 102, 204);
    COLORREF runYes = RGB(34, 139, 34);
    COLORREF runNo = RGB(160, 60, 60);
    COLORREF displayBezel = RGB(30, 40, 60);
    COLORREF displayBg = RGB(15, 20, 35);
    COLORREF displayPixel = RGB(80, 250, 123);
};

struct AppState {
    HWND hwnd = nullptr;
    bool running = false;
    std::string loadedRomPath;
};

AppState g_app;
UiTheme g_theme;
HBRUSH g_brushWindow = nullptr;
HBRUSH g_brushPanel = nullptr;

void createThemeBrushes() {
    g_brushWindow = CreateSolidBrush(g_theme.windowBg);
    g_brushPanel = CreateSolidBrush(g_theme.panelBg);
}

void destroyThemeBrushes() {
    if (g_brushWindow) {
        DeleteObject(g_brushWindow);
        g_brushWindow = nullptr;
    }
    if (g_brushPanel) {
        DeleteObject(g_brushPanel);
        g_brushPanel = nullptr;
    }
}

HWND g_btnLoad = nullptr;
HWND g_btnRun = nullptr;
HWND g_btnPause = nullptr;
HWND g_btnStep = nullptr;
HWND g_btnReset = nullptr;
HWND g_btnQuit = nullptr;
HWND g_editLog = nullptr;
HWND g_editMemory = nullptr;
HWND g_editRomPath = nullptr;
HWND g_staticRomLabel = nullptr;
HWND g_staticRunState = nullptr;
HWND g_staticRegsLabel = nullptr;
HWND g_staticMemoryLabel = nullptr;
HWND g_staticRegs = nullptr;
HWND g_staticKeys = nullptr;
HWND g_tooltip = nullptr;

TOOLINFOA g_romPathToolInfo = {};
char g_romPathTooltipText[MAX_PATH + 64] = {};

RECT g_displayRect = {20, 88, 540, 448};

int mapKeyboardToChip8(WPARAM key) {
    switch (key) {
        case '1':
            return 0x1;
        case '2':
            return 0x2;
        case '3':
            return 0x3;
        case '4':
            return 0xC;
        case 'Q':
            return 0x4;
        case 'W':
            return 0x5;
        case 'E':
            return 0x6;
        case 'R':
            return 0xD;
        case 'A':
            return 0x7;
        case 'S':
            return 0x8;
        case 'D':
            return 0x9;
        case 'F':
            return 0xE;
        case 'Z':
            return 0xA;
        case 'X':
            return 0x0;
        case 'C':
            return 0xB;
        case 'V':
            return 0xF;
        default:
            return -1;
    }
}

bool isVirtualKeyDown(int vk) {
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
}

void pollChip8Keyboard() {
    chip8_set_key(0x1, isVirtualKeyDown('1') || isVirtualKeyDown(VK_NUMPAD1));
    chip8_set_key(0x2, isVirtualKeyDown('2') || isVirtualKeyDown(VK_NUMPAD2));
    chip8_set_key(0x3, isVirtualKeyDown('3') || isVirtualKeyDown(VK_NUMPAD3));
    chip8_set_key(0xC, isVirtualKeyDown('4') || isVirtualKeyDown(VK_NUMPAD4));
    chip8_set_key(0x4, isVirtualKeyDown('Q'));
    chip8_set_key(0x5, isVirtualKeyDown('W'));
    chip8_set_key(0x6, isVirtualKeyDown('E'));
    chip8_set_key(0xD, isVirtualKeyDown('R'));
    chip8_set_key(0x7, isVirtualKeyDown('A'));
    chip8_set_key(0x8, isVirtualKeyDown('S'));
    chip8_set_key(0x9, isVirtualKeyDown('D'));
    chip8_set_key(0xE, isVirtualKeyDown('F'));
    chip8_set_key(0xA, isVirtualKeyDown('Z'));
    chip8_set_key(0x0, isVirtualKeyDown('X'));
    chip8_set_key(0xB, isVirtualKeyDown('C'));
    chip8_set_key(0xF, isVirtualKeyDown('V'));
}

void focusMainWindow() {
    if (g_app.hwnd) {
        SetFocus(g_app.hwnd);
    }
}

void appendLog(const std::string& text) {
    if (!g_editLog || text.empty()) {
        return;
    }
    const int length = GetWindowTextLengthA(g_editLog);
    SendMessageA(g_editLog, EM_SETSEL, length, length);
    SendMessageA(g_editLog, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(text.c_str()));
}

void setLog(const std::string& text) {
    if (g_editLog) {
        SetWindowTextA(g_editLog, text.c_str());
    }
}

void updateRegisterPanel() {
    if (!g_staticRegs) {
        return;
    }

    const uint8_t* v = chip8_get_v();
    char buffer[512];
    std::snprintf(
        buffer,
        sizeof(buffer),
        "V0=%02X V1=%02X V2=%02X V3=%02X V4=%02X V5=%02X V6=%02X V7=%02X\r\n"
        "V8=%02X V9=%02X VA=%02X VB=%02X VC=%02X VD=%02X VE=%02X VF=%02X\r\n"
        "I=%04X  PC=%04X  SP=%02X  DT=%02X  ST=%02X",
        v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7],
        v[8], v[9], v[10], v[11], v[12], v[13], v[14], v[15],
        chip8_get_i(), chip8_get_pc(), chip8_get_sp(),
        chip8_get_delay_timer(), chip8_get_sound_timer());
    SetWindowTextA(g_staticRegs, buffer);
}

void updateMemoryPanel() {
    if (!g_editMemory) {
        return;
    }

    const uint8_t* memory = chip8_get_memory();
    const uint16_t pc = chip8_get_pc();
    std::string text;

    for (uint16_t addr = 0x200; addr < 0x300; addr += 16) {
        char line[128];
        std::snprintf(line, sizeof(line), "%04X:", addr);
        text += line;
        if (addr <= pc && pc < addr + 16) {
            text += ">";
        } else {
            text += " ";
        }

        for (int i = 0; i < 16; i++) {
            char byteText[8];
            std::snprintf(byteText, sizeof(byteText), " %02X", memory[addr + i]);
            text += byteText;
        }
        text += "\r\n";
    }

    SetWindowTextA(g_editMemory, text.c_str());
}

void updateStatusPanel() {
    if (g_editRomPath) {
        if (g_app.loadedRomPath.empty()) {
            SetWindowTextA(g_editRomPath, "No ROM loaded. Use Load ROM or bundled roms/pong.ch8.");
            g_romPathTooltipText[0] = '\0';
        } else {
            SetWindowTextA(g_editRomPath, g_app.loadedRomPath.c_str());
            std::snprintf(
                g_romPathTooltipText,
                sizeof(g_romPathTooltipText),
                "%s",
                g_app.loadedRomPath.c_str());
        }
    }

    if (g_tooltip && g_editRomPath) {
        g_romPathToolInfo.cbSize = sizeof(g_romPathToolInfo);
        g_romPathToolInfo.uFlags = TTF_SUBCLASS | TTF_IDISHWND;
        g_romPathToolInfo.hwnd = g_app.hwnd;
        g_romPathToolInfo.uId = reinterpret_cast<UINT_PTR>(g_editRomPath);
        g_romPathToolInfo.lpszText = g_romPathTooltipText[0] ? g_romPathTooltipText : const_cast<char*>("");
        SendMessageA(g_tooltip, TTM_UPDATETIPTEXTA, 0, reinterpret_cast<LPARAM>(&g_romPathToolInfo));
    }

    if (g_staticRunState) {
        char runText[32];
        std::snprintf(
            runText,
            sizeof(runText),
            "Running: %s",
            g_app.running ? "yes" : "no");
        SetWindowTextA(g_staticRunState, runText);
        InvalidateRect(g_staticRunState, nullptr, TRUE);
    }
}

void updateManualPanel() {
    if (g_staticKeys) {
        SetWindowTextA(g_staticKeys, get_rom_manual(g_app.loadedRomPath).c_str());
    }
}

void refreshPanels() {
    updateRegisterPanel();
    updateMemoryPanel();
    updateStatusPanel();
    updateManualPanel();
    InvalidateRect(g_app.hwnd, &g_displayRect, FALSE);
}

void stopCpuTimer() {
    g_app.running = false;
    KillTimer(g_app.hwnd, TIMER_CPU);
    updateStatusPanel();
}

void startCpuTimer() {
    if (!chip8_has_rom()) {
        appendLog("Load a ROM before running.\r\n");
        return;
    }
    g_app.running = true;
    SetTimer(g_app.hwnd, TIMER_CPU, 2, nullptr);
    focusMainWindow();
    updateStatusPanel();
}

bool loadRomFromPath(const std::string& path) {
    std::vector<uint8_t> data;
    if (!load_rom_file(path.c_str(), data)) {
        appendLog("Failed to load ROM file.\r\n");
        return false;
    }

    stopCpuTimer();
    if (!chip8_load_rom(data.data(), data.size())) {
        appendLog("ROM is too large for CHIP-8 memory.\r\n");
        return false;
    }

    g_app.loadedRomPath = path;
    setLog("ROM loaded. Press Run or Step to begin.\r\n");
    focusMainWindow();
    refreshPanels();
    return true;
}

void onLoadRomClicked() {
    std::string path;
    if (pick_rom_file(g_app.hwnd, path)) {
        loadRomFromPath(path);
    }
}

void initRomPathTooltip(HWND hwnd) {
    g_tooltip = CreateWindowExA(
        0,
        TOOLTIPS_CLASSA,
        nullptr,
        WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        hwnd,
        nullptr,
        GetModuleHandle(nullptr),
        nullptr);

    if (!g_tooltip) {
        return;
    }

    g_romPathToolInfo.cbSize = sizeof(g_romPathToolInfo);
    g_romPathToolInfo.uFlags = TTF_SUBCLASS | TTF_IDISHWND;
    g_romPathToolInfo.hwnd = hwnd;
    g_romPathToolInfo.uId = reinterpret_cast<UINT_PTR>(g_editRomPath);
    g_romPathToolInfo.lpszText = g_romPathTooltipText;
    SendMessageA(g_tooltip, TTM_ADDTOOLA, 0, reinterpret_cast<LPARAM>(&g_romPathToolInfo));
}

void createChildControls(HWND hwnd) {
    g_btnLoad = CreateWindowExA(
        0, "BUTTON", "Load ROM",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        20, 10, 90, 32, hwnd, reinterpret_cast<HMENU>(IDC_BTN_LOAD), nullptr, nullptr);

    g_btnRun = CreateWindowExA(
        0, "BUTTON", "Run",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        120, 10, 70, 32, hwnd, reinterpret_cast<HMENU>(IDC_BTN_RUN), nullptr, nullptr);

    g_btnPause = CreateWindowExA(
        0, "BUTTON", "Pause",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        200, 10, 70, 32, hwnd, reinterpret_cast<HMENU>(IDC_BTN_PAUSE), nullptr, nullptr);

    g_btnStep = CreateWindowExA(
        0, "BUTTON", "Step",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        280, 10, 70, 32, hwnd, reinterpret_cast<HMENU>(IDC_BTN_STEP), nullptr, nullptr);

    g_btnReset = CreateWindowExA(
        0, "BUTTON", "Reset",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        360, 10, 70, 32, hwnd, reinterpret_cast<HMENU>(IDC_BTN_RESET), nullptr, nullptr);

    g_btnQuit = CreateWindowExA(
        0, "BUTTON", "Quit",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        440, 10, 70, 32, hwnd, reinterpret_cast<HMENU>(IDC_BTN_QUIT), nullptr, nullptr);

    g_staticRomLabel = CreateWindowExA(
        0, "STATIC", "ROM:",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
        20, 48, 48, 32, hwnd, reinterpret_cast<HMENU>(IDC_STATIC_ROM_LABEL), nullptr, nullptr);

    g_editRomPath = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | ES_READONLY | ES_AUTOHSCROLL | ES_LEFT,
        72, 48, 755, 32, hwnd, reinterpret_cast<HMENU>(IDC_EDIT_ROM_PATH), nullptr, nullptr);

    g_staticRunState = CreateWindowExA(
        0, "STATIC", "Running: no",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
        835, 48, 125, 32, hwnd, reinterpret_cast<HMENU>(IDC_STATIC_RUN_STATE), nullptr, nullptr);

    g_staticRegsLabel = CreateWindowExA(
        0, "STATIC", "Registers:",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        560, 88, 120, 20, hwnd, reinterpret_cast<HMENU>(IDC_STATIC_REGS_LABEL), nullptr, nullptr);

    g_staticRegs = CreateWindowExA(
        0, "STATIC", "",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        560, 108, 400, 80, hwnd, reinterpret_cast<HMENU>(IDC_STATIC_REGS), nullptr, nullptr);

    g_staticMemoryLabel = CreateWindowExA(
        0, "STATIC", "Memory dump:",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        560, 192, 120, 20, hwnd, reinterpret_cast<HMENU>(IDC_STATIC_MEMORY_LABEL), nullptr, nullptr);

    g_editMemory = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL,
        560, 212, 400, 270, hwnd, reinterpret_cast<HMENU>(IDC_EDIT_MEMORY), nullptr, nullptr);

    g_editLog = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL,
        20, 492, 940, 200, hwnd, reinterpret_cast<HMENU>(IDC_EDIT_LOG), nullptr, nullptr);

    g_staticKeys = CreateWindowExA(
        0, "STATIC",
        "Load a ROM to see game controls.",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 700, 940, 40, hwnd, reinterpret_cast<HMENU>(IDC_STATIC_KEYS), nullptr, nullptr);

    HFONT fontUi = CreateFontA(
        14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

    HFONT fontUiBold = CreateFontA(
        14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

    HFONT fontMono = CreateFontA(
        16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas");

    HWND uiControls[] = {
        g_btnLoad, g_btnRun, g_btnPause, g_btnStep, g_btnReset, g_btnQuit,
        g_staticRomLabel, g_editRomPath, g_staticRunState, g_staticKeys,
    };

    for (HWND control : uiControls) {
        SendMessage(control, WM_SETFONT, reinterpret_cast<WPARAM>(fontUi), TRUE);
    }

    SendMessage(g_staticRegsLabel, WM_SETFONT, reinterpret_cast<WPARAM>(fontUiBold), TRUE);
    SendMessage(g_staticMemoryLabel, WM_SETFONT, reinterpret_cast<WPARAM>(fontUiBold), TRUE);

    HWND monoControls[] = {g_staticRegs, g_editMemory, g_editLog};
    for (HWND control : monoControls) {
        SendMessage(control, WM_SETFONT, reinterpret_cast<WPARAM>(fontMono), TRUE);
    }

    initRomPathTooltip(hwnd);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            g_app.hwnd = hwnd;
            chip8_reset();
            createChildControls(hwnd);
            SetTimer(hwnd, TIMER_60HZ, 16, nullptr);
            refreshPanels();
            return 0;

        case WM_CTLCOLORSTATIC: {
            HDC hdcStatic = reinterpret_cast<HDC>(wParam);
            const HWND hwndStatic = reinterpret_cast<HWND>(lParam);
            SetBkMode(hdcStatic, OPAQUE);
            SetBkColor(hdcStatic, g_theme.windowBg);
            if (hwndStatic == g_staticRunState) {
                SetTextColor(hdcStatic, g_app.running ? g_theme.runYes : g_theme.runNo);
            } else if (hwndStatic == g_staticRegsLabel || hwndStatic == g_staticMemoryLabel) {
                SetTextColor(hdcStatic, g_theme.accent);
            } else {
                SetTextColor(hdcStatic, g_theme.labelText);
            }
            return reinterpret_cast<LRESULT>(g_brushWindow);
        }

        case WM_CTLCOLOREDIT: {
            HDC hdcEdit = reinterpret_cast<HDC>(wParam);
            SetBkMode(hdcEdit, OPAQUE);
            SetBkColor(hdcEdit, g_theme.panelBg);
            SetTextColor(hdcEdit, g_theme.labelText);
            return reinterpret_cast<LRESULT>(g_brushPanel);
        }

        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case IDC_BTN_LOAD:
                    onLoadRomClicked();
                    break;
                case IDC_BTN_RUN:
                    startCpuTimer();
                    break;
                case IDC_BTN_PAUSE:
                    stopCpuTimer();
                    break;
                case IDC_BTN_STEP:
                    pollChip8Keyboard();
                    appendLog(chip8_step());
                    refreshPanels();
                    focusMainWindow();
                    break;
                case IDC_BTN_RESET:
                    stopCpuTimer();
                    chip8_reset();
                    if (!g_app.loadedRomPath.empty()) {
                        loadRomFromPath(g_app.loadedRomPath);
                    } else {
                        setLog("Reset.\r\n");
                        refreshPanels();
                    }
                    break;
                case IDC_BTN_QUIT:
                    DestroyWindow(hwnd);
                    break;
                default:
                    break;
            }
            return 0;

        case WM_TIMER:
            if (wParam == TIMER_CPU && g_app.running) {
                pollChip8Keyboard();
                for (int i = 0; i < 20; i++) {
                    chip8_step();
                    if (!chip8_is_running()) {
                        stopCpuTimer();
                        appendLog("CPU halted.\r\n");
                        break;
                    }
                }
                refreshPanels();
            } else if (wParam == TIMER_60HZ) {
                chip8_tick_timers();
            }
            return 0;

        case WM_KEYDOWN: {
            const int key = mapKeyboardToChip8(wParam);
            if (key >= 0) {
                chip8_set_key(key, true);
            }
            return 0;
        }

        case WM_KEYUP: {
            const int key = mapKeyboardToChip8(wParam);
            if (key >= 0) {
                chip8_set_key(key, false);
            }
            return 0;
        }

        case WM_LBUTTONDOWN: {
            const int x = GET_X_LPARAM(lParam);
            const int y = GET_Y_LPARAM(lParam);
            if (x >= g_displayRect.left && x < g_displayRect.right &&
                y >= g_displayRect.top && y < g_displayRect.bottom) {
                focusMainWindow();
            }
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            constexpr int kBezel = 4;
            RECT outerRect = {
                g_displayRect.left - kBezel,
                g_displayRect.top - kBezel,
                g_displayRect.right + kBezel,
                g_displayRect.bottom + kBezel,
            };
            HBRUSH bezelBrush = CreateSolidBrush(g_theme.displayBezel);
            FillRect(hdc, &outerRect, bezelBrush);
            DeleteObject(bezelBrush);

            draw_chip8_display(hdc, chip8_get_display(), g_displayRect);

            HPEN pen = CreatePen(PS_SOLID, 2, g_theme.displayBezel);
            HGDIOBJ oldPen = SelectObject(hdc, pen);
            HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(HOLLOW_BRUSH));
            Rectangle(hdc, g_displayRect.left, g_displayRect.top, g_displayRect.right, g_displayRect.bottom);
            SelectObject(hdc, oldBrush);
            SelectObject(hdc, oldPen);
            DeleteObject(pen);

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            stopCpuTimer();
            KillTimer(hwnd, TIMER_60HZ);
            destroyThemeBrushes();
            PostQuitMessage(0);
            return 0;

        default:
            break;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

}  // namespace

int AppRun(HINSTANCE hInstance, int nCmdShow) {
    INITCOMMONCONTROLSEX icc = {};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_WIN95_CLASSES;
    InitCommonControlsEx(&icc);

    srand(GetTickCount());
    chip8_reset();

    createThemeBrushes();
    set_display_colors({g_theme.displayBg, g_theme.displayPixel});

    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = g_brushWindow;
    wc.lpszClassName = kWindowClass;

    if (!RegisterClassExA(&wc)) {
        return 1;
    }

    HWND hwnd = CreateWindowExA(
        0,
        kWindowClass,
        "CHIP-8 Virtual Machine Emulator",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1000,
        780,
        nullptr,
        nullptr,
        hInstance,
        nullptr);

    if (!hwnd) {
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    char exePath[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exePath, MAX_PATH);
    std::string exeDir = exePath;
    const size_t slash = exeDir.find_last_of("\\/");
    if (slash != std::string::npos) {
        exeDir = exeDir.substr(0, slash);
    }

    const std::string exeRom = exeDir + "\\roms\\pong.ch8";
    const std::string cwdRom = "roms\\pong.ch8";
    if (!loadRomFromPath(exeRom)) {
        loadRomFromPath(cwdRom);
    }

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return static_cast<int>(msg.wParam);
}
