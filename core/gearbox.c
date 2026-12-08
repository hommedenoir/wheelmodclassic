/* Same rules as WheelModCE (GTA IV): R <-> N only when nearly stopped, auto-clutch opens on a
   shift and closes again over ClutchInTime, the clutch pedal always wins. */
#include "gearbox.h"
#include "mathx.h"

void gb_reset(gb_state *s){
    s->sel=1; s->up_was=s->down_was=0; s->mod_clutch=1; s->shift_until=0; s->last_ms=0;
}

void gb_step(gb_state *s, const gb_cfg *c, unsigned now, int up, int down, float speed,
             int maxg, float thr, float brk, float clu, gb_out *o){
    float dt, pedal_closed;
    int shifted=0;
    if(maxg<1) maxg=1; if(maxg>7) maxg=7;
    if(!c->sequential){ up=down=0; maxg=1; }
    if(s->sel>maxg) s->sel=maxg;
    speed=fabsf_(speed);

    if(up&&!s->up_was){
        if(s->sel==-1){ if(speed<c->reverse_speed) s->sel=0; }
        else if(s->sel==0) s->sel=1;
        else if(s->sel<maxg){ s->sel++; shifted=1; if(c->throttle_cut) s->shift_until=now+(unsigned)c->shift_ms; }
    }
    if(down&&!s->down_was){
        if(s->sel>0){ s->sel--; shifted=-1; }
        else if(s->sel==0&&speed<c->reverse_speed) s->sel=-1;
    }
    s->up_was=up; s->down_was=down;
    if(shifted&&!c->manual_clutch) s->mod_clutch=0.1f;

    dt=s->last_ms?clampf((float)(now-s->last_ms)/1000.0f,0,0.1f):0;
    s->last_ms=now;
    s->mod_clutch=minf(1,s->mod_clutch+dt*0.9f/maxf(0.05f,c->clutch_in));

    pedal_closed=1-clu; if(pedal_closed>0.97f) pedal_closed=1;
    o->clutch=c->manual_clutch?pedal_closed:minf(s->mod_clutch,pedal_closed);
    if(c->throttle_cut&&(int)(s->shift_until-now)>0) thr=0;
    o->gas = s->sel==-1 ? -thr : (s->sel==0 ? 0 : thr);
    o->brake=brk;
    o->free_rev = s->sel==0 || o->clutch<0.1f;
    o->shifted=shifted;
}
