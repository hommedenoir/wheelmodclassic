/* Native tests (Linux/any x86): gearbox rules, force model, PE patcher. Build: see tests/run.sh */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../core/gearbox.h"
#include "../core/forcemodel.h"
#include "../core/devpolicy.h"
#define WM_DLL_NAME "WheelModSA.dll"
#include "../core/pepatch.h"
static int fails;
#define CHECK(c,msg) do{ if(!(c)){ printf("FAIL: %s\n",msg); fails++; } else printf("ok:   %s\n",msg); }while(0)

static void gearbox(void){
    gb_cfg c={1,0,1,150,0.35f,1}; gb_state s; gb_out o; unsigned t=1000;
    gb_reset(&s);
    gb_step(&s,&c,t,0,0,0,5,1,0,0,&o); CHECK(s.sel==1&&o.gas>0.99f,"starts in 1st, throttle passes");
    gb_step(&s,&c,t+=16,1,0,10,5,1,0,0,&o); CHECK(s.sel==2,"paddle up -> 2nd");
    CHECK(o.gas==0,"throttle cut right after the upshift");
    CHECK(o.clutch<0.2f,"auto-clutch opens on the shift");
    gb_step(&s,&c,t+=16,1,0,10,5,1,0,0,&o); CHECK(s.sel==2,"holding the paddle does not shift again");
    for(int i=0;i<40;i++) gb_step(&s,&c,t+=16,0,0,10,5,1,0,0,&o);
    CHECK(o.clutch>0.99f&&o.gas>0.99f,"clutch back in and throttle back after ~0.6 s");
    for(int i=0;i<8;i++){ gb_step(&s,&c,t+=16,1,0,20,5,1,0,0,&o); gb_step(&s,&c,t+=16,0,0,20,5,1,0,0,&o); }
    CHECK(s.sel==5,"stops at the car's top gear");
    for(int i=0;i<6;i++){ gb_step(&s,&c,t+=16,0,1,20,5,0,0,0,&o); gb_step(&s,&c,t+=16,0,0,20,5,0,0,0,&o); }
    CHECK(s.sel==0,"down to N while moving, never R");
    gb_step(&s,&c,t+=16,0,1,0.2f,5,0,0,0,&o); gb_step(&s,&c,t+=16,0,0,0.2f,5,1,0,0,&o);
    CHECK(s.sel==-1&&o.gas<-0.99f,"R when stopped, throttle drives backwards");
    gb_step(&s,&c,t+=16,0,0,0.2f,5,1,0,1,&o); CHECK(o.clutch==0&&o.free_rev,"clutch pedal down opens the clutch");
    c.sequential=0; gb_reset(&s); gb_step(&s,&c,t+=16,1,0,5,5,1,0,0,&o); CHECK(s.sel==1&&o.gas>0.99f,"Sequential=0: paddles ignored, game shifts");
}
static fm_cfg FC={0.4f,0,1, 0.2f,0.7f,30, 0.8f,0.18f,15, 1, 0.8f,0.6f,45,12,0, 0.4f,0.8f,3};
static float run(float steer_rad, float x, float turn_rate, float speed, float *speed_out, fm_parts *pp){
    fm_motion m={0}; fm_pose p={0}; fm_steer st={0}; float f=0, head=1.0f;
    static int car; fm_reset(); p.car=&car; st.x=x; st.lockfrac=0.27f; st.steer_rad=steer_rad; st.lock_rad=0.6f; st.lockdeg_wheel=120; st.front_grip=-1;
    for(int i=0;i<120;i++){ double t=i/60.0; head+=turn_rate/60;
        p.t=t; p.fwd[0]=cosf(head); p.fwd[1]=sinf(head); p.pos[0]+=speed/60*cosf(head); p.pos[1]+=speed/60*sinf(head);
        fm_update(&p,&m,3); f=fm_force(&FC,&m,&st,t,pp); }
    if(speed_out) *speed_out=m.speed; return f;
}
static void force(void){
    fm_parts pp; float sp;
    float f=run(0,0.2f,0,0,&sp,&pp); CHECK(f<0,"standing still, wheel turned right -> force back to centre");
    f=run(0,-0.2f,0,0,&sp,&pp); CHECK(f>0,"wheel turned left -> force to the right");
    run(0,0,0,20,&sp,&pp); CHECK(fabsf(sp-20)<0.5f,"speed from positions: 20 m/s measured");
    f=run(0,0.6f,0,0,&sp,&pp); CHECK(pp.lock<0,"past the car's steering lock -> soft lock pushes back");
    /* cornering left at speed with the front wheels pointing left (+): tyre force pulls towards centre (to the right, +) */
    run(0.1f,-0.05f,0.8f,15,&sp,&pp); CHECK(pp.tyre>0,"cornering left: tyre force pulls the wheel back towards centre");
    run(-0.1f,0.05f,-0.8f,15,&sp,&pp); CHECK(pp.tyre<0,"cornering right: mirror image");
    { fm_motion m={0}; fm_pose p={0}; int car; fm_reset(); p.car=&car; p.fwd[0]=1; int crashed=0;
      for(int i=0;i<240;i++){ p.t=i/60.0; float v=i<150?25:0; p.pos[0]+=v/60; fm_update(&p,&m,3); if(m.crash!=0) crashed=1; }
      CHECK(crashed,"sudden stop from 90 km/h -> crash jolt"); }
    { fm_motion m={0}; fm_pose p={0}; int car; fm_reset(); p.car=&car; p.fwd[0]=1; int crashed=0;
      for(int i=0;i<600;i++){ p.t=i/60.0; float v=i<300?25:25-(i-300)/60.0f*6; if(v<0)v=0; p.pos[0]+=v/60; fm_update(&p,&m,3); if(m.crash!=0) crashed=1; }
      CHECK(!crashed,"hard braking (0.6 g) is not a crash"); }
}
static unsigned char *rd(const char*p,long*n){ FILE*f=fopen(p,"rb"); if(!f) return 0; fseek(f,0,2); *n=ftell(f); rewind(f); unsigned char*b=malloc(*n); if(fread(b,1,*n,f)!=(size_t)*n) exit(1); fclose(f); return b; }
static void patcher(const char *exe){
    long n; unsigned char *b=rd(exe,&n), *o; size_t on; char m[100]; int r;
    if(!b){ printf("skip: patcher test (no %s)\n",exe); return; }
    o=malloc(n+0x10000); r=wm_patch(b,n,o,&on,m,sizeof m);
    CHECK(r==WM_OK,"patcher adds the import to a 32-bit exe");
    CHECK(wm_is_patched(o,on)&&!wm_is_patched(b,n),"patched exe is recognised, original is not");
    { unsigned char *o2=malloc(on+0x10000); size_t o2n; CHECK(wm_patch(o,on,o2,&o2n,m,sizeof m)==WM_ALREADY,"patching twice is refused"); }
    FILE *f=fopen("/tmp/wm_patched.exe","wb"); fwrite(o,1,on,f); fclose(f);
    CHECK(wm_protection(b,n)==0,"unprotected exe is not taken for SafeDisc");
    { unsigned pe=*(unsigned*)(b+0x3c), sec=pe+24+*(unsigned short*)(b+pe+20); unsigned char *sd=malloc(n), *o3=malloc(n+0x10000); size_t o3n;
      memcpy(sd,b,n); memcpy(sd+sec+40,"stxt371\0",8);           /* second section renamed like SafeDisc does */
      CHECK(wm_protection(sd,n)==1,"SafeDisc exe recognised (stxt section)");
      CHECK(wm_patch(sd,n,o3,&o3n,m,sizeof m)==WM_ERR,"SafeDisc exe is never edited");
      memcpy(sd+sec+40,".securom",8); CHECK(wm_protection(sd,n)==2,"SecuROM exe recognised"); }
}
static void devices(void){
    dp_list l={0}; unsigned T248V=0x044F,T248P=0xB696, NACV=0x146B,NACP=0x0D01, LOGV=0x046D,F310P=0xC216, G29P=0xC24F, XV=0x045E,XP=0x028E;
    /* what Windows reports: T248 = wheel, Nacon pad, Logitech F310 pad, Xbox pad */
    dp_note(&l,T248V,T248P,0x0116); dp_note(&l,NACV,NACP,0x0115); dp_note(&l,LOGV,F310P,0x0115); dp_note(&l,XV,XP,0x0115);
    CHECK(dp_pick_score(&l,T248V,T248P,1,T248V,T248P,1)==99,"T248 named in the ini is picked");
    CHECK(dp_pick_score(&l,T248V,T248P,1,0,0,1)==3,"T248 not in the ini: picked because it reports as a wheel");
    CHECK(dp_pick_score(&l,NACV,NACP,1,T248V,T248P,0)==0,"Nacon gamepad is never picked");
    CHECK(dp_pick_score(&l,LOGV,F310P,1,T248V,T248P,1)==0,"Logitech gamepad is never picked, despite the wheel brand");
    CHECK(dp_pick_score(&l,XV,XP,1,T248V,T248P,0)==0,"Xbox pad is never picked");
    CHECK(dp_hide(1,0x0116,T248V,T248P,T248V,T248P,0,0,0)==1,"T248 hidden from the game");
    CHECK(dp_hide(1,0x0115,NACV,NACP,T248V,T248P,1,T248V,T248P)==0,"Nacon stays visible to the game");
    CHECK(dp_hide(1,0x0115,LOGV,F310P,T248V,T248P,1,T248V,T248P)==0,"Logitech gamepad stays visible to the game");
    CHECK(dp_hide(1,0x0115,XV,XP,T248V,T248P,1,T248V,T248P)==0,"Xbox pad stays visible to the game");
    CHECK(dp_hide(1,0x0116,LOGV,G29P,T248V,T248P,1,T248V,T248P)==1,"a second wheel (G29) is hidden too");
    CHECK(dp_hide(0,0x0116,T248V,T248P,T248V,T248P,1,T248V,T248P)==0,"HideWheelFromGame=0 hides nothing");
    { dp_list e={0}; CHECK(dp_pick_score(&e,LOGV,G29P,1,T248V,T248P,1)==2,"no type information at all: brand fallback still finds a wheel"); }
}
int main(int c,char**v){ gearbox(); force(); devices(); patcher(c>1?v[1]:"bin/linktest/WheelModLinkTest-Patcher.exe");
    printf(fails?"\n%d FAILED\n":"\nall passed\n",fails); return fails!=0; }
