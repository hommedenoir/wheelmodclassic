/* Ported from WheelModCE's motion_update() and ffb_frame(). Speeds are measured over time windows
   (frame-to-frame differences jitter: the game's physics step and our clock don't line up). */
#include "forcemodel.h"
#include "mathx.h"

#define HN 64
static struct { double t; float p[3], head, roll; } H[HN]; static int h_n, h_i;
static struct { double t; float lng, lat; } A[HN]; static int a_n, a_i;
static void *g_car; static double g_start, g_crash_until;
static float g_crash, g_rollrate, g_rollsmooth, g_lastx; static double g_lastt;

void fm_reset(void){ h_n=a_n=0; g_car=0; g_crash=0; g_crash_until=0; g_rollrate=g_rollsmooth=0; g_lastt=0; }

static int back(double age){ int k,j; for(k=1;k<h_n;k++){ j=(h_i-k+HN)%HN; if(H[h_i].t-H[j].t>=age) return j; } return -1; }
static float wrap(float a){ if(a>WM_PI) a-=2*WM_PI; if(a<-WM_PI) a+=2*WM_PI; return a; }

void fm_update(const fm_pose *p, fm_motion *m, float coll_g){
    float fl=sqrtf_(p->fwd[0]*p->fwd[0]+p->fwd[1]*p->fwd[1]), fx, fy, head; int i, jf, js;
    if(fl<0.001f){ m->valid=0; return; }
    fx=p->fwd[0]/fl; fy=p->fwd[1]/fl; head=atan2f_(fy,fx);
    if(p->car!=g_car||(h_n&&(p->t-H[h_i].t>0.25||p->t<H[h_i].t))){ fm_reset(); g_car=p->car; g_start=p->t; }
    if(!h_n||H[h_i].p[0]!=p->pos[0]||H[h_i].p[1]!=p->pos[1]||p->t-H[h_i].t>0.02){
        h_i=h_n?(h_i+1)%HN:0; if(h_n<HN) h_n++;
        H[h_i].t=p->t; for(i=0;i<3;i++) H[h_i].p[i]=p->pos[i]; H[h_i].head=head; H[h_i].roll=p->roll; }
    jf=back(0.06); js=back(0.25);
    if(jf<0){ m->valid=0; return; }
    { float dt=(float)(H[h_i].t-H[jf].t), v[3];
      for(i=0;i<3;i++) v[i]=(H[h_i].p[i]-H[jf].p[i])/dt;
      m->lng=v[0]*fx+v[1]*fy; m->lat=v[0]*fy-v[1]*fx;
      m->yaw=-wrap(H[h_i].head-H[jf].head)/dt;
      g_rollrate=(H[h_i].roll-H[jf].roll)/dt; g_rollsmooth=g_rollsmooth*0.9f+g_rollrate*0.1f;
      m->speed=sqrtf_(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]); }
    if(js>=0){ float dt=(float)(H[h_i].t-H[js].t), vs[3], lng, lat; int ja=-1, k;
      for(i=0;i<3;i++) vs[i]=(H[h_i].p[i]-H[js].p[i])/dt;
      m->speed=sqrtf_(vs[0]*vs[0]+vs[1]*vs[1]+vs[2]*vs[2]);
      lng=vs[0]*fx+vs[1]*fy; lat=vs[0]*fy-vs[1]*fx;
      a_i=a_n?(a_i+1)%HN:0; if(a_n<HN) a_n++; A[a_i].t=p->t; A[a_i].lng=lng; A[a_i].lat=lat;
      for(k=1;k<a_n;k++){ int j=(a_i-k+HN)%HN; if(p->t-A[j].t>=0.2){ ja=j; break; } }
      if(ja>=0){ float da=(float)(p->t-A[ja].t), al=(lng-A[ja].lng)/da, at=(lat-A[ja].lat)/da;
        float g=sqrtf_(al*al+at*at)/9.81f;
        if(p->t-g_start>1.5&&g>coll_g&&p->t>g_crash_until+0.3){
            float strength=minf(1,0.4f+maxf(0,g-coll_g)/6);
            g_crash=(fabsf_(at)>2?-signf(at):1.0f)*strength; g_crash_until=p->t+0.25; } }
    }
    m->crash=p->t<g_crash_until?g_crash*(float)((g_crash_until-p->t)/0.25):0;
    m->valid=1;
}

static float sat_curve(float u){ float a=fabsf_(u), mm; if(a<=1) mm=sinf_(a*WM_PI/2); else mm=maxf(0.25f,1-(a-1)*0.75f); return signf(u)*mm; }

float fm_force(const fm_cfg *c, const fm_motion *m, const fm_steer *s, double t, fm_parts *o){
    float dt, vel, speed=m->valid?fabsf_(m->speed):0, spring, damper, fs, fd, fk, fsat=0, fdet=0, fc=0, over, force, slip=0;
    static float fvel;
    dt=(float)(t-g_lastt); if(g_lastt==0||dt>0.25f||dt<=0){ g_lastx=s->x; dt=0.016f; }
    vel=(s->x-g_lastx)/dt; fvel=fvel*0.6f+vel*0.4f; g_lastx=s->x; g_lastt=t;

    spring=c->spring_min+(c->spring_max-c->spring_min)*minf(1,speed/maxf(1,c->spring_full));
    damper=c->damper_max+(c->damper_min-c->damper_max)*minf(1,speed/maxf(1,c->damper_fade));
    fs=-spring*clampf(s->x/maxf(0.01f,s->lockfrac),-1,1);
    fd=-damper*clampf(fvel*0.5f,-1,1);
    if(m->valid) fd+=-c->sat_damp*clampf((m->lng-1)/maxf(1,c->sat_full-1),0,1)*clampf(fvel*0.25f/maxf(0.02f,s->lockfrac),-1,1);
    over=fabsf_(s->x)-s->lockfrac; fk=over>0?-signf(s->x)*minf(1,over*25)*c->lock_str:0;

    if(m->valid){
        float peak=c->sat_peak>0?c->sat_peak*WM_PI/180:s->peak_slip, latf, travel, fade, grip=1, hp;
        if(peak<0.1f||peak>0.6f) peak=0.3f;
        peak=maxf(peak,c->sat_wheel_deg*(s->lock_rad/maxf(1,s->lockdeg_wheel)));
        latf=m->lat+m->yaw*1.3f;                         /* front axle ~1.3 m ahead */
        travel=atan2f_(latf,maxf(2,fabsf_(m->lng)));
        slip=travel-(-s->steer_rad);
        fade=clampf((m->lng-1)/maxf(1,c->sat_full-1),0,1);
        if(c->air_light&&s->front_grip>=0) grip=s->front_grip;
        fsat=c->sat_gain*sat_curve(slip/peak)*fade*grip;
        hp=g_rollrate-g_rollsmooth;
        fdet=-c->detail_gain*clampf(hp/40,-1,1)*minf(1,speed/5);
        fc=m->crash*c->coll_gain;
    }
    force=(fs+fd+fk+fsat+fdet+fc)*c->gain;
    if(c->invert) force=-force;
    force=clampf(force,-1,1);
    if(o){ o->spring=fs; o->damp=fd; o->lock=fk; o->tyre=fsat; o->detail=fdet; o->crash=fc; o->total=force; o->slip=slip; }
    return force;
}
