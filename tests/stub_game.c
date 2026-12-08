/* Link test only: a game layer that installs no hooks. Proves the core builds into a working DLL. */
#include "../core/game.h"
int game_install(void){ wm_log("stub game layer: no hooks",0); return 0; }
void game_action(void *car, int id, int pressed, int held){ (void)car; (void)id; (void)pressed; (void)held; }
void game_release_actions(void *car){ (void)car; }
