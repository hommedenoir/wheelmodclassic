#include "win.h"
#include "util.h"
#include "input.h"
#include "mathx.h"

in_dev W={-1};
/* Thrustmaster, Logitech, Fanatec, Moza, ... (USB vendor IDs) */
static const unsigned short MAKERS[]={0x044F,0x046D,0x0EB7,0x346E,0x16D0,0x0483,0x3670,0x2433,0x3416,0x11FF};
int in_is_wheel_maker(unsigned vid){ int k; for(k=0;k<(int)(sizeof MAKERS/2);k++) if(vid==MAKERS[k]) return 1; return 0; }
static unsigned rdu(const unsigned char*p){ return *(const unsigned*)p; }

int in_find(const in_cfg *c, char *l, unsigned cap){
    unsigned n=joyGetNumDevs(), id; int best=-1, bestscore=0, k; unsigned char caps[728], bc[728];
    if(n>16) n=16;
    for(id=0;id<n;id++){
        unsigned short mid, pid; int score;
        if(joyGetDevCapsW(id,caps,sizeof caps)!=0) continue;
        mid=*(unsigned short*)caps; pid=*(unsigned short*)(caps+2);
        if(mid==c->vid&&pid==c->pid){ best=(int)id; for(k=0;k<728;k++) bc[k]=caps[k]; bestscore=99; break; }
        if(!c->autodetect||mid==0x045E) continue;
        score=0; for(k=0;k<(int)(sizeof MAKERS/2);k++) if(mid==MAKERS[k]) score=2;
        if(!score&&rdu(caps+136)>=3&&rdu(caps+92)>=6) score=1;      /* 3+ axes and 6+ buttons */
        if(score>bestscore){ bestscore=score; best=(int)id; for(k=0;k<728;k++) bc[k]=caps[k]; }
    }
    if(best<0) return 0;
    W.id=best; W.vid=*(unsigned short*)bc; W.pid=*(unsigned short*)(bc+2);
    W.is_t248=(W.vid==0x044F&&W.pid==0xB696);
    W.mn[0]=rdu(bc+68); W.mx[0]=rdu(bc+72); W.mn[1]=rdu(bc+76); W.mx[1]=rdu(bc+80); W.mn[2]=rdu(bc+84); W.mx[2]=rdu(bc+88);
    W.mn[3]=rdu(bc+104); W.mx[3]=rdu(bc+108); W.mn[4]=rdu(bc+112); W.mx[4]=rdu(bc+116); W.mn[5]=rdu(bc+120); W.mx[5]=rdu(bc+124);
    { char t[12]; l[0]=0; u_cat(l,cap,"Wheel found: VID "); u_hex(t,W.vid,4); u_cat(l,cap,t);
      u_cat(l,cap," PID "); u_hex(t,W.pid,4); u_cat(l,cap,t);
      u_cat(l,cap,bestscore==99?" (the one in the ini)":" (picked automatically)"); }
    return 1;
}
int in_poll(void){
    unsigned j[13]; int i;
    if(W.id<0) return 0;
    for(i=0;i<13;i++) j[i]=0; j[0]=52; j[1]=0xFF;                  /* JOYINFOEX, JOY_RETURNALL */
    if(joyGetPosEx((unsigned)W.id,j)!=0){ W.id=-1; return 0; }
    for(i=0;i<6;i++) W.ax[i]=j[2+i]; W.buttons=j[8]; W.pov=j[10]; return 1;
}
float in_axis01(int i){ float r,f; if(i<0||i>5) return 0; r=(float)W.mx[i]-(float)W.mn[i]; if(r<=0) return 0;
    f=((float)W.ax[i]-(float)W.mn[i])/r; return clampf(f,0,1); }
int in_button(int n){ return n>=1&&n<=32&&(W.buttons&(1u<<(n-1))); }
float in_pedal(const in_cfg *c, int ax, int inv){ float f; if(ax<0) return 0; f=in_axis01(ax); if(inv) f=1-f;
    if(f<=c->pedal_dz) return 0; f=(f-c->pedal_dz)/maxf(0.01f,c->pedal_sat-c->pedal_dz); return minf(f,1); }
float in_steer_raw(const in_cfg *c){ return c->ax_steer<0?0:in_axis01(c->ax_steer)*2-1; }
float in_steer(const in_cfg *c){ float s=in_steer_raw(c), a; if(c->inv_steer) s=-s;
    a=fabsf_(s); if(a<=c->steer_dz) return 0; return clampf(signf(s)*(a-c->steer_dz)/(1-c->steer_dz),-1,1); }
void in_pedals(const in_cfg *c, float *thr, float *brk){
    if(c->combined_pedals){                 /* one axis: middle = nothing, one way throttle, other way brake */
        float v=in_axis01(c->ax_thr)*2-1; if(c->inv_thr) v=-v;
        *thr=maxf(0,-v); *brk=maxf(0,v);
        *thr=*thr<=c->pedal_dz?0:minf(1,(*thr-c->pedal_dz)/maxf(0.01f,c->pedal_sat-c->pedal_dz));
        *brk=*brk<=c->pedal_dz?0:minf(1,(*brk-c->pedal_dz)/maxf(0.01f,c->pedal_sat-c->pedal_dz));
    } else { *thr=in_pedal(c,c->ax_thr,c->inv_thr); *brk=in_pedal(c,c->ax_brake,c->inv_brake); }
}
