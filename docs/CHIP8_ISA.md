# CHIP-8 Instruction Set (Classic)

Reference for the emulator implemented in this project. All instructions are 2 bytes, big-endian.

## Memory map

| Region | Address | Purpose |
|--------|---------|---------|
| Font data | `0x050`–`0x09F` | Built-in hex digit sprites (80 bytes) |
| Program | `0x200`–`0xFFF` | Loaded ROM image |
| Stack | Internal | 16 levels, 16-bit return addresses |
| Display | Internal | 64 x 32 pixels, monochrome |

## Registers

| Register | Size | Role |
|----------|------|------|
| V0–VF | 8 bits each | General purpose (VF = flag for carry/collision) |
| I | 16 bits | Index register (memory addresses) |
| PC | 16 bits | Program counter (starts at 0x200) |
| SP | 8 bits | Stack pointer |
| DT | 8 bits | Delay timer (decrements at 60 Hz) |
| ST | 8 bits | Sound timer (decrements at 60 Hz) |

## Instruction formats

| Format | Bits | Meaning |
|--------|------|---------|
| `NNNN` | `oooo nnnn nnnn nnnn` | 12-bit address |
| `NN` | `oooo oooo nnnn nnnn` | 8-bit constant |
| `X` | `oooo oxxx oooo oooo` | register index |
| `Y` | `oooo oooo oyyy oooo` | register index |
| `N` | `oooo oooo oooo nnnn` | 4-bit value |

## Opcode table

| Opcode | Mnemonic | Description |
|--------|----------|-------------|
| `00E0` | CLS | Clear display |
| `00EE` | RET | Return from subroutine |
| `1NNN` | JP addr | Jump to `NNN` |
| `2NNN` | CALL addr | Call subroutine at `NNN` |
| `3XNN` | SE Vx, byte | Skip if `Vx == NN` |
| `4XNN` | SNE Vx, byte | Skip if `Vx != NN` |
| `5XY0` | SE Vx, Vy | Skip if `Vx == Vy` |
| `6XNN` | LD Vx, byte | `Vx = NN` |
| `7XNN` | ADD Vx, byte | `Vx += NN` |
| `8XY0` | LD Vx, Vy | `Vx = Vy` |
| `8XY1` | OR Vx, Vy | `Vx \|= Vy` |
| `8XY2` | AND Vx, Vy | `Vx &= Vy` |
| `8XY3` | XOR Vx, Vy | `Vx ^= Vy` |
| `8XY4` | ADD Vx, Vy | `Vx += Vy`, VF = carry |
| `8XY5` | SUB Vx, Vy | `Vx -= Vy`, VF = NOT borrow |
| `8XY6` | SHR Vx | Shift Vx right, VF = LSB |
| `8XY7` | SUBN Vx, Vy | `Vx = Vy - Vx`, VF = NOT borrow |
| `8XYE` | SHL Vx | Shift Vx left, VF = MSB |
| `9XY0` | SNE Vx, Vy | Skip if `Vx != Vy` |
| `ANNN` | LD I, addr | `I = NNN` |
| `BNNN` | JP V0, addr | Jump to `NNN + V0` |
| `CXNN` | RND Vx, byte | `Vx = random AND NN` |
| `DXYN` | DRW Vx, Vy, n | Draw n-byte sprite at (Vx,Vy), XOR, VF = collision |
| `EX9E` | SKP Vx | Skip if key in Vx is pressed |
| `EXA1` | SKNP Vx | Skip if key in Vx is not pressed |
| `FX07` | LD Vx, DT | `Vx = delay timer` |
| `FX0A` | LD Vx, K | Wait for key, store in Vx |
| `FX15` | LD DT, Vx | `delay timer = Vx` |
| `FX18` | LD ST, Vx | `sound timer = Vx` |
| `FX1E` | ADD I, Vx | `I += Vx` |
| `FX29` | LD F, Vx | `I = sprite address for digit Vx` |
| `FX33` | LD B, Vx | Store BCD of Vx at M[I], M[I+1], M[I+2] |
| `FX55` | LD [I], Vx | Store V0..Vx in memory starting at I |
| `FX65` | LD Vx, [I] | Load V0..Vx from memory starting at I |

## Example program trace (ADD demo concept)

For a program that loads two values and adds them, execution looks like:

```
PC=0200  6005  LD V0, 0x05
PC=0202  6103  LD V1, 0x03
PC=0204  8014  ADD V0, V1
PC=0206  00EE  RET
```

After execution: `V0 = 0x08`, `VF = 0` (no carry).

## Fetch-decode-execute cycle

1. **Fetch**: Read opcode at `PC` and `PC+1`, combine as 16-bit value.
2. **Decode**: Split into `X`, `Y`, `N`, `NN`, `NNN` fields.
3. **Execute**: Perform operation; update registers, memory, PC, stack, or display.
4. **Advance**: Increment PC by 2 unless jump, call, return, or skip modifies it.
