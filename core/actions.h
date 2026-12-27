/* Wheel buttons and D-pad -> actions, from [ButtonMap] in the ini.
   Core actions: none, Horn (presses HornKey), Handbrake, WheelOnOff, Key:<key> (holds that key).
   Game actions: whatever the game layer lists in WM_GAME.actions (e.g. Nitro, Hydraulics, Siren). */
#ifndef WM_ACTIONS_H
#define WM_ACTIONS_H
void act_load(const char *ini, int is_t248);
/* every frame while driving: buttons = 32-bit mask, pov = hundredths of a degree (0xFFFF = centred) */
void act_update(void *car, unsigned buttons, unsigned pov);
void act_set_shift_buttons(unsigned mask);   /* bit n = button n+1: paddles used for shifting do nothing else in the car */
void act_check_toggle(unsigned buttons, unsigned pov);   /* while the wheel is off: only WheelOnOff */
void act_update_onfoot(unsigned buttons, unsigned pov);   /* keys and WheelOnOff only */
void act_release(void *car);
int  act_toggle_requested(void);
int  act_handbrake(void);                                  /* a Handbrake button is held */
int  act_last_pressed(void);                               /* 1-32 = button, 101-104 = D-pad, 0 = none */
int  act_button_used(int button);
#endif
