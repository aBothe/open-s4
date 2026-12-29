/* game/roles/buildings/CTradingBuildingRole_SendSideBarInfo.cpp - CTradingBuildingRole::SendSideBarInfo, the original 0x43D720.
   (thiscall, two stack arguments: the info record and the flag; ret 8; void.) The record gets 0x0E as its kind dword (+4); the 43 bytes
   from +8 are zeroed, then byte i gets table1AB[i] when TestTable1D6(i, 2) holds. The event is 0x25E (kInfoSubPanelRefresh) when the flag
   is nonzero, else 0x25F (kInfoSubPanelOpen), with the record as its lParam (wParam 0), sent when the event engine exists. Same shape as
   CStorageBuildingRole::SendSideBarInfo (0x43A630). The original's EH frame is not reproduced (no catch; no destructor): the record and the
   event are plain objects here, as in the sibling. The record's class is not known (a guess: a side bar record of kind 0x0E). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "game/roles/buildings/CTradingBuildingRole_SendSideBarInfo.hpp"
#include "game/info/CInfoExchange.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/EvnEventType.hpp"

namespace game::roles::buildings {

namespace {

/* the layout the original writes (a guess: the record's class is not known) */
struct TradeSideBarRecord {
    uint32_t head;           /* +0x00: not written by the original */
    uint32_t kind;           /* +0x04: 0x0E */
    uint8_t  amounts[0x2B];  /* +0x08: one byte per index 0..42 */
};

static_assert(offsetof(TradeSideBarRecord, kind) == 0x04, "kind");
static_assert(offsetof(TradeSideBarRecord, amounts) == 0x08, "amounts");

}

/* 0x43D720 (thiscall, two stack arguments: the info record and the flag; ret 8; void) */
void CTradingBuildingRole::SendSideBarInfo(game::info::CInfoExchange *info, uint8_t flag)
{
    TradeSideBarRecord *const record = reinterpret_cast<TradeSideBarRecord *>(info);
    record->kind = 0x0E;
    for (int32_t i = 0; i < 0x2B; ++i)
        record->amounts[i] = 0;
    for (int32_t i = 0; i < 0x2B; ++i) {
        if (TestTable1D6(i, 2) != 0)
            record->amounts[i] = static_cast<uint8_t>(table1AB[i]);
    }

    const unsigned eventType = (flag != 0) ? engine::EvnEventType::kInfoSubPanelRefresh : engine::EvnEventType::kInfoSubPanelOpen;
    engine::CEvn_Event event(eventType, 0, static_cast<unsigned>(reinterpret_cast<uintptr_t>(info)));
    if (engine::IEventEngine::Current() != nullptr)
        engine::IEventEngine::Current()->SendAMessage(event);
}

/* 0x43D720 (thiscall, two stack arguments; ret 8): the hook thunk */
void CC_THISCALL S4R_CTradingBuildingRole_SendSideBarInfo(CTradingBuildingRole *self, game::info::CInfoExchange *info, uint8_t flag)
{
    self->SendSideBarInfo(info, flag);
    S4R_NO_TAIL_JUMP();
}

}
