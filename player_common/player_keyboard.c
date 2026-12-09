/* SPDX-License-Identifier: GPL-3.0-or-later
 * Compact PS/2 set-2 decoder for the stock Uzebus keyboard interface.
 * Key positions follow kernel/keyboard.c; the kernel itself is unchanged. */
#include "player_keyboard.h"
#ifdef __AVR__
#include <avr/pgmspace.h>
#else
#define PROGMEM
#define pgm_read_byte(p) (*(const uint8_t *)(p))
#endif
static const uint8_t keys[0x84] PROGMEM={
    [0x0d]=PLAYER_KEY_TAB,[0x0e]='`',[0x15]='q',[0x16]='1',
    [0x1a]='z',[0x1b]='s',[0x1c]='a',[0x1d]='w',[0x1e]='2',
    [0x21]='c',[0x22]='x',[0x23]='d',[0x24]='e',[0x25]='4',[0x26]='3',
    [0x29]=' ',[0x2a]='v',[0x2b]='f',[0x2c]='t',[0x2d]='r',[0x2e]='5',
    [0x31]='n',[0x32]='b',[0x33]='h',[0x34]='g',[0x35]='y',[0x36]='6',
    [0x3a]='m',[0x3b]='j',[0x3c]='u',[0x3d]='7',[0x3e]='8',
    [0x41]=',',[0x42]='k',[0x43]='i',[0x44]='o',[0x45]='0',[0x46]='9',
    [0x49]='.',[0x4a]='/',[0x4b]='l',[0x4c]=';',[0x4d]='p',[0x4e]='-',
    [0x52]='\'',[0x54]='[',[0x55]='=',[0x5a]=PLAYER_KEY_ENTER,
    [0x5b]=']',[0x5d]='\\',[0x66]=PLAYER_KEY_BACKSPACE,[0x69]='1',
    [0x6b]='4',[0x6c]='7',[0x70]='0',[0x71]='.',[0x72]='2',[0x73]='5',
    [0x74]='6',[0x75]='8',[0x76]=PLAYER_KEY_ESCAPE,[0x79]='+',[0x7a]='3',
    [0x7b]='-',[0x7c]='*',[0x7d]='9'
};
static const char plain[] PROGMEM="`1234567890-=[]\\;',./";
static const char shifted[] PROGMEM="~!@#$%^&*()_+{}|:\"<>?";

#ifdef __AVR__
__attribute__((optimize("no-tree-switch-conversion","no-jump-tables")))
#endif
void PlayerKeyboardFeed(PlayerKeyboard *s,uint8_t scan){
    if(!scan||scan==0xff)return;
    if(s->pause){--s->pause;return;}
    if(scan==0xe1){s->pause=7;s->flags&=~(PLAYER_KB_EXTENDED|PLAYER_KB_BREAK);return;}
    if(scan==0xe0){s->flags|=PLAYER_KB_EXTENDED;return;}
    if(scan==0xf0){s->flags|=PLAYER_KB_BREAK;return;}
    uint8_t flags=s->flags;
    s->flags&=~(PLAYER_KB_EXTENDED|PLAYER_KB_BREAK);
    if(!(flags&PLAYER_KB_EXTENDED) && (scan==0x12||scan==0x59)){
        uint8_t bit=scan==0x12?PLAYER_KB_LSHIFT:PLAYER_KB_RSHIFT;
        if(flags&PLAYER_KB_BREAK)s->flags&=~bit;else s->flags|=bit;
        return;
    }
    if(flags&PLAYER_KB_BREAK)return;
    if(scan==0x58 && !(flags&PLAYER_KB_EXTENDED)){s->flags^=PLAYER_KB_CAPS;return;}
    uint8_t key=0;
    if(flags&PLAYER_KB_EXTENDED){
        switch(scan){
        case 0x6b:key=PLAYER_KEY_LEFT;break;
        case 0x72:key=PLAYER_KEY_DOWN;break;
        case 0x74:key=PLAYER_KEY_RIGHT;break;
        case 0x75:key=PLAYER_KEY_UP;break;
        case 0x7d:key=PLAYER_KEY_PAGEUP;break;
        case 0x7a:key=PLAYER_KEY_PAGEDOWN;break;
        case 0x71:key=PLAYER_KEY_DELETE;break;
        case 0x5a:key=PLAYER_KEY_ENTER;break;
        case 0x4a:key='/';break;
        }
    }else if(scan<sizeof(keys))key=pgm_read_byte(keys+scan);
    uint8_t shift=flags&(PLAYER_KB_LSHIFT|PLAYER_KB_RSHIFT);
    if(key>='a'&&key<='z'){
        if((shift!=0)^((flags&PLAYER_KB_CAPS)!=0))key-='a'-'A';
    }else if(shift){
        for(uint8_t i=0;i<sizeof(plain)-1;i++)
            if(key==pgm_read_byte(plain+i)){key=pgm_read_byte(shifted+i);break;}
    }
    if(key&&!s->key)s->key=key;
}
