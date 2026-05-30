#include "chip8.h"

#include <cstdlib>
#include <sstream>
#include <iomanip>

namespace {

constexpr int kMemorySize = 4096;
constexpr int kDisplayWidth = 64;
constexpr int kDisplayHeight = 32;
constexpr uint16_t kProgramStart = 0x200;

const uint8_t kFont[80] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0,
    0x20, 0x60, 0x20, 0x20, 0x70,
    0xF0, 0x10, 0xF0, 0x80, 0xF0,
    0xF0, 0x10, 0xF0, 0x10, 0xF0,
    0x90, 0x90, 0xF0, 0x10, 0x10,
    0xF0, 0x80, 0xF0, 0x10, 0xF0,
    0xF0, 0x80, 0xF0, 0x90, 0xF0,
    0xF0, 0x10, 0x20, 0x40, 0x40,
    0xF0, 0x90, 0xF0, 0x90, 0xF0,
    0xF0, 0x90, 0xF0, 0x10, 0xF0,
    0xF0, 0x90, 0xF0, 0x90, 0x90,
    0xE0, 0x90, 0xE0, 0x90, 0xE0,
    0xF0, 0x80, 0x80, 0x80, 0xF0,
    0xE0, 0x90, 0x90, 0x90, 0xE0,
    0xF0, 0x80, 0xF0, 0x80, 0xF0,
    0xF0, 0x80, 0xF0, 0x80, 0x80,
};

struct Chip8 {
    uint8_t memory[kMemorySize]{};
    uint8_t V[16]{};
    uint16_t I = 0;
    uint16_t PC = kProgramStart;
    uint8_t SP = 0;
    uint16_t stack[16]{};
    uint8_t delayTimer = 0;
    uint8_t soundTimer = 0;
    bool display[kDisplayWidth * kDisplayHeight]{};
    bool keys[16]{};
    bool running = true;
    bool romLoaded = false;
};

Chip8 g_chip8;

void loadFont() {
    for (int i = 0; i < 80; i++) {
        g_chip8.memory[0x50 + i] = kFont[i];
    }
}

void clearDisplay() {
    for (int i = 0; i < kDisplayWidth * kDisplayHeight; i++) {
        g_chip8.display[i] = false;
    }
}

uint8_t randByte() {
    return static_cast<uint8_t>(rand() & 0xFF);
}

bool drawSprite(uint8_t x, uint8_t y, uint8_t height) {
    bool collision = false;
    x %= kDisplayWidth;
    y %= kDisplayHeight;

    for (int row = 0; row < height; row++) {
        const uint8_t spriteRow = g_chip8.memory[g_chip8.I + row];
        for (int col = 0; col < 8; col++) {
            if ((spriteRow & (0x80 >> col)) == 0) {
                continue;
            }

            const int px = x + col;
            const int py = y + row;
            if (px >= kDisplayWidth || py >= kDisplayHeight) {
                continue;
            }

            const int index = py * kDisplayWidth + px;
            if (g_chip8.display[index]) {
                collision = true;
            }
            g_chip8.display[index] = !g_chip8.display[index];
        }
    }

    return collision;
}

std::string formatTrace(uint16_t pcBefore, uint16_t opcode, const std::string& mnemonic) {
    std::ostringstream out;
    out << "PC=" << std::hex << std::uppercase << std::setfill('0')
        << std::setw(4) << pcBefore << "  "
        << std::setw(4) << opcode << "  "
        << mnemonic << "\r\n";
    return out.str();
}

}  // namespace

void chip8_reset() {
    g_chip8 = Chip8{};
    loadFont();
    clearDisplay();
}

bool chip8_load_rom(const uint8_t* data, size_t size) {
    if (data == nullptr || size == 0 || size > kMemorySize - kProgramStart) {
        return false;
    }

    chip8_reset();
    for (size_t i = 0; i < size; i++) {
        g_chip8.memory[kProgramStart + i] = data[i];
    }
    g_chip8.romLoaded = true;
    g_chip8.PC = kProgramStart;
    return true;
}

std::string chip8_step() {
    if (!g_chip8.running || !g_chip8.romLoaded) {
        return "";
    }

    const uint16_t pcBefore = g_chip8.PC;
    const uint16_t opcode = (static_cast<uint16_t>(g_chip8.memory[g_chip8.PC]) << 8) |
                            g_chip8.memory[g_chip8.PC + 1];

    const uint16_t nnn = opcode & 0x0FFF;
    const uint8_t nn = opcode & 0x00FF;
    const uint8_t n = opcode & 0x000F;
    const uint8_t x = (opcode & 0x0F00) >> 8;
    const uint8_t y = (opcode & 0x00F0) >> 4;

    g_chip8.PC += 2;
    std::ostringstream mn;

    switch (opcode & 0xF000) {
        case 0x0000:
            if (opcode == 0x00E0) {
                clearDisplay();
                mn << "CLS";
            } else if (opcode == 0x00EE) {
                if (g_chip8.SP == 0) {
                    g_chip8.running = false;
                    mn << "RET (stack underflow)";
                } else {
                    g_chip8.SP--;
                    g_chip8.PC = g_chip8.stack[g_chip8.SP];
                    mn << "RET -> PC=0x" << std::hex << std::uppercase << g_chip8.PC;
                }
            } else {
                mn << "UNKNOWN 0x" << std::hex << std::uppercase << opcode;
            }
            break;

        case 0x1000:
            g_chip8.PC = nnn;
            mn << "JP 0x" << std::hex << std::uppercase << nnn;
            break;

        case 0x2000:
            if (g_chip8.SP >= 16) {
                g_chip8.running = false;
                mn << "CALL (stack overflow)";
            } else {
                g_chip8.stack[g_chip8.SP] = g_chip8.PC;
                g_chip8.SP++;
                g_chip8.PC = nnn;
                mn << "CALL 0x" << std::hex << std::uppercase << nnn;
            }
            break;

        case 0x3000:
            if (g_chip8.V[x] == nn) {
                g_chip8.PC += 2;
            }
            mn << "SE V" << static_cast<int>(x) << ", 0x" << std::hex << std::uppercase
               << static_cast<int>(nn);
            break;

        case 0x4000:
            if (g_chip8.V[x] != nn) {
                g_chip8.PC += 2;
            }
            mn << "SNE V" << static_cast<int>(x) << ", 0x" << std::hex << std::uppercase
               << static_cast<int>(nn);
            break;

        case 0x5000:
            if (g_chip8.V[x] == g_chip8.V[y]) {
                g_chip8.PC += 2;
            }
            mn << "SE V" << static_cast<int>(x) << ", V" << static_cast<int>(y);
            break;

        case 0x6000:
            g_chip8.V[x] = nn;
            mn << "LD V" << static_cast<int>(x) << ", 0x" << std::hex << std::uppercase
               << static_cast<int>(nn);
            break;

        case 0x7000:
            g_chip8.V[x] += nn;
            mn << "ADD V" << static_cast<int>(x) << ", 0x" << std::hex << std::uppercase
               << static_cast<int>(nn);
            break;

        case 0x8000:
            switch (n) {
                case 0x0:
                    g_chip8.V[x] = g_chip8.V[y];
                    mn << "LD V" << static_cast<int>(x) << ", V" << static_cast<int>(y);
                    break;
                case 0x1:
                    g_chip8.V[x] |= g_chip8.V[y];
                    mn << "OR V" << static_cast<int>(x) << ", V" << static_cast<int>(y);
                    break;
                case 0x2:
                    g_chip8.V[x] &= g_chip8.V[y];
                    mn << "AND V" << static_cast<int>(x) << ", V" << static_cast<int>(y);
                    break;
                case 0x3:
                    g_chip8.V[x] ^= g_chip8.V[y];
                    mn << "XOR V" << static_cast<int>(x) << ", V" << static_cast<int>(y);
                    break;
                case 0x4: {
                    const uint16_t sum = static_cast<uint16_t>(g_chip8.V[x]) + g_chip8.V[y];
                    g_chip8.V[0xF] = sum > 255 ? 1 : 0;
                    g_chip8.V[x] = static_cast<uint8_t>(sum);
                    mn << "ADD V" << static_cast<int>(x) << ", V" << static_cast<int>(y);
                    break;
                }
                case 0x5:
                    g_chip8.V[0xF] = g_chip8.V[x] >= g_chip8.V[y] ? 1 : 0;
                    g_chip8.V[x] -= g_chip8.V[y];
                    mn << "SUB V" << static_cast<int>(x) << ", V" << static_cast<int>(y);
                    break;
                case 0x6: {
                    g_chip8.V[0xF] = g_chip8.V[x] & 0x1;
                    g_chip8.V[x] >>= 1;
                    mn << "SHR V" << static_cast<int>(x);
                    break;
                }
                case 0x7:
                    g_chip8.V[0xF] = g_chip8.V[y] >= g_chip8.V[x] ? 1 : 0;
                    g_chip8.V[x] = g_chip8.V[y] - g_chip8.V[x];
                    mn << "SUBN V" << static_cast<int>(x) << ", V" << static_cast<int>(y);
                    break;
                case 0xE: {
                    g_chip8.V[0xF] = (g_chip8.V[x] & 0x80) >> 7;
                    g_chip8.V[x] <<= 1;
                    mn << "SHL V" << static_cast<int>(x);
                    break;
                }
                default:
                    mn << "UNKNOWN 8xy" << static_cast<int>(n);
                    break;
            }
            break;

        case 0x9000:
            if (g_chip8.V[x] != g_chip8.V[y]) {
                g_chip8.PC += 2;
            }
            mn << "SNE V" << static_cast<int>(x) << ", V" << static_cast<int>(y);
            break;

        case 0xA000:
            g_chip8.I = nnn;
            mn << "LD I, 0x" << std::hex << std::uppercase << nnn;
            break;

        case 0xB000:
            g_chip8.PC = nnn + g_chip8.V[0];
            mn << "JP V0, 0x" << std::hex << std::uppercase << nnn;
            break;

        case 0xC000:
            g_chip8.V[x] = randByte() & nn;
            mn << "RND V" << static_cast<int>(x) << ", 0x" << std::hex << std::uppercase
               << static_cast<int>(nn);
            break;

        case 0xD000: {
            const bool collision = drawSprite(g_chip8.V[x], g_chip8.V[y], n);
            g_chip8.V[0xF] = collision ? 1 : 0;
            mn << "DRW V" << static_cast<int>(x) << ", V" << static_cast<int>(y) << ", "
               << static_cast<int>(n);
            break;
        }

        case 0xE000:
            if (nn == 0x9E) {
                if (g_chip8.keys[g_chip8.V[x] & 0x0F]) {
                    g_chip8.PC += 2;
                }
                mn << "SKP V" << static_cast<int>(x);
            } else if (nn == 0xA1) {
                if (!g_chip8.keys[g_chip8.V[x] & 0x0F]) {
                    g_chip8.PC += 2;
                }
                mn << "SKNP V" << static_cast<int>(x);
            } else {
                mn << "UNKNOWN Ex" << std::hex << std::uppercase << static_cast<int>(nn);
            }
            break;

        case 0xF000:
            switch (nn) {
                case 0x07:
                    g_chip8.V[x] = g_chip8.delayTimer;
                    mn << "LD V" << static_cast<int>(x) << ", DT";
                    break;
                case 0x0A: {
                    bool found = false;
                    for (int k = 0; k < 16; k++) {
                        if (g_chip8.keys[k]) {
                            g_chip8.V[x] = static_cast<uint8_t>(k);
                            mn << "LD V" << static_cast<int>(x) << ", K=" << k;
                            found = true;
                            break;
                        }
                    }
                    if (!found) {
                        g_chip8.PC -= 2;
                        mn << "LD V" << static_cast<int>(x) << ", K (waiting)";
                    }
                    break;
                }
                case 0x15:
                    g_chip8.delayTimer = g_chip8.V[x];
                    mn << "LD DT, V" << static_cast<int>(x);
                    break;
                case 0x18:
                    g_chip8.soundTimer = g_chip8.V[x];
                    mn << "LD ST, V" << static_cast<int>(x);
                    break;
                case 0x1E:
                    g_chip8.I += g_chip8.V[x];
                    mn << "ADD I, V" << static_cast<int>(x);
                    break;
                case 0x29:
                    g_chip8.I = static_cast<uint16_t>(0x50 + g_chip8.V[x] * 5);
                    mn << "LD F, V" << static_cast<int>(x);
                    break;
                case 0x33: {
                    g_chip8.memory[g_chip8.I] = g_chip8.V[x] / 100;
                    g_chip8.memory[g_chip8.I + 1] = (g_chip8.V[x] / 10) % 10;
                    g_chip8.memory[g_chip8.I + 2] = g_chip8.V[x] % 10;
                    mn << "LD B, V" << static_cast<int>(x);
                    break;
                }
                case 0x55:
                    for (int r = 0; r <= x; r++) {
                        g_chip8.memory[g_chip8.I + r] = g_chip8.V[r];
                    }
                    mn << "LD [I], V" << static_cast<int>(x);
                    break;
                case 0x65:
                    for (int r = 0; r <= x; r++) {
                        g_chip8.V[r] = g_chip8.memory[g_chip8.I + r];
                    }
                    mn << "LD V" << static_cast<int>(x) << ", [I]";
                    break;
                default:
                    mn << "UNKNOWN Fx" << std::hex << std::uppercase << static_cast<int>(nn);
                    break;
            }
            break;

        default:
            mn << "UNKNOWN";
            break;
    }

    return formatTrace(pcBefore, opcode, mn.str());
}

void chip8_tick_timers() {
    if (g_chip8.delayTimer > 0) {
        g_chip8.delayTimer--;
    }
    if (g_chip8.soundTimer > 0) {
        g_chip8.soundTimer--;
    }
}

void chip8_set_key(int key, bool pressed) {
    if (key >= 0 && key < 16) {
        g_chip8.keys[key] = pressed;
    }
}

const bool* chip8_get_display() {
    return g_chip8.display;
}

const uint8_t* chip8_get_v() {
    return g_chip8.V;
}

uint16_t chip8_get_i() {
    return g_chip8.I;
}

uint16_t chip8_get_pc() {
    return g_chip8.PC;
}

uint8_t chip8_get_sp() {
    return g_chip8.SP;
}

uint8_t chip8_get_delay_timer() {
    return g_chip8.delayTimer;
}

uint8_t chip8_get_sound_timer() {
    return g_chip8.soundTimer;
}

const uint8_t* chip8_get_memory() {
    return g_chip8.memory;
}

bool chip8_is_running() {
    return g_chip8.running;
}

bool chip8_has_rom() {
    return g_chip8.romLoaded;
}
