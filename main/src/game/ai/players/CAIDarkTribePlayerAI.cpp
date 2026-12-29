/**
 * @file CAIDarkTribePlayerAI.cpp
 * @brief CAIDarkTribePlayerAI (namespace game::ai::players): the constructor (0x50D760), Update (0x50D8E0), Initialize (0x50DA20),
 *        Load (0x50D790), Save (0x50D840) and the list object factory (0x5103A0); also the base members ProcessEvents (0x50D0D0),
 *        NotifyCellItems (0x50CFB0) and DispatchListNodes (0x50D050).
 * @details
 *   Load: tag 0xA5911000, version (check 0..2); for a version other than 0 the base, tag 0xA5911002, firstBuildingId and
 *   firstBuildingKind; for version 2 with a check of 1, one sector from the factory 0x5103A0 (loaded); tag 0xA5911001;
 *   Initialize (primary slot 2) when no sector was loaded.
 *   Save writes the same, with the first sector only when firstBuildingId and the count are above zero.
 */
#include "game/ai/sectors/CAISectorAI.hpp"
#include "game/ai/sectors/CAIDarkTribeSectorAI.hpp"
#include "s4.h"
#include "game/buildings/CBuildingLists.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/ai/players/CAIDarkTribePlayerAI.hpp"
#include "game/ai/players/CAIPlayerAI.hpp"
#include "io/stream/CMemStream.hpp"

#include "game/ai/AIConstants.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/CAIEventQueue.hpp"
#include "game/ai/ObjectKindSectorKey.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIScheduler.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"

using game::ai::players::CAIDarkTribePlayerAI;
using game::ai::players::CAIPlayerAI;

namespace {

const uint32_t kTagBegin = 0xA5911000;
const uint32_t kTagVersion2 = 0xA5911002;
const uint32_t kTagEnd = 0xA5911001;

} /* namespace */

namespace game::ai::players {

/* 0x50D760 (thiscall, ecx = the object, one stack argument: the player; ret 4): the constructor. */
CAIDarkTribePlayerAI::CAIDarkTribePlayerAI(int32_t player) : CAIPlayerAI(player, 1u)
{
}

/* 0x5103A0 (cdecl, two stack arguments; returns eax): the list object factory (see the header). The block of 0x418 bytes is
   allocated by operator new (0x5B0242); the constructor 0x511040 runs on it and its eax is the result. */
void *CAIDarkTribePlayerAI::CreateListObject(CAIPlayerAI *player, uint32_t value)
{
    void *block = msvc6::OperatorNew(0x418u);
    if (block == nullptr)
        return nullptr;
    return ::new (block) game::ai::sectors::CAIDarkTribeSectorAI(player, static_cast<int32_t>(value));
}

/* 0x50D790 (ret 8): secondary slot 0, Load. The tag, a version (check 0..2). For a version other than 0 the base is loaded, a
   tag, two dwords (firstBuildingId, firstBuildingKind). For version 2 or more a check (0..1) decides whether one sector is made
   by the factory and loaded. Then the end tag. Initialize runs unless a sector was loaded. */
void CC_STDCALL CAIDarkTribePlayerAI::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(kTagBegin);
    const uint32_t version = stream.ReadIndex(0, 2);
    bool initialize = true;

    if (version != 0) {
        CAIPlayerAI::Load(stream);
        stream.ReadDwordExpect(kTagVersion2);
        stream >> firstBuildingId;
        stream >> firstBuildingKind;

        if (version != 1 && stream.ReadIndex(0, 1) != 0) {
            game::ai::sectors::CAISectorAI *sector =
                static_cast<game::ai::sectors::CAIDarkTribeSectorAI *>(CreateListObject(this, firstBuildingId));
            sectorList[listCount] = sector;
            listCount += 1;
            sector->Load(stream);
            initialize = false;
        }
    }

    stream.ReadDwordExpect(kTagEnd);

    if (initialize)
        Initialize();
}

/* 0x50D840 (ret 8): secondary slot 1, Save. The tag, the dword 2, the base's Save, a tag, the two dwords. When firstBuildingId
   (signed) and the count are both above zero: the dword 1 and the first sector's Save; otherwise the dword 0. Then the end
   tag. */
void CC_STDCALL CAIDarkTribePlayerAI::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagBegin);
    stream << 2;
    CAIPlayerAI::Save(stream);
    stream.WriteTag(kTagVersion2);
    stream << firstBuildingId;
    stream << firstBuildingKind;

    if (static_cast<int32_t>(firstBuildingId) > 0 && listCount > 0) {
        stream << 1;
        sectorList[0]->Save(stream);
    } else {
        stream << 0;
    }

    stream.WriteTag(kTagEnd);
}

/* 0x50CFB0 (thiscall, three stack arguments: x, y, flag; ret 0xC). See the header. The flag is the low byte of the third argument. */
void CAIPlayerAI::NotifyCellItems(uint32_t x, uint32_t y, uint8_t flag)
{
    taskforce::CAITaskForceMember *node = taskForce124.childHead;
    while (node != nullptr) {
        taskforce::CAITaskForceMember *const next = node->next;
        const uint32_t id = node->id;
        S4R_AIObjectTable_PostPlaceEvent(id, x, y, 1u);
        if (flag != 0)
            game::ai::FlaggedObjectStep(id);
        taskForce124.RemoveChild(node);
        node = next;
    }
}

/* 0x50D050 (thiscall, no arguments; ret 0). See the header. The original's out-parameters are two dwords of its frame; here they
   are locals. */
void CAIPlayerAI::DispatchListNodes()
{
    taskforce::CAITaskForceMember *node = taskForce1C4.childHead;
    while (node != nullptr) {
        taskforce::CAITaskForceMember *const next = node->next;
        const uint32_t id = node->id;
        uint32_t kind = 0;
        uint32_t sector = 0;
        S4R_ObjectKindSectorKey_508520(id, &kind, &sector);
        if (ContainsSectorNumber(sector)) {
            NotifySector(id, kind, sector);
        } else {
            suicideSquad.AddChild(node, 0u);
        }
        node = next;
    }
}

/* 0x50D0D0 (thiscall, no arguments; ret 0). The event is four dwords: the type, then three arguments. 0x508250 is a helper that
   stays original; 0x50D010 is the rebuilt S4R_CAIPlayerAI_ContainsSectorNumber, and NotifyCellItems (0x50CFB0) and
   DispatchListNodes (0x50D050) are rebuilt members. The callers do not read eax. */
void CAIPlayerAI::ProcessEvents()
{
    const int32_t childCount = listCount;

    for (const uint32_t *ev = reinterpret_cast<const uint32_t *>(events.Pop(1)); ev != nullptr;
         ev = reinterpret_cast<const uint32_t *>(events.Pop(1))) {
        /* the sector the event is for; 0: every child */
        int32_t filter = 0;
        bool forward = true;

        switch (ev[0]) {
        case 0x12: {
            const uint32_t id = ev[2];
            if (game::ai::ObjectKindNibble(id) != 0)
                taskForce174.AddCandidate(id, 0);
            break;
        }
        case 0x13:
        case 0x15:
        case 0x16: {
            const uint32_t id = ev[2];
            if (ev[0] == 0x13 && ev[1] != playerIndex)
                break;
            if (game::ai::ObjectKindNibble(id) != 0)
                taskForce84.AddCandidate(id, 0);
            break;
        }
        case 0x14: {
            const uint32_t id = ev[2];
            const uint32_t mode = ev[3];
            filter = static_cast<int32_t>(S4R_AIObjectTable_CellRecordLow_508250(id));
            if (mode == 1) {
                if (filter <= 0) {
                    taskForce84.AddCandidate(id, 0);
                    forward = false;
                } else if (!ContainsSectorNumber(static_cast<uint32_t>(filter))) {
                    taskForce1C4.AddCandidate(id, 0);
                    forward = false;
                }
            } else if (mode == 2 || filter <= 0) {
                taskForce84.AddCandidate(id, 0);
                forward = false;
            }
            break;
        }
        case 0x19: {
            const uint32_t id = ev[2];
            const uint32_t flag = ev[3];
            uint32_t kind;
            uint32_t key;
            game::ai::ObjectKindAndSectorKey(id, &kind, &key);
            if (kind == 0xB || kind == 0xA)
                (flag == 1 ? taskForce124 : taskForceD4).AddCandidate(id, 0);
            else if (kind != 0 && static_cast<int32_t>(key) > 0)
                NotifySector(id, kind, key);
            break;
        }
        case 0x1D:
            if (darkTribeFlag == 0)
                forward = false;
            break;
        case 0x1C: {
            if (darkTribeFlag != 0) {
                forward = false;
                break;
            }
            const uint32_t x = ev[3] & 0xFFFFu;
            const int32_t y = static_cast<int32_t>(ev[3]) >> 16;
            const uint32_t what = ev[2];
            if (what == 8 || what == 0xD) {
                NotifyCellItems(x, static_cast<uint32_t>(y), static_cast<uint8_t>(what == 8 ? 1u : 0u));
                forward = false;
                break;
            }
            DispatchListNodes();
            uint32_t memberX;
            int32_t memberY;
            if (suicideSquad.FirstMemberPosition(&memberX, &memberY) != 0) {
                const uint32_t now = game::ai::CAIMain::GameTick();
                if (now < suicideAgent.key1 && suicideAgent.parent != nullptr)
                    suicideAgent.parent->SetKey(&suicideAgent, now);
            }
            break;
        }
        default:
            break;
        }

        if (!forward || childCount <= 0)
            continue;
        for (int32_t i = 0; i < childCount; ++i) {
            game::ai::sectors::CAISectorAI *const sector = sectorList[i];
            if (static_cast<int32_t>(sector->sectorNumber) == filter || filter == 0)
                sector->Slot7(ev[0], ev[1], ev[2], ev[3]);
        }
    }
}

} /* namespace game::ai::players */

namespace {
/* the integer square root that the original's fsqrt and _ftol give: the truncation of sqrt(n); a negative n gives the
 * x87 indefinite integer 0x80000000 (the NaN case of _ftol) */
int32_t TruncatedSqrt(int32_t n)
{
    if (n < 0) {
        return static_cast<int32_t>(0x80000000u);
    }
    uint32_t value = static_cast<uint32_t>(n);
    uint32_t root = 0;
    uint32_t bit = 1u << 30;
    while (bit > value) {
        bit >>= 2;
    }
    while (bit != 0) {
        if (value >= root + bit) {
            value -= root + bit;
            root = (root >> 1) + bit;
        } else {
            root >>= 1;
        }
        bit >>= 2;
    }
    return static_cast<int32_t>(root);
}

const uint32_t kRecordA = 0x38;
const uint32_t kRecordB = 0x3C;
const uint32_t kRecordC = 0x40;
const uint32_t kRecordD = 0x44;
}

/* 0x50DA20 (slot 2): see the header. */
void game::ai::players::CAIDarkTribePlayerAI::Initialize()
{
    CAIPlayerAI::Initialize();
    AddFreeObjectsToSlotList();

    const uint32_t arg = playerIndex;
    uint32_t result = game::buildings::CBuildingLists::FirstFor(arg, 0x32);
    firstBuildingId = result;
    if (result != 0) {
        firstBuildingKind = 0x32;
    } else {
        result = game::buildings::CBuildingLists::FirstFor(arg, 0x33);
        firstBuildingId = result;
        firstBuildingKind = (result != 0) ? 0x33 : 0;
    }

    if (firstBuildingId != 0) {
        game::ai::sectors::CAISectorAI *sector =
            static_cast<game::ai::sectors::CAIDarkTribeSectorAI *>(CreateListObject(this, firstBuildingId));
        sectorList[listCount] = sector;
        listCount += 1;
    }
}

/* 0x50D8E0 (slot 4): the tick gate of the cell record, the call to 0x5096A0, then the tail (see the header). The
 * original's EH frame is not reproduced. The float step is (int)sqrt((double)n), the truncation of the original's fsqrt
 * and _ftol (TruncatedSqrt). */
void CC_STDCALL game::ai::players::CAIDarkTribePlayerAI::Update()
{
    const uint32_t tick = game::ai::CAIMain::GameTick();

    const bool ready = S4R_AIObjectTable_Flag24Or25(firstBuildingId);
    if (!ready || S4R_AIObjectTable_ByteNibble20(firstBuildingId) != playerIndex) {
        events.items.EraseRange(events.items.first, events.items.last);
        events.head = 0;
        return;
    }

    const char *record = reinterpret_cast<const char *>(AIPlayerRecordSlot(playerIndex));
    const int32_t a = *reinterpret_cast<const int32_t *>(record + kRecordA);
    const int32_t b = *reinterpret_cast<const int32_t *>(record + kRecordB);
    const int32_t c = *reinterpret_cast<const int32_t *>(record + kRecordC);
    const int32_t d = *reinterpret_cast<const int32_t *>(record + kRecordD);

    /* the cadence: the tick is a multiple of 14 * c (unsigned div, the remainder must be zero) */
    const bool cadence = (a > 0 || b > 0) && c > 0
        && (tick % (static_cast<uint32_t>(c) * 14u)) == 0;
    if (cadence && game::ai::CAIMain::PlayerMana(static_cast<int32_t>(playerIndex)) < d) {
        const int32_t n = static_cast<int32_t>(S4R_CBuildingLists_CountFor(playerIndex, 0x31, 1));
        const int32_t f = TruncatedSqrt(n);
        const uint32_t amount = static_cast<uint32_t>(f) * static_cast<uint32_t>(b) + static_cast<uint32_t>(a);
        game::ai::CAIMain::AddToPlayerCounter(playerIndex, amount);
    }

    /* the tail, also after the cadence test failed */
    const int32_t count = listCount;
    if (count > 0)
        sectorList[0]->ResolvePosition();
    ProcessEvents();
    ApplyNodes();

    scheduler.CallTick(tick, 0x1FF);
    if (count > 0)
        sectorList[0]->Update();
}

/* 0x50D790: thunk to CAIDarkTribePlayerAI::Load (the vtable passes the secondary base) */
void CC_STDCALL S4R_CAIDarkTribePlayerAI_Load(io::ISaveChunkObject *self, io::stream::CMemStream *stream)
{
    static_cast<CAIDarkTribePlayerAI *>(self)->CAIDarkTribePlayerAI::Load(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x50DA20 (slot 2): thunk to CAIDarkTribePlayerAI::Initialize (thiscall, ret 0) */
void CC_THISCALL S4R_CAIDarkTribePlayerAI_Slot5(CAIDarkTribePlayerAI *self)
{
    self->CAIDarkTribePlayerAI::Initialize();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x50D840: thunk to CAIDarkTribePlayerAI::Save */
void CC_STDCALL S4R_CAIDarkTribePlayerAI_Save(io::ISaveChunkObject *self, io::stream::CMemStream *stream)
{
    static_cast<CAIDarkTribePlayerAI *>(self)->CAIDarkTribePlayerAI::Save(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x50D760 (thiscall, one stack argument, ret 4; eax = the object): thunk to the constructor */
void *CC_THISCALL S4R_CAIDarkTribePlayerAI_Construct(void *object, int32_t player)
{
    void *result = ::new (object) game::ai::players::CAIDarkTribePlayerAI(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5103A0: thunk to CAIDarkTribePlayerAI::CreateListObject (cdecl, two stack arguments; returns eax) */
void *CC_CDECL S4R_CAIDarkTribePlayerAI_CreateListObject(void *player, uint32_t value)
{
    void *created = CAIDarkTribePlayerAI::CreateListObject(static_cast<game::ai::players::CAIPlayerAI *>(player), value);
    S4R_NO_TAIL_JUMP();
    return created;
}

/* 0x50D0D0: thunk to CAIDarkTribePlayerAI::ProcessEvents (thiscall, ret 0) */
void CC_THISCALL S4R_CAIDarkTribePlayerAI_ProcessEvents(CAIDarkTribePlayerAI *self)
{
    self->ProcessEvents();
    S4R_NO_TAIL_JUMP();
}

/* 0x50CFB0: thunk to CAIDarkTribePlayerAI::NotifyCellItems (thiscall, three stack arguments, ret 0xC) */
void CC_THISCALL S4R_CAIDarkTribePlayerAI_NotifyCellItems(CAIDarkTribePlayerAI *self, uint32_t x, uint32_t y, uint8_t flag)
{
    self->NotifyCellItems(x, y, flag);
    S4R_NO_TAIL_JUMP();
}

/* 0x50D050: thunk to CAIDarkTribePlayerAI::DispatchListNodes (thiscall, no arguments, ret 0) */
void CC_THISCALL S4R_CAIDarkTribePlayerAI_DispatchListNodes(CAIDarkTribePlayerAI *self)
{
    self->DispatchListNodes();
    S4R_NO_TAIL_JUMP();
}

// Origin (inferred): compiler-generated from ordinary C++ (MSVC-style codegen: 1 _ftol calls for the float->int casts, x87 ops fild/fsqrt)
// Float->int: _ftol truncation (call 0x5B043E, 1x)
// Original 0x0050D8E0-0x0050DA14 (108 insns, too long to list; end from ret + padding)
/* 0x50D8E0 (slot 4): thunk to CAIDarkTribePlayerAI::Update (stdcall, the object first, ret 4) */
void CC_STDCALL S4R_CAIDarkTribePlayerAI_Slot4(CAIDarkTribePlayerAI *self)
{
    self->CAIDarkTribePlayerAI::Update();
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
