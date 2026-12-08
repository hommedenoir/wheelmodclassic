/* Shared memory between the mod in the game and the force feedback helper (WheelModFFB.exe).
   The game side only writes the wanted force; the helper owns the wheel's force feedback.
   Name: "Local\WheelModFFB_<game process id>". */
#ifndef WM_FFBSHARE_H
#define WM_FFBSHARE_H
#define WM_FFBSHARE_MAGIC 0x31424657   /* 'WFB1' */
typedef struct {
    volatile long magic;
    volatile float force;      /* -1..1, from the game side */
    volatile long active;      /* 1 = apply the force, 0 = no force (not driving, paused, ...) */
    volatile long quit;        /* 1 = helper should stop */
    volatile long status;      /* helper: 0 starting, 1 running, -1 gave up */
    volatile long seq;         /* helper: bumped whenever msg changes */
    char msg[240];             /* helper: last status line, for the game's log */
} wm_ffbshare;
#endif
