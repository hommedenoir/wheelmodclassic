/* WheelModSA: names and default layouts. GTA San Andreas: wheel steering, pedals, handbrake and force feedback
   with the paddle gearbox (Sequential=1). Hooks: game.c. */
#include "../../core/game.h"
static const char *const ACTIONS[]={ 0 };
/* T248 (PC mode): 1 L1 paddle, 2 R1 paddle, 6 Cross, 7 Share, 8 Options, 10 L2, 13 PS, 21 E+, 22 L3 */
static const char *const T248[36]={ "Key:Q","Key:E",0,"Key:Q","Key:E", "Handbrake","Key:2","Key:F","Key:Q+E","Key:Alt", 0,0,"Key:V",0,0, 0,0,0,0,0, "Key:Insert","Horn","Key:Q+E",0,0, 0,0,0,0,0, 0,0,
                                    /* PovUp Right Down Left */ "Key:NumPad8","Key:NumPad6","Key:NumPad2","Key:NumPad4" };
static const char *const ANY[36]={ 0 };
const wm_game_info WM_GAME={ "WheelModSA", "GTA San Andreas (1.0)", ACTIONS, T248, ANY,
"; Paddles shift gears in the car (Sequential=1). Sequential=0: the game shifts and the paddles look left/right (Q/E).\r\n"
"; T248 defaults: paddles = shift (or look left/right with Sequential=0), Cross = Handbrake, L3 = Horn, Options = get in/out (F),\r\n"
";                L2 = fire / nitro (Left Alt), Share = sub-mission (2), E+ = next radio station (Insert),\r\n"
";                Square / Circle = look left / right (for drive-bys), R2 / R3 = look behind (Q+E together),\r\n"
";                PS = camera (V), D-pad = hydraulics (NumPad 8/6/2/4; L3 locks them in a lowrider).\r\n"
"; Check these keys against the game's own controls menu if something does nothing.\r\n", 1, "H" };
