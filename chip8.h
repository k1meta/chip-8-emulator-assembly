#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

void chip8_reset();
bool chip8_load_rom(const uint8_t* data, size_t size);
std::string chip8_step();
void chip8_tick_timers();

void chip8_set_key(int key, bool pressed);

const bool* chip8_get_display();
const uint8_t* chip8_get_v();
uint16_t chip8_get_i();
uint16_t chip8_get_pc();
uint8_t chip8_get_sp();
uint8_t chip8_get_delay_timer();
uint8_t chip8_get_sound_timer();
const uint8_t* chip8_get_memory();
bool chip8_is_running();
bool chip8_has_rom();
