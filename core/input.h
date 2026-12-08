/* Wheel / pedals / any game controller through the Windows joystick API (winmm).
   Works with every DirectInput device: wheels of any brand, separate pedals, sticks.
   Xbox pads (Microsoft) are never picked automatically so a controller keeps working for walking. */
#ifndef WM_INPUT_H
#define WM_INPUT_H
#include "devpolicy.h"
typedef struct {
    unsigned vid, pid; int autodetect;
    int ax_steer, ax_thr, ax_brake, ax_clutch, ax_hand;      /* 0..5 = X Y Z R U V, -1 = none */
    int inv_steer, inv_thr, inv_brake, inv_clutch, inv_hand;
    float steer_dz, pedal_dz, pedal_sat;
    int combined_pedals;                                     /* 1 = throttle and brake share one axis (old wheels) */
} in_cfg;

typedef struct { int id; unsigned vid, pid; unsigned mn[6], mx[6], ax[6], buttons, pov; int is_t248; } in_dev;
extern in_dev W;

int   in_find(const in_cfg *c, const dp_list *devs, char *logline, unsigned cap);  /* 1 = found; logline says which */
int   in_poll(void);                                          /* 0 = gone */
float in_axis01(int i);
int   in_button(int n);                                       /* 1..32 */
float in_pedal(const in_cfg *c, int ax, int inv);
float in_steer(const in_cfg *c);                              /* -1..1, + = right */
float in_steer_raw(const in_cfg *c);                          /* -1..1 device direction (for force feedback) */
int   in_is_wheel_maker(unsigned vid);                         /* known wheel brand (USB vendor ID) */
void  in_pedals(const in_cfg *c, float *thr, float *brk);     /* handles combined pedals */
#endif
