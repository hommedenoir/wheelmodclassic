/* WheelModVC: names, button actions and default layouts. The hooks go in game.c (needs gta-vc.exe 1.0). */
#include "../../core/game.h"
static const char *const ACTIONS[]={ "Siren", 0 };
static const char *const T248[36]={ 0,0,0,0,0, "Siren",0,"Key:F",0,0, 0,0,"Key:V",0,0, 0,0,0,0,0, 0,"Horn",0,0,0, 0,0,0,0,0, 0,0,
                                    0,"Key:E",0,"Key:Q" };
static const char *const ANY[36]={ 0 };
const wm_game_info WM_GAME={ "WheelModVC", "GTA Vice City (1.0)", ACTIONS, T248, ANY,
"; Game actions: Siren (on/off in emergency vehicles)\r\n"
"; T248 defaults: Cross = Siren, L3 = Horn, Options = get out (F), PS = camera (V), D-pad left/right = look (Q/E)\r\n", 0, "CapsLock" };
