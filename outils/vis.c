// SPDX-License-Identifier: GPL-2.0-or-later
#include "quantum.h"
#include "transactions.h"
#include "visuel.h"
#include "ledcfg.h"
#include "sync_timer.h"
#include <stdio.h>
#include <time.h>
#include <string.h>
static uint8_t leds=0; static bool gauche=true; static uint8_t raw[512]; static uint8_t col[70][3]; static matrix_row_t mat[10];
static uint8_t f_leds(void){return leds;} static void f_kb(report_keyboard_t*r){} static void f_nk(report_nkro_t*r){} static void f_m(report_mouse_t*r){} static void f_e(report_extra_t*r){}
static host_driver_t drv={f_leds,f_kb,f_nk,f_m,f_e};
matrix_row_t matrix_get_row(uint8_t r){return mat[r];} bool matrix_is_on(uint8_t r,uint8_t c){return mat[r]>>c&1;}
bool is_keyboard_left(void){return gauche;} static bool maitre=true; static slave_callback_t cb; bool is_keyboard_master(void){return maitre;}
void transaction_register_rpc(int8_t i,slave_callback_t c){cb=c;} static int envois; bool transaction_rpc_exec(int8_t i,uint8_t n,const void*b,uint8_t m,void*o){envois++;return true;}
void oled_set_cursor(uint8_t c,uint8_t l){} void oled_write_raw(const char*d,uint16_t n){memcpy(raw,d,n);}
uint8_t rgb_matrix_get_val(void){return 128;} void rgb_matrix_set_color(int i,uint8_t r,uint8_t g,uint8_t b){col[i][0]=r;col[i][1]=g;col[i][2]=b;}
void advance_time(uint32_t);
static void tick(int ms){for(int t=0;t<ms;t+=40){advance_time(40);action_exec(MAKE_TICK_EVENT);housekeeping_task_user();oled_task_user();}}
static void dump(const char*n){
 housekeeping_task_user(); rgb_matrix_indicators_advanced_user(0,35); rgb_matrix_indicators_advanced_user(35,70);
 printf("S %s",n); for(int i=0;i<70;i++)printf(" %d,%d,%d",col[i][0],col[i][1],col[i][2]); printf("\n");
 printf("O"); for(int i=0;i<512;i++)printf(" %d",raw[i]); printf("\n");}
#include <stdlib.h>
uint32_t sync_timer_read32(void){return timer_read32();}
int main(void){ gauche=!getenv("DROITE"); maitre=!getenv("ESCLAVE"); eeconfig_init(); eeconfig_read_keymap(&keymap_config); host_set_driver(&drv); layer_state_set(0); default_layer_set(1); keyboard_post_init_user();

#ifdef BENCH
 struct timespec a0,b0; clock_gettime(CLOCK_MONOTONIC,&a0); for(int i=0;i<20000;i++){advance_time(40);oled_task_user();} clock_gettime(CLOCK_MONOTONIC,&b0); printf("%.1f us par image (PC)\n",((b0.tv_sec-a0.tv_sec)*1e9+(b0.tv_nsec-a0.tv_nsec))/20000/1e3); return 0;
#endif
 char l[256],n[99]; int a,b,c;
 while(fgets(l,256,stdin)){
  if(sscanf(l,"K %d %d %d",&a,&b,&c)==3){ if(c)mat[a]|=1<<b; else mat[a]&=~(1<<b); keyevent_t e=MAKE_KEYEVENT(a,b,c);action_exec(e);tick(40);}
  else if(sscanf(l,"T %d",&a)==1)tick(a); else if(sscanf(l,"R %d",&a)==1){bepo_etat_t e={.dispo=a,.aide=1};default_layer_set(1<<a);cb(sizeof e,&e,0,0);}  else if(sscanf(l,"H %d",&a)==1)bepo_host_set(a); else if(sscanf(l,"S %98s",n)==1)dump(n);}
 fprintf(stderr,"envois %d\n",envois);}
void suspend_wakeup_init_kb(void){} void suspend_power_down_kb(void){} void led_suspend(void){} void led_wakeup(void){} void led_set(uint8_t x){} void mcu_reset(void){} void bootloader_jump(void){}
void eeconfig_update_rgb_matrix_default(void){} void eeconfig_force_flush_rgb_matrix(void){} bool process_underglow(uint16_t k,keyrecord_t*r){return true;} bool process_rgb_matrix(uint16_t k,keyrecord_t*r){return true;} void rgb_matrix_task(void){} void rgb_matrix_set_suspend_state(bool s){} bool oled_off(void){return true;}
