/* WheelModVC: names and default layouts. GTA Vice City: wheel steering, pedals, handbrake and force feedback
   (the game keeps shifting by itself). Hooks: game.c (gta-vc.exe 1.0, also the SecuROM disc exe). */
#include "../../core/game.h"
static const char *const ACTIONS[]={ 0 };
/* T248 (PC mode): 1 L1 paddle, 2 R1 paddle, 6 Cross, 7 Share, 8 Options, 10 L2, 13 PS, 21 E+, 22 L3 */
static const char *const T248[36]={ "Key:Q","Key:E",0,0,0, "Handbrake","Key:CapsLock","Key:F",0,"Key:Ctrl", 0,0,"Key:V",0,0, 0,0,0,0,0, 0,"Horn",0,0,0, 0,0,0,0,0, 0,0,
                                    /* PovUp Right Down Left */ "Key:R","Key:WheelDown",0,"Key:WheelUp" };
static const char *const ANY[36]={ 0 };
const wm_game_info WM_GAME={ "WheelModVC", "GTA Vice City (1.0)", ACTIONS, T248, ANY,
"; Vice City shifts by itself, so the paddles are free: by default they look left/right (Q/E).\r\n"
"; T248 defaults: paddles = look left/right (Q/E), Cross = Handbrake, Share = sub-mission (Caps Lock), L2 = fire (drive-by), L3 = Horn, Options = get in/out (F),\r\n"
";                PS = camera (V), D-pad up = next radio station (R), right/left = next/previous weapon (mouse wheel).\r\n"
"; Check these keys against the game's own controls menu if something does nothing.\r\n", 0, "Shift" };  /* VC: horn = Left Shift; Caps Lock is sub-mission there */
