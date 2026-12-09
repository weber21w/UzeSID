/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef PLAYER_INPUT_H
#define PLAYER_INPUT_H
#include <stdint.h>
#include "player_keyboard.h"
/* UI mouse bits are separate from joypad X/A; raw SNES bits overlap them. */
#define PLAYER_BTN_MOUSE_LEFT 0x1000u
#define PLAYER_BTN_MOUSE_RIGHT 0x2000u
extern uint8_t player_input_key;
void PlayerInputInit(void);
void PlayerInputUpdate(uint16_t *buttons,uint16_t *previous,uint8_t ylimit);
#endif
