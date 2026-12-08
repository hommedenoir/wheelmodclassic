/* Which controller the mod drives with, and which ones the game must not see.
   Decided by what a device IS (DirectInput device type), not by brand: a Logitech or Thrustmaster
   gamepad stays a gamepad. Plain C, no OS calls (tested in tests/test_core.c). */
#ifndef WM_DEVPOLICY_H
#define WM_DEVPOLICY_H
#define WM_DEVTYPE_JOYSTICK 0x14
#define WM_DEVTYPE_GAMEPAD  0x15
#define WM_DEVTYPE_DRIVING  0x16      /* DI8DEVTYPE_DRIVING: wheels */
#define WM_VID_MICROSOFT    0x045E

typedef struct { unsigned vid, pid, type; } dp_dev;
typedef struct { dp_dev d[16]; int n; } dp_list;     /* controllers Windows reported, with their type */

void dp_note(dp_list *l, unsigned vid, unsigned pid, unsigned type);
int  dp_type_of(const dp_list *l, unsigned vid, unsigned pid);   /* low byte of the type, 0 = not in the list */

/* score for picking the mod's device: 99 = the one named in the ini, 3 = reports as a wheel,
   2 = known wheel brand when Windows gave no type information at all, 0 = never (gamepads, Xbox pads) */
int  dp_pick_score(const dp_list *l, unsigned vid, unsigned pid, int autodetect, unsigned ini_vid, unsigned ini_pid, int known_wheel_brand);

/* 1 = keep this device away from the game's own controller code */
int  dp_hide(int hide_on, unsigned type, unsigned vid, unsigned pid, unsigned ini_vid, unsigned ini_pid,
             int using_dev, unsigned use_vid, unsigned use_pid);
#endif
