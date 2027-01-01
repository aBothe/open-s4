/* game/simulation/CLogic.hpp - part of the rebuilt S4_Main.exe */
#pragma once

#include "msvc6.h"
#include "config/CConfigManager.hpp"
#include "util/ProfileTimer.hpp"
#include "util/CBBObject.hpp"

/* CLogic.cpp: CLogic, the object at *0xA32A28 (its other members are original) */
class CFutureEvents;
namespace game {
class CEffects;
}

namespace game::simulation {
/* RTTI CLogic, vtable 0x5D77C8 (one slot, the destructor); derives from CBBObject. */
class CLogic final : public util::CBBObject {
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

    const void *panelRefreshFn;         /* +0x04 */
    const void *panelRefreshRecord;     /* +0x08 */
    uint8_t     panelRefreshFlag;       /* +0x0C */
    uint8_t     pad0D[3];
    const void *selectionRefreshFn;     /* +0x10 */
    const void *selectionRefreshRecord; /* +0x14 */
    uint32_t    selectionRefreshId;     /* +0x18 */
    uint8_t     recordStatistics;       /* +0x1C: when 1, Update runs the statistic step 0x4BA360 (guess from that use) */
    uint8_t     pad1D[3];
    CFutureEvents    *futureEvents;     /* +0x20: released by the destructor through its slot 2 (DeleteSubobjectAt4) */
    game::CEffects *effects;            /* +0x24: the effects (released by the destructor through its slot 3 (ReleaseMember)) */
    /* +0x28 .. +0x38: zeroed by the constructor (0x4B2680); SpreadLevels uses +0x28/+0x2C as a cell walk, UpdateAmbientSound +0x34/+0x38 */
    int32_t     unknown28;
    int32_t     unknown2C;
    int32_t     unknown30;
    int32_t     unknown34;
    int32_t     unknown38;

    static CLogic * &Current() { static CLogic *value{}; return value; } /* 0xA32A28: the pointer at 0xA32A28 */
    /* the static timer the constructor starts (0x794F38; no other reader was found) */
    static util::ProfileTimer &StartupTimer() { static util::ProfileTimer value{}; return value; } /* 0x794F38 */
    /* two words the constructor zeroes (0x794F58, 0x794F5C); their meaning is not known, no other reader was found */
    static uint32_t &StaticUnknownWord0() { static uint32_t value{}; return value; } /* 0x794F58 */
    static uint32_t &StaticUnknownWord1() { static uint32_t value{}; return value; } /* 0x794F5C */
    /* not zero: the ambient sounds are not updated (0x7B8BA0) */
    void Update();             /* 0x4b2860: the logic step of a tick */
    void SpreadLevels();       /* 0x4b2de0 */
    void UpdateCursor();       /* 0x4b2a20 */
    void UpdateAmbientSound(); /* 0x4b2d00 */
    /* 0x4B2680 (thiscall, no argument; ret 0; eax result: this): zeroes the refresh fields and the unknown words, takes the
     * future events object (0x4A47F0) into futureEvents and the effects (0x4A2E80) into effects, and starts the static timer
     * 0x794F38. */
    CLogic();
    /* 0x4B2730 (thiscall, no argument; ret 0) is the body; 0x4B2710 (thiscall, the flags; ret 4; returns this) is slot 0, the
     * deleting form. It runs the destructors of nine static objects and releases the objects at +0x20 (slot 2) and +0x24
     * (slot 3). */
    ~CLogic() override;
    /* 0x4C73F0 (cdecl in effect, no argument; plain ret; ecx is not read): the modifier keys (0x10 alt, 4 shift, 8 ctrl; the
     * alt and ctrl pair alone gives 0x10). Static: it reads no object. Called by UpdateCursor. */
    static uint32_t ModifierKeys();
};
static_assert(offsetof(CLogic, panelRefreshFlag) == 0x0C, "panelRefreshFlag");
static_assert(offsetof(CLogic, selectionRefreshId) == 0x18, "selectionRefreshId");
static_assert(offsetof(CLogic, recordStatistics) == 0x1C, "recordStatistics");
static_assert(offsetof(CLogic, futureEvents) == 0x20, "futureEvents");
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

int CC_CDECL     S4R_NeighbourX(int x, int dir); /* 0x4b2980 */
int CC_CDECL     S4R_NeighbourY(int y, int dir); /* 0x4b29b0 */
int CC_CDECL     S4R_RandomDirection();          /* 0x4b29e0 */
