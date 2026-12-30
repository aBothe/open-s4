/* game/roles/buildings/CTradingBuildingRole_FillSideBarRecord0D.cpp - CTradingBuildingRole::FillSideBarRecord0D, the original 0x43D5E0
   (thiscall, two stack arguments: the info record and the flag; ret 8; void). The sibling of SendSideBarInfo (0x43D720, kind 0x0E).
   Nothing happens when list2AC is null, or when the owner (the object of ownerId) is null or not a building (the event is then skipped
   too). Otherwise the record gets 0x0D as its kind (+4); the dword at +8 and the dword at +0xC and the byte at +0x10 are cleared; the bytes
   +8+i for i = 1 .. the player count (the dword at 0x7D207C) get CInternationalTrader::GetFlag(the owner's player, i); the bytes +0x11+i for
   i = 0 .. 42 get S4R_ForwardSlotWord4B17C0(the owner's player, the owner, i), as bytes. The event is 0x25E (kInfoSubPanelRefresh) when the flag
   is nonzero, else 0x25F (kInfoSubPanelOpen), with the record as its lParam (wParam 0), sent when the event engine exists. */
#include "s4.h"
#include "msvc6.h"
#include "CInputProcessor.hpp"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "game/roles/buildings/CTradingBuildingRole_FillSideBarRecord0D.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/trade/CInternationalTrader.hpp"
#include "game/info/CInfoExchange.hpp"
#include "game/CPlayerManager.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/EvnEventType.hpp"

namespace game::roles::buildings {

namespace {

/* the player count of the trade (the dword at 0x7D207C) */
int32_t PlayerCount()
{
    return game::CPlayerManager::NumPlayers();
}

/* the layout the original writes (the record's class is not known: a side bar record of kind 0x0D) */
#pragma pack(push, 1)
struct SideBarRecord0D {
    uint32_t head;      /* +0x00: not written by the original */
    uint32_t kind;      /* +0x04: 0x0D */
    union {
        struct {
            uint32_t word08;    /* +0x08: cleared */
            uint32_t word0C;    /* +0x0C: cleared */
            uint8_t  byte10;    /* +0x10: cleared */
        };
        uint8_t  fromPlayer[9]; /* +0x08: the same bytes: the flag of player i at index i */
    };
    uint8_t  bytes11[0x2B];  /* +0x11 .. +0x3B: the owner's flags by index 0..42 */
};
#pragma pack(pop)

static_assert(offsetof(SideBarRecord0D, kind) == 0x04, "kind");
static_assert(offsetof(SideBarRecord0D, word08) == 0x08, "word08");
static_assert(offsetof(SideBarRecord0D, byte10) == 0x10, "byte10");
static_assert(offsetof(SideBarRecord0D, bytes11) == 0x11, "bytes11");

} /* namespace */

/* 0x43D5E0 (thiscall, two stack arguments: the info record and the flag; ret 8; void): see the file header */
void CTradingBuildingRole::FillSideBarRecord0D(game::info::CInfoExchange *info, uint8_t flag)
{
    if (list2AC == nullptr)
        return;

    SideBarRecord0D *const record = reinterpret_cast<SideBarRecord0D *>(info);
    record->kind = 0x0D;

    game::simulation::ObjectBase *const owner = game::simulation::CObjectList::Instance()[ownerId];
    if (owner == nullptr || owner->kind != game::simulation::ObjectKind::Building)
        return;

    record->word08 = 0;
    record->word0C = 0;
    record->byte10 = 0;

    const uint32_t player = owner->Player();
    for (int32_t i = 1; i <= PlayerCount(); ++i)
        record->fromPlayer[i] = static_cast<uint8_t>(game::trade::CInternationalTrader::GetFlag(player, static_cast<uint32_t>(i)));

    for (uint32_t i = 0; i < 0x2B; ++i)
        record->bytes11[i] = static_cast<uint8_t>(S4R_ForwardSlotWord4B17C0(player, reinterpret_cast<uint8_t *>(owner), i));

    const unsigned eventType = (flag != 0) ? engine::EvnEventType::kInfoSubPanelRefresh : engine::EvnEventType::kInfoSubPanelOpen;
    engine::CEvn_Event event(eventType, 0, static_cast<unsigned>(reinterpret_cast<uintptr_t>(info)));
    if (engine::IEventEngine::Current() != nullptr)
        engine::IEventEngine::Current()->SendAMessage(event);
}

} /* namespace game::roles::buildings */

/* 0x43D5E0 (thiscall, two stack arguments; ret 8): the hook thunk */
void CC_THISCALL S4R_CTradingBuildingRole_FillSideBarRecord0D(game::roles::buildings::CTradingBuildingRole *self, game::info::CInfoExchange *info, uint8_t flag)
{
    self->FillSideBarRecord0D(info, flag);
    S4R_NO_TAIL_JUMP();
}
