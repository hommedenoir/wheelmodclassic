/* Loader mode for exes that must not be edited (SafeDisc / SecuROM discs):
   the mod DLL is copied into the game folder as dinput8.dll. Windows looks in the game folder first,
   so the game loads it instead of the system DirectInput; every call is passed on unchanged.
   The game exe and the disc check stay exactly as they are.

   The protection wrapper decrypts the game's code after the process starts, so the hooks are put in
   on the game's FIRST DirectInput8Create call (the game is initialising its controls by then).

   Chaining: if another mod already used dinput8.dll (e.g. an ASI loader), the patcher renames it to
   dinput8_next.dll and we pass the calls on to that one, so both keep working. */
#include "win.h"
#include "util.h"

void wm_late_install(void);          /* mod.c: installs the game hooks once */
const char *wm_dir(void);            /* mod.c: folder of this DLL, with trailing backslash */
void wm_log_enum_wrapped(void);      /* mod.c: logs once */
int wm_proxy_mode(void);             /* mod.c: 1 = we were loaded as dinput8.dll */

static HMODULE g_next;
static HMODULE next_dll(void){
    char p[700];
    if(g_next) return g_next;
    if(wm_proxy_mode()){
        u_cpy(p,sizeof p,wm_dir()); u_cat(p,sizeof p,"dinput8_next.dll");
        if(u_exists(p)) g_next=LoadLibraryA(p);
    }
    if(!g_next){ unsigned n=GetSystemDirectoryA(p,sizeof p-20); if(n&&n<sizeof p-20){ u_cat(p,sizeof p,"\\dinput8.dll"); g_next=LoadLibraryA(p); } }
    return g_next;
}
static void *next_fn(const char *name){ HMODULE h=next_dll(); return h?GetProcAddress(h,name):0; }

typedef long (WINAPI *fn_create)(void*,DWORD,const GUID*,void**,void*);
typedef long (WINAPI *fn_v)(void);
typedef long (WINAPI *fn_gco)(const GUID*,const GUID*,void**);
typedef void *(WINAPI *fn_df)(void);

/* used by the force feedback code in both modes */
long WINAPI wm_real_DirectInput8Create(void *inst, DWORD ver, const GUID *iid, void **out, void *outer){
    fn_create f=(fn_create)next_fn("DirectInput8Create");
    return f?f(inst,ver,iid,out,outer):(long)0x80004005;          /* E_FAIL */
}

/* ---- hiding the wheel from the GAME's own joystick code ----
   Old GTAs treat any controller as a gamepad: resting pedals look like a stick held over, which pulls the
   camera. We wrap IDirectInput8::EnumDevices (vtable slot 4) of the game's DirectInput object and leave the
   wheel out of the list, so the game never opens it. Our own searches set wm_enum_unfiltered to THEIR
   thread ID, so only they see everything: the game's thread is filtered even if it searches at the same moment.
   and still sees everything. The A and W interfaces have separate vtables: up to 2 are wrapped. */
int wm_hide_device(unsigned vid, unsigned pid, unsigned type);   /* mod.c: 1 = keep it away from the game */
void wm_note_device(unsigned vid, unsigned pid, unsigned type);  /* mod.c: remember what Windows reported */
int wm_hide_enabled(void);
volatile DWORD wm_enum_unfiltered;    /* thread ID of our own unfiltered search, 0 = none */
typedef int (WINAPI *fn_enumcb)(const unsigned char*,void*);
typedef long (WINAPI *fn_enum)(void*,DWORD,fn_enumcb,void*,DWORD);
static struct { void **vt; fn_enum orig; } g_enum[2];
typedef struct { fn_enumcb cb; void *ref; } enum_ctx;
static int WINAPI enum_filter(const unsigned char *ddi, void *p){
    enum_ctx *c=(enum_ctx*)p; unsigned d1=*(const unsigned*)(ddi+20);     /* guidProduct.Data1 = MAKELONG(VID,PID) */
    unsigned type=*(const unsigned*)(ddi+36);                             /* dwDevType (same offset in A and W) */
    wm_note_device(d1&0xFFFF,d1>>16,type);
    if(wm_enum_unfiltered!=GetCurrentThreadId()&&wm_hide_device(d1&0xFFFF,d1>>16,type)) return 1;  /* DIENUM_CONTINUE: skip it */
    return c->cb(ddi,c->ref);
}
static long WINAPI enum_hook_k(int k, void *self, DWORD type, fn_enumcb cb, void *ref, DWORD flags){
    enum_ctx c; c.cb=cb; c.ref=ref;
    if(!cb) return g_enum[k].orig(self,type,cb,ref,flags);
    return g_enum[k].orig(self,type,enum_filter,&c,flags);
}
static long WINAPI enum_hook0(void *s,DWORD t,fn_enumcb cb,void *r,DWORD f){ return enum_hook_k(0,s,t,cb,r,f); }
static long WINAPI enum_hook1(void *s,DWORD t,fn_enumcb cb,void *r,DWORD f){ return enum_hook_k(1,s,t,cb,r,f); }
static void wrap_enum(void *di){
    void **vt; int k; DWORD old;
    if(!di) return;
    vt=*(void***)di;
    for(k=0;k<2;k++) if(g_enum[k].vt==vt) return;                     /* already wrapped */
    for(k=0;k<2&&g_enum[k].vt;k++);
    if(k==2) return;
    if(!VirtualProtect(&vt[4],4,PAGE_EXECUTE_READWRITE,&old)) return;
    g_enum[k].orig=(fn_enum)vt[4]; g_enum[k].vt=vt;
    vt[4]=(void*)(k==0?enum_hook0:enum_hook1);
    VirtualProtect(&vt[4],4,old,&old);
    wm_log_enum_wrapped();
}

/* our own look at the attached controllers and their types (no filtering), once, inside the running game */
static const GUID IID_DI8W = {0xBF798031,0x483A,0x4DA2,{0xAA,0x99,0x5D,0x64,0xED,0x36,0x97,0x00}};
static int WINAPI scan_cb(const unsigned char *ddi, void *p){ unsigned d1=*(const unsigned*)(ddi+20); (void)p;
    wm_note_device(d1&0xFFFF,d1>>16,*(const unsigned*)(ddi+36)); return 1; }
int wm_scan_devices(void){
    void *di=0; long hr=wm_real_DirectInput8Create(GetModuleHandleA(0),0x0800,&IID_DI8W,&di,0);
    if(hr<0||!di) return 0;
    wm_enum_unfiltered=GetCurrentThreadId();
    ((fn_enum)((*(void***)di)[4]))(di,4 /*DI8DEVCLASS_GAMECTRL*/,scan_cb,0,1 /*ATTACHEDONLY*/);
    wm_enum_unfiltered=0;
    ((long (WINAPI*)(void*))((*(void***)di)[2]))(di);    /* Release */
    return 1;
}

/* ---- exports of dinput8.dll (and the game's import, redirected here in patched-exe mode) ---- */
long WINAPI DirectInput8Create(void *inst, DWORD ver, const GUID *iid, void **out, void *outer){
    long hr;
    if(wm_proxy_mode()) wm_late_install();
    hr=wm_real_DirectInput8Create(inst,ver,iid,out,outer);
    if(hr>=0&&out&&wm_hide_enabled()) wrap_enum(*out);
    return hr;
}
long WINAPI DllCanUnloadNow(void){ fn_v f=(fn_v)next_fn("DllCanUnloadNow"); return f?f():1; }
long WINAPI DllGetClassObject(const GUID *c,const GUID *i,void **o){ fn_gco f=(fn_gco)next_fn("DllGetClassObject"); if(o) *o=0; return f?f(c,i,o):(long)0x80040111; }
long WINAPI DllRegisterServer(void){ fn_v f=(fn_v)next_fn("DllRegisterServer"); return f?f():(long)0x80004005; }
long WINAPI DllUnregisterServer(void){ fn_v f=(fn_v)next_fn("DllUnregisterServer"); return f?f():(long)0x80004005; }
void *WINAPI GetdfDIJoystick(void){ fn_df f=(fn_df)next_fn("GetdfDIJoystick"); return f?f():0; }
