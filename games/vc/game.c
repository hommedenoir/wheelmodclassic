/* WheelModVC game layer: GTA Vice City 1.0 (gta-vc.exe; the SecuROM disc exe has plain game code).
   Read from gta-vc.exe 1.0 (see docs/vc-1.0-notes.md). Same design as GTA III, other addresses:

   CAutomobile::ProcessControlInputs(uint8 pad)  0x588DE0, called through the car vtable slot at 0x69ADD8.
     It reads the pad and writes:  car+0x298 steering (smoothed, -1..1, + = left)
                                   car+0x1EC front-wheel angle (radians, + = left)
                                             = PI/180 * lock * steering * |steering|   (Vice City steers on a curve)
                                   car+0x1F0 gas pedal (-1..1, negative = reverse)
                                   car+0x1F4 brake pedal (0..1)
                                   car+0x1F9 bit 0x20 handbrake on
   car+0x120 handling (handling+0xA0 steering lock in degrees), car+0x14 forward vector, car+0x34 position,
   car+0x70 move speed.   FindPlayerPed 0x4BC120, FindPlayerVehicle 0x4BC1E0, CPad::Pads 0x7DBCB0 (+0xF0 = controls off, word). */
#include "../../core/win.h"
#include "../../core/game.h"

typedef unsigned char u8;
#define VT_SLOT          0x69ADD8
#define FN_CONTROLS      0x588DE0
#define FN_FIND_PED      0x4BC120
#define FN_FIND_VEHICLE  0x4BC1E0
#define FN_GETPAD        0x4AB060
#define PAD0             0x7DBCB0
#define PAD_CONTROLS_OFF 0xF0

#define C_FWD      0x14
#define C_POS      0x34
#define C_SPEED    0x70
#define C_HANDLING 0x120
#define C_STEER    0x1EC
#define C_GAS      0x1F0
#define C_BRAKE    0x1F4
#define C_FLAGS    0x1F9     /* bit 0x20: handbrake */
#define C_STEERRATIO 0x298
#define H_LOCK     0xA0

void *g_vc_orig;
static void *(__cdecl *find_ped)(void)=(void*(__cdecl*)(void))FN_FIND_PED;
static void *(__cdecl *find_vehicle)(void)=(void*(__cdecl*)(void))FN_FIND_VEHICLE;

static int bytes_are(unsigned addr, const u8 *want, int n, const char *what){
    const u8 *p=(const u8*)addr; int i;
    for(i=0;i<n;i++) if(p[i]!=want[i]){ wm_logh("  not Vice City 1.0 code at ",addr,0); wm_log("    (",what); return 0; }
    return 1;
}
static float sqrt_(float x){ float r; if(x<=0) return 0; __asm__("fsqrt" : "=t"(r) : "0"(x)); return r; }

void __cdecl vc_post(u8 *car){
    wm_in in; wm_out o; u8 *ped; float *fwd, *pos, *spd, lock=0.6f; u8 *hd; int i;
    for(i=0;i<(int)sizeof in;i++) ((u8*)&in)[i]=0;
    ped=(u8*)find_ped();
    in.driving = ped && find_vehicle()==car && *(unsigned short*)((u8*)PAD0+PAD_CONTROLS_OFF)==0;
    in.car=car; in.kind=WM_KIND_CAR;
    fwd=(float*)(car+C_FWD); pos=(float*)(car+C_POS); spd=(float*)(car+C_SPEED);
    in.pos[0]=pos[0]; in.pos[1]=pos[1]; in.pos[2]=pos[2]; in.fwd[0]=fwd[0]; in.fwd[1]=fwd[1];
    hd=*(u8**)(car+C_HANDLING);
    if(hd){ float d=*(float*)(hd+H_LOCK); if(d>5&&d<80) lock=d*3.14159265f/180; }
    in.steer_lock=lock; in.front_grip=-1; in.game_gear=-2; in.game_rpm=-1; in.max_gear=5;
    wm_frame(&in,&o);
    if(!o.active) return;

    { float gas=o.gas, brake=o.brake, fspeed=spd[0]*fwd[0]+spd[1]*fwd[1]+spd[2]*fwd[2], s=-o.steer;
      /* the game shifts: brake while (nearly) stopped or rolling back = reverse, like the game's own logic */
      if(!o.sequential&&brake>0.05f&&gas<0.05f&&fspeed<0.01f){ gas=-brake; brake=0; }
      /* the wheel steers linearly; the game's own steering value is kept consistent with its curve */
      *(float*)(car+C_STEERRATIO)= s<0 ? -sqrt_(-s) : sqrt_(s);
      *(float*)(car+C_STEER)=-o.steer_rad;
      *(float*)(car+C_GAS)=gas;
      *(float*)(car+C_BRAKE)=brake;
      if(o.handbrake>0.5f) car[C_FLAGS]|=0x20; }
}

/* thiscall replacement: ecx = car, one stack argument (pad number), callee pops it */
__asm__(
".text\n"
".globl _vc_stub\n"
"_vc_stub:\n"
"  pushl %ecx\n"
"  pushl 8(%esp)\n"
"  call *_g_vc_orig\n"
"  popl %ecx\n"
"  pushal\n"
"  pushl %ecx\n"
"  call _vc_post\n"
"  addl $4, %esp\n"
"  popal\n"
"  ret $4\n");
extern void vc_stub(void);

int game_install(void){
    static const u8 controls[]={0x53,0x55,0x89,0xCD,0x83,0xEC,0x30};       /* push ebx; push ebp; mov ebp,ecx; sub esp,30h */
    static const u8 findped[] ={0x0F,0xB6,0x05,0xFB,0x0A,0xA1,0x00};       /* movzx eax, byte [0xA10AFB] */
    static const u8 getpad[]  ={0x8B,0x44,0x24,0x04,0x69,0xC0,0x14,0x01};  /* mov eax,[esp+4]; imul eax,eax,114h */
    DWORD old; void **slot=(void**)VT_SLOT;
    wm_log("Checking gta-vc.exe:",0);
    if(!bytes_are(FN_CONTROLS,controls,7,"car controls) - this is not Vice City 1.0 (1.1 and Steam are not supported yet)")||
       !bytes_are(FN_FIND_PED,findped,7,"find player)")||!bytes_are(FN_FIND_VEHICLE,findped,7,"find player vehicle)")||
       !bytes_are(FN_GETPAD,getpad,8,"pads)")) return 0;
    if(*slot!=(void*)FN_CONTROLS) wm_logh("  car controls slot holds ",(unsigned)*slot," (another mod hooked it?) - using that as the original");
    g_vc_orig=*slot;
    if(!VirtualProtect(slot,4,PAGE_EXECUTE_READWRITE,&old)){ wm_log("  cannot write the car controls slot",0); return 0; }
    *slot=(void*)vc_stub;
    VirtualProtect(slot,4,old,&old);
    wm_log("  Vice City 1.0: car controls hooked",0);
    return 1;
}
void game_action(void *car, int id, int pressed, int held){ (void)car; (void)id; (void)pressed; (void)held; }
void game_release_actions(void *car){ (void)car; }
