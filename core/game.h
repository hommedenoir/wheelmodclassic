/* The contract between the shared core and one game layer (games/<game>/game.c).

   A game layer:
   1. defines WM_GAME (names, files, its own button actions and default layouts),
   2. implements game_install(): checks the exe version and installs its hooks
      (returns 0 if this exe is not supported; then the mod stays off and says why in the log),
   3. calls wm_frame() once per physics step for the player's vehicle and writes the result
      (wm_out) into the car, and calls game_action() handling for its own actions.
   Everything else (wheel, pedals, gearbox, force feedback, buttons, settings, logs) is the core's. */
#ifndef WM_GAME_H
#define WM_GAME_H

enum { WM_KIND_CAR, WM_KIND_BIKE, WM_KIND_BOAT, WM_KIND_HELI, WM_KIND_PLANE, WM_KIND_OTHER };

typedef struct {
    int   driving;        /* 1 = the player drives this vehicle and has control (no cutscene/arrest) */
    void *car;            /* identity of the vehicle: a new one resets the gearbox and the force history */
    int   kind;           /* WM_KIND_... */
    double t;             /* seconds (core fills this in if 0) */
    float pos[3];         /* world position in metres */
    float fwd[2];         /* forward direction on the ground */
    float roll;           /* degrees, 0 if unknown */
    float steer_lock;     /* this car's max front-wheel angle in radians (0 = default 0.6) */
    float peak_slip;      /* tyre peak slip angle in radians (0 = default) */
    int   max_gear;       /* forward gears (0 = 5) */
    float front_grip;     /* 0..1 front wheels touching the ground, -1 = unknown */
    int   game_gear;      /* gear the game itself shows (for the test log), -2 = unknown */
    float game_rpm;       /* engine revs as the game keeps them, for the log, -1 = unknown */
} wm_in;

typedef struct {
    int   active;         /* 0 = do not touch the car this frame (wheel off, not moved yet, ...) */
    float steer;          /* -1..1 of the car's steering lock, + = RIGHT */
    float steer_rad;      /* the same as an angle in radians, + = RIGHT */
    float gas;            /* -1..1, negative = drive backwards (reverse gear selected) */
    float brake;          /* 0..1 */
    float handbrake;      /* 0..1 (HandbrakeAxis or a Handbrake button) */
    int   sequential;     /* 1 = player shifts: write gear/clutch if the game can */
    int   gear;           /* -1 R, 0 N, 1.. */
    float clutch;         /* 0..1 closed; a game without a clutch should multiply gas by this */
    int   free_rev;       /* neutral or clutch open */
} wm_out;

typedef struct {
    const char *name;             /* "WheelModSA" - used for the DLL, ini and log names */
    const char *game_title;       /* "GTA San Andreas" */
    const char *const *actions;   /* names of game actions usable in [ButtonMap], NULL-terminated */
    const char *const *t248_map;  /* 36 defaults for the T248 (Button1..32, PovUp/Right/Down/Left), NULL = none */
    const char *const *any_map;   /* 36 defaults for other wheels */
    const char *ini_extra;        /* game-specific ini text appended to the default ini (may be "") */
    int gearbox;                  /* 1 = the game layer can take the paddle gearbox; 0 = the game shifts (Sequential forced off) */
    const char *horn_key;         /* the game's default horn key, e.g. "CapsLock" */
} wm_game_info;

extern const wm_game_info WM_GAME;

/* game layer -> core */
void wm_frame(const wm_in *in, wm_out *out);
void wm_log(const char *a, const char *b);
void wm_logh(const char *a, unsigned v, const char *b);
int  wm_ini_int(const char *section, const char *key, int def);
float wm_ini_float(const char *section, const char *key, float def);

/* core -> game layer */
int  game_install(void);                                   /* 1 = hooks in place */
/* every frame while driving with the wheel, for each game action that has a button:
   id = index in WM_GAME.actions, pressed = went down this frame, held = is down now */
void game_action(void *car, int id, int pressed, int held);
void game_release_actions(void *car);                      /* left the car: let go of held actions */
#endif
