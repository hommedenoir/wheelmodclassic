/* Sequential gearbox on the paddles: R - N - 1 - 2 - ... with auto-clutch and throttle cut.
   Plain C, no OS calls (tested on Linux in tests/test_core.c). */
#ifndef WM_GEARBOX_H
#define WM_GEARBOX_H
typedef struct {
    int   sequential;      /* 1 = player shifts with the paddles, 0 = the game shifts */
    int   manual_clutch;   /* 1 = only the clutch pedal, 0 = auto-clutch (pedal overrides) */
    int   throttle_cut;    /* cut the throttle for shift_ms after an upshift */
    int   shift_ms;
    float clutch_in;       /* seconds for the auto-clutch to come back in */
    float reverse_speed;   /* m/s: below this R <-> N is allowed */
} gb_cfg;

typedef struct {
    int sel;               /* -1 = R, 0 = N, 1.. = gear */
    int up_was, down_was;
    float mod_clutch;      /* auto-clutch, 0 = open, 1 = closed */
    unsigned shift_until, last_ms;
} gb_state;

typedef struct {
    float gas;             /* -1..1, negative = drive backwards (R) */
    float brake;           /* 0..1 */
    float clutch;          /* 0..1 how far the clutch is closed (1 = power goes through) */
    int   free_rev;        /* 1 = neutral or clutch open: engine revs with the throttle, car not driven */
    int   shifted;         /* 1 = a shift happened in this step (+1 up, -1 down) */
} gb_out;

void gb_reset(gb_state *s);
/* now_ms: a millisecond clock. up/down: paddle buttons held. speed: m/s (absolute).
   max_gear: forward gears of this car (1..7). thr/brk/clu: pedals 0..1 (clu 1 = pedal fully down). */
void gb_step(gb_state *s, const gb_cfg *c, unsigned now_ms, int up, int down, float speed,
             int max_gear, float thr, float brk, float clu, gb_out *o);
#endif
