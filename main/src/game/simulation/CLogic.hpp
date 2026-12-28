/* game/simulation/CLogic.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CLOGIC_HPP
#define S4R_CLOGIC_HPP

#include "msvc6.h"
#include "config/CConfigManager.hpp"
#include "util/ProfileTimer.hpp"

/* CLogic.cpp: CLogic, the object at *0xA32A28 (its other members are original) */
namespace game {
class CEffects;
}

namespace game::simulation {
class CLogic {
public:
    /* The two info panel refreshes that Update runs every 16 ticks, set and cleared by the input processor. The first one is
       called as fn(record, 1, flag), the second as fn(record, 1, id). */
    void SetPanelRefresh(const void *fn, const void *record, uint8_t flag)
    {
        panelRefreshFn = fn;
        panelRefreshRecord = record;
        panelRefreshFlag = flag;
    }
    void ClearPanelRefresh() { SetPanelRefresh(nullptr, nullptr, 0); }
    void SetSelectionRefresh(const void *fn, const void *record, uint32_t id)
    {
        selectionRefreshFn = fn;
        selectionRefreshRecord = record;
        selectionRefreshId = id;
    }
    void ClearSelectionRefresh() { SetSelectionRefresh(nullptr, nullptr, 0); }

    void       *vtable;                 /* +0x00 */
    const void *panelRefreshFn;         /* +0x04 */
    const void *panelRefreshRecord;     /* +0x08 */
    uint8_t     panelRefreshFlag;       /* +0x0C */
    uint8_t     pad0D[3];
    const void *selectionRefreshFn;     /* +0x10 */
    const void *selectionRefreshRecord; /* +0x14 */
    uint32_t    selectionRefreshId;     /* +0x18 */
    uint8_t     recordStatistics;       /* +0x1C: when 1, Update runs the statistic step 0x4BA360 (guess from that use) */
    uint8_t     pad1D[3];
    /* +0x20: an object released by DtorBody (vtable slot 2). Its slot 3 takes the quota messages (7, subtype, 0, packed, y) of
       CAnimalManager (0x416010 and 0x417860); the object's own type is not known. */
    void       *objectAt20;
    game::CEffects *effects;            /* +0x24: the effects (released by DtorBody through its slot 3) */
    /* +0x28 .. +0x38: zeroed by Construct (0x4B2680); no reader found yet, so only the offset is named */
    uint32_t    unknown28;
    uint32_t    unknown2C;
    uint32_t    unknown30;
    uint32_t    unknown34;
    uint32_t    unknown38;

    static CLogic *&Current() { return GAME_VAR(CLogic *, 0x00A32A28); } /* the pointer at 0xA32A28 */
    /* the static timer the constructor starts (0x794F38; no other reader was found) */
    static util::ProfileTimer &StartupTimer() { return GAME_VAR(util::ProfileTimer, 0x00794F38); }
    /* two words the constructor zeroes (0x794F58, 0x794F5C); their meaning is not known, no other reader was found */
    static uint32_t &StaticUnknownWord0() { return GAME_VAR(uint32_t, 0x00794F58); }
    static uint32_t &StaticUnknownWord1() { return GAME_VAR(uint32_t, 0x00794F5C); }
    /* not zero: the ambient sounds are not updated (0x7B8BA0) */
    void Update();             /* 0x4b2860: the logic step of a tick */
    void SpreadLevels();       /* 0x4b2de0 */
    void UpdateCursor();       /* 0x4b2a20 */
    void UpdateAmbientSound(); /* 0x4b2d00 */
    /* 0x4B2730 (thiscall, no argument; ret 0): the destructor body. It sets the vtable 0x5D77C8, runs the destructors of nine
     * static objects, releases the objects at +0x20 (vtable slot 2) and +0x24 (slot 3), and sets the base vtable 0x5D6FE0.
     * The original's exception frame (fs:[0] and the state word) is not reproduced. */
    void DtorBody();
    /* 0x4B2680 (thiscall, no argument; ret 0; eax result: this): the constructor. It stores the vtable 0x5D77C8, makes the unwind
     * guard (its action stores the base vtable 0x5D6FE0), takes the future events object (0x4A47F0) into objectAt20 and the
     * effects (0x4A2E80) into effects, zeroes the refresh fields and the unknown words, and starts the static timer 0x794F38. */
    CLogic *Construct();
    /* 0x4B2710 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor, virtual slot 0 of the
     * vtable 0x5D77C8: DtorBody (0x4B2730), then game_delete when bit 0 of the flags is set */
    CLogic *ScalarDtor(uint8_t flags);
    /* 0x4C73F0 (cdecl in effect, no argument; plain ret; ecx is not read): the modifier keys (0x10 alt, 4 shift, 8 ctrl; the
     * alt and ctrl pair alone gives 0x10). Static: it reads no object. Called by UpdateCursor. */
    static uint32_t ModifierKeys();
};
static_assert(offsetof(CLogic, panelRefreshFlag) == 0x0C, "panelRefreshFlag");
static_assert(offsetof(CLogic, selectionRefreshId) == 0x18, "selectionRefreshId");
static_assert(offsetof(CLogic, recordStatistics) == 0x1C, "recordStatistics");
static_assert(offsetof(CLogic, objectAt20) == 0x20, "objectAt20");
static_assert(offsetof(CLogic, effects) == 0x24, "effects");
static_assert(offsetof(CLogic, unknown28) == 0x28, "unknown28");
static_assert(offsetof(CLogic, unknown38) == 0x38, "unknown38");
static_assert(sizeof(CLogic) == 0x3C, "the logic object is 0x3C bytes");
}
void CC_THISCALL S4R_CLogic_Update(game::simulation::CLogic *self);
void CC_THISCALL S4R_CLogic_SpreadLevels(game::simulation::CLogic *self);
void CC_THISCALL S4R_CLogic_UpdateCursor(game::simulation::CLogic *self);
void CC_THISCALL S4R_CLogic_UpdateAmbientSound(game::simulation::CLogic *self);
void CC_THISCALL S4R_CLogic_DtorBody(game::simulation::CLogic *self); /* 0x4B2730 */
game::simulation::CLogic *CC_THISCALL S4R_CLogic_Construct(game::simulation::CLogic *self); /* 0x4B2680 (ret 0; returns this) */
game::simulation::CLogic *CC_THISCALL S4R_CLogic_ScalarDtor(game::simulation::CLogic *self, uint8_t flags); /* 0x4B2710 (ret 4) */
uint32_t CC_CDECL S4R_CLogic_ModifierKeys(void); /* 0x4C73F0 (cdecl, no argument, ret 0) */

#endif
