/* SPDX-License-Identifier: GPL-3.0-or-later; native CUzeBox integration fixture. */
#define SDL_MAIN_HANDLED
#undef main
#define main player_test_emulator_main
#include "main.c"
#undef main
#include "cu_vdev.h"
#include "cu_multitap.h"
#include "cu_kbd.h"
int main(int argc,char **argv){
 if(argc!=2)return 2;
 appcfg_defaults(&main_cfg);main_headless=TRUE;main_unthrottled=TRUE;main_nolimit=TRUE;
 if(!guicore_init(GUICORE_HEADLESS,"Player input test"))return 3;
 audio_set_headless(TRUE);if(!audio_init())return 4;
 main_cfg.sd_timing_preset=CU_SPISD_PRESET_FAST;main_cfg.spiram_pages_mode=3;
 /* Keep the command pipes alive while the emulator resets host descriptors. */
 int saved_in=fcntl(0,F_DUPFD,100),saved_out=fcntl(1,F_DUPFD,100);
 if(!mainui_load_rom_file(argv[1]))return 5;
 dup2(saved_in,0);dup2(saved_out,1);close(saved_in);close(saved_out);
 char command[256];unsigned a,b,c;
 while(fgets(command,sizeof command,stdin)){
  if(sscanf(command,"frames %u",&a)==1){for(unsigned i=0;i<a;i++)frame_run(FALSE,FALSE);puts("@OK");}
  else if(sscanf(command,"read %u %u",&a,&b)==2){uint8 *ram=cu_avr_get_state()->sram;printf("@");for(unsigned i=0;i<b;i++)printf("%u ",ram[a+i]);puts("");}
  else if(sscanf(command,"write %u %u",&a,&b)==2){cu_avr_get_state()->sram[a]=b;puts("@OK");}
  else if(sscanf(command,"key %x",&a)==1){cu_kbd_debug_enqueue_port_byte(1,a);puts("@OK");}
  else if(sscanf(command,"pad %u %x",&a,&b)==2){cu_ctr_setsnes(a,b);puts("@OK");}
  else if(sscanf(command,"device %u %u",&a,&b)==2){
   if(a==1){cu_kbd_set_enabled(b==3);cu_kbd_bypassed=b==3?0:1;}
   if(b==0 || (a==1 && b==3))cu_multitap_set_slot_vdev(a,0,CU_VDEV_INVALID);
   else {c=cu_vdev_create((cu_vdev_type_t)b,"Player test device");cu_multitap_set_slot_vdev(a,0,c);}
   printf("@%u\n",cu_multitap_get_slot_vdev(a,0));
  }
  else if(sscanf(command,"packet %u %x %x",&a,&b,&c)==3){cu_vdev_set_packet_words(cu_multitap_get_slot_vdev(a,0),b,c);puts("@OK");}
  else if(command[0]=='q'){puts("@OK");fflush(stdout);break;}
  else puts("ERROR");
  fflush(stdout);
 }
 audio_quit();guicore_quit();return 0;
}
