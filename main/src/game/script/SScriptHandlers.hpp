/* game/script/SScriptHandlers.hpp - SScriptHandlers */
#ifndef S4R_GAME_SCRIPT_SSCRIPTHANDLERS_HPP
#define S4R_GAME_SCRIPT_SSCRIPTHANDLERS_HPP

#include "msvc6.h"

namespace game::script {

/* the functions of the script that handle one game event: up to 0x40 function ids (0xFF: unused) */
struct SScriptHandlers {
    int     count;
    uint8_t ids[0x40];
    int  Find(int fn);     /* 0x47d5e0 (ret 4): the index of fn in ids, -1 */
    void Add(int fn);      /* 0x47d620 (ret 4): fn goes into the first free slot, or to the end; a present fn is not added twice */
    void Remove(int fn);   /* 0x47d690 (ret 4): fn's slot is freed, the count is trimmed past the free slots at its end */
    void Load(void *s);    /* 0x47d6c0 (ret 4): the list from the save stream */
    void Save(void *s);    /* 0x47d700 (ret 4): the list to the save stream */
};

} /* namespace game::script */

int  CC_THISCALL S4R_SScriptHandlers_Find(game::script::SScriptHandlers *self, int fn);
void CC_THISCALL S4R_SScriptHandlers_Add(game::script::SScriptHandlers *self, int fn);
void CC_THISCALL S4R_SScriptHandlers_Remove(game::script::SScriptHandlers *self, int fn);
void CC_THISCALL S4R_SScriptHandlers_Load(game::script::SScriptHandlers *self, void *s);   /* 0x47d6c0 */
void CC_THISCALL S4R_SScriptHandlers_Save(game::script::SScriptHandlers *self, void *s);   /* 0x47d700 */

#endif
