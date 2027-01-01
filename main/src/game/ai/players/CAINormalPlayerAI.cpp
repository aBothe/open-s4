/**
 * @file CAINormalPlayerAI.cpp
 * @brief CAINormalPlayerAI (namespace game::ai::players): the constructor (0x50DB70), Load (0x50DBA0), Save (0x50DC40),
 *        Initialize (0x50DCB0) and AddChainSectors (0x50CCE0).
 * @details
 *   Load and Save are the slots of the secondary vtable (stdcall, the stream; ret 8). The sector factory 0x510330 takes the
 *   player object and a cell.
 */
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/SAIBuildingChainCursor.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/map/CellIndex.hpp"
#include "msvc6.h"
#include "game/ai/players/CAINormalPlayerAI.hpp"
#include "game/ai/players/CAIPlayerAI.hpp"
#include "io/stream/CMemStream.hpp"

using game::ai::players::CAINormalPlayerAI;

namespace {

const uint32_t kTagLoadBegin = 0xA5912000;
const uint32_t kTagListBegin = 0xA5912002;
const uint32_t kTagEnd = 0xA5912001;

} /* namespace */

namespace game::ai::players {

/* 0x50DB70 (thiscall, ecx = the object, one stack argument: the player; ret 4): the constructor. */
CAINormalPlayerAI::CAINormalPlayerAI(int32_t player) : CAIPlayerAI(player, 0u)
{
}

/* 0x50DBA0 (ret 8): secondary slot 0, Load. The tag, then a check (0, 1): when it is above zero the base is loaded, a tag, a
   dword n, and n sectors (each made by the factory and loaded); then the end tag. When the check is zero, Initialize (primary
   slot 2) runs and only the end tag follows. */
void CC_STDCALL CAINormalPlayerAI::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(kTagLoadBegin);
    const uint32_t present = stream.ReadIndex(0, 1);

    if (present > 0) {
        CAIPlayerAI::Load(stream);
        stream.ReadDwordExpect(kTagListBegin);

        const uint32_t count = stream.ReadDword();
        for (uint32_t i = 0; i < count; ++i) {
            /* the player is the factory's argument; the new sector is loaded and listed */
            game::ai::sectors::CAISectorAI *sector = static_cast<game::ai::sectors::CAINormalSectorAI *>(
                game::ai::sectors::CAINormalSectorAI::Create(this, 0));
            sector->Load(stream);
            sectorList[listCount] = sector;
            listCount += 1;
        }
        stream.ReadDwordExpect(kTagEnd);
    } else {
        Initialize();
        stream.ReadDwordExpect(kTagEnd);
    }
}

/* 0x50DC40 (ret 8): secondary slot 1, Save. The dword 1, the base's Save, a tag, the count, each sector's Save, then the end
   tag. */
void CC_STDCALL CAINormalPlayerAI::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagLoadBegin);
    stream << 1;
    CAIPlayerAI::Save(stream);
    stream.WriteTag(kTagListBegin);

    stream << static_cast<uint32_t>(listCount);
    for (int32_t i = 0; i < listCount; ++i)
        sectorList[i]->Save(stream);

    stream.WriteTag(kTagEnd);
}

} /* namespace game::ai::players */

/* 0x50DBA0: thunk to CAINormalPlayerAI::Load */
/* 0x50CCE0 (thiscall, no arguments; ret 0): see the header. The list (listCount at +0x48, the items from +0x4C) is the base's; the
   keys of the listed sectors are their sectorNumber (+0x104). Each new sector gets 0x510330 (the packed cell (y << 16) + x) and
   is appended; the list is full at eight. Local keys mirror the list: the original keeps the same count in its frame. */
void game::ai::players::CAINormalPlayerAI::AddChainSectors()
{
    const uint32_t player = playerIndex;
    const uint32_t width = game::map::CellStride(); /* the map stride, the same word as the cell formula of AIMapCells */
    constexpr uint32_t kChainKinds[3] = {0x30u, 0x2Fu, 0x2Eu};

    if (listCount >= kMaxSectors) {
        return;
    }
    uint32_t keys[kMaxSectors] = {};
    int32_t keyCount = 0;
    for (int32_t index = 0; index < listCount; ++index) {
        keys[keyCount++] = sectorList[index]->sectorNumber;
    }

    for (const uint32_t kind : kChainKinds) {
        game::ai::SAIBuildingChainCursor cursor;
        cursor.Begin(player, kind);
        uint32_t x = 0;
        int32_t y = 0;
        while (cursor.Next(&x, &y)) {
            const uint32_t cell = static_cast<uint32_t>(static_cast<int32_t>(width) * y) + x;
            const uint32_t key = S4R_AIMapCell_RecordLow(cell);
            bool listed = false;
            for (int32_t index = keyCount - 1; index >= 0; --index) {
                if (keys[index] == key) {
                    listed = true;
                    break;
                }
            }
            if (listed) {
                continue;
            }
            keys[keyCount++] = key;
            sectorList[listCount] = static_cast<game::ai::sectors::CAINormalSectorAI *>(
                S4R_CAINormalSectorAI_Create(this, (static_cast<uint32_t>(y) << 16) + x));
            listCount += 1;
            if (listCount >= kMaxSectors) {
                return;
            }
        }
    }
}

/* 0x50DCB0 (slot 2): the base's Initialize (0x50D510), then AddFreeObjectsToSlotList (0x50D380) and AddChainSectors
   (0x50CCE0). */
void game::ai::players::CAINormalPlayerAI::Initialize()
{
    CAIPlayerAI::Initialize();
    AddFreeObjectsToSlotList();
    AddChainSectors();
}

/* 0x50CCE0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CAINormalPlayerAI_AddChainSectors(game::ai::players::CAINormalPlayerAI *self)
{
    self->AddChainSectors();
    S4R_NO_TAIL_JUMP();
}

/* 0x50DBA0: thunk to CAINormalPlayerAI::Load (the vtable passes the secondary base) */
void CC_STDCALL S4R_CAINormalPlayerAI_Load(io::ISaveChunkObject *self, io::stream::CMemStream *stream)
{
    static_cast<CAINormalPlayerAI *>(self)->CAINormalPlayerAI::Load(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x50DC40: thunk to CAINormalPlayerAI::Save */
void CC_STDCALL S4R_CAINormalPlayerAI_Save(io::ISaveChunkObject *self, io::stream::CMemStream *stream)
{
    static_cast<CAINormalPlayerAI *>(self)->CAINormalPlayerAI::Save(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x50DB70 (thiscall, one stack argument, ret 4; eax = the object): thunk to the constructor */
void *CC_THISCALL S4R_CAINormalPlayerAI_Construct(void *object, int32_t player)
{
    void *result = ::new (object) game::ai::players::CAINormalPlayerAI(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50DCB0 (slot 2): thunk to CAINormalPlayerAI::Initialize (thiscall, ret 0) */
void CC_THISCALL S4R_CAINormalPlayerAI_Slot5(CAINormalPlayerAI *self)
{
    self->CAINormalPlayerAI::Initialize();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
