/* game/savegame/GeneralEntry.hpp - GeneralEntry */
#ifndef S4R_GAME_SAVEGAME_GENERALENTRY_HPP
#define S4R_GAME_SAVEGAME_GENERALENTRY_HPP

#include "msvc6.h"

namespace game::savegame {

/* one of the eight entries at +0x188 (0x54 bytes each; 3 bytes of padding at the end) */
struct GeneralEntry {
    uint32_t tag;        /* +0x00 */
    wchar_t  text[32];   /* +0x04: 0x40 bytes */
    uint32_t d44;        /* +0x44 */
    uint32_t d48;        /* +0x48 */
    uint32_t d4c;        /* +0x4C */
    uint8_t  b50;        /* +0x50 */
    uint8_t  pad[3];

    void Load(void *stream);                 /* 0x407750 (thiscall, one stack argument: the stream; ret 4) */
    void Save(void *stream);                 /* 0x4076E0 (thiscall, one stack argument: the stream; ret 4) */
};
static_assert(sizeof(GeneralEntry) == 0x54, "GeneralEntry");

} /* namespace game::savegame */
void CC_THISCALL S4R_GeneralEntry_Load(game::savegame::GeneralEntry *self, void *stream); /* 0x407750 */
void CC_THISCALL S4R_GeneralEntry_Save(game::savegame::GeneralEntry *self, void *stream); /* 0x4076E0 */

#endif
