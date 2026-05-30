# CHIP-8 Virtual Machine Emulator

Computer architecture course project: a full **CHIP-8 interpreter** with a Win32 GUI for inspection, stepping, and running classic ROM programs.

## Requirements

- Windows 10 or later
- MinGW-w64 g++ (MSYS2 UCRT64 or Code::Blocks MinGW bundle)

No third-party libraries beyond standard Win32 (`user32`, `gdi32`, `comctl32`).

## Build

From the `prjekat/` directory:

```powershell
g++ -Wall -g -mwindows -o bin/Debug/prjekat.exe main.cpp app.cpp chip8.cpp display.cpp rom_loader.cpp -luser32 -lgdi32 -lcomctl32
```

Or open `prjekat.cbp` in Code::Blocks and press F9.

Copy ROMs next to the executable:

```powershell
mkdir bin\Debug\roms -Force
copy roms\*.ch8 bin\Debug\roms\
```

## Run

```powershell
cd bin\Debug
.\prjekat.exe
```

Pong loads automatically if `roms\pong.ch8` exists beside the executable.

## Controls

| Button | Action |
|--------|--------|
| Load ROM | Open a `.ch8` file |
| Run | Execute instructions continuously |
| Pause | Stop continuous execution |
| Step | Execute one instruction |
| Reset | Reset VM and reload last ROM |

## CHIP-8 keypad mapping

| CHIP-8 key | Keyboard |
|------------|----------|
| 1 2 3 C | 1 2 3 4 |
| 4 5 6 D | Q W E R |
| 7 8 9 E | A S D F |
| A 0 B | Z X C V |

Controls for the loaded game appear in the bottom status bar and update automatically when you **Load ROM**. Manuals are included for all ROMs in the [netpro2k/Chip8](https://github.com/netpro2k/Chip8/tree/master/games) collection.

### Pong (netpro2k ROM)

| Action | Keyboard |
|--------|----------|
| Left paddle up | **1** |
| Left paddle down | **Q** |

Keys are polled every frame while **Run** is active.

## Bundled ROMs

| File | Description |
|------|-------------|
| `roms/pong.ch8` | Classic Pong |
| `roms/snake.ch8` | Tapeworm (snake-style CHIP-8 game) |
| `roms/breakout.ch8` | Breakout |
| `roms/ibm.ch8` | IBM logo demo |

ROMs sourced from the [netpro2k/Chip8](https://github.com/netpro2k/Chip8) test collection.

## Project structure

| File | Purpose |
|------|---------|
| `chip8.cpp` | VM core: fetch-decode-execute, memory, registers, stack, timers |
| `display.cpp` | 64x32 framebuffer rendering |
| `rom_loader.cpp` | Load `.ch8` binaries |
| `app.cpp` | Win32 GUI, timers, keyboard input |
| `docs/CHIP8_ISA.md` | Instruction set reference |
| `docs/ARCHITECTURE.md` | System design for report/presentation |

## Presentation talking points

1. Programs are **binary ROM images** loaded into emulated RAM at `0x200`.
2. The CPU implements the full classic CHIP-8 **fetch-decode-execute** cycle.
3. **16 registers**, **4 KB memory**, **stack**, and **timers** match the CHIP-8 architecture.
4. The **display buffer** is updated by `DRW` sprite instructions (memory to pixels).
5. **Single-step mode** exposes register and memory state for debugging and demos.
