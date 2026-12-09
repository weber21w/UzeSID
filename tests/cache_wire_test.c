/* Compare the AVR layout-copy path with the portable field codecs. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../Cache.c"
static u32 seed=1;
static void fill(u8 *p,unsigned n){while(n--){seed=seed*1664525u+1013904223u;*p++=(u8)(seed>>24);}}
int main(void){
    for(unsigned i=0;i<1000;i++){
        u8 raw[128],encoded[128];fill(raw,sizeof raw);
        UzesidLidxHeader lh;UzesidLidxRecord lr;UzesidUsdcHeader uh;UzesidUsdcEntry e;
        lidx_decode_header(&lh,raw);assert(!memcmp(&lh,raw,64));
        assert(lh.flags==UzesidRd32(raw+8)&&lh.crc32==UzesidRd32(raw+44));
        lidx_decode_record(&lr,raw);assert(!memcmp(&lr,raw,24));
        usdc_decode_header(&uh,raw);assert(!memcmp(&uh,raw,64));
        usdc_encode_header(&uh,encoded);assert(!memcmp(encoded,raw,64));
        usdc_decode_entry(&e,raw);
        assert(e.usd_size==UzesidRd32(raw+20)&&e.first_block==UzesidRd32(raw+36));
        assert(e.title[31]==0&&e.author[31]==0&&e.released[15]==0);
        raw[75]=raw[107]=raw[123]=0;
        usdc_encode_entry(&e,encoded);assert(!memcmp(encoded,raw,128));
    }
    puts("PASS: 1000 LIDX/USDC header, record and entry codec vectors");
}
