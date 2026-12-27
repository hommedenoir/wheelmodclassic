/* Core of WheelMod Classic: settings, log, wheel on/off, take-over, gearbox, force feedback.
   The game layer calls wm_frame() for the player's vehicle once per physics step. */
#include "win.h"
#include "util.h"
#include "mathx.h"
#include "game.h"
#include "input.h"
#include "actions.h"
#include "gearbox.h"
#include "forcemodel.h"
#include "ffb.h"
#include "devpolicy.h"
#include "ffbshare.h"
int wm_scan_devices(void);   /* proxy.c */
static dp_list g_devs;      /* controllers Windows reported, with their type */

#define CORE_VERSION "0.1.0"

static HMODULE g_self; static char g_dir[600], g_ini[700], g_log[700];
static in_cfg IC; static gb_cfg GC; static fm_cfg FC;
static struct { float rot_deg, ratio, quick, reverse_speed; int takeover_on_move, debug_log, ffb_on, ffb_log, hide; } C;
static long long g_qpf;

/* ---------- log ---------- */
void wm_log(const char *a,const char *b){
    HANDLE h; DWORD w;
    h=CreateFileA(g_log,GENERIC_WRITE,FILE_SHARE_READ,0,OPEN_ALWAYS,0,0); if(h==INVALID_HANDLE_VALUE) return;
    SetFilePointer(h,0,0,FILE_END);
    WriteFile(h,a,u_len(a),&w,0); if(b) WriteFile(h,b,u_len(b),&w,0); WriteFile(h,"\r\n",2,&w,0); CloseHandle(h);
}
void wm_logh(const char *a,unsigned v,const char *b){ char t[12], l[300]; u_hex(t,v,8); u_cpy(l,sizeof l,a); u_cat(l,sizeof l,t); if(b) u_cat(l,sizeof l,b); wm_log(l,0); }
static void ftoa2(char *o,float v){ char t[16]; int neg=v<0; unsigned w,f; if(neg) v=-v; if(v>99999) v=99999;
    w=(unsigned)v; f=(unsigned)((v-(float)w)*100+0.5f); if(f>=100){ w++; f-=100; }
    o[0]=0; if(neg) u_cat(o,16,"-"); u_dec(t,w); u_cat(o,16,t); u_cat(o,16,"."); if(f<10) u_cat(o,16,"0"); u_dec(t,f); u_cat(o,16,t); }

/* ---------- settings ---------- */
static const char *INI_TOP =
"; Axes: X Y Z R U V (or none). Buttons: 1-32 (0 = none). Changes are read when the game starts.\r\n"
"[Device]\r\n"
"VID=044F   ; 044F = Thrustmaster. If this wheel is not connected, AutoDetect picks one\r\n"
"PID=B696   ; B696 = T248\r\n"
"AutoDetect=1   ; 1 = use the first wheel found (any brand), never an Xbox pad\r\n"
"\r\n[Axes]\r\n"
"SteerAxis=X\r\nThrottleAxis=Y\r\nBrakeAxis=Z\r\nClutchAxis=R   ; none = no clutch pedal\r\nHandbrakeAxis=none   ; an analogue handbrake, if you have one\r\n"
"InvertSteer=0\r\nInvertThrottle=1   ; most pedals report full scale when released\r\nInvertBrake=1\r\nInvertClutch=1\r\nInvertHandbrake=0\r\n"
"CombinedPedals=0   ; 1 = old wheels where throttle and brake are one axis (ThrottleAxis)\r\n"
"\r\n[Tuning]\r\n"
"WheelRotationDeg=900   ; what the wheel is set to in its driver\r\n"
"SteeringRatio=2   ; wheel degrees per degree of front-wheel angle. Lower = quicker steering\r\n"
"SteerQuickness=1\r\nSteerDeadzone=0.02\r\nPedalDeadzone=0.03\r\nPedalSaturation=0.97\r\n"
"ReverseSpeed=1   ; m/s: below this you can shift into R and out of it\r\n"
"\r\n[Gearbox]\r\n"
"Sequential=1   ; 1 = you shift with the paddles (R-N-1-2-...), 0 = the game shifts\r\n"
"ShiftUpButton=2   ; T248 right paddle\r\nShiftDownButton=1   ; T248 left paddle\r\n"
"ClutchMode=Auto   ; Auto = the mod works the clutch, the pedal overrides it. Manual = only your pedal\r\n"
"ClutchInTime=0.35\r\nThrottleCut=1\r\nShiftTimeMs=150\r\n"
"\r\n[Behaviour]\r\n"
"TakeOverOnlyWhenMoved=1   ; the wheel takes over once you move it, so a controller still works\r\n"
"HideWheelFromGame=1   ; 1 = the game's own controller code does not see the wheel (stops pedals pulling the camera)\r\n"
"DebugLog=0   ; 1 = log pedals, gears and the car twice a second (for testing)\r\n"
"FfbLog=0   ; 1 = log every part of the force 25 times a second (for testing)\r\n"
"\r\n[ForceFeedback]\r\n"
"FfbEnabled=1\r\nFfbHelper=1   ; 1 = force feedback runs in WheelModFFB.exe (needed for old games), 0 = inside the game\r\nFfbGain=0.4\r\nFfbInvert=0   ; 1 if the wheel pushes AWAY from the centre\r\n"
"SpringMin=0.2\r\nSpringMax=0.7\r\nSpringFullSpeed=30\r\nDamperMax=0.8\r\nDamperMin=0.18\r\nDamperFadeSpeed=15\r\n"
"SoftLockStrength=1\r\nSatGain=0.8\r\nSatDamping=0.6\r\nSatWheelDeg=45\r\nSatFullSpeed=12\r\nSatPeakDeg=0\r\n"
"DetailGain=0.4\r\nCollisionGain=0.8\r\nCollisionG=3\r\nAirMakesLight=1\r\n"
"\r\n[ButtonMap]\r\n"
"; Button1..Button32 and PovUp, PovRight, PovDown, PovLeft (D-pad).\r\n"
"; Actions: none, Horn, Handbrake, WheelOnOff (same as F7), Key:<key> (holds that key, e.g. Key:F, Key:Up, Key:LButton)\r\n"
"; HornKey: the game's horn key (see the game's controls menu)\r\n";

static void ini(const char*sec,const char*key,const char*def,char*out,int cap){
    int i; GetPrivateProfileStringA(sec,key,def,out,(DWORD)cap,g_ini);
    for(i=0;out[i];i++) if(out[i]==';'||out[i]=='\t'){ out[i]=0; break; }
    for(i=(int)u_len(out)-1;i>=0&&out[i]==' ';i--) out[i]=0;
}
static int atoi_(const char*s){ int n=0,neg=0; while(*s==' ') s++; if(*s=='-'){neg=1;s++;} while(*s>='0'&&*s<='9') n=n*10+(*s++-'0'); return neg?-n:n; }
static float atof_(const char*s){ float n=0,f=0.1f; int neg=0; while(*s==' ') s++; if(*s=='-'){neg=1;s++;}
    while(*s>='0'&&*s<='9') n=n*10+(*s++-'0'); if(*s=='.'){ s++; while(*s>='0'&&*s<='9'){ n+=(*s++-'0')*f; f*=0.1f; } } return neg?-n:n; }
static unsigned hex_(const char*s){ unsigned n=0; int d; while(*s==' ') s++;
    for(;;){ char c=*s; d=c>='0'&&c<='9'?c-'0':(c>='a'&&c<='f'?c-'a'+10:(c>='A'&&c<='F'?c-'A'+10:-1)); if(d<0) break; n=n*16+(unsigned)d; s++; } return n; }
int wm_ini_int(const char*s,const char*k,int d){ char b[64],t[16]; if(d<0){ t[0]='-'; u_dec(t+1,(unsigned)-d); } else u_dec(t,(unsigned)d); ini(s,k,t,b,64);
    if(u_ieq(b,"true")) return 1; if(u_ieq(b,"false")) return 0; return atoi_(b); }
float wm_ini_float(const char*s,const char*k,float d){ char b[64]; ini(s,k,"",b,64); return b[0]?atof_(b):d; }
static int ini_axis(const char*s,const char*k,const char*d){ char b[16]; const char*n="XYZRUV"; int i; ini(s,k,d,b,16);
    for(i=0;i<6;i++) if(b[0]==n[i]||b[0]==n[i]+32) return i; return -1; }

static void write_default_ini(void){
    HANDLE h=CreateFileA(g_ini,GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0); DWORD w; char head[200];
    if(h==INVALID_HANDLE_VALUE) return;
    u_cpy(head,sizeof head,"; "); u_cat(head,sizeof head,WM_GAME.name); u_cat(head,sizeof head," settings for ");
    u_cat(head,sizeof head,WM_GAME.game_title); u_cat(head,sizeof head,".\r\n");
    WriteFile(h,head,u_len(head),&w,0);
    WriteFile(h,INI_TOP,u_len(INI_TOP),&w,0);
    { char hk[80]; u_cpy(hk,sizeof hk,"HornKey="); u_cat(hk,sizeof hk,WM_GAME.horn_key?WM_GAME.horn_key:"H"); u_cat(hk,sizeof hk,"\r\n"); WriteFile(h,hk,u_len(hk),&w,0); }
    if(WM_GAME.ini_extra) WriteFile(h,WM_GAME.ini_extra,u_len(WM_GAME.ini_extra),&w,0);
    CloseHandle(h);
}
static void load_settings(void){
    char b[64];
    if(!u_exists(g_ini)){ write_default_ini(); wm_log("Wrote default settings file",0); }
    ini("Device","VID","044F",b,64); IC.vid=hex_(b); ini("Device","PID","B696",b,64); IC.pid=hex_(b);
    IC.autodetect=wm_ini_int("Device","AutoDetect",1);
    IC.ax_steer=ini_axis("Axes","SteerAxis","X"); IC.ax_thr=ini_axis("Axes","ThrottleAxis","Y");
    IC.ax_brake=ini_axis("Axes","BrakeAxis","Z"); IC.ax_clutch=ini_axis("Axes","ClutchAxis","R"); IC.ax_hand=ini_axis("Axes","HandbrakeAxis","none");
    IC.inv_steer=wm_ini_int("Axes","InvertSteer",0); IC.inv_thr=wm_ini_int("Axes","InvertThrottle",1);
    IC.inv_brake=wm_ini_int("Axes","InvertBrake",1); IC.inv_clutch=wm_ini_int("Axes","InvertClutch",1); IC.inv_hand=wm_ini_int("Axes","InvertHandbrake",0);
    IC.combined_pedals=wm_ini_int("Axes","CombinedPedals",0);
    IC.steer_dz=wm_ini_float("Tuning","SteerDeadzone",0.02f); IC.pedal_dz=wm_ini_float("Tuning","PedalDeadzone",0.03f); IC.pedal_sat=wm_ini_float("Tuning","PedalSaturation",0.97f);
    C.rot_deg=wm_ini_float("Tuning","WheelRotationDeg",900); C.ratio=wm_ini_float("Tuning","SteeringRatio",2); C.quick=wm_ini_float("Tuning","SteerQuickness",1);
    GC.reverse_speed=wm_ini_float("Tuning","ReverseSpeed",1);
    GC.sequential=WM_GAME.gearbox?wm_ini_int("Gearbox","Sequential",1):0;   /* no paddle gearbox in this game (yet) */
    ini("Gearbox","ClutchMode","Auto",b,64); GC.manual_clutch=u_ieq(b,"manual");
    GC.clutch_in=wm_ini_float("Gearbox","ClutchInTime",0.35f); GC.throttle_cut=wm_ini_int("Gearbox","ThrottleCut",1); GC.shift_ms=wm_ini_int("Gearbox","ShiftTimeMs",150);
    C.takeover_on_move=wm_ini_int("Behaviour","TakeOverOnlyWhenMoved",1);
    C.hide=wm_ini_int("Behaviour","HideWheelFromGame",1);
    C.debug_log=wm_ini_int("Behaviour","DebugLog",0); C.ffb_log=wm_ini_int("Behaviour","FfbLog",0);
    C.ffb_on=wm_ini_int("ForceFeedback","FfbEnabled",1); FC.gain=wm_ini_float("ForceFeedback","FfbGain",0.4f); FC.invert=wm_ini_int("ForceFeedback","FfbInvert",0);
    FC.spring_min=wm_ini_float("ForceFeedback","SpringMin",0.2f); FC.spring_max=wm_ini_float("ForceFeedback","SpringMax",0.7f); FC.spring_full=wm_ini_float("ForceFeedback","SpringFullSpeed",30);
    FC.damper_max=wm_ini_float("ForceFeedback","DamperMax",0.8f); FC.damper_min=wm_ini_float("ForceFeedback","DamperMin",0.18f); FC.damper_fade=wm_ini_float("ForceFeedback","DamperFadeSpeed",15);
    FC.lock_str=wm_ini_float("ForceFeedback","SoftLockStrength",1); FC.sat_gain=wm_ini_float("ForceFeedback","SatGain",0.8f); FC.sat_damp=wm_ini_float("ForceFeedback","SatDamping",0.6f);
    FC.sat_wheel_deg=wm_ini_float("ForceFeedback","SatWheelDeg",45); FC.sat_full=wm_ini_float("ForceFeedback","SatFullSpeed",12); FC.sat_peak=wm_ini_float("ForceFeedback","SatPeakDeg",0);
    FC.detail_gain=wm_ini_float("ForceFeedback","DetailGain",0.4f); FC.coll_gain=wm_ini_float("ForceFeedback","CollisionGain",0.8f); FC.coll_g=wm_ini_float("ForceFeedback","CollisionG",3);
    FC.air_light=wm_ini_int("ForceFeedback","AirMakesLight",1);
    act_load(g_ini,0);
}

/* ---------- per-frame state ---------- */
static gb_state G; static void *s_car; static int s_took_over, s_enabled=1, s_f7_was, s_active;
static float s_ref_steer=-2; static DWORD g_next_search, d_next;
static volatile float g_ffb_target; static volatile HWND g_ffb_hwnd; static volatile long g_ffb_want;
static volatile DWORD g_drive_ms, g_frame_ms; static volatile long g_lock_act, g_was_in_car;
/* the game thread (driving) and the background thread (on foot) both read the wheel and its buttons:
   never at the same time */
static void lock_act(void){ while(InterlockedCompareExchange(&g_lock_act,1,0)!=0) Sleep(0); }
static int trylock_act(void){ return InterlockedCompareExchange(&g_lock_act,1,0)==0; }
static void unlock_act(void){ InterlockedExchange(&g_lock_act,0); } static int s_btn_up=2, s_btn_down=1;
static double now_s(void){ long long c; QueryPerformanceCounter(&c); return (double)c/(double)g_qpf; }

static void stop_driving(void){
    if(s_car){ act_release(s_car); g_ffb_target=0; }
    s_car=0; s_active=0;
}
/* ---------- force feedback thread ----------
   Two ways, chosen by FfbHelper in the ini:
   1 (default): the helper program WheelModFFB.exe (next to this DLL) owns the wheel's force feedback in its
      own clean process. Old games run with Windows compatibility fixes that can stop wheel drivers from
      creating force effects inside the game (GTA III: AcLayers). We only write the wanted force into shared
      memory; the helper quits when the game closes.
   0: force feedback inside the game process (as in WheelModCE for GTA IV), on this thread with COM on.
   The game thread only hands over the wanted force (g_ffb_target) and the game's window (g_ffb_hwnd). */
static wm_ffbshare *g_share;
static int start_helper(void){
    char name[64], t[12], exe[700], cmd[800]; HANDLE map; unsigned si[17]; unsigned pi[4]; int i; char layer[300];
    u_cpy(name,sizeof name,"Local\\WheelModFFB_"); u_dec(t,GetCurrentProcessId()); u_cat(name,sizeof name,t);
    map=CreateFileMappingA(INVALID_HANDLE_VALUE,0,0x04 /*PAGE_READWRITE*/,0,sizeof(wm_ffbshare),name);
    if(!map){ wm_log("Force feedback helper: could not create shared memory",0); return 0; }
    g_share=(wm_ffbshare*)MapViewOfFile(map,0xF001F,0,0,0);
    if(!g_share){ wm_log("Force feedback helper: could not map shared memory",0); return 0; }
    g_share->force=0; g_share->active=0; g_share->quit=0; g_share->status=0; g_share->seq=0; g_share->msg[0]=0; g_share->magic=WM_FFBSHARE_MAGIC;
    u_cpy(exe,sizeof exe,g_dir); u_cat(exe,sizeof exe,"WheelModFFB.exe");
    if(!u_exists(exe)){ wm_log("Force feedback helper missing: ",exe); return 0; }
    /* start it WITHOUT the game's compatibility layer: it is inherited through this variable */
    if(GetEnvironmentVariableA("__COMPAT_LAYER",layer,sizeof layer)){ wm_log("Game runs with compatibility layer: ",layer); SetEnvironmentVariableA("__COMPAT_LAYER",0); }
    u_cpy(cmd,sizeof cmd,"\""); u_cat(cmd,sizeof cmd,exe); u_cat(cmd,sizeof cmd,"\" ");
    u_dec(t,GetCurrentProcessId()); u_cat(cmd,sizeof cmd,t); u_cat(cmd,sizeof cmd," ");
    u_hex(t,W.vid,4); u_cat(cmd,sizeof cmd,t); u_cat(cmd,sizeof cmd," "); u_hex(t,W.pid,4); u_cat(cmd,sizeof cmd,t);
    for(i=0;i<17;i++) si[i]=0; si[0]=68; pi[0]=pi[1]=pi[2]=pi[3]=0;
    if(!CreateProcessA(exe,cmd,0,0,0,0x08000000 /*CREATE_NO_WINDOW*/,0,g_dir,si,pi)){ wm_log("Force feedback helper could not be started",0); return 0; }
    CloseHandle((HANDLE)(long)pi[0]); CloseHandle((HANDLE)(long)pi[1]);
    wm_log("Force feedback helper started",0);
    return 1;
}
static DWORD WINAPI ffb_thread(void *arg){
    static const DWORD wait_ms[]={5000,30000,120000};
    DWORD next=0; int tries=0, helper=wm_ini_int("ForceFeedback","FfbHelper",1), started=0; long com, seen=0; char st[300];
    (void)arg;
    com=CoInitializeEx(0,0 /*COINIT_MULTITHREADED*/);
    wm_logh("Force feedback thread started (COM init ",(unsigned)com,helper?", using the helper program)":", inside the game)");
    for(;;){ DWORD now; Sleep(4); now=GetTickCount();
        if(helper){
            if(!g_ffb_want||W.id<0) continue;
            if(!started){ started=1; if(!start_helper()){ wm_log("Falling back to force feedback inside the game",0); helper=0; } continue; }
            g_share->force=g_ffb_target; g_share->active=now-g_drive_ms<=300;
            if(g_share->seq!=seen){ char m[260]; seen=g_share->seq; u_cpy(m,sizeof m,(const char*)g_share->msg); wm_log("Force feedback: ",m); }
            continue;
        }
        if(!ffb_ready()){
            HWND h=g_ffb_hwnd, fg;
            if(!g_ffb_want||tries>3||now<next||!h) continue;
            fg=GetForegroundWindow(); if(fg!=h){ next=now+1000; continue; }   /* DirectInput needs the game's window in front */
            if(ffb_init(W.vid,W.pid,h,st,sizeof st)){ wm_log("Force feedback running: ",st); continue; }
            wm_log("Force feedback not started: ",st);
            if(tries<3) next=now+wait_ms[tries];
            else wm_log("Force feedback stays off for this session (gave up after 4 tries). Steering works without it.",0);
            tries++; continue;
        }
        /* the game stopped sending (pause menu, loading, alt-tab, out of the car): no force */
        ffb_set(now-g_drive_ms>300?0:g_ffb_target);
    }
    return 0;
}
static void ffb_hand_over(float f){
    HWND h=GetForegroundWindow(); DWORD pid=0;
    if(h){ GetWindowThreadProcessId(h,&pid); if(pid==GetCurrentProcessId()) g_ffb_hwnd=h; }
    g_ffb_target=f; g_drive_ms=GetTickCount(); g_ffb_want=1;
}

static void drive_log(const wm_in *in, const wm_out *o, float t_, float b_, float c_, float speed){
    char l[600], n[16]; HANDLE h; DWORD w, now=GetTickCount(); char p[700];
    if(!C.debug_log||now<d_next) return; d_next=now+500;
    l[0]=0;
    u_cat(l,sizeof l,"t="); u_dec(n,now/100%100000); u_cat(l,sizeof l,n);
    u_cat(l,sizeof l," speed="); ftoa2(n,speed); u_cat(l,sizeof l,n);
    u_cat(l,sizeof l," pedals T/B/C="); ftoa2(n,t_); u_cat(l,sizeof l,n); u_cat(l,sizeof l,"/"); ftoa2(n,b_); u_cat(l,sizeof l,n); u_cat(l,sizeof l,"/"); ftoa2(n,c_); u_cat(l,sizeof l,n);
    u_cat(l,sizeof l," out steer/gas/brake="); ftoa2(n,o->steer); u_cat(l,sizeof l,n); u_cat(l,sizeof l,"/"); ftoa2(n,o->gas); u_cat(l,sizeof l,n); u_cat(l,sizeof l,"/"); ftoa2(n,o->brake); u_cat(l,sizeof l,n);
    u_cat(l,sizeof l," gear mine/game="); if(o->gear<0) u_cat(l,sizeof l,"R"); else { u_dec(n,(unsigned)o->gear); u_cat(l,sizeof l,n); }
    u_cat(l,sizeof l,"/"); if(in->game_gear<-1) u_cat(l,sizeof l,"?"); else if(in->game_gear<0) u_cat(l,sizeof l,"R"); else { u_dec(n,(unsigned)in->game_gear); u_cat(l,sizeof l,n); }
    u_cat(l,sizeof l," clutch="); ftoa2(n,o->clutch); u_cat(l,sizeof l,n);
    u_cat(l,sizeof l," rpm="); ftoa2(n,in->game_rpm); u_cat(l,sizeof l,n);
    u_cat(l,sizeof l," ffb="); ftoa2(n,ffb_last_force()); u_cat(l,sizeof l,n);
    u_cpy(p,sizeof p,g_dir); u_cat(p,sizeof p,WM_GAME.name); u_cat(p,sizeof p,"-drive.log");
    h=CreateFileA(p,GENERIC_WRITE,FILE_SHARE_READ,0,OPEN_ALWAYS,0,0); if(h==INVALID_HANDLE_VALUE) return;
    SetFilePointer(h,0,0,FILE_END); WriteFile(h,l,u_len(l),&w,0); WriteFile(h,"\r\n",2,&w,0); CloseHandle(h);
}
static HANDLE fl_h; static DWORD fl_next;
static void ffb_log(const fm_parts *p, const fm_motion *m){
    char l[300], n[16], path[700]; DWORD w, now=GetTickCount(); int i;
    float v[9]={p->spring,p->damp,p->lock,p->tyre,p->detail,p->crash,p->total,p->slip,m->lat}; const char *lab[9]={"spring=","damp=","lock=","tyre=","detail=","crash=","total=","slip=","lat="};
    if(!C.ffb_log||now<fl_next) return; fl_next=now+40;
    if(!fl_h){ u_cpy(path,sizeof path,g_dir); u_cat(path,sizeof path,WM_GAME.name); u_cat(path,sizeof path,"-ffb.log");
        fl_h=CreateFileA(path,GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,0,0); if(fl_h==INVALID_HANDLE_VALUE){ fl_h=0; C.ffb_log=0; return; } }
    l[0]=0; u_cat(l,sizeof l,"ms="); u_dec(n,now%10000000); u_cat(l,sizeof l,n); u_cat(l,sizeof l," v="); ftoa2(n,m->lng); u_cat(l,sizeof l,n);
    for(i=0;i<9;i++){ u_cat(l,sizeof l," "); u_cat(l,sizeof l,lab[i]); ftoa2(n,v[i]); u_cat(l,sizeof l,n); }
    u_cat(l,sizeof l,"\r\n"); WriteFile(fl_h,l,u_len(l),&w,0);
}

static void wm_frame_locked(const wm_in *in0, wm_out *o);
static void search_wheel(void){
    DWORD now=GetTickCount(); static int said, scanned; char l[120];
    if(W.id>=0||now<g_next_search) return;
    g_next_search=now+5000;
    if(!scanned){ int wheels=0, i; scanned=1; wm_scan_devices();
        for(i=0;i<g_devs.n;i++) if((g_devs.d[i].type&0xFF)==WM_DEVTYPE_DRIVING) wheels++;
        { char t[12]; u_dec(t,(unsigned)g_devs.n); u_cpy(l,sizeof l,"Controllers attached: "); u_cat(l,sizeof l,t);
          u_dec(t,(unsigned)wheels); u_cat(l,sizeof l,", of which wheels: "); u_cat(l,sizeof l,t); wm_log(l,0); } }
    if(in_find(&IC,&g_devs,l,sizeof l)){ wm_log(l,0); act_load(g_ini,W.is_t248); }
    else if(!said){ wm_log("No wheel found yet (checked again every 5 seconds).",0); said=1; }
}
static void toggle_wheel(void){
    s_enabled=!s_enabled;
    wm_log(s_enabled?"Wheel switched on":"Wheel switched off (F7 or WheelOnOff to switch back on)",0);
}

void wm_frame(const wm_in *in0, wm_out *o){
    lock_act(); wm_frame_locked(in0,o); unlock_act();
}
static void wm_frame_locked(const wm_in *in0, wm_out *o){
    DWORD now=GetTickCount(); wm_in in=*in0; float inS, inT, inB, inC, inH, lock, lockdeg, half, frac; gb_out g; fm_motion m; fm_pose p; fm_steer st; fm_parts parts;
    o->active=0;
    if(in.t==0) in.t=now_s();
    if(W.id<0) search_wheel();
    if(W.id<0||!in.driving){ stop_driving(); return; }
    g_frame_ms=now; g_was_in_car=1;

    /* F7 or a WheelOnOff button: wheel on/off */
    { int f7=(GetAsyncKeyState(0x76)&0x8000)!=0;
      if(!s_enabled&&in_poll()) act_check_toggle(W.buttons,W.pov);
      if((f7&&!s_f7_was)||act_toggle_requested()){ toggle_wheel(); if(!s_enabled) stop_driving(); }
      s_f7_was=f7; }
    if(!s_enabled) return;

    if(in.car!=s_car){ stop_driving(); s_car=in.car; s_took_over=0; s_ref_steer=-2; gb_reset(&G); }
    if(!in_poll()){ wm_log("Wheel disconnected",0); stop_driving(); return; }

    inS=in_steer(&IC); in_pedals(&IC,&inT,&inB);
    inC=IC.ax_clutch>=0?in_pedal(&IC,IC.ax_clutch,IC.inv_clutch):0;
    inH=IC.ax_hand>=0?in_pedal(&IC,IC.ax_hand,IC.inv_hand):0;
    if(!s_took_over){
        if(!C.takeover_on_move) s_took_over=1;
        else { if(s_ref_steer<-1.5f) s_ref_steer=inS; if(fabsf_(inS-s_ref_steer)>0.05f||inT>0.1f||inB>0.1f) s_took_over=1; }
        if(!s_took_over){ g_ffb_target=0; return; }
        { static int said; if(!said){ wm_log("Wheel took over the vehicle - driving with the wheel",0); said=1; } }
    }
    s_active=1;
    act_update(in.car,W.buttons,W.pov);
    if(act_handbrake()) inH=1;

    /* motion first: the gearbox needs the speed */
    p.t=in.t; p.pos[0]=in.pos[0]; p.pos[1]=in.pos[1]; p.pos[2]=in.pos[2]; p.fwd[0]=in.fwd[0]; p.fwd[1]=in.fwd[1]; p.roll=in.roll; p.car=in.car;
    fm_update(&p,&m,FC.coll_g);

    gb_step(&G,&GC,now,in_button(s_btn_up),in_button(s_btn_down),m.valid?m.speed:0,in.max_gear?in.max_gear:5,inT,inB,inC,&g);

    /* steering: the wheel's range is matched to this vehicle's steering lock */
    lock=in.steer_lock>0?in.steer_lock:0.6f;
    lockdeg=lock*180/WM_PI; half=maxf(90,C.rot_deg/2);
    lockdeg=minf(half,maxf(30,lockdeg*C.ratio/maxf(0.1f,C.quick)));
    frac=clampf(inS*half/lockdeg,-1,1);

    o->active=1; o->steer=frac; o->steer_rad=frac*lock;
    o->gas=g.gas; o->brake=g.brake; o->handbrake=inH;
    o->sequential=GC.sequential; o->gear=G.sel; o->clutch=g.clutch; o->free_rev=g.free_rev;

    if(C.ffb_on){ float f;
        st.x=in_steer_raw(&IC); st.lockfrac=minf(1,lockdeg/half); st.steer_rad=-o->steer_rad; st.lock_rad=lock;
        st.lockdeg_wheel=lockdeg; st.peak_slip=in.peak_slip; st.front_grip=in.front_grip;
        f=fm_force(&FC,&m,&st,in.t,&parts);
        ffb_hand_over(f); ffb_log(&parts,&m);
    }
    drive_log(&in,o,inT,inB,inC,m.valid?m.speed:0);
}

/* ---------- hiding the wheel from the game's own controller code (see proxy.c) ---------- */
int wm_hide_enabled(void){ return C.hide; }
void wm_note_device(unsigned vid, unsigned pid, unsigned type){ dp_note(&g_devs,vid,pid,type); }
int wm_hide_device(unsigned vid, unsigned pid, unsigned type){
    return dp_hide(C.hide,type,vid,pid,IC.vid,IC.pid,W.id>=0,W.vid,W.pid);
}
void wm_log_enum_wrapped(void){ static int said; if(!said){ wm_log("Wheel hidden from the game's own controller code (HideWheelFromGame=1)",0); said=1; } }

/* patched-exe mode: send the game's own DirectInput8Create import through ours (proxy.c), so the wheel can
   be hidden from it as in loader mode. Only the game exe's import table is changed, in memory. */
long WINAPI DirectInput8Create(void*,DWORD,const GUID*,void**,void*);
static void redirect_dinput_import(void){
    unsigned char *base=(unsigned char*)GetModuleHandleA(0); unsigned pe, imp; HMODULE di=GetModuleHandleA("dinput8.dll"); void *real;
    if(!di) return;
    real=GetProcAddress(di,"DirectInput8Create"); if(!real) return;
    pe=*(unsigned*)(base+0x3c); imp=*(unsigned*)(base+pe+24+96+8);
    if(!imp) return;
    { unsigned *d=(unsigned*)(base+imp);
      for(;d[3];d+=5){ const char *nm=(const char*)(base+d[3]); void **iat; DWORD old;
          if(!u_ieq(nm,"dinput8.dll")) continue;
          for(iat=(void**)(base+d[4]);*iat;iat++) if(*iat==real&&VirtualProtect(iat,4,PAGE_READWRITE,&old)){
              *iat=(void*)DirectInput8Create; VirtualProtect(iat,4,old,&old); wm_log("Game's DirectInput import routed through the mod",0); } } }
}

/* zero the force when the game stops calling us (pause menu, loading, alt-tab, ...) */
/* Background thread, every 20 ms:
   - when the player is NOT in a car: let go of keys held from the car (left the car with a button down),
     find the wheel, and make its key buttons and WheelOnOff/F7 work on foot too. */
static DWORD WINAPI watchdog(void *arg){
    (void)arg;
    for(;;){ DWORD now; Sleep(20); now=GetTickCount();
        if(now-g_frame_ms<=300||!trylock_act()) continue;
        if(now-g_frame_ms>300){
            if(g_was_in_car){ g_was_in_car=0; act_release(0); s_car=0; }
            if(W.id<0) search_wheel();
            else if(in_poll()){
                int f7=(GetAsyncKeyState(0x76)&0x8000)!=0;
                if(s_enabled) act_update_onfoot(W.buttons,W.pov); else act_check_toggle(W.buttons,W.pov);
                if((f7&&!s_f7_was)||act_toggle_requested()){ toggle_wheel(); if(!s_enabled) act_release(0); }
                s_f7_was=f7;
            }
        }
        unlock_act();
    }
    return 0;
}

__declspec(dllexport) int __stdcall WheelMod_Init(void){ return 0; }   /* referenced by the patched exe */

/* ---------- start-up: two ways in ----------
   1. Patched exe (unprotected exes): the exe imports <name>.dll, hooks go in at once.
   2. Loader mode (protected discs, see proxy.c): we are dinput8.dll; the exe is untouched and the
      hooks go in on the game's first DirectInput call, after the protection has decrypted the code. */
static int g_proxy, g_passive; static volatile long g_installed;
const char *wm_dir(void){ return g_dir; }
int wm_proxy_mode(void){ return g_proxy; }
void wm_late_install(void){
    if(g_passive||InterlockedCompareExchange(&g_installed,1,0)!=0) return;
    if(game_install()){ wm_log("Hooks installed. The wheel is looked for once the game is running.",0); g_frame_ms=GetTickCount()-1000; CreateThread(0,0,watchdog,0,0,0); if(C.ffb_on) CreateThread(0,0,ffb_thread,0,0,0); }
    else wm_log("Mod stays off for this exe (see above).",0);
}
static DWORD WINAPI proxy_check(void *a){
    (void)a; Sleep(60000);
    if(!g_installed) wm_log("Loader mode: the game has not started DirectInput after 60 s - mod not active yet.",0);
    return 0;
}

BOOL __stdcall DllMain(HMODULE hinst, DWORD reason, void *res){
    (void)res;
    if(reason==1){
        char exe[600], me[600]; int i;
        g_self=hinst; DisableThreadLibraryCalls(hinst);
        GetModuleFileNameA(hinst,me,sizeof me); u_cpy(g_dir,sizeof g_dir,me); u_dirname(g_dir);
        for(i=(int)u_len(me)-1;i>=0&&me[i]!='\\'&&me[i]!='/';i--);
        g_proxy=u_ieq(me+i+1,"dinput8.dll");
        u_cpy(g_ini,sizeof g_ini,g_dir); u_cat(g_ini,sizeof g_ini,WM_GAME.name); u_cat(g_ini,sizeof g_ini,".ini");
        u_cpy(g_log,sizeof g_log,g_dir); u_cat(g_log,sizeof g_log,WM_GAME.name); u_cat(g_log,sizeof g_log,".log");
        wm_log("=== ",WM_GAME.name); wm_log("core " CORE_VERSION " for ",WM_GAME.game_title);
        GetModuleFileNameA(0,exe,sizeof exe); wm_log("Game exe: ",exe);
        wm_log(g_proxy?"Loaded as dinput8.dll (loader mode, game exe untouched)":"Loaded by the patched exe",0);
        { /* the mod installed both ways (patched exe AND dinput8.dll): only the first copy may run */
          char mx[64], t[12]; u_cpy(mx,sizeof mx,"Local\\WheelMod_"); u_dec(t,GetCurrentProcessId()); u_cat(mx,sizeof mx,t);
          if(CreateMutexA(0,0,mx)&&GetLastError()==183 /*ERROR_ALREADY_EXISTS*/){
              g_passive=1;
              wm_log("A second copy of the mod was loaded (installed both ways?) - this copy stays off. Run the patcher again to clean up.",0);
              return 1; } }
        { /* Windows applies compatibility fixes ("shims") to many old games, e.g. pretending to be Windows 98.
             Those can change how DirectInput and wheel drivers behave inside the game, so say what we see. */
          DWORD v=GetVersion(); char l[200], t[12]; static const char *shims[]={"AcGenral.dll","AcLayers.dll","AcXtrnal.dll","AcSpecfc.dll","apphelp.dll",0}; int i;
          u_cpy(l,sizeof l,"Windows version as this game sees it: "); u_dec(t,v&0xFF); u_cat(l,sizeof l,t); u_cat(l,sizeof l,".");
          u_dec(t,(v>>8)&0xFF); u_cat(l,sizeof l,t); u_cat(l,sizeof l," build "); u_dec(t,(v>>16)&0x7FFF); u_cat(l,sizeof l,t);
          if(v&0x80000000) u_cat(l,sizeof l," (Windows 9x mode!)");
          wm_log(l,0);
          u_cpy(l,sizeof l,"Compatibility modules loaded:");
          { int any=0; for(i=0;shims[i];i++) if(GetModuleHandleA(shims[i])){ u_cat(l,sizeof l," "); u_cat(l,sizeof l,shims[i]); any=1; }
            if(!any) u_cat(l,sizeof l," none"); }
          wm_log(l,0); }
        QueryPerformanceFrequency(&g_qpf); if(!g_qpf) g_qpf=1000;
        load_settings();
        s_btn_up=wm_ini_int("Gearbox","ShiftUpButton",2); s_btn_down=wm_ini_int("Gearbox","ShiftDownButton",1);
        if(GC.sequential){ unsigned m=0; if(s_btn_up>=1&&s_btn_up<=32) m|=1u<<(s_btn_up-1); if(s_btn_down>=1&&s_btn_down<=32) m|=1u<<(s_btn_down-1); act_set_shift_buttons(m); }
        gb_reset(&G); fm_reset();
        if(!g_proxy){ if(C.hide) redirect_dinput_import(); wm_late_install(); }
        else CreateThread(0,0,proxy_check,0,0,0);
        /* NOT here: the joystick functions load other DLLs, which can freeze the game while it starts
           (Windows loader lock). The first search happens in wm_frame, inside the running game. */
    }
    return 1;
}
