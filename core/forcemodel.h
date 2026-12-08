/* Force feedback model (same as WheelModCE / wheelmodIV), fed by a game-independent car pose.
   Plain C, no OS calls. The game layer only says where the car is and which way it points. */
#ifndef WM_FORCEMODEL_H
#define WM_FORCEMODEL_H
typedef struct {
    float gain; int invert, air_light;
    float spring_min, spring_max, spring_full;     /* centring 0..1, full at spring_full m/s */
    float damper_max, damper_min, damper_fade;
    float lock_str;                                /* soft lock at the car's steering lock */
    float sat_gain, sat_damp, sat_wheel_deg, sat_full, sat_peak;  /* tyre force */
    float detail_gain, coll_gain, coll_g;
} fm_cfg;

typedef struct {               /* one frame of car pose, from the game layer */
    double t;                  /* seconds, any steadily rising clock */
    float pos[3];              /* metres */
    float fwd[2];              /* forward direction on the ground (x,y), need not be normalised */
    float roll;                /* degrees, 0 if unknown */
    void *car;                 /* a new car resets the history */
} fm_pose;

typedef struct {               /* motion measured from the pose history */
    int valid;
    float lng, lat;            /* m/s forward and sideways (right = +) */
    float yaw;                 /* rad/s, right = + */
    float speed;               /* m/s, 0.25 s average */
    float crash;               /* -1..1 jolt while a crash is being felt */
} fm_motion;

typedef struct {               /* steering geometry for this frame */
    float x;                   /* raw steering-wheel position -1..1 (device direction) */
    float lockfrac;            /* where the car's steering lock sits on the wheel, 0..1 */
    float steer_rad;           /* front-wheel angle applied, + = left */
    float lock_rad;            /* the car's steering lock, radians */
    float lockdeg_wheel;       /* steering-wheel degrees from centre to the car's lock */
    float peak_slip;           /* radians, 0 = default */
    float front_grip;          /* 0..1 front wheels on the ground, <0 = unknown */
} fm_steer;

typedef struct { float spring, damp, lock, tyre, detail, crash, total, slip; } fm_parts;

void  fm_reset(void);
void  fm_update(const fm_pose *p, fm_motion *m, float coll_g);   /* coll_g: crash jolt threshold in g */
float fm_force(const fm_cfg *c, const fm_motion *m, const fm_steer *s, double t, fm_parts *parts);
#endif
