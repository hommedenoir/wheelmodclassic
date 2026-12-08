/* WheelModSA: names, button actions and default layouts. The hooks go in game.c (needs gta_sa.exe 1.0 US). */
#include "../../core/game.h"
static const char *const ACTIONS[]={ "Nitro", "Hydraulics", "Siren", 0 };
/* T248 (PC mode): 1 L1 paddle, 2 R1 paddle, 6 Cross, 7 Share, 8 Options, 10 L2, 13 PS, 21 E+, 22 L3 */
static const char *const T248[36]={ 0,0,0,0,0, "Nitro",0,"Key:F",0,"Hydraulics", 0,0,"Key:V",0,0, 0,0,0,0,0, 0,"Horn",0,0,0, 0,0,0,0,0, 0,0,
                                    /* PovUp Right Down Left */ "Siren","Key:E",0,"Key:Q" };
static const char *const ANY[36]={ 0 };
const wm_game_info WM_GAME={ "WheelModSA", "GTA San Andreas (1.0 US)", ACTIONS, T248, ANY,
"; Game actions: Nitro (fires the nitrous, cars with nitro), Hydraulics (hold: car goes up/down, cars with hydraulics),\r\n"
";               Siren (on/off in emergency vehicles)\r\n"
"; T248 defaults: Cross = Nitro, L2 = Hydraulics, L3 = Horn, Options = get out (F), PS = camera (V),\r\n"
";                D-pad up = Siren, left/right = look left/right (Q/E)\r\n", 1, "H" };
