// SPDX-License-Identifier: GPL-2.0-or-later
#include "quantum.h"
#include "host.h"
#include "bepo_host.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static uint8_t leds=0; // num lock state sim
static uint8_t prev[6];
static uint8_t f_leds(void){return leds;}
static void f_kb(report_keyboard_t*r){
  for(int i=0;i<6;i++) if(r->keys[i]==KC_NUM_LOCK){int was=0;for(int j=0;j<6;j++)was|=prev[j]==KC_NUM_LOCK; if(!was) leds^=1;}
  memcpy(prev,r->keys,6);
  printf("R %d",r->mods); for(int i=0;i<6;i++) if(r->keys[i]) printf(" %d",r->keys[i]); printf("\n");}
static void f_nk(report_nkro_t*r){} static void f_m(report_mouse_t*r){} static void f_e(report_extra_t*r){}
static host_driver_t drv={f_leds,f_kb,f_nk,f_m,f_e};
matrix_row_t matrix_get_row(uint8_t r){return 0;}
static void ev(int r,int c,int p){ keyevent_t e=MAKE_KEYEVENT(r,c,p); action_exec(e); }
void advance_time(uint32_t);
int main(int argc,char**argv){
  eeconfig_init(); eeconfig_read_keymap(&keymap_config); host_set_driver(&drv); layer_state_set(0); default_layer_set(1);
  char line[256];
  while(fgets(line,sizeof line,stdin)){
    int a,b,c;
    if(sscanf(line,"K %d %d %d",&a,&b,&c)==3){ev(a,b,c);advance_time(20);action_exec(MAKE_TICK_EVENT);}
    else if(sscanf(line,"H %d",&a)==1) bepo_host_set(a);
    else if(sscanf(line,"D %d",&a)==1) bepo_dispo_set(a);
    else if(sscanf(line,"W %d",&a)==1) {for(bepo_etat_t e_;bepo_etat_lire(&e_),e_.uni!=a;){keyrecord_t r={.event={.pressed=true}};process_record_bepo_host(BH_WINC,&r);}}
    else if(sscanf(line,"T %d",&a)==1) {for(int z=0;z<a;z+=10){advance_time(10);action_exec(MAKE_TICK_EVENT);bepo_host_tache();}}
    else if(sscanf(line,"N %d",&a)==1) leds=a;
    else if(line[0]=='#') printf("%s",line);
  } return 0;}
void suspend_wakeup_init_kb(void){} void suspend_power_down_kb(void){} void led_suspend(void){} void led_wakeup(void){} void led_set(uint8_t x){} void mcu_reset(void){} void bootloader_jump(void){}

void visuel_init(void){} void visuel_sync(void){}
