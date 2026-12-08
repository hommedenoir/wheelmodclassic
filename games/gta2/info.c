/* WheelMod2: names and default layouts. GTA 2 is top-down: wheel steering, pedals, handbrake and force feedback.
   The hooks go in game.c (needs gta2.exe). */
#include "../../core/game.h"
static const char *const ACTIONS[]={ 0 };
static const char *const T248[36]={ 0,0,0,0,0, "Handbrake",0,"Key:Return",0,0, 0,0,0,0,0, 0,0,0,0,0, 0,"Horn",0,0,0, 0,0,0,0,0, 0,0, 0,0,0,0 };
static const char *const ANY[36]={ 0 };
const wm_game_info WM_GAME={ "WheelMod2", "GTA 2", ACTIONS, T248, ANY,
"; T248 defaults: Cross = Handbrake, L3 = Horn, Options = get out (Return)\r\n", 0, "H" };
