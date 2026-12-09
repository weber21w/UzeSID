#include <assert.h>
#include <stdio.h>
#include "../player_keyboard.h"
static unsigned char take(PlayerKeyboard *s){unsigned char k=s->key;s->key=0;return k;}
static void feed(PlayerKeyboard *s,unsigned char a,unsigned char b,unsigned char c){PlayerKeyboardFeed(s,a);PlayerKeyboardFeed(s,b);PlayerKeyboardFeed(s,c);}
int main(void){
    PlayerKeyboard s={0};
    PlayerKeyboardFeed(&s,0x1c);assert(take(&s)=='a');
    feed(&s,0xf0,0,0x1c);assert(!take(&s));
    feed(&s,0xe0,0,0x75);assert(take(&s)==PLAYER_KEY_UP);
    feed(&s,0xe0,0xf0,0x75);assert(!take(&s));
    PlayerKeyboardFeed(&s,0x75);assert(take(&s)=='8');
    PlayerKeyboardFeed(&s,0x12);PlayerKeyboardFeed(&s,0x59);
    feed(&s,0xf0,0x12,0x1c);assert(take(&s)=='A');
    PlayerKeyboardFeed(&s,0x4c);assert(take(&s)==':');
    feed(&s,0xf0,0x59,0x1c);assert(take(&s)=='a');
    PlayerKeyboardFeed(&s,0x58);PlayerKeyboardFeed(&s,0x1c);assert(take(&s)=='A');
    PlayerKeyboardFeed(&s,0x12);PlayerKeyboardFeed(&s,0x1c);assert(take(&s)=='a');
    feed(&s,0xf0,0x12,0x16);assert(take(&s)=='1');
    PlayerKeyboardFeed(&s,0x12);PlayerKeyboardFeed(&s,0x16);assert(take(&s)=='!');
    feed(&s,0xf0,0x12,0x58);
    PlayerKeyboardFeed(&s,0x1c);PlayerKeyboardFeed(&s,0x32);assert(take(&s)=='a');
    PlayerKeyboardFeed(&s,0xe1);
    unsigned char pause[]={0x14,0x77,0xe1,0xf0,0x14,0xf0,0x77};
    for(unsigned i=0;i<sizeof pause;i++)PlayerKeyboardFeed(&s,pause[i]);
    assert(!take(&s));assert(!s.flags&&!s.pause);
    feed(&s,0xe0,0x12,0x1c);assert(take(&s)=='a');
    for(unsigned n=0;n<256;n++){s=(PlayerKeyboard){0};PlayerKeyboardFeed(&s,n);}
    puts("PASS: scan-code bounds, idle gaps, extended keys, key releases, independent Shift keys, Caps Lock, punctuation, Pause and pending-key preservation");
}
