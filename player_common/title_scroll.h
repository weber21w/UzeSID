/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef UZE_PLAYER_TITLE_SCROLL_H
#define UZE_PLAYER_TITLE_SCROLL_H
#include <stdint.h>

/* Format-independent: NSF/SID/SAP title adapters can use the same display. */
#define PLAYER_TITLE_BYTES 64U
#define PLAYER_TITLE_COLUMNS 18U
#define PLAYER_TITLE_HOLD 120U
#define PLAYER_TITLE_RATE 8U
#define PLAYER_TITLE_GAP 3U
#define PLAYER_TITLE_BLANK 255U

/* Call once per video frame. Returns nonzero only when the window moves.
 * Title length must be < PLAYER_TITLE_BYTES; these counters use four bytes
 * including the caller's length, independent of its chosen string storage. */
static inline uint8_t PlayerTitleAdvance(uint8_t length, uint8_t visible,
        uint8_t *offset, uint8_t *hold, uint8_t *tick){
    if(length <= visible){
        *offset = 0; *hold = PLAYER_TITLE_HOLD; *tick = 0;
        return 0;
    }
    if(!*offset && *hold){ --*hold; return 0; }
    if(++*tick < PLAYER_TITLE_RATE) return 0;
    *tick = 0;
    if(++*offset >= length + PLAYER_TITLE_GAP){
        *offset = 0;
        *hold = PLAYER_TITLE_HOLD;
    }
    return 1;
}

/* A blank sentinel lets each player draw from either AVR or SPI RAM. */
static inline uint8_t PlayerTitleIndex(uint8_t length, uint8_t offset,
        uint8_t column, uint8_t visible){
    uint8_t index;
    if(!length) return PLAYER_TITLE_BLANK;
    if(length <= visible) return column < length ? column : PLAYER_TITLE_BLANK;
    index = (uint8_t)(offset + column);
    while(index >= length + PLAYER_TITLE_GAP) index -= length + PLAYER_TITLE_GAP;
    return index < length ? index : PLAYER_TITLE_BLANK;
}
#endif
