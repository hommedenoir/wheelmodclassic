/* WheelModFFB.exe - force feedback helper, started by the mod in the background.
   Old games run with Windows compatibility fixes ("shims") that can stop wheel drivers from creating
   force effects inside the game's process. This small program talks to the wheel from its own clean
   process instead; the mod in the game only writes the wanted force into shared memory (ffbshare.h).
   Command line: <game process id> <VID hex> <PID hex>. It quits by itself when the game closes. */
#include "win.h"
#include "util.h"
#include "ffb.h"
#include "ffbshare.h"

volatile DWORD wm_enum_unfiltered;                       /* ffb.c sets it; nothing is filtered here */
typedef long (WINAPI *fn_create)(void*,DWORD,const GUID*,void**,void*);
long WINAPI wm_real_DirectInput8Create(void *inst, DWORD ver, const GUID *iid, void **out, void *outer){
    static fn_create f; char p[300];
    if(!f){ unsigned n=GetSystemDirectoryA(p,sizeof p-20); HMODULE h; if(!n) return (long)0x80004005;
        u_cat(p,sizeof p,"\\dinput8.dll"); h=LoadLibraryA(p); if(h) f=(fn_create)GetProcAddress(h,"DirectInput8Create"); }
    return f?f(inst,ver,iid,out,outer):(long)0x80004005;
}
__declspec(dllimport) BOOL WINAPI PeekMessageA(void*,HWND,unsigned,unsigned,unsigned);
__declspec(dllimport) long WINAPI DispatchMessageA(const void*);

static unsigned num(const char **pp, int base){
    const char *p=*pp; unsigned n=0; int d;
    while(*p==' ') p++;
    for(;;){ char c=*p; d=c>='0'&&c<='9'?c-'0':(base==16&&c>='a'&&c<='f'?c-'a'+10:(base==16&&c>='A'&&c<='F'?c-'A'+10:-1)); if(d<0) break; n=n*(unsigned)base+(unsigned)d; p++; }
    *pp=p; return n;
}
static void say(wm_ffbshare *s, const char *a, const char *b){
    u_cpy(s->msg,sizeof s->msg,a); if(b) u_cat(s->msg,sizeof s->msg,b);
    InterlockedExchange(&s->seq,s->seq+1);
}

void __stdcall start(void){
    static const DWORD wait_ms[]={5000,30000,120000};
    const char *cl=GetCommandLineA(); unsigned gpid, vid, pid; char name[64], t[12], st[300];
    HANDLE game, map; wm_ffbshare *s; HWND h; int tries=0; DWORD next=0; unsigned char msg[64];
    if(*cl=='"'){ cl++; while(*cl&&*cl!='"') cl++; if(*cl) cl++; } else while(*cl&&*cl!=' ') cl++;
    gpid=num(&cl,10); vid=num(&cl,16); pid=num(&cl,16);
    game=OpenProcess(0x00100000 /*SYNCHRONIZE*/,0,gpid);
    u_cpy(name,sizeof name,"Local\\WheelModFFB_"); u_dec(t,gpid); u_cat(name,sizeof name,t);
    map=OpenFileMappingA(0xF001F /*FILE_MAP_ALL_ACCESS*/,0,name);
    if(!game||!map) ExitProcess(1);
    s=(wm_ffbshare*)MapViewOfFile(map,0xF001F,0,0,0);
    if(!s||s->magic!=WM_FFBSHARE_MAGIC) ExitProcess(2);
    CoInitializeEx(0,0);
    /* a small window of our own: DirectInput wants one for exclusive access (it never has to be in front) */
    h=CreateWindowExA(0x80 /*WS_EX_TOOLWINDOW*/,"STATIC","WheelModFFB",0x80000000 /*WS_POPUP*/,0,0,1,1,0,0,GetModuleHandleA(0),0);
    if(!h){ say(s,"helper: could not create its window",0); s->status=-1; ExitProcess(3); }
    say(s,"helper started",0);
    for(;;){
        DWORD now=GetTickCount();
        while(PeekMessageA(msg,0,0,0,1)) DispatchMessageA(msg);
        if(WaitForSingleObject(game,0)==0||s->quit) break;                 /* the game closed */
        if(!ffb_ready()){
            if(s->status<0||now<next){ Sleep(20); continue; }
            if(ffb_init(vid,pid,h,st,sizeof st)){ say(s,"running in helper: ",st); s->status=1; continue; }
            say(s,"not started in helper: ",st);
            if(tries<3) next=now+wait_ms[tries]; else s->status=-1;
            tries++; continue;
        }
        ffb_set(s->active?s->force:0);
        Sleep(4);
    }
    ffb_set(0);
    ExitProcess(0);
}
