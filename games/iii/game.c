/* WheelModIII game layer: GTA III 1.0 (gta3.exe; the disc exe has the same code once SafeDisc has decrypted it).
   Everything here was read from gta3.exe 1.0 (see docs/iii-1.0-notes.md):

   CAutomobile::ProcessControlInputs(uint8 pad)  0x53B660, called through the car vtable slot at 0x600C64.
     It reads the pad and writes:  car+0x280 steering (smoothed, -1..1, + = left)
                                   car+0x1E8 front-wheel angle (radians, + = left) = PI * lock/180 * steering
                                   car+0x1EC gas pedal (-1..1, negative = reverse)
                                   car+0x1F0 brake pedal (0..1)
                                   car+0x1F5 bit 0x20 handbrake on
   car+0x128 handling (handling+0xA0 steering lock in degrees), car+0x14 forward vector, car+0x34 position,
   car+0x78 move speed.   FindPlayerPed 0x4A1150, FindPlayerVehicle 0x4A10C0, CPad::Pads 0x6F0360 (+0xDF = controls off).

   We put our own function in the vtable slot: it runs the game's function first, then overwrites its
   result with the wheel. Nothing is hooked until every byte we rely on matches 1.0. */
#include "../../core/win.h"
#include "../../core/game.h"

typedef unsigned char u8;
#define VT_SLOT          0x600C64
#define FN_CONTROLS      0x53B660
#define FN_FIND_PED      0x4A1150
#define FN_FIND_VEHICLE  0x4A10C0
#define PAD0             0x6F0360
#define PAD_CONTROLS_OFF 0xDF

#define C_FWD     0x14
#define C_POS     0x34
#define C_SPEED   0x78
#define C_HANDLING 0x128
#define C_STEER   0x1E8
#define C_GAS     0x1EC
#define C_BRAKE   0x1F0
#define C_FLAGS   0x1F5     /* bit 0x20: handbrake */
#define C_STEERRATIO 0x280
#define H_LOCK    0xA0

void *g_iii_orig;                         /* the game's ProcessControlInputs, used by the stub */
static void *(__cdecl *find_ped)(void)=(void*(__cdecl*)(void))FN_FIND_PED;
static void *(__cdecl *find_vehicle)(void)=(void*(__cdecl*)(void))FN_FIND_VEHICLE;

static int bytes_are(unsigned addr, const u8 *want, int n, const char *what){
    const u8 *p=(const u8*)addr; int i;
    for(i=0;i<n;i++) if(p[i]!=want[i]){ wm_logh("  not GTA III 1.0 code at ",addr,0); wm_log("    (",what); return 0; }
    return 1;
}

void __cdecl iii_post(u8 *car){
    wm_in in; wm_out o; u8 *ped; float *fwd, *pos, *spd, lock=0.6f; u8 *hd; int i;
    for(i=0;i<(int)sizeof in;i++) ((u8*)&in)[i]=0;
    ped=(u8*)find_ped();
    in.driving = ped && find_vehicle()==car && ((u8*)PAD0)[PAD_CONTROLS_OFF]==0;
    in.car=car; in.kind=WM_KIND_CAR;
    fwd=(float*)(car+C_FWD); pos=(float*)(car+C_POS); spd=(float*)(car+C_SPEED);
    in.pos[0]=pos[0]; in.pos[1]=pos[1]; in.pos[2]=pos[2]; in.fwd[0]=fwd[0]; in.fwd[1]=fwd[1];
    hd=*(u8**)(car+C_HANDLING);
    if(hd){ float d=*(float*)(hd+H_LOCK); if(d>5&&d<80) lock=d*3.14159265f/180; }
    in.steer_lock=lock; in.front_grip=-1; in.game_gear=-2; in.game_rpm=-1; in.max_gear=5;
    wm_frame(&in,&o);
    if(!o.active) return;

    { float gas=o.gas, brake=o.brake, fspeed=spd[0]*fwd[0]+spd[1]*fwd[1]+spd[2]*fwd[2];
      /* the game shifts: brake while (nearly) stopped or rolling back = reverse, like the game's own logic */
      if(!o.sequential&&brake>0.05f&&gas<0.05f&&fspeed<0.01f){ gas=-brake; brake=0; }
      *(float*)(car+C_STEERRATIO)=-o.steer;
      *(float*)(car+C_STEER)=-o.steer_rad;
      *(float*)(car+C_GAS)=gas;
      *(float*)(car+C_BRAKE)=brake;
      if(o.handbrake>0.5f) car[C_FLAGS]|=0x20; }
}

/* thiscall replacement: ecx = car, one stack argument (pad number), callee pops it */
__asm__(
".text\n"
".globl _iii_stub\n"
"_iii_stub:\n"
"  pushl %ecx\n"
"  pushl 8(%esp)\n"
"  call *_g_iii_orig\n"
"  popl %ecx\n"
"  pushal\n"
"  pushl %ecx\n"
"  call _iii_post\n"
"  addl $4, %esp\n"
"  popal\n"
"  ret $4\n");
extern void iii_stub(void);

int game_install(void){
    static const u8 entry10[]   ={0x55,0x89,0xE5,0x53};                       /* WinMain area, the usual 1.0 check */
    static const u8 controls[]  ={0x53,0x55,0x89,0xCD,0x83,0xEC,0x30};       /* push ebx; push ebp; mov ebp,ecx; sub esp,30h */
    static const u8 findped[]   ={0x0F,0xB6,0x05,0x61,0xCD,0x95,0x00};       /* movzx eax, byte [0x95CD61] */
    static const u8 findveh[]   ={0x0F,0xB6,0x05,0x61,0xCD,0x95,0x00};
    DWORD old; void **slot=(void**)VT_SLOT;
    wm_log("Checking gta3.exe:",0);
    if(!bytes_are(0x5C1E70,entry10,4,"version check)")) { wm_log("This is not GTA III 1.0 (1.1 and Steam are not supported yet).",0); return 0; }
    if(!bytes_are(FN_CONTROLS,controls,7,"car controls)")||!bytes_are(FN_FIND_PED,findped,7,"find player)")||!bytes_are(FN_FIND_VEHICLE,findveh,7,"find player vehicle)")) return 0;
    if(*slot!=(void*)FN_CONTROLS){
        wm_logh("  car controls slot holds ",(unsigned)*slot," (another mod hooked it?) - using that as the original");
    }
    g_iii_orig=*slot;
    if(!VirtualProtect(slot,4,PAGE_EXECUTE_READWRITE,&old)){ wm_log("  cannot write the car controls slot",0); return 0; }
    *slot=(void*)iii_stub;
    VirtualProtect(slot,4,old,&old);
    wm_log("  GTA III 1.0: car controls hooked",0);
    return 1;
}
void game_action(void *car, int id, int pressed, int held){ (void)car; (void)id; (void)pressed; (void)held; }
void game_release_actions(void *car){ (void)car; }
