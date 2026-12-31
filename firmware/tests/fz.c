#include "editor_host.c"
static int why; static int loud_erase, erases, verbose; static uint32_t loud_at[4]; static int32_t loud_lv[4];
static uint32_t frames; static float *rec; static uint32_t rec_n, rec_cap;
static void xl_erase_hook(void){ erases++; int amp=0; for(int v=0;v<6;v++) amp|=xl_v[v].amp>>12;
  if ((amp && xl_own==1 && xl_fade>300)||xl_beat||(xl_level>400)) { if(loud_erase<4) loud_at[loud_erase]=fm1_ms,loud_lv[loud_erase]=xl_level; loud_erase++; if(why) printf("LOUD by itself: %d own %d level %u beat %d\n",why,xl_own,xl_level,xl_beat);} }
static void step(void){ static uint32_t acc,nb; int32_t o[CTL*2]; mix_block(o,CTL);
  for(uint32_t i=0;i<CTL*2;i++){ int32_t a=o[i]<0?-o[i]:o[i]; if(a>audio_peak)audio_peak=a; if(rec&&rec_n<rec_cap)rec[rec_n++]=o[i];}
  for(uint32_t i=1;i<CTL;i+=2){scope_bufr[scope_w&(SCOPE_N-1)]=vis_tap[2*i+1];scope_buf[scope_w++&(SCOPE_N-1)]=vis_tap[2*i];}
  acc+=CTL*10; while(acc>=441){acc-=441;fm1_ms++;} frames+=CTL;
  if(!(nb++%11)){ xl_input(); rx_take(); if(!(nb%22<11))return; xl_leds(); xl_draw(); why=1;autosave_tick();why=2;sections_flush();why=0; } }
static void ms(uint32_t n){ uint32_t e=fm1_ms+n; while((int32_t)(e-fm1_ms)>0) step(); }
static void key(int k,int on){ if(on)fm1_in.notes|=1u<<k; else fm1_in.notes&=~(1u<<k);}
static void btn(int b,int on){uint32_t m=1u<<panel.btn[b]; if(on)fm1_in.buttons|=m,edges_btn|=m; else fm1_in.buttons&=~m;}
static void tap(int b){btn(b,1);ms(40);btn(b,0);ms(40);}
static void ktap(int k){key(k,1);ms(60);key(k,0);ms(60);}
static void enc(int e,int n){encs[panel.enc[e]]+=n*panel.dir[e];}
static void pick(int i){ xl_choose(i); xl.pick_t=fm1_ms-200; ms(400);}
static void midi(int st,int a,int b){ midi_in_event((st>>4)|st<<8|a<<16|b<<24);}
static void boot(int ed){ flash_ok=1; song.master_q12=4096; settings_init(); panel_init(); for(int i=0;i<G_COUNT;i++)song.g[i]=GP[i].def; fm6_init();
  for(int i=0;i<NTRK;i++){track_defaults(&trk[i]); if(i<NPART){set_engine_of(&trk[i],TRK_DEF[i][0]);apply_preset_to(&trk[i],TRK_DEF[i][1]);trk[i].engine=trk[i].eng_req;} track_defaults_steps(&trk[i]);}
  TDRUM->p[P_E0]=DRUM_DEFAULT_KIT; song.sel=0; autosave_resume(); song.master_q12=4096; layers_init(); go_home(); ui.force=1; xl_ed=ed; fm1_ms=1000; xl_splash(); ms(300);}
static int held(void){int n=0;for(int p=0;p<NPART;p++)for(int i=0;i<NVOICE;i++)n+=trk[p].v[i].active!=0;return n;}
static int xla(void){int n=0;for(int v=0;v<6;v++)n+=xl_v[v].gate||xl_v[v].amp;return n;}
static uint32_t R=1; static uint32_t rn(uint32_t n){R^=R<<13;R^=R>>17;R^=R<<5;return (R>>3)%n;}
#include "cases.h"
