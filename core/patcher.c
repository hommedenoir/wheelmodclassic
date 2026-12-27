/* Patcher: makes the game exe load the mod DLL by itself (no ASI loader needed).
   Usage: put the patcher and the DLL in the game folder and double-click the patcher.
   "<patcher> restore" puts the original exe back. Which exe and DLL: the game's patcher_cfg.h. */
#include "patcher_cfg.h"
#include "win.h"
#include "util.h"
#include "pepatch.h"

static HANDLE out;
static void say(const char*s){ DWORD w; WriteFile(out,s,u_len(s),&w,0); }
static void sayln(const char*s){ say(s); say("\r\n"); }

static u8 *read_all(const char*path,unsigned *len){
    HANDLE h=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,0,0); DWORD n,r; u8*b;
    if(h==INVALID_HANDLE_VALUE) return 0;
    n=GetFileSize(h,0); b=VirtualAlloc(0,n+0x10000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!b||!ReadFile(h,b,n,&r,0)||r!=n){ CloseHandle(h); return 0; }
    CloseHandle(h); *len=n; return b;
}
static int write_all(const char*path,const u8*b,unsigned n){
    HANDLE h=CreateFileA(path,GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0); DWORD w;
    if(h==INVALID_HANDLE_VALUE) return 0;
    if(!WriteFile(h,b,n,&w,0)||w!=n){ CloseHandle(h); return 0; }
    CloseHandle(h); return 1;
}

static char mydir[600];

/* ---------- loader mode: <mod>.dll copied in as dinput8.dll, exe untouched ---------- */
static int file_has(const char *path,const char *needle){
    unsigned len, i, n=u_len(needle), k; u8 *b=read_all(path,&len); int hit=0;
    if(!b) return 0;
    for(i=0;!hit&&i+n<=len;i++){ k=0; while(k<n&&b[i+k]==(u8)needle[k]) k++; if(k==n) hit=1; }
    VirtualFree(b,0,MEM_RELEASE); return hit;
}
static void loader_install(const char *gamedir){
    char px[700], next[700], src[700];
    u_cpy(px,sizeof px,gamedir); u_cat(px,sizeof px,"dinput8.dll");
    u_cpy(next,sizeof next,gamedir); u_cat(next,sizeof next,"dinput8_next.dll");
    u_cpy(src,sizeof src,mydir); u_cat(src,sizeof src,WM_DLL_NAME);
    if(!u_exists(src)){ say("  "); say(WM_DLL_NAME); sayln(" not found next to the patcher, stopped (nothing changed)."); return; }
    if(u_exists(px)&&!file_has(px,"WheelMod_Init")){
        if(u_exists(next)){ sayln("  another dinput8.dll and a dinput8_next.dll are already here, stopped (nothing changed)."); return; }
        if(!MoveFileExA(px,next,MOVEFILE_WRITE_THROUGH)){ sayln("  could not rename the existing dinput8.dll, stopped (nothing changed)."); return; }
        sayln("  the dinput8.dll that was here (another mod) is now dinput8_next.dll - it keeps working.");
    }
    if(!CopyFileA(src,px,0)){ sayln("  could not copy the mod in (is the game running?)."); return; }
    say("  installed in loader mode: "); say(WM_DLL_NAME); sayln(" copied in as dinput8.dll.");
    sayln("  The game exe and its disc check are untouched. To remove: run the patcher with: restore");
}
static void loader_restore(const char *gamedir){
    char px[700], next[700];
    u_cpy(px,sizeof px,gamedir); u_cat(px,sizeof px,"dinput8.dll");
    u_cpy(next,sizeof next,gamedir); u_cat(next,sizeof next,"dinput8_next.dll");
    if(!u_exists(px)||!file_has(px,"WheelMod_Init")){ sayln("  loader mode was not installed."); return; }
    if(!DeleteFileA(px)){ sayln("  could not remove dinput8.dll (is the game running?)."); return; }
    sayln("  loader mode removed (dinput8.dll deleted).");
    if(u_exists(next)&&MoveFileExA(next,px,MOVEFILE_WRITE_THROUGH)) sayln("  the other mod's dinput8.dll is back in place.");
}

/* returns 1 if something was found at that path */
static int loader_only;
static int do_one(const char*exe,int restore){
    char bak[700], tmp[700], dll[700], src[700], m[128]; unsigned len; size_t olen; u8*img,*o; int r;
    static char gamedir[700]; int prot;
    if(!u_exists(exe)) return 0;
    u_cpy(bak,sizeof bak,exe); u_cat(bak,sizeof bak,".wmbak");
    u_cpy(gamedir,sizeof gamedir,exe); u_dirname(gamedir);
    say("\r\n"); sayln(exe);
    if(restore){
        loader_restore(gamedir);
        if(!u_exists(bak)){ sayln("  no exe backup (the exe was not edited)."); return 1; }
        if(MoveFileExA(bak,exe,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) sayln("  original restored.");
        else sayln("  could not restore (is the game still running?).");
        return 1;
    }
    img=read_all(exe,&len);
    if(!img){ sayln("  could not read the file (is the game running?)."); return 1; }
    prot=wm_protection(img,len);
    if(prot||loader_only){
        if(prot) sayln(prot==1?"  this exe is protected by SafeDisc (disc version): it will NOT be edited.":"  this exe is protected by SecuROM: it will NOT be edited.");
        VirtualFree(img,0,MEM_RELEASE); loader_install(gamedir); return 1; }
    if(wm_is_patched(img,len)){ sayln("  already patched, nothing to do."); }
    else {
        o=VirtualAlloc(0,len+0x10000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
        r=wm_patch(img,len,o,&olen,m,sizeof m);
        if(r!=WM_OK){ say("  cannot patch: "); sayln(m); return 1; }
        u_cpy(tmp,sizeof tmp,exe); u_cat(tmp,sizeof tmp,".wmnew");
        if(!write_all(bak,img,len)){ sayln("  could not write the backup, stopped (nothing changed)."); return 1; }
        if(!write_all(tmp,o,(unsigned)olen)){ sayln("  could not write the new exe, stopped (nothing changed)."); DeleteFileA(tmp); return 1; }
        if(!MoveFileExA(tmp,exe,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){ sayln("  could not replace the exe (is the game running?)."); DeleteFileA(tmp); return 1; }
        sayln("  patched. Backup saved as:"); say("  "); sayln(bak);
        VirtualFree(o,0,MEM_RELEASE);
    }
    { /* the exe now loads the mod itself: a loader-mode dinput8.dll from before would load it a second time */
      char px[700]; u_cpy(px,sizeof px,gamedir); u_cat(px,sizeof px,"dinput8.dll");
      if(u_exists(px)&&file_has(px,"WheelMod_Init")){ sayln("  removing the loader-mode dinput8.dll from before (the exe loads the mod now):"); loader_restore(gamedir); } }
    VirtualFree(img,0,MEM_RELEASE);
    /* the game will not start without the DLL next to it */
    u_cpy(dll,sizeof dll,exe); u_dirname(dll); u_cat(dll,sizeof dll,WM_DLL_NAME);
    u_cpy(src,sizeof src,mydir); u_cat(src,sizeof src,WM_DLL_NAME);
    if(!u_ieq(dll,src)&&u_exists(src)){ if(CopyFileA(src,dll,0)){ say("  "); say(WM_DLL_NAME); sayln(" copied next to it."); } }
    if(!u_exists(dll)){ say("  WARNING: "); say(WM_DLL_NAME); sayln(" is missing next to this exe."); sayln("  The game will not start until it is there (or run the patcher with: restore)."); }
    return 1;
}

void __stdcall start(void){
    static const char *names[]=WM_EXES;
    char *cl=GetCommandLineA(), path[700], dummy[4]; int restore=0, found=0; unsigned i; DWORD n;
    out=GetStdHandle(STD_OUTPUT_HANDLE);
    /* skip program name, look for "restore" */
    if(*cl=='"'){ cl++; while(*cl&&*cl!='"') cl++; if(*cl) cl++; } else while(*cl&&*cl!=' ') cl++;
    while(*cl==' ') cl++;
    if(u_ieq(cl,"restore")||u_ieq(cl,"restore ")) restore=1;
    if(u_ieq(cl,"loader")||u_ieq(cl,"loader ")) loader_only=1;    /* never edit the exe, always loader mode */
    GetModuleFileNameA(0,mydir,sizeof mydir); u_dirname(mydir);
    sayln(WM_PATCHER_TITLE);
    sayln(restore?"Mode: restore (removes the mod, puts the original exe back)":(loader_only?"Mode: loader (dinput8.dll, the exe is never edited)":"Mode: install (edits the exe, or loader mode for copy-protected exes)"));
    for(i=0;i<sizeof names/sizeof names[0];i++){ u_cpy(path,sizeof path,mydir); u_cat(path,sizeof path,names[i]); found+=do_one(path,restore); }
    if(!found){ sayln(""); sayln(WM_NOT_FOUND); }
    sayln(""); say("Press Enter to close."); ReadFile(GetStdHandle(STD_INPUT_HANDLE),dummy,1,&n,0);
    ExitProcess(0);
}
