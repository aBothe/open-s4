/* game/ai/CAIMain.hpp - CAIMain (RTTI name, vtable 0x5F6628, interface IAIMain at 0x5F6668): the AI manager of the game.
   The object is the static one at 0x7D8FE0 (the .data initializer of g_pAI, 0x65F01C, holds its address, and the
   static constructor 0x50AE30 sets its vtable). It keeps one AI player object per player (players 1..8, a pointer
   each; the object's class is CAIPlayerAI or a subclass, not rebuilt yet), a bit per player in `flags`, the
   scheduler sub-object at +0x30 (CAIScheduler, vtable 0x5F59A8, not rebuilt yet) and the active flag at +4.
   The same pointer is also used by the event code of the eco sector manager and the roles (vtable slot 11). */
#ifndef S4R_CAIMAIN_HPP
#define S4R_CAIMAIN_HPP

#include "msvc6.h"

namespace game::ai {
class CAIMain {
public:
    /* the object at 0x7D8FE0 */
    static CAIMain &Instance() { return GAME_VAR(CAIMain, 0x007D8FE0); }
    /* g_pAI at 0x65F01C: the pointer to the AI manager (equal to &Instance() at start-up) */
    static CAIMain *&Current() { return GAME_VAR(CAIMain *, 0x0065F01C); }

    /* the AI manager's own methods, rebuilt or original */
    void Update();                                   /* 0x50AFC0 (vtable slot 6): the tick of the AI. Calls the entry, so the hook applies */
    void PlayerAdded(int player);                    /* 0x50B020 (slot 7): an AI player takes over; creates its object if the player has none */
    void PlayerRemoved(int player);                  /* 0x50B050 (slot 8): a player leaves; deletes its object and clears its bit */
    bool IsActive();                                 /* 0x50AF30 (slot 4, original): the active flag at +4 */
    void Event(int code, int a, int b, int c);       /* slot 11 (0x50B0F0, original): the event call of the GUI and the eco sectors */

    const void *vtable;                              /* +0x00: 0x5F6628 (set by the original constructor 0x50AE30) */
    uint8_t     active;                              /* +0x04: the manager is running (read by IsActive and the player slots; who sets it is not traced yet) */
    uint8_t     pad[3];
    uint32_t    flags;                               /* +0x08: bit p set = player p has an AI object (cleared by PlayerRemoved) */
    void       *players[9];                          /* +0x0C: the AI object of player p at index p (index 0 unused, 1..8) */

    /* +0x30: the scheduler sub-object (CAIScheduler) */
    void *Scheduler() { return reinterpret_cast<char *>(this) + 0x30; }
};
}

static_assert(offsetof(game::ai::CAIMain, vtable) == 0x00, "CAIMain layout");
static_assert(offsetof(game::ai::CAIMain, active) == 0x04, "CAIMain layout");
static_assert(offsetof(game::ai::CAIMain, flags) == 0x08, "CAIMain layout");
static_assert(offsetof(game::ai::CAIMain, players) == 0x0C, "CAIMain layout");

void CC_THISCALL S4R_CAIMain_Update(game::ai::CAIMain *self);
void CC_THISCALL S4R_CAIMain_PlayerAdded(game::ai::CAIMain *self, int player);
void CC_THISCALL S4R_CAIMain_PlayerRemoved(game::ai::CAIMain *self, int player);

#endif
