/* WheelFFBTest: runs the mod's force feedback start OUTSIDE any game, to see whether the wheel accepts
   a force effect on this PC right now. Double-click it with the wheel plugged in; it opens a small window,
   pushes the wheel left and right for 3 seconds if it can, and prints what happened.
   Optional arguments: VID PID in hex (default 044F B696 = Thrustmaster T248). */
#include "../core/win.h"
#include "../core/util.h"
#include "../core/ffb.h"

__declspec(dllimport) BOOL WINAPI PeekMessageA(void*,HWND,unsigned,unsigned,unsigned);
__declspec(dllimport) long WINAPI DispatchMessageA(const void*);
__declspec(dllimport) BOOL WINAPI SetForegroundWindow(HWND);

volatile DWORD wm_enum_unfiltered;                      /* ffb.c sets it; no filtering in this program */
typedef long (WINAPI *fn_create)(void*,DWORD,const GUID*,void**,void*);
long WINAPI wm_real_DirectInput8Create(void *inst, DWORD ver, const GUID *iid, void **out, void *outer){
    static fn_create f; char p[300];
    if(!f){ unsigned n=GetSystemDirectoryA(p,sizeof p-20); HMODULE h; if(!n) return (long)0x80004005;
        u_cat(p,sizeof p,"\\dinput8.dll"); h=LoadLibraryA(p); if(h) f=(fn_create)GetProcAddress(h,"DirectInput8Create"); }
    return f?f(inst,ver,iid,out,outer):(long)0x80004005;
}
static void say(const char*s){ DWORD w; WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),s,u_len(s),&w,0); }
static void sayln(const char*s){ say(s); say("\r\n"); }
static void pump(HWND h, DWORD ms){ unsigned char msg[64]; DWORD end=GetTickCount()+ms;
    while(GetTickCount()<end){ while(PeekMessageA(msg,0,0,0,1)) DispatchMessageA(msg); Sleep(5); } (void)h; }
static unsigned hexarg(const char **pp, unsigned def){
    const char *p=*pp; unsigned n=0; int d, got=0;
    while(*p==' ') p++;
    for(;;){ char c=*p; d=c>='0'&&c<='9'?c-'0':(c>='a'&&c<='f'?c-'a'+10:(c>='A'&&c<='F'?c-'A'+10:-1)); if(d<0) break; n=n*16+(unsigned)d; p++; got=1; }
    *pp=p; return got?n:def;
}

void __stdcall start(void){
    char st[300], t[12], dummy[4]; HWND h; long com; unsigned vid, pid; int i; DWORD n;
    const char *cl=GetCommandLineA();
    if(*cl=='"'){ cl++; while(*cl&&*cl!='"') cl++; if(*cl) cl++; } else while(*cl&&*cl!=' ') cl++;
    vid=hexarg(&cl,0x044F); pid=hexarg(&cl,0xB696);
    sayln("WheelMod force feedback test (outside any game)");
    say("Wheel: VID "); u_hex(t,vid,4); say(t); say(" PID "); u_hex(t,pid,4); sayln(t);
    com=CoInitializeEx(0,0); say("COM: "); u_hex(t,(unsigned)com,8); sayln(t);
    h=CreateWindowExA(0,"STATIC","WheelMod force feedback test",0x10CF0000 /*WS_OVERLAPPEDWINDOW|WS_VISIBLE*/,100,100,420,120,0,0,GetModuleHandleA(0),0);
    if(!h){ sayln("Could not open the test window."); goto done; }
    SetForegroundWindow(h); pump(h,300);
    for(i=1;i<=2;i++){
        say("Try "); u_dec(t,(unsigned)i); say(t); say(": ");
        if(ffb_init(vid,pid,h,st,sizeof st)){
            sayln(st);
            sayln("Pushing the wheel LEFT and RIGHT for 3 seconds - hold it lightly...");
            { int k; for(k=0;k<6;k++){ ffb_set(k%2?0.35f:-0.35f); pump(h,500); } }
            ffb_set(0); pump(h,200);
            sayln("");
            sayln("RESULT: force feedback WORKS outside the game. Did you feel the wheel push both ways?");
            goto done;
        }
        sayln(st);
        pump(h,1000);
    }
    sayln("");
    sayln("RESULT: force feedback does NOT start, even outside any game.");
    sayln("Check that no other program is using the wheel (Thrustmaster Control Panel, SimHub,");
    sayln("other games or wheel tools) and try again. Replugging the wheel can also help.");
done:
    if(h) DestroyWindow(h);
    sayln(""); say("Press Enter to close."); ReadFile(GetStdHandle(STD_INPUT_HANDLE),dummy,1,&n,0);
    ExitProcess(0);
}
