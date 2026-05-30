#include "rom_manual.h"

#include <algorithm>
#include <cctype>
#include <string>

namespace {

const char* kKeypadMap =
    "Keypad: 1 2 3 4 | Q W E R | A S D F | Z X C V";

std::string basenameLower(const std::string& path) {
    size_t pos = path.find_last_of("\\/");
    std::string name = pos == std::string::npos ? path : path.substr(pos + 1);
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return name;
}

std::string manualFor(const std::string& name) {
    if (name == "pong.ch8") {
        return "Pong: 1 = paddle up, Q = paddle down.";
    }
    if (name == "pong2.ch8" || name == "vers.ch8" || name == "squash.ch8") {
        return "Two-player Pong: Player 1: 1/Q. Player 2: 4/R (keys 4 and R).";
    }
    if (name == "breakout.ch8" || name == "vbrix.ch8" || name == "brix.ch8") {
        return "Breakout/Brix: Q = paddle left, E = paddle right.";
    }
    if (name == "connect4.ch8") {
        return "Connect 4: 1-7 = drop in column (keys 1, 2, 3, 4, Q, W, E).";
    }
    if (name == "tapeworm.ch8" || name == "snake.ch8") {
        return "Snake/Tapeworm: 2/4/6/8 = turn (keys W, Q, E, S).";
    }
    if (name == "tetris.ch8") {
        return "Tetris: Q/E = move, W = rotate, S = soft drop (try 4/6/5/8 if unsure).";
    }
    if (name == "invaders.ch8") {
        return "Invaders: Q/E = move, W or 2 = fire.";
    }
    if (name == "tictac.ch8") {
        return "Tic-tac-toe: 1-9 on keypad (1 top-left ... 9 bottom-right). Use 1-9, QWER, ASDF.";
    }
    if (name == "15puzzle.ch8" || name == "puzzle.ch8") {
        return "15 Puzzle: 2/4/6/8 = slide tile (W, Q, E, S).";
    }
    if (name == "maze.ch8" || name == "blinky.ch8" || name == "cave.ch8") {
        return "Maze/Blinky/Cave: 2/4/6/8 = move (W, Q, E, S).";
    }
    if (name == "tank.ch8") {
        return "Tank: 2/4/6/8 = move (W, Q, E, S). F = fire.";
    }
    if (name == "missile.ch8" || name == "rocket.ch8" || name == "ufo.ch8") {
        return "Missile/Rocket/UFO: Q/E = steer or move left/right.";
    }
    if (name == "syzygy.ch8") {
        return "Syzygy: Q/E = move, W = fire.";
    }
    if (name == "wall.ch8" || name == "wipeoff.ch8" || name == "filter.ch8" || name == "blitz.ch8") {
        return "Paddle game: Q/E or 1/Q = move paddle left/right or up/down.";
    }
    if (name == "hidden.ch8") {
        return "Hidden: Q/W/E/S = move (4/5/6/8). X = action.";
    }
    if (name == "guess.ch8" || name == "merlin.ch8") {
        return "Guess/Merlin: number keys 0-F (0-9, QWER...). Follow on-screen prompts.";
    }
    if (name == "ibm.ch8" || name == "c8pic.ch8" || name == "kaleid.ch8" || name == "x-mirror.ch8") {
        return "Demo program: no controls needed. Press Run and watch.";
    }
    return "Custom ROM: try 2/4/6/8 (W/Q/E/S) for movement, Q/E for paddles, 1-4 for actions.";
}

}  // namespace

std::string get_rom_manual(const std::string& romPath) {
    if (romPath.empty()) {
        return std::string("Load a ROM to see game controls. ") + kKeypadMap;
    }

    const std::string name = basenameLower(romPath);
    return manualFor(name) + std::string("  |  ") + kKeypadMap;
}
