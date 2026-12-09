/* SPDX-License-Identifier: GPL-3.0-or-later
 * Shared SNES joypad/mouse and port-2 Uzebus keyboard input. */
#include <uzebox.h>
#include <util/atomic.h>
#include "player_input.h"
#define PlayerWait200ns() asm volatile("lpm\n\tlpm\n\t" ::: "r0")
extern uint16_t joypad1_status_lo,joypad2_status_lo,joypad1_status_hi,joypad2_status_hi;
static volatile uint8_t player_input_bus_busy,player_keyboard_present;
static PlayerKeyboard player_keyboard;
uint8_t player_input_key;

/* A command byte is exchanged MSB first, as in the stock keyboard driver. */
static uint8_t PlayerKeyboardByte(uint8_t command){
    uint8_t data=0;
    for(uint8_t i=0;i<8;i++){
        if(command&0x80)JOYPAD_OUT_PORT|=_BV(JOYPAD_LATCH_PIN);
        else JOYPAD_OUT_PORT&=~_BV(JOYPAD_LATCH_PIN);
        JOYPAD_OUT_PORT&=~_BV(JOYPAD_CLOCK_PIN);command<<=1;
        asm volatile("lpm\n\t" ::: "r0");
        data=(data<<1)|((JOYPAD_IN_PORT&_BV(JOYPAD_DATA2_PIN))!=0);
        JOYPAD_OUT_PORT|=_BV(JOYPAD_CLOCK_PIN);
    }
    JOYPAD_OUT_PORT&=~_BV(JOYPAD_LATCH_PIN);
    return data;
}
static void PlayerKeyboardPoll(void){
    if(player_input_bus_busy||player_keyboard.key)return;
    JOYPAD_OUT_PORT&=~_BV(JOYPAD_CLOCK_PIN);
    JOYPAD_OUT_PORT|=_BV(JOYPAD_LATCH_PIN);
    for(uint8_t i=0;i<5;i++)PlayerWait200ns();
    JOYPAD_OUT_PORT&=~_BV(JOYPAD_LATCH_PIN);
    JOYPAD_OUT_PORT|=_BV(JOYPAD_CLOCK_PIN);
    for(uint8_t i=0;i<5;i++)PlayerWait200ns();
    /* The first response is the pending scan code; ask for ID without losing
     * that scan. The next response identifies newer (CC) or legacy (00)
     * adapters. Ordinary controllers return neither; mouse clicks must never
     * become keyboard shortcuts. END closes the same transaction. */
    uint8_t scan=PlayerKeyboardByte(2),id=PlayerKeyboardByte(1);
    player_keyboard_present=(id==0xcc||id==0);
    if(player_keyboard_present)PlayerKeyboardFeed(&player_keyboard,scan);
    else {player_keyboard.flags=0;player_keyboard.pause=0;}
}
void PlayerInputInit(void){SetUserPostVsyncCallback(PlayerKeyboardPoll);}

static void PlayerInputWord(uint16_t *first,uint16_t *second){
    uint16_t a=0,b=0;
    for(uint8_t i=0;i<16;i++){
        a<<=1;b<<=1;
        JOYPAD_OUT_PORT&=~_BV(JOYPAD_CLOCK_PIN);
        if(!(JOYPAD_IN_PORT&_BV(JOYPAD_DATA1_PIN)))a|=1;
        if(!(JOYPAD_IN_PORT&_BV(JOYPAD_DATA2_PIN)))b|=1;
        JOYPAD_OUT_PORT|=_BV(JOYPAD_CLOCK_PIN);
        for(uint8_t j=0;j<34;j++)PlayerWait200ns();
    }
    *first=a;*second=b;
}
static uint16_t PlayerInputReverse(uint16_t word){
    uint16_t out=0;
    for(uint8_t i=0;i<16;i++){out=(out<<1)|(word&1);word>>=1;}
    return out;
}
static void PlayerInputRead(void){
    player_input_bus_busy=1;
    JOYPAD_OUT_PORT|=_BV(JOYPAD_LATCH_PIN);
    for(uint8_t i=0;i<9;i++)PlayerWait200ns();
    JOYPAD_OUT_PORT&=~_BV(JOYPAD_LATCH_PIN);
    PlayerInputWord(&joypad1_status_lo,&joypad2_status_lo);
    joypad1_status_lo=PlayerInputReverse(joypad1_status_lo);
    joypad2_status_lo=PlayerInputReverse(joypad2_status_lo);
    joypad1_status_hi=joypad2_status_hi=0;
    if(joypad1_status_lo==0xffff)joypad1_status_lo=0;
    if(player_keyboard_present||joypad2_status_lo==0xffff)joypad2_status_lo=0;
    const uint16_t reset=BTN_START|BTN_SELECT|BTN_Y|BTN_B;
    if(joypad1_status_lo==reset||joypad2_status_lo==reset)SoftReset();
    if((joypad1_status_lo|joypad2_status_lo)&MOUSE_SIGNATURE){
        for(uint8_t i=0;i<9;i++)PlayerWait200ns();
        PlayerInputWord(&joypad1_status_hi,&joypad2_status_hi);
    }
    player_input_bus_busy=0;
}
static uint8_t PlayerInputClamp(int16_t value,uint8_t maximum){
    return value<0?0:value>maximum?maximum:value;
}
static int8_t PlayerInputDelta(uint8_t value){return value&0x80?-(value&0x7f):value;}
__attribute__((optimize("no-tree-switch-conversion","no-jump-tables")))
static uint16_t PlayerInputKeyButtons(uint8_t key){
    switch(key){
    case PLAYER_KEY_UP:return BTN_UP;
    case PLAYER_KEY_DOWN:case PLAYER_KEY_TAB:return BTN_DOWN;
    case PLAYER_KEY_LEFT:return BTN_LEFT;
    case PLAYER_KEY_RIGHT:return BTN_RIGHT;
    case PLAYER_KEY_ENTER:case ' ':return BTN_Y;
    case PLAYER_KEY_ESCAPE:return BTN_B;
    case PLAYER_KEY_PAGEUP:return BTN_SL;
    case PLAYER_KEY_PAGEDOWN:case 'n':case 'N':return BTN_SR;
    case 's':case 'S':return BTN_X;
    }
    return 0;
}
void PlayerInputUpdate(uint16_t *buttons,uint16_t *previous,uint8_t ylimit){
    PlayerInputRead();*previous=*buttons;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE){player_input_key=player_keyboard.key;player_keyboard.key=0;}
    uint16_t keys=PlayerInputKeyButtons(player_input_key),pad=0;
    int16_t x=sprites[0].x,y=sprites[0].y;
    for(uint8_t port=0;port<2;port++){
        uint16_t standard=port?joypad2_status_lo:joypad1_status_lo;
        if(standard&MOUSE_SIGNATURE){
            if(standard&0x0200)pad|=PLAYER_BTN_MOUSE_LEFT;
            if(standard&0x0100)pad|=PLAYER_BTN_MOUSE_RIGHT;
            uint16_t motion=port?joypad2_status_hi:joypad1_status_hi;
            x+=PlayerInputDelta(motion);y+=PlayerInputDelta(motion>>8);
        }else pad|=standard&0x0fff;
    }
    *buttons=pad|keys;*previous&=~keys;
    uint8_t speed=keys&(BTN_LEFT|BTN_RIGHT|BTN_UP|BTN_DOWN)?8:(pad&BTN_SR)?1:2;
    if(*buttons&BTN_LEFT)x-=speed;else if(*buttons&BTN_RIGHT)x+=speed;
    if(*buttons&BTN_UP)y-=speed;else if(*buttons&BTN_DOWN)y+=speed;
    sprites[0].x=PlayerInputClamp(x,SCREEN_TILES_H*TILE_WIDTH-8);
    sprites[0].y=PlayerInputClamp(y,ylimit>4?ylimit-4:0);
}
