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

/* ---- exports of dinput8.dll ---- */
long WINAPI DirectInput8Create(void *inst, DWORD ver, const GUID *iid, void **out, void *outer){
    if(wm_proxy_mode()) wm_late_install();
    return wm_real_DirectInput8Create(inst,ver,iid,out,outer);
}
long WINAPI DllCanUnloadNow(void){ fn_v f=(fn_v)next_fn("DllCanUnloadNow"); return f?f():1; }
long WINAPI DllGetClassObject(const GUID *c,const GUID *i,void **o){ fn_gco f=(fn_gco)next_fn("DllGetClassObject"); if(o) *o=0; return f?f(c,i,o):(long)0x80040111; }
long WINAPI DllRegisterServer(void){ fn_v f=(fn_v)next_fn("DllRegisterServer"); return f?f():(long)0x80004005; }
long WINAPI DllUnregisterServer(void){ fn_v f=(fn_v)next_fn("DllUnregisterServer"); return f?f():(long)0x80004005; }
void *WINAPI GetdfDIJoystick(void){ fn_df f=(fn_df)next_fn("GetdfDIJoystick"); return f?f():0; }
