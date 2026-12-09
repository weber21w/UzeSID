/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef PLAYER_KEYBOARD_H
#define PLAYER_KEYBOARD_H
#include <stdint.h>
/* Match the public Uzebox keyboard key values. */
enum {
    PLAYER_KEY_BACKSPACE=8, PLAYER_KEY_TAB=9, PLAYER_KEY_PAGEUP=11,
    PLAYER_KEY_PAGEDOWN=12, PLAYER_KEY_ENTER=13, PLAYER_KEY_UP=26,
    PLAYER_KEY_ESCAPE=27, PLAYER_KEY_DOWN=28, PLAYER_KEY_LEFT=29,
    PLAYER_KEY_RIGHT=30, PLAYER_KEY_DELETE=6
};
enum {PLAYER_KB_LSHIFT=1, PLAYER_KB_RSHIFT=2, PLAYER_KB_CAPS=4,
      PLAYER_KB_BREAK=8, PLAYER_KB_EXTENDED=16};
typedef struct {uint8_t flags, pause; volatile uint8_t key;} PlayerKeyboard;
void PlayerKeyboardFeed(PlayerKeyboard *state, uint8_t scan);
#endif
