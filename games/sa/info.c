/* WheelModSA: names and default layouts. GTA San Andreas: wheel steering, pedals, handbrake and force feedback
   (first version: the game keeps shifting by itself; nitro/hydraulics buttons come next). Hooks: game.c. */
#include "../../core/game.h"
static const char *const ACTIONS[]={ 0 };
/* T248 (PC mode): 1 L1 paddle, 2 R1 paddle, 6 Cross, 7 Share, 8 Options, 10 L2, 13 PS, 21 E+, 22 L3 */
static const char *const T248[36]={ "Key:Q","Key:E",0,0,0, "Handbrake",0,"Key:F",0,0, 0,0,"Key:V",0,0, 0,0,0,0,0, 0,"Horn",0,0,0, 0,0,0,0,0, 0,0,
                                    /* PovUp Right Down Left */ 0,0,0,0 };
static const char *const ANY[36]={ 0 };
const wm_game_info WM_GAME={ "WheelModSA", "GTA San Andreas (1.0)", ACTIONS, T248, ANY,
"; First version: San Andreas shifts by itself, so the paddles look left/right (Q/E).\r\n"
"; T248 defaults: paddles = look left/right (Q/E), Cross = Handbrake, L3 = Horn, Options = get in/out (F),\r\n"
";                PS = camera (V).\r\n"
"; Check these keys against the game's own controls menu if something does nothing.\r\n", 0, "H" };
