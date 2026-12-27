/* WheelModSA game layer: GTA San Andreas 1.0 (gta_sa.exe 1.0 US or EU; the SecuROM disc exe has plain game code).
   Read from gta_sa.exe 1.0 EU (see docs/sa-1.0-notes.md). Same design as Vice City, other addresses:

   CAutomobile::ProcessControlInputs(uint8 pad)  0x6AD690, called through vtable slot 24 of three car vtables
     (0x871180, 0x871838, 0x871C88: CAutomobile and two cars built on it). It reads the pad and writes:
                                   car+0x58C steering (smoothed, -1..1, + = left)
                                   car+0x494 front-wheel angle (radians, + = left)
                                             = PI/180 * lock * steering * |steering|   (steers on a curve, like VC)
                                   car+0x49C gas pedal (-1..1, negative = reverse)
                                   car+0x4A0 brake pedal (0..1)
                                   car+0x428 bit 0x20 handbrake on
   car+0x384 handling (handling+0xA0 steering lock in degrees), car+0x14 matrix (+0x10 forward, +0x30 position),
   car+0x44 move speed.   FindPlayerPed(-1) 0x56E210, FindPlayerVehicle(-1,0) 0x56E0D0,
   CPad::GetPad 0x53FB70 -> CPad::Pads 0xB73458 (+0x10E = controls off, word). */
#include "../../core/win.h"
#include "../../core/game.h"

typedef unsigned char u8;
#define FN_CONTROLS      0x6AD690
#define FN_FIND_PED      0x56E210
#define FN_FIND_VEHICLE  0x56E0D0
#define FN_GETPAD        0x53FB70
#define PAD0             0xB73458
#define PAD_CONTROLS_OFF 0x10E

#define C_MATRIX   0x14
#define M_FWD      0x10
#define M_POS      0x30
#define C_SPEED    0x44
#define C_HANDLING 0x384
#define C_STEER    0x494
#define C_GAS      0x49C
#define C_BRAKE    0x4A0
#define C_FLAGS    0x428     /* bit 0x20: handbrake */
#define C_STEERRATIO 0x58C
#define H_LOCK     0xA0
#define H_GEARS    0x76      /* handling+0x2C transmission, +0x4A number of forward gears */
#define C_GEAR     0x4B4     /* current gear: 0 = reverse/standing, 1.. forward */

/* Paddle gearbox: cTransmission::CalculateDriveAcceleration 0x6D05E0 (thiscall, ret 20h) picks the gear from the
   speed and then works out the drive force for it. For the player's car we
   - call it through our wrapper from the car's call site 0x6B27F4 (E8 rel32), with the gear set to ours, and
   - turn its gear change at 0x6D0690 (mov [edi],dl; fld [0xC1CB40]) into "keep this gear" while that call runs. */
#define FN_DRIVE      0x6D05E0
#define CALL_DRIVE    0x6B27F4
#define GEARCHANGE    0x6D0690
#define GEAR_KEEP     0x6D06C0   /* continues with the gear as it is */
#define GEAR_CHANGED  0x6D0698   /* original path after the change */

static const unsigned SLOTS[3]={ 0x871180, 0x871838, 0x871C88 };
void *g_sa_orig[3];
u8 *g_sa_seq_car;            /* player's car while the paddle gearbox drives it, else 0 */
u8  g_sa_seq_gear;           /* gear byte to use for it */
u8  g_sa_lock;               /* 1 while the drive-force call for that car runs */
unsigned g_sa_ret;
static int g_sa_drive_ok;   /* paddle gearbox hooks are in */
static void *(__cdecl *find_ped)(int)=(void*(__cdecl*)(int))FN_FIND_PED;
static void *(__cdecl *find_vehicle)(int,int)=(void*(__cdecl*)(int,int))FN_FIND_VEHICLE;

static int bytes_are(unsigned addr, const u8 *want, int n, const char *what){
    const u8 *p=(const u8*)addr; int i;
    for(i=0;i<n;i++) if(p[i]!=want[i]){ wm_logh("  not San Andreas 1.0 code at ",addr,0); wm_log("    (",what); return 0; }
    return 1;
}
static float sqrt_(float x){ float r; if(x<=0) return 0; __asm__("fsqrt" : "=t"(r) : "0"(x)); return r; }

void __cdecl sa_post(u8 *car){
    wm_in in; wm_out o; u8 *ped, *m; float *fwd, *pos, *spd, lock=0.6f; u8 *hd; int i;
    for(i=0;i<(int)sizeof in;i++) ((u8*)&in)[i]=0;
    m=*(u8**)(car+C_MATRIX); if(!m) return;
    ped=(u8*)find_ped(-1);
    in.driving = ped && find_vehicle(-1,0)==car && *(unsigned short*)((u8*)PAD0+PAD_CONTROLS_OFF)==0;
    in.car=car; in.kind=WM_KIND_CAR;
    fwd=(float*)(m+M_FWD); pos=(float*)(m+M_POS); spd=(float*)(car+C_SPEED);
    in.pos[0]=pos[0]; in.pos[1]=pos[1]; in.pos[2]=pos[2]; in.fwd[0]=fwd[0]; in.fwd[1]=fwd[1];
    hd=*(u8**)(car+C_HANDLING);
    if(hd){ float d=*(float*)(hd+H_LOCK); if(d>5&&d<80) lock=d*3.14159265f/180; }
    in.steer_lock=lock; in.front_grip=-1; in.game_gear=car[C_GEAR]; in.game_rpm=-1;
    in.max_gear = hd && hd[H_GEARS]>=1 && hd[H_GEARS]<=6 ? hd[H_GEARS] : 5;
    wm_frame(&in,&o);
    if(!o.active||!o.sequential||!in.driving){ if(g_sa_seq_car==car) g_sa_seq_car=0; }
    if(!o.active) return;

    { float gas=o.gas, brake=o.brake, fspeed=spd[0]*fwd[0]+spd[1]*fwd[1]+spd[2]*fwd[2], s=-o.steer;
      if(!o.sequential&&brake>0.05f&&gas<0.05f&&fspeed<0.01f){ gas=-brake; brake=0; }
      if(o.sequential&&in.driving&&g_sa_drive_ok){
          int g=o.gear;
          if(g>in.max_gear) g=in.max_gear;
          if(g<0){ g_sa_seq_gear=0; if(gas>0) gas=-gas; }          /* R */
          else if(g==0){ g_sa_seq_gear=1; gas=0; }                  /* N: not driven */
          else { g_sa_seq_gear=(u8)g; if(gas<0) gas=0; }
          if(o.free_rev) gas=0; else gas*=o.clutch;
          g_sa_seq_car=car; }
      *(float*)(car+C_STEERRATIO)= s<0 ? -sqrt_(-s) : sqrt_(s);
      *(float*)(car+C_STEER)=-o.steer_rad;
      *(float*)(car+C_GAS)=gas;
      *(float*)(car+C_BRAKE)=brake;
      if(o.handbrake>0.5f) car[C_FLAGS]|=0x20; }
}

/* thiscall replacements: ecx = car, one stack argument (pad number), callee pops it. One stub per vtable. */
#define STUB(n) \
__asm__(".text\n.globl _sa_stub" #n "\n_sa_stub" #n ":\n" \
"  pushl %ecx\n  pushl 8(%esp)\n  call *_g_sa_orig+4*" #n "\n  popl %ecx\n" \
"  pushal\n  pushl %ecx\n  call _sa_post\n  addl $4, %esp\n  popal\n  ret $4\n");
STUB(0) STUB(1) STUB(2)
extern void sa_stub0(void), sa_stub1(void), sa_stub2(void);

/* call-site wrapper: esi = the car at 0x6B27F4. Arguments stay on the stack for the original (it pops 20h). */
__asm__(".text\n.globl _sa_drive_wrap\n_sa_drive_wrap:\n"
"  cmpl _g_sa_seq_car, %esi\n  jne 1f\n  testl %esi, %esi\n  jz 1f\n"
"  movb _g_sa_seq_gear, %al\n  movb %al, 0x4B4(%esi)\n  movb $1, _g_sa_lock\n"
"1:\n  popl _g_sa_ret\n  movl $0x6D05E0, %eax\n  call *%eax\n  movb $0, _g_sa_lock\n  pushl _g_sa_ret\n  ret\n");
/* replaces the gear change in the drive-force code */
__asm__(".text\n.globl _sa_gear_cave\n_sa_gear_cave:\n"
"  cmpb $0, _g_sa_lock\n  jne 2f\n  movb %dl, (%edi)\n  flds 0xC1CB40\n  pushl $0x6D0698\n  ret\n"
"2:\n  pushl $0x6D06C0\n  ret\n");
extern void sa_drive_wrap(void), sa_gear_cave(void);

static int install_gearbox(void){
    static const u8 call_site[]={0xE8};
    static const u8 change[]={0x88,0x17,0xD9,0x05,0x40,0xCB,0xC1,0x00};
    static const u8 drive[]={0x8B,0x44,0x24,0x10,0x8B,0x10,0x89,0x15,0x40,0xCB,0xC1,0x00};
    DWORD old; u8 *p;
    if(!bytes_are(FN_DRIVE,drive,12,"drive force)")||!bytes_are(GEARCHANGE,change,8,"gear change)")||
       !bytes_are(CALL_DRIVE,call_site,1,"drive force call)")) return 0;
    if(*(int*)(CALL_DRIVE+1)+CALL_DRIVE+5!=FN_DRIVE){ wm_log("  drive force call goes somewhere else - paddle gearbox off",0); return 0; }
    p=(u8*)CALL_DRIVE;
    if(!VirtualProtect(p,5,PAGE_EXECUTE_READWRITE,&old)) return 0;
    *(int*)(p+1)=(int)((u8*)sa_drive_wrap-(p+5)); VirtualProtect(p,5,old,&old);
    p=(u8*)GEARCHANGE;
    if(!VirtualProtect(p,8,PAGE_EXECUTE_READWRITE,&old)) return 0;
    p[0]=0xE9; *(int*)(p+1)=(int)((u8*)sa_gear_cave-(p+5)); p[5]=0x90; p[6]=0x90; p[7]=0x90;
    VirtualProtect(p,8,old,&old);
    return 1;
}

int game_install(void){
    static const u8 controls[]={0x83,0xEC,0x18,0x53,0x8A,0x5C,0x24,0x20};          /* sub esp,18h; push ebx; mov bl,[esp+20h] */
    static const u8 findped[] ={0x8B,0x44,0x24,0x04,0x85,0xC0,0x7D,0x07,0x0F,0xB6,0x05,0x74,0xCD,0xB7,0x00};
    static const u8 getpad[]  ={0x8B,0x44,0x24,0x04,0x69,0xC0,0x34,0x01,0x00,0x00,0x05,0x58,0x34,0xB7,0x00};
    void (*stubs[3])(void)={ sa_stub0, sa_stub1, sa_stub2 };
    DWORD old; int i, n=0;
    wm_log("Checking gta_sa.exe:",0);
    if(*(unsigned*)0x8245BC==0x94BF) wm_log("  version: 1.0 EU",0);
    else if(*(unsigned*)0x82457C==0x94BF) wm_log("  version: 1.0 US",0);
    else { wm_log("  this is not San Andreas 1.0 (1.01, Steam and the Definitive Edition are not supported)",0); return 0; }
    if(!bytes_are(FN_CONTROLS,controls,8,"car controls)")||
       !bytes_are(FN_FIND_PED,findped,15,"find player)")||!bytes_are(FN_FIND_VEHICLE,findped,15,"find player vehicle)")||
       !bytes_are(FN_GETPAD,getpad,15,"pads)")) return 0;
    for(i=0;i<3;i++){
        void **slot=(void**)SLOTS[i];
        if(*slot!=(void*)FN_CONTROLS){ wm_logh("  car controls slot ",SLOTS[i]," holds something else - left alone"); continue; }
        g_sa_orig[i]=*slot;
        if(!VirtualProtect(slot,4,PAGE_EXECUTE_READWRITE,&old)){ wm_log("  cannot write a car controls slot",0); continue; }
        *slot=(void*)stubs[i]; VirtualProtect(slot,4,old,&old); n++;
    }
    if(!n){ wm_log("  no car controls slot could be hooked",0); return 0; }
    g_sa_drive_ok=install_gearbox();
    wm_log(g_sa_drive_ok?"  paddle gearbox hooked (San Andreas no longer shifts the player's car when Sequential=1)":"  paddle gearbox NOT hooked - the game keeps shifting",0);
    wm_log("  San Andreas 1.0: car controls hooked",0);
    return 1;
}
void game_action(void *car, int id, int pressed, int held){ (void)car; (void)id; (void)pressed; (void)held; }
void game_release_actions(void *car){ (void)car; }
