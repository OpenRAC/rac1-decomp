/* Veldin (return), level 18: one function of the menu that only this level has. The update of moby 1750
   calls it in each frame. */
#include "common.h"
#include "structs/menu.h"
#include "game/system/memcard.h"

extern MenuSystem l18_menu_system; /* this level's menu_system */

/* Keeps the game as it is now in `buffer`, the first time only: MenuSystem.kept_save is what the menu goes back to with
   memcard_RestoreGame. */
void keep_game_in_buffer_once(char *buffer) {
    if (l18_menu_system.kept_save == 0) {
        l18_menu_system.kept_save = (s32)buffer;
        memcard_MakeWholeSave(buffer);
    }
}
