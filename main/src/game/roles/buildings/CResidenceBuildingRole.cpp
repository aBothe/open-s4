/* CResidenceBuildingRole.cpp - CResidenceBuildingRole (CResidenceBuildingRole.hpp): 0x425520 (ScalarDeleting), 0x425540 (Release),
   0x4254F0 (TypeId), 0x4254E0 (Kind), 0x425500 (ReturnTrue), 0x4254B0 (Zero13), 0x4254C0 (Zero14), 0x4254D0 (NoOp17),
   0x425510 (NoOp23), 0x4378F0 (StepAndDraw), 0x437630 (SetEntry).
   0x4374E0 (Dump, slot 1), 0x437930 (SubtractLimitFromStatistic, slot 11), 0x437540 (Start, slot 6), 0x437690 (RunState, slot 3),
   0x437670 (FreeCount).
   Not rebuilt yet (original code):
   the factory 0x424F76 (the object's allocation and the call of the constructor 0x428D10). Slot 22 (0x437970) is rebuilt below;
   its helper 0x437670 is not. */
#include "s4.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/buildings/CResidenceBuildingRole.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"
#include "engine/IEventEngine.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/info/CBuildingInfoEx.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "resources/CGfxManager.hpp"
#include "game/CPlayerManager.hpp"
#include "game/roles/buildings/CEyeCatcherRole.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"

using game::simulation::ObjectFlags;

/* game globals and original functions */
#define RESIDENCE_KIND       0xE

/* 0x457F10 (thiscall on the settler manager; the x and y arguments by pointer, in and out, then the sector; ret 0xC; bool): finds
   a free cell near (x, y) for the sector. Not rebuilt yet. */
/* 0x4B91A0 (thiscall on the statistics object at 0x795938; arguments (group, 1); ret 8): one step of the group's statistic.
   Not rebuilt yet. */

/* the building type table: 0x350-byte entries; the index is 83 * (the low nibble of +0x20) + the word at +0x0C */

namespace game {
namespace roles {
namespace buildings {

namespace {

/* the limit of a type entry: the dword at +0x1F0 */
int32_t EntryLimit(void *entry)
{
    return *reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(entry) + 0x1F0);
}

}

namespace {

/* the byte at an offset of a building type entry (unsigned and signed reads) */
uint8_t EntryU8(void *entry, uint32_t offset)
{
    return *(reinterpret_cast<uint8_t *>(entry) + offset);
}

int8_t EntryS8(void *entry, uint32_t offset)
{
    return *reinterpret_cast<int8_t *>(reinterpret_cast<uint8_t *>(entry) + offset);
}

/* the local player's number (the global at 0x7D2080) */
int32_t LocalPlayerNumber()
{
    return game::CPlayerManager::LocalPlayer();
}

/* the settler cap: 10000 / the player count when there are more than 4 players, else 2500 (the player count at 0x7D207C, signed) */
int32_t SettlerCap()
{
    const int32_t players = game::CPlayerManager::NumPlayers();
    return players > 4 ? 10000 / players : 2500;
}

/* the settler count of a group: the kinds 1 to 66 of the group's row in the second table of the settler manager (grids[1] at 0x988,
   67 dwords a group; this pointer is grids[1][1], the kind 1 of the group 0) */
int32_t GroupSettlerTotal(int32_t group)
{
    const uint32_t *table = reinterpret_cast<const uint32_t *>(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0x98C)));
    int32_t total = 0;
    for (int32_t kind = 0; kind < 66; ++kind)
        total += static_cast<int32_t>(table[67 * group + kind]);
    return total;
}

/* the AI notice that a residence of the group reached its limit: slot 11 of the AI manager with (8, group, the object's id, 0) */
void NoticeLimitReached(game::simulation::ObjectBase *obj, int group)
{
    game::ai::CAIMain *ai = game::ai::CAIMain::Current();
    ai->CallEvent(8, group, obj->id, 0);
}

}

/* 0x425520 (thiscall, one argument: the flags; ret 4) */
CResidenceBuildingRole *CResidenceBuildingRole::ScalarDeleting(unsigned flags)
{
    this->CResidenceBuildingRole::~CResidenceBuildingRole();
    if (flags & 1)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x4254F0 (thiscall, no arguments; ret 0) */
int CResidenceBuildingRole::TypeId()
{
    return CResidenceBuildingRole::GlobalTypeId();
}

/* 0x4254E0 (thiscall, no arguments; ret 0) */
int CResidenceBuildingRole::Kind()
{
    return RESIDENCE_KIND;
}

/* 0x425500 (thiscall, no arguments; ret 0) */
bool CResidenceBuildingRole::ReturnTrue()
{
    return true;
}

/* 0x4254B0 (thiscall, one argument; ret 4) */
int CResidenceBuildingRole::Zero13(int unused)
{
    return 0;
}

/* 0x4254C0 (thiscall, one argument; ret 4) */
int CResidenceBuildingRole::Zero14(int unused)
{
    return 0;
}

/* 0x4254D0 (thiscall, one argument; ret 4) */
void CResidenceBuildingRole::NoOp17(int unused)
{
}

/* 0x425510 (thiscall, two arguments; ret 8) */
void CResidenceBuildingRole::NoOp23(int a, int b)
{
}

/* 0x437970 (thiscall, two arguments: the object and the flag (only its low byte is read); ret 8): virtual slot 22. The original's
   EH frame (fs:[0]) is not reproduced: its FuncInfo (0x60F070) has no try block, so the frame only unwinds. The state goes to the
   info record CBuildingInfoEx (0x794648): +0x04 = 0 (field04); the other bytes are not named yet, so they are written as globals.
   Then the event 0x25C (flag not zero) or 0x25A is sent with the record as lParam. The helper 0x437670 (FreeCount) gives the
   residence's free count: max(0, the entry's limit at +0x1F0 minus the count byte at +0x17C). The original
   also stores 0 at esp+0x20 before the call: the EH state write, not reproduced. */
void CResidenceBuildingRole::Slot22(game::simulation::ObjectBase *obj, uint8_t flag)
{
    using game::buildings::CBuildingLists;
    using game::info::CBuildingInfoEx;

    CBuildingInfoEx::Instance().kind = 0;                                        /* 0x79464C */
    game::roles::buildings::CEyeCatcherRole::StatRace() = static_cast<uint8_t>(obj->Race());             /* the low nibble of the object's byte +0x20 */
    game::roles::buildings::CEyeCatcherRole::StatTypeLow() = static_cast<uint8_t>(obj->type);               /* the low byte of the object's word +0xC */
    game::roles::buildings::CEyeCatcherRole::StatByteB() = 0;
    game::roles::buildings::CBuildingSiteRole::StatOwnerBit12() = obj->HasFlag(ObjectFlags::Working) ? 1 : 0;      /* bit 12 of the object's flags (+0x14) */
    game::roles::buildings::CEyeCatcherRole::StatByteD() = 0;
    game::roles::buildings::CEyeCatcherRole::StatByteA() = 0;
    game::roles::buildings::CEyeCatcherRole::StatByteE() = 0xFF;
    game::roles::buildings::CEyeCatcherRole::StatFreeCount() = static_cast<uint8_t>(FreeCount());

    /* the building counts of the object's player and kind: mode 0 (under construction), then mode 1 (finished) */
    const int32_t player = static_cast<int32_t>(obj->Player());
    const int32_t kind = static_cast<int32_t>(obj->type);
    game::roles::buildings::CEyeCatcherRole::StatCount0() = static_cast<uint8_t>(CBuildingLists::Instance().CountOf(player, kind, 0));
    game::roles::buildings::CEyeCatcherRole::StatCount1() = static_cast<uint8_t>(CBuildingLists::Instance().CountOf(player, kind, 1));

    engine::CEvn_Event ev(flag != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(&CBuildingInfoEx::Instance())));
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* 0x4378F0 (thiscall, two arguments: the building, the second argument; ret 8): the base step through the virtual
   slot 4 (IBuildingRole::BaseStep), then the gfx call 0x586370 on the global at 0xA32A1C with (the second argument,
   the low nibble of the building's byte +0x20, the word +0x0C of the building, 1, this + 0x4C).
   The rebuild first returned after the slot-4 call and left this call out; the missing call made the next gfx
   frame read a null entry (crash in GfxEngine.dll, found with the building test map). */
void game::roles::buildings::CResidenceBuildingRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
}

/* 0x4374E0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump is IBuildingRole::Dump (0x429070);
   then " 1 " and the byte at +0x17C as an int. */
void CResidenceBuildingRole::Dump(io::stream::TextWriter &stream)
{
    IBuildingRole::Dump(stream);
    io::stream::TextWriter &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (int)count << (char)(' ');
}

/* 0x437630 (thiscall, one argument: the object; ret 4) */
void CResidenceBuildingRole::SetEntry(game::simulation::ObjectBase *obj)
{
    typeEntry = BuildingTypeEntryOf(obj);
}

/* 0x437670 (thiscall, no arguments; ret 0; not virtual): the limit (dword at +0x1F0 of the type entry at +0x178) minus the count byte
   at +0x17C, computed as a signed 32-bit difference; a negative result gives 0 (jns). */
int32_t CResidenceBuildingRole::FreeCount()
{
    const int32_t remaining = EntryLimit(typeEntry) - static_cast<int32_t>(count);
    return remaining < 0 ? 0 : remaining;
}

}
}
}

/* 0x437930 (thiscall, no arguments; ret 0): the owner's object is the table entry at this+6 (ownerId); the statistic gets
   CStatistic::AddToRecordA04(group, -limit), group = the owner's byte +0x20 >> 4, limit = the dword at +0x1F0 of the type entry */
bool game::roles::buildings::CResidenceBuildingRole::SubtractLimitFromStatistic()
{
    int32_t limit = EntryLimit(typeEntry);
    game::simulation::ObjectBase *owner = game::simulation::CObjectList::Instance()[ownerId];
    int group = owner->Player();
    game::statistics::CStatistic::Instance().AddToRecordA04(group, -limit);
    return true;
}

CC_THISCALL uint8_t S4R_CResidenceBuildingRole_SubtractLimitFromStatistic(game::roles::buildings::CResidenceBuildingRole *self)
{
    auto result = self->SubtractLimitFromStatistic();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x437540 (thiscall, one argument: the object; ret 4): virtual slot 6, the start of the building. The base init (0x42A160),
   active = 3, the counter = 0, and the statistic gets (group, limit), group = the object's byte +0x20 >> 4. Then, while the eco
   sector manager counts settlers of the group: the counter becomes the count, or the limit + 1 with the AI notice (slot 11 of
   the AI manager with (8, group, the object's id, 0)). The eco sector manager steps; the virtual slot 22 runs when the object's
   bit 0x200 is set; the object registers for a logic update (0x1F) while the counter is below the limit. */
void game::roles::buildings::CResidenceBuildingRole::Start(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);
    active = 3;
    int32_t limit = EntryLimit(typeEntry);
    int group = obj->Player();
    count = 0;
    game::statistics::CStatistic::Instance().AddToRecordA04(group, limit);
    game::ecosector::CEcoSectorManager &eco = game::ecosector::CEcoSectorManager::Instance();
    if (eco.Count(group) != 0)
    {
        int32_t now = eco.Count(group);
        if (now < limit)
        {
            count = static_cast<uint8_t>(now);
        }
        else
        {
            count = static_cast<uint8_t>(limit + 1);
            NoticeLimitReached(obj, group);
        }
    }
    eco.Step();
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 0);
    if (static_cast<int32_t>(count) < limit)
        obj->RegisterForLogicUpdate(0x1F);
}

/* 0x437690 (thiscall, one argument: the object; ret 4): virtual slot 3, the state machine of the residence. When the object's bit
   0x200 is set, slot 22 runs with 1 first. State 2 counts flag05 up to the entry's byte at +0x1E0 (logic update 0xE each step); past
   it, state 3 starts while the counter is below the limit (logic update 1). State 3 places a settler while the counter is below the
   limit: the eco sector of the object's cell gives the cell search (0x457F10), the settler count of the group must be below the cap,
   and AddSettler adds the entry's kind. A settler counts a step of the statistic, and the counter goes up. At the limit the AI gets
   its notice and the function returns. The tail registers the next logic update: 0xE with state 2 when the entry's byte at +0x1E0
   is set, else 0x1F. */
void game::roles::buildings::CResidenceBuildingRole::RunState(game::simulation::ObjectBase *obj)
{
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 1);
    if (active == 2)
    {
        if (flag05 <= EntryU8(typeEntry, 0x1E0))
        {
            flag05 = static_cast<uint8_t>(flag05 + 1);
            obj->RegisterForLogicUpdate(0xE);
            return;
        }
        if (static_cast<int32_t>(count) >= EntryLimit(typeEntry))
            return;
        flag05 = 0;
        active = 3;
        obj->RegisterForLogicUpdate(1);
        return;
    }
    if (active != 3)
        return;
    const int32_t limit = EntryLimit(typeEntry);
    if (static_cast<int32_t>(count) >= limit)
        return;

    /* the building's first footprint point (CBuilding::point48, +0x48 in the original, not the object's pos at +0x18): x in the
       low word, y in the high word; the cell index is y * width + x */
    const uint32_t pos = static_cast<uint32_t>(static_cast<const game::simulation::CBuilding *>(obj)->point48);
    const int32_t x = static_cast<int32_t>(pos & 0xFFFF);
    const int32_t y = static_cast<int32_t>(pos) >> 16;
    const int32_t width = game::map::Landscape::Get().Size();
    const uint16_t record = game::map::Landscape::Get().TileIds()[width * y + x];
    const int32_t group = obj->Player();
    const uint16_t ecoSector = game::map::TileRecord::At(record).EcoSector();

    if (GroupSettlerTotal(group) < SettlerCap())
    {
        int32_t cellX = x;
        int32_t cellY = y;
        if (game::simulation::CSettlers::FindSettlerCell(&cellX, &cellY, ecoSector))
        {
            const int32_t kind = EntryS8(typeEntry, 0x1DE);
            const uint32_t id = game::simulation::CSettlers::Instance().AddSettler(
                static_cast<uint32_t>(cellX), static_cast<uint32_t>(cellY), static_cast<uint32_t>(group),
                static_cast<uint32_t>(kind), 0);
            if (static_cast<int32_t>(id) > 0)
            {
                game::statistics::CStatistic::Instance().CountPlayerSlot(group, 1);
                count = static_cast<uint8_t>(count + 1);
                if (static_cast<int32_t>(count) >= limit)
                {
                    NoticeLimitReached(obj, group);
                    if ((obj->HasFlag(ObjectFlags::Selected)) && group == LocalPlayerNumber())
                        CallSlot22(obj, 1);
                    return;
                }
                if ((obj->HasFlag(ObjectFlags::Selected)) && group == LocalPlayerNumber())
                    CallSlot22(obj, 1);
            }
        }
    }

    /* the tail: the next logic update */
    if (EntryU8(typeEntry, 0x1E0) != 0)
    {
        flag05 = 0;
        obj->RegisterForLogicUpdate(0xE);
        active = 2;
    }
    else
    {
        obj->RegisterForLogicUpdate(0x1F);
    }
}

CC_THISCALL void S4R_CResidenceBuildingRole_Start(game::roles::buildings::CResidenceBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Start(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CResidenceBuildingRole_RunState(game::roles::buildings::CResidenceBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->RunState(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CResidenceBuildingRole_Slot22(game::roles::buildings::CResidenceBuildingRole *self, game::simulation::ObjectBase *obj, uint8_t flag)
{
    self->Slot22(obj, flag);
    S4R_NO_TAIL_JUMP();
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL game::roles::buildings::CResidenceBuildingRole *S4R_CResidenceBuildingRole_ScalarDeleting(game::roles::buildings::CResidenceBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CResidenceBuildingRole_Release(game::roles::buildings::CResidenceBuildingRole *self)
{
    self->game::roles::buildings::CResidenceBuildingRole::~CResidenceBuildingRole();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CResidenceBuildingRole_TypeId(game::roles::buildings::CResidenceBuildingRole *self)
{
    auto result = self->game::roles::buildings::CResidenceBuildingRole::TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CResidenceBuildingRole_Kind(game::roles::buildings::CResidenceBuildingRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CResidenceBuildingRole_ReturnTrue(game::roles::buildings::CResidenceBuildingRole *self)
{
    auto result = self->ReturnTrue();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CResidenceBuildingRole_Zero13(game::roles::buildings::CResidenceBuildingRole *self, int unused)
{
    auto result = self->Zero13(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CResidenceBuildingRole_Zero14(game::roles::buildings::CResidenceBuildingRole *self, int unused)
{
    auto result = self->Zero14(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CResidenceBuildingRole_NoOp17(game::roles::buildings::CResidenceBuildingRole *self, int unused)
{
    self->NoOp17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CResidenceBuildingRole_NoOp23(game::roles::buildings::CResidenceBuildingRole *self, int a, int b)
{
    self->NoOp23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CResidenceBuildingRole_StepAndDraw(game::roles::buildings::CResidenceBuildingRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->game::roles::buildings::CResidenceBuildingRole::StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

/* 0x437450 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The original enters EH state 0 after
   the base load; the unwind action is the base vptr store (0x41D840). Then the vtable 0x5C4B18, the version (must be 1)
   and the count byte, which the original reads as a short and keeps the low byte of. */
game::roles::buildings::CResidenceBuildingRole *game::roles::buildings::CResidenceBuildingRole::ConstructForLoad(io::stream::TextReader &stream)
{
    LoadFromStream(stream);

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    short raw = 0;
    stream >> (&raw);
    count = static_cast<uint8_t>(raw);
    return this;
}

game::roles::buildings::CResidenceBuildingRole *CC_THISCALL S4R_CResidenceBuildingRole_ConstructForLoad(game::roles::buildings::CResidenceBuildingRole *self, void *stream)
{
    game::roles::buildings::CResidenceBuildingRole *const result = (::new (self) game::roles::buildings::CResidenceBuildingRole)->ConstructForLoad(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

CC_THISCALL void S4R_CResidenceBuildingRole_Dump(game::roles::buildings::CResidenceBuildingRole *self, void *stream)
{
    self->game::roles::buildings::CResidenceBuildingRole::Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CResidenceBuildingRole_SetEntry(game::roles::buildings::CResidenceBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->SetEntry(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int32_t S4R_CResidenceBuildingRole_FreeCount(game::roles::buildings::CResidenceBuildingRole *self)
{
    int32_t r = self->FreeCount();
    S4R_NO_TAIL_JUMP();
    return r;
}
