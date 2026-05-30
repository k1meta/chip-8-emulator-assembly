# System Architecture

## Overview

This project implements a **CHIP-8 virtual machine**: a software simulation of the COSMAC VIP CHIP-8 computer architecture. User programs (`.ch8` ROM files) are loaded into emulated memory and executed by an interpreter loop.

## Block diagram

```mermaid
flowchart TB
    subgraph host [Host Windows Application]
        GUI["app.cpp GUI"]
        Display["display.cpp 64x32 canvas"]
        Loader["rom_loader.cpp"]
    end

    subgraph vm [CHIP-8 Virtual Machine]
        CPU["chip8.cpp interpreter"]
        Regs["Registers V0-VF, I, PC, SP"]
        RAM["4096-byte memory"]
        Stack["Return stack"]
        Timers["Delay and sound timers"]
        FB["Display buffer 64x32"]
        Keys["16-key keypad state"]
    end

    Loader -->|"ROM bytes at 0x200"| RAM
    GUI -->|"Run / Step / Reset"| CPU
    GUI -->|"Key events"| Keys
    CPU --> Regs
    CPU --> RAM
    CPU --> Stack
    CPU --> Timers
    CPU --> FB
    CPU --> Keys
    Display -->|"reads pixels"| FB
    GUI --> Display
```

## Fetch-decode-execute

Each instruction cycle in `chip8_step()`:

1. Read 16-bit opcode from `memory[PC]` and `memory[PC+1]`.
2. Decode bit fields (top nibble determines instruction family).
3. Execute the operation (ALU, memory access, draw, flow control).
4. Update PC (normally +2; skips and jumps differ).

The GUI **Step** button calls `chip8_step()` once. **Run** uses a timer to call it repeatedly (~10 instructions per 2 ms tick).

## Memory organization

| Address | Content |
|---------|---------|
| `0x000`–`0x04F` | Reserved / interpreter use |
| `0x050`–`0x09F` | Hex font sprites (loaded on reset) |
| `0x0A0`–`0x1FF` | Reserved |
| `0x200`–`0xFFF` | Program ROM and runtime data |

Programs never execute below `0x200` in standard CHIP-8.

## Register file

Sixteen 8-bit registers `V0`–`VF` form the primary datapath. `VF` doubles as a flag for:

- Carry/borrow after arithmetic (`ADD Vx,Vy`, `SUB`, `SUBN`)
- Shift overflow bits (`SHR`, `SHL`)
- Sprite collision after `DRW`

The **index register** `I` holds memory addresses for sprites, BCD storage, and bulk register save/load.

## Stack mechanism

`CALL` pushes the return address (current PC) onto an internal 16-entry stack and jumps. `RET` pops and restores PC. This models subroutine calls without a conventional call stack in RAM.

## Display subsystem

The 64x32 framebuffer is internal to the VM. The `DRW Vx, Vy, N` instruction:

1. Reads N bytes from memory starting at address `I`.
2. Each byte is an 8-pixel row of a sprite.
3. Pixels are XORed onto the display (toggle on/off).
4. `VF` is set if any pixel was turned off (collision).

The host GUI reads this buffer and scales it to a window region via GDI.

## Timers

- **Delay timer (DT)**: Decrements at 60 Hz; used for game timing.
- **Sound timer (ST)**: Decrements at 60 Hz; non-zero indicates beep on original hardware.

The host runs `chip8_tick_timers()` on a 16 ms timer.

## Input

Sixteen logical keys map to a host keyboard layout. Key state is stored in `keys[0..15]`. Instructions `SKP`, `SKNP`, and `LD Vx, K` read this state.

## GUI inspection features

| Panel | Shows |
|-------|-------|
| Display | Live 64x32 output |
| Registers | V0–VF, I, PC, SP, DT, ST |
| Memory | Hex dump of `0x200`–`0x2FF`, PC row marked |
| Log | Per-instruction trace from `chip8_step()` |

These support single-step debugging and classroom demonstration of how machine state changes per instruction.

## Example execution trace

Loading Pong and stepping the first instructions might show:

```
PC=0200  2EAE  CALL 0x2AE
PC=0202  ...
```

Pressing **Step** repeatedly walks through the program while registers and memory update in the side panel.

## Design choices

- **Classic CHIP-8** only (no Super CHIP-8 extensions).
- **Modern shift semantics** for `8XY6`/`8XYE` (shift Vx, not Vy) for compatibility with common ROMs.
- **Non-blocking host UI**: no `Sleep` in the message loop; timers drive execution.
- **Blocking key read** for `FX0A`: PC stays on the instruction until a key is pressed.

## Files

| Module | Responsibility |
|--------|----------------|
| `chip8.cpp` | VM state and instruction implementation |
| `display.cpp` | Host rendering of VM framebuffer |
| `rom_loader.cpp` | File I/O for ROM images |
| `app.cpp` | Win32 window, controls, timers, input routing |
| `main.cpp` | Application entry point |
