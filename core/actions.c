/* From WheelModCE's buttons.c, with the GTA IV car flags moved out to the game layer. */
#include "win.h"
#include "util.h"
#include "actions.h"
#include "game.h"

enum { A_NONE, A_HORN, A_HAND, A_WHEEL, A_KEY, A_GAME };    /* A_GAME + i = WM_GAME.actions[i] */
static struct { int action, vk, vk2, held, held2, was; } M[36];   /* vk2: second key of a Key:A+B combo */          /* 0..31 buttons, 32..35 POV up/right/down/left */
static int g_horn_vk='H', g_toggle, g_last, g_hand;
static char g_seen[36];
static void note_press(int i){
    static const char *pov[4]={"PovUp","PovRight","PovDown","PovLeft"}; char m[48]; int n=0, v=i+1;
    if(g_seen[i]) return; g_seen[i]=1;
    if(i<32){ const char *p="Button"; while(*p) m[n++]=*p++; if(v>=10) m[n++]=(char)('0'+v/10); m[n++]=(char)('0'+v%10); m[n]=0; }
    else u_cpy(m,48,pov[i-32]);
    wm_log("Wheel button pressed (first time this session): ",m);
}

static const struct { const char *n; int vk; } KEYS[]={
 {"Up",0x26},{"Down",0x28},{"Left",0x25},{"Right",0x27},{"Space",0x20},{"Return",0x0D},{"Enter",0x0D},{"Escape",0x1B},{"Esc",0x1B},
 {"Tab",0x09},{"CapsLock",0x14},{"Caps",0x14},{"LShiftKey",0xA0},{"Shift",0xA0},{"LControlKey",0xA2},{"Ctrl",0xA2},{"Alt",0xA4},{"Back",0x08},{"Backspace",0x08},
 {"Insert",0x2D},{"Delete",0x2E},{"Home",0x24},{"End",0x23},{"PageUp",0x21},{"PageDown",0x22},
 {"NumPad0",0x60},{"NumPad1",0x61},{"NumPad2",0x62},{"NumPad3",0x63},{"NumPad4",0x64},{"NumPad5",0x65},{"NumPad6",0x66},{"NumPad7",0x67},{"NumPad8",0x68},{"NumPad9",0x69},
 {"Add",0x6B},{"Subtract",0x6D},{"Multiply",0x6A},{"Divide",0x6F},{"LButton",0x01},{"RButton",0x02},{"MButton",0x04},{"WheelUp",0x1001},{"WheelDown",0x1002}};   /* 0x1001/0x1002: mouse wheel, not real VKs */
static int key_of(const char *s){
    unsigned i; while(*s==' ') s++;
    if(s[0]&&!s[1]){ char c=s[0]; if(c>='a'&&c<='z') c-=32; if((c>='A'&&c<='Z')||(c>='0'&&c<='9')) return c; }
    if((s[0]=='D'||s[0]=='d')&&s[1]>='0'&&s[1]<='9'&&!s[2]) return s[1];
    if((s[0]=='F'||s[0]=='f')&&s[1]>='1'&&s[1]<='9'){ int n=s[1]-'0'; if(s[2]>='0'&&s[2]<='9'&&!s[3]) n=n*10+s[2]-'0'; else if(s[2]) n=0; if(n>=1&&n<=12) return 0x6F+n; }
    for(i=0;i<sizeof KEYS/sizeof KEYS[0];i++) if(u_ieq(s,KEYS[i].n)) return KEYS[i].vk;
    return 0;
}
static int ext(int vk){ return vk>=0x21&&vk<=0x2E&&vk!=0x2C?1:(vk==0x6F||vk==0xA3||vk==0xA5); }
static void send_key(int vk,int down){
    unsigned in[7]; int i;
    for(i=0;i<7;i++) in[i]=0;
    if(vk==0x1001||vk==0x1002){ if(down){ in[3]=(unsigned)(vk==0x1001?120:-120); in[4]=0x0800u; SendInput(1,in,28); } return; }   /* one wheel notch on press */
    if(vk==0x01||vk==0x02||vk==0x04){ in[0]=0; in[4]=vk==0x01?(down?2u:4u):vk==0x02?(down?8u:16u):(down?0x20u:0x40u); SendInput(1,in,28); return; }   /* mouse buttons */
    { unsigned sc=MapVirtualKeyA((unsigned)vk,0); if(!sc) return;
      in[0]=1; in[1]=sc<<16; in[2]=8u|(ext(vk)?1u:0u)|(down?0u:2u); SendInput(1,in,28); }
}
static void parse(int idx,const char *t){
    int i;
    M[idx].action=A_NONE; M[idx].vk=0; M[idx].vk2=0;
    if(u_ieq(t,"Horn")) M[idx].action=A_HORN;
    else if(u_ieq(t,"Handbrake")) M[idx].action=A_HAND;
    else if(u_ieq(t,"WheelOnOff")) M[idx].action=A_WHEEL;
    else if((t[0]=='K'||t[0]=='k')&&(t[1]=='E'||t[1]=='e')&&(t[2]=='Y'||t[2]=='y')&&t[3]==':'){
        char a[32]; int j=0; const char *p=t+4;
        while(*p&&*p!='+'&&j<31) a[j++]=*p++; a[j]=0;              /* Key:Q+E = both keys together */
        M[idx].vk=key_of(a); M[idx].vk2=(*p=='+'&&p[1])?key_of(p+1):0;
        if(M[idx].vk) M[idx].action=A_KEY; }
    else if(WM_GAME.actions) for(i=0;WM_GAME.actions[i];i++) if(u_ieq(t,WM_GAME.actions[i])){ M[idx].action=A_GAME+i; break; }
}
static void rd(const char *ini,const char *key,const char *def,char *out,int cap){
    int i; GetPrivateProfileStringA("ButtonMap",key,def,out,(DWORD)cap,ini);
    for(i=0;out[i];i++) if(out[i]==';'||out[i]=='\t'){ out[i]=0; break; }
    for(i=(int)u_len(out)-1;i>=0&&out[i]==' ';i--) out[i]=0;
}
void act_load(const char *ini, int is_t248){
    static const char *pov[4]={"PovUp","PovRight","PovDown","PovLeft"};
    const char *const *def=is_t248?WM_GAME.t248_map:WM_GAME.any_map; char k[16], v[64], n[4]; int i;
    for(i=0;i<36;i++){
        const char *d=def&&def[i]?def[i]:"none";
        if(i<32){ u_cpy(k,16,"Button"); u_dec(n,(unsigned)i+1); u_cat(k,16,n); } else u_cpy(k,16,pov[i-32]);
        rd(ini,k,d,v,64); parse(i,v); }
    rd(ini,"HornKey",WM_GAME.horn_key?WM_GAME.horn_key:"H",v,64); g_horn_vk=key_of(v); if(!g_horn_vk) g_horn_vk='H';
}
static int pov_dir(unsigned pov,int dir){ int d; if(pov>35999) return 0; d=(int)pov-dir*9000; if(d<0) d=-d; if(d>18000) d=36000-d; return d<=6750; }
static int down_of(int i,unsigned b,unsigned pov){ return i<32?(int)((b>>i)&1):pov_dir(pov,i-32); }

void act_check_toggle(unsigned b,unsigned pov){
    int i; for(i=0;i<36;i++){ int d=down_of(i,b,pov); if(d&&!M[i].was&&M[i].action==A_WHEEL) g_toggle=1; M[i].was=d; }
}
static unsigned g_skip;   /* buttons that shift gears in the car: they do nothing else there */
void act_set_shift_buttons(unsigned mask){ g_skip=mask; }
void act_update(void *car,unsigned b,unsigned pov){
    int i; g_hand=0;
    for(i=0;i<36;i++){
        int d=(i<32&&(g_skip>>i&1u))?0:down_of(i,b,pov), a=M[i].action, pressed=d&&!M[i].was;
        if(pressed){ g_last=i<32?i+1:101+(i-32); note_press(i);
            if(a==A_WHEEL) g_toggle=1;
            else if(a==A_HORN){ send_key(g_horn_vk,1); M[i].held=g_horn_vk; }
            else if(a==A_KEY){ send_key(M[i].vk,1); M[i].held=M[i].vk; if(M[i].vk2){ send_key(M[i].vk2,1); M[i].held2=M[i].vk2; } } }
        if(!d&&M[i].was&&M[i].held){ send_key(M[i].held,0); M[i].held=0; if(M[i].held2){ send_key(M[i].held2,0); M[i].held2=0; } }
        if(a==A_HAND&&d) g_hand=1;
        if(a>=A_GAME) game_action(car,a-A_GAME,pressed,d);
        M[i].was=d;
    }
}
/* on foot (from the mod's background thread): only keys and WheelOnOff - nothing that needs a car */
void act_update_onfoot(unsigned b,unsigned pov){
    int i;
    for(i=0;i<36;i++){
        int d=down_of(i,b,pov), a=M[i].action, pressed=d&&!M[i].was;
        if(pressed){ g_last=i<32?i+1:101+(i-32); note_press(i);
            if(a==A_WHEEL) g_toggle=1;
            else if(a==A_HORN){ send_key(g_horn_vk,1); M[i].held=g_horn_vk; }
            else if(a==A_KEY){ send_key(M[i].vk,1); M[i].held=M[i].vk; if(M[i].vk2){ send_key(M[i].vk2,1); M[i].held2=M[i].vk2; } } }
        if(!d&&M[i].was&&M[i].held){ send_key(M[i].held,0); M[i].held=0; if(M[i].held2){ send_key(M[i].held2,0); M[i].held2=0; } }
        M[i].was=d;
    }
}
void act_release(void *car){ int i; for(i=0;i<36;i++){ if(M[i].held){ send_key(M[i].held,0); M[i].held=0; } if(M[i].held2){ send_key(M[i].held2,0); M[i].held2=0; } M[i].was=0; } g_hand=0; if(car) game_release_actions(car); }
int act_toggle_requested(void){ int t=g_toggle; g_toggle=0; return t; }
int act_handbrake(void){ return g_hand; }
int act_last_pressed(void){ return g_last; }
int act_button_used(int b){ return b>=1&&b<=32&&M[b-1].action!=A_NONE; }
