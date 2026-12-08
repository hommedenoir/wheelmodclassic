#include "devpolicy.h"

void dp_note(dp_list *l, unsigned vid, unsigned pid, unsigned type){
    int i;
    for(i=0;i<l->n;i++) if(l->d[i].vid==vid&&l->d[i].pid==pid){ l->d[i].type=type; return; }
    if(l->n<16){ l->d[l->n].vid=vid; l->d[l->n].pid=pid; l->d[l->n].type=type; l->n++; }
}
int dp_type_of(const dp_list *l, unsigned vid, unsigned pid){
    int i; for(i=0;i<l->n;i++) if(l->d[i].vid==vid&&l->d[i].pid==pid) return (int)(l->d[i].type&0xFF);
    return 0;
}
int dp_pick_score(const dp_list *l, unsigned vid, unsigned pid, int autodetect, unsigned ini_vid, unsigned ini_pid, int brand){
    int t;
    if(vid==ini_vid&&pid==ini_pid) return 99;              /* named in the ini: always, whatever it reports */
    if(!autodetect||vid==WM_VID_MICROSOFT) return 0;
    t=dp_type_of(l,vid,pid);
    if(t==WM_DEVTYPE_DRIVING) return 3;
    if(t) return 0;                                         /* Windows says it is a gamepad/joystick/...: not ours */
    if(l->n==0&&brand) return 2;                            /* no type information at all: fall back to the brand */
    return 0;
}
int dp_hide(int hide_on, unsigned type, unsigned vid, unsigned pid, unsigned ini_vid, unsigned ini_pid,
            int using_dev, unsigned use_vid, unsigned use_pid){
    if(!hide_on) return 0;
    if((type&0xFF)==WM_DEVTYPE_DRIVING) return 1;
    if(vid==ini_vid&&pid==ini_pid&&vid!=WM_VID_MICROSOFT) return 1;
    if(using_dev&&vid==use_vid&&pid==use_pid) return 1;
    return 0;
}
