/* IBuildingRole.cpp - IBuildingRole (IBuildingRole.hpp): 0x41CFB0 (slot 2), 0x429E00 (slot 4), 0x42A630 (slot 20),
   0x429A50 (slot 26), 0x4297D0 (slot 27) and the forwarding and empty slots 9, 12, 15, 16, 18, 19, 21, 29, 31 */
#include "game/movement/WalkTables.hpp"
#include "game/CellOffsetTable.hpp"
#include "s4.h"
#include "StoreVtable.hpp"
#include "msvc6_stream.h"
#include "msvc6.h"
#include "game/buildings/BuildingFootprint.hpp"
#include "game/EntityConstants.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CSettler.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/roles/RoleConstants.hpp"
#include "resources/CGfxManager.hpp"
#include "resources/CSoundManager.hpp"
#include "game/CGameType.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/roles/TypedBuildingRole.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/ai/CAIMain.hpp"
#include "msvc6_crt.h"

using game::simulation::CObjectList;

/* game globals */


namespace game {
namespace roles {

namespace {

/* the graphics job count of a building kind (0x586140, GfxBuildingFrames) */
unsigned JobCount(game::RaceKind kind, unsigned job)
{
    return S4R_GfxBuildingFrames(resources::CGfxManager::Current(), static_cast<int>(kind), job);
}

/* the next counter of a job: (counter + 1) modulo the count (a count of zero or less counts as one) */
uint32_t NextCycle(uint32_t counter, unsigned count)
{
    unsigned n = ((int)count > 0) ? count : 1u;
    return (counter + 1) % n;
}

/* one source entry of the footprint's sound table: 0x10 bytes at +0x1F8 of the footprint (ten of them, entry i at +0x1F8 + 16 i);
   the fields are the offsets read by 0x42A210 */
struct FootprintSource {
    uint32_t job;      /* +0x00: the job value (zero: the entry is empty) */
    uint8_t  index;    /* +0x04: the sound slot the entry goes to */
    uint8_t  mode;     /* +0x05: 0, 1 or 2: how the job counter advances */
    uint8_t  param;    /* +0x06: the counter, base or limit value of the entry */
    uint8_t  pad07;
    uint32_t soundId;  /* +0x08 */
    uint8_t  chance;   /* +0x0C */
    uint8_t  trigger;  /* +0x0D */
    uint8_t  pad0E[2];
};
static_assert(sizeof(FootprintSource) == 0x10, "FootprintSource is 0x10 bytes");

/* one record of the kind table at 0x6E2E68 (0x24 bytes; the index is race * 47 + kind), read by 0x42A3C0 (ApplyKind); the
   fields are the offsets of that listing. The table is not named in the other files. */
struct KindEntry {
    int32_t  count;        /* +0x00: signed; above zero the record gives one sound entry, else the kind's case table */
    uint8_t  index;        /* +0x04: the sound slot of the entry (and of the job counter) */
    uint8_t  pad05;
    uint8_t  param;        /* +0x06: the limit of the entry (zero: the graphics job count) */
    uint8_t  pad07;
    uint32_t soundId;      /* +0x08 */
    uint8_t  chance;       /* +0x0C */
    uint8_t  trigger;      /* +0x0D */
    uint8_t  pad0E[2];
    int32_t  level;        /* +0x10: signed; above zero the level part is set */
    uint16_t word14;       /* +0x14: the word of the role at +0x168 */
    uint16_t word16;       /* +0x16: the word of the role at +0x16A */
    uint8_t  levelLimit;   /* +0x18 */
    uint8_t  levelFlags;   /* +0x19 */
    uint8_t  pad1A[2];
    uint32_t extraSoundId; /* +0x1C */
    uint8_t  extraChance;  /* +0x20 */
    uint8_t  extraTrigger; /* +0x21 */
    uint8_t  pad22[2];
};
static_assert(sizeof(KindEntry) == 0x24, "KindEntry is 0x24 bytes");

/* a percent chance: 100 always plays; otherwise the draw rand() % 100 must not exceed the chance */
bool ChanceHit(uint8_t chance)
{
    if (chance == 100)
        return true;
    int draw = crt_rand() % 100;
    return !((int)chance < draw);
}

/* the sound of the building: the sound manager plays the id at the position (x low word, y high word) */
void PlaySoundAt(uint32_t id, int pos)
{
    game::map::MapPosition at(pos);
    int x = at.X();
    int y = at.Y();
    resources::CSoundManager::Current()->PlaySoundFXAt(id, x, y, 0); /* 0x4F35F0, loop 0 */
}

/* the level part: the level advances when its count of steps is reached (0x42A0DF) */
void AdvanceLevel(IBuildingRole *role)
{
    uint8_t flags = role->levelFlags;
    if ((flags & 1) == 0) {
        role->level = 0;
        return;
    }
    uint8_t next = (uint8_t)(role->level + 1);
    role->levelCounter = 0;
    role->cycle = 0;
    role->level = next;
    if ((flags & 0x40) == 0) {
        role->levelLimit = role->nextLimit;
        role->levelFlags = (uint8_t)(flags | 0x40);
    } else {
        role->levelLimit = (uint8_t)S4R_GfxResourceFrames(resources::CGfxManager::Current(), next); /* 0x586810 */
        role->levelFlags = 0;
    }
}

/* the eco sector entry of the table at 0x7798A4 (a pointer per id; the ids come from a cell record's high word) */
game::ecosector::CEcoSector *EcoSectorEntry(uint32_t id)
{
    return reinterpret_cast<game::ecosector::CEcoSector *const *>(0x007798A4u)[id];
}

/* the index of the cell at (x, y): y * the map width + x (x the low word, y the high word of a position) */
int CellOfPosition(int x, int y)
{
    return y * game::map::Landscape::Get().Size() + x;
}

/* the eco sector id of the cell at (x, y): the high word of the cell's tile record (0 for none) */
uint32_t EcoSectorOfCell(int x, int y)
{
    uint16_t tile = game::map::Landscape::Get().TileIds()[CellOfPosition(x, y)];
    return game::map::TileRecord::At(tile).EcoSector();
}

/* the first try of the cell search is allowed when the eco sector id is below 0x4000, its entry exists and its owner byte is the
   target's owner player (the high nibble of the target's byte +0x20) */
bool SectorUsable(uint32_t id, const game::simulation::ObjectBase *target)
{
    if (id >= 0x4000)
        return false;
    game::ecosector::CEcoSector *entry = EcoSectorEntry(id);
    if (entry == nullptr)
        return false;
    return entry->owner == target->Player();
}

/* 0x457F10 (the x and y by pointer, in and out, then the sector; ret 0xC; bool): finds a free cell near (x, y) for the sector.
   The settler manager's static member (CSettlers::FindSettlerCell). */
bool FindSettlerCell(int *x, int *y, uint32_t sector)
{
    return game::simulation::CSettlers::FindSettlerCell(x, y, static_cast<int>(sector));
}

/* a run of goods of one kind at the object's position: DepositNear (0x41B6F0) in batches of eight. A count of zero does nothing;
   the rest of the count goes last, a negative count is passed on as it is */
void DepositRun(const game::simulation::ObjectBase *obj, int value, int count)
{
    if (count == 0)
        return;
    while (count > 8) {
        game::simulation::CPileManager::Instance()->DepositNear(obj->pos.X(), obj->pos.Y(), value, 8);
        count -= 8;
    }
    game::simulation::CPileManager::Instance()->DepositNear(obj->pos.X(), obj->pos.Y(), value, count);
}

}

/* 0x41CFB0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
IBuildingRole *IBuildingRole::ScalarDeleting(unsigned flags)
{
    IBuildingRole *self = this;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return self;
}

/* the ostream writes of the dump (the MSVC6 operator<< overloads; the IAT addresses as in CEcoSector_Save.cpp) */

/* 0x429070 (thiscall, one argument: the stream; ret 4): virtual slot 1. Each field is written as " value " (a space, the
   value, a space) in this order: the constant 4, active, flag05, ownerId, targetId, ticks, word0C, field10, word14,
   word16, word18, word1A, byte1C (bool), byte1D (bool), level, levelLimit, levelCounter, cycle, word168, word16A,
   levelFlags, nextLimit, extraSoundId, extraChance, extraTrigger, the ten job pairs and the ten sound slots (the rest
   of the list; the reader 0x428D70 fails on a save that stops here). */
void IBuildingRole::Dump(msvc6::OStream &stream)
{
    reinterpret_cast<game::simulation::ObjectBase *>(this)->WriteStamp(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(4) << (char)(' ');
    s << (char)(' ') << (int)(active) << (char)(' ');
    s << (char)(' ') << (int)(flag05) << (char)(' ');
    s << (char)(' ') << (uint16_t)(ownerId) << (char)(' ');
    s << (char)(' ') << (uint16_t)(targetId) << (char)(' ');
    s << (char)(' ') << (short)(ticks) << (char)(' ');
    s << (char)(' ') << (uint16_t)(word0C) << (char)(' ');
    s << (char)(' ') << (int)(field10) << (char)(' ');
    s << (char)(' ') << (uint16_t)(word14) << (char)(' ');
    s << (char)(' ') << (uint16_t)(word16) << (char)(' ');
    s << (char)(' ') << (uint16_t)(word18) << (char)(' ');
    s << (char)(' ') << (uint16_t)(word1A) << (char)(' ');
    s << (char)(' ') << (bool)(byte1C != 0) << (char)(' ');
    s << (char)(' ') << (bool)(byte1D != 0) << (char)(' ');
    s << (char)(' ') << (int)(level) << (char)(' ');
    s << (char)(' ') << (int)(levelLimit) << (char)(' ');
    s << (char)(' ') << (int)(levelCounter) << (char)(' ');
    s << (char)(' ') << (int)(cycle) << (char)(' ');
    s << (char)(' ') << (short)(word168) << (char)(' ');
    s << (char)(' ') << (short)(word16A) << (char)(' ');
    /* the rest of the original writer's list (0x4292D9..0x429510) */
    s << (char)(' ') << (int)(levelFlags) << (char)(' ');
    s << (char)(' ') << (int)(nextLimit) << (char)(' ');
    s << (char)(' ') << (int)(extraSoundId) << (char)(' ');
    s << (char)(' ') << (int)(extraChance) << (char)(' ');
    s << (char)(' ') << (int)(extraTrigger) << (char)(' ');
    /* ten job pairs from +0x4C: each is two uints (the job, then the counter) */
    for (int k = 0; k < 10; ++k) {
        const Job &entry = jobs[k];
        s << (char)(' ') << (unsigned)(entry.job) << (char)(' ');
        s << (char)(' ') << (unsigned)(entry.counter) << (char)(' ');
    }
    /* ten sound slots of 0x14 bytes from +0x9C. Each is written from its offsets T+1, T+2, T+3, T+4 (uint), T+8, T+9,
       T+0, T+12 (int), T+16, T+17 (the original's read order: T+4 is printed as uint, the others as int, the reader 0x428D70
       reads T+12 as int, so a value above 2^31 would fail the load) */
    for (int k = 0; k < 10; ++k) {
        const SoundSlot &slot = soundSlots[k];
        s << (char)(' ') << (int)(slot.counter) << (char)(' ');
        s << (char)(' ') << (int)(slot.mode) << (char)(' ');
        s << (char)(' ') << (int)(slot.base) << (char)(' ');
        s << (char)(' ') << (unsigned)(slot.job) << (char)(' ');
        s << (char)(' ') << (int)(slot.limit) << (char)(' ');
        s << (char)(' ') << (int)(slot.rate) << (char)(' ');
        s << (char)(' ') << (int)(slot.active) << (char)(' ');
        s << (char)(' ') << (int)(slot.soundId) << (char)(' ');
        s << (char)(' ') << (int)(slot.chance) << (char)(' ');
        s << (char)(' ') << (int)(slot.trigger) << (char)(' ');
    }
}

namespace {

/* the bad-version exception of the reader: an object with only its vptr, thrown with the game's throw call (as in
   CBuildingSiteRole, which uses the same object and throw info) */
void __attribute__((noinline)) ThrowRoleVersion()
{
    struct {
        const void *vptr;
    } exc = {reinterpret_cast<const void *>(0x005C1B88u)};
    CXX_THROW_CALL(&exc, reinterpret_cast<const void *>(0x0060C650u));
    for (;;) {
    } /* not reached: the throw call does not return */
}

/* one byte field of the stream: a short is read and its low byte stored (the original reads into a two byte temporary) */
void ReadByteField(msvc6::IStream &stream, uint8_t *dst)
{
    short value = 0;
    stream >> (&value);
    *dst = static_cast<uint8_t>(value);
}

/* one bool field of the stream (the original's operator>>(bool &) writes the byte directly) */
void ReadBoolField(msvc6::IStream &stream, uint8_t *dst)
{
    bool value = false;
    stream >> (&value);
    *dst = value ? 1 : 0;
}

/* one 16-bit field read as a signed short (the original's operator>>(short &)) and stored as its bits */
void ReadShortAsWord(msvc6::IStream &stream, uint16_t *dst)
{
    short value = 0;
    stream >> (&value);
    *dst = static_cast<uint16_t>(value);
}

} /* namespace */

/* 0x428D70 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor of the base role. The building
   roles' stream constructors call it on the object they are building. It stores the vptr 0x5C4244, reads the version (must be 4,
   else the bad-version exception is thrown), then the fields in the order of Dump, the ten job pairs and the ten sound slots.
   Its last write is the dword at this + 0x178, which lies past IBuildingRole (it is not a member: the derived roles own
   that space), and the global at 0x72C27C, which is cleared. */
IBuildingRole *IBuildingRole::LoadFromStream(msvc6::IStream &stream)
{
    SetVtableOnly();
    uint32_t version = 0;
    stream >> (&version);
    if (version != 4u)
        ThrowRoleVersion();
    ReadByteField(stream, &active);
    ReadByteField(stream, &flag05);
    stream >> (&ownerId);
    stream >> (&targetId);
    stream >> (&ticks);
    stream >> (&word0C);
    stream >> (&field10);
    stream >> (&word14);
    stream >> (&word16);
    stream >> (&word18);
    stream >> (&word1A);
    ReadBoolField(stream, &byte1C);
    ReadBoolField(stream, &byte1D);
    ReadByteField(stream, &level);
    ReadByteField(stream, &levelLimit);
    ReadByteField(stream, &levelCounter);
    ReadByteField(stream, &cycle);
    ReadShortAsWord(stream, &word168);
    ReadShortAsWord(stream, &word16A);
    ReadByteField(stream, &levelFlags);
    ReadByteField(stream, &nextLimit);
    /* the extra sound is read as a signed int (operator>>(int &)) and stored as its dword */
    int32_t extraSound = 0;
    stream >> (&extraSound);
    extraSoundId = static_cast<uint32_t>(extraSound);
    ReadByteField(stream, &extraChance);
    ReadByteField(stream, &extraTrigger);
    for (int k = 0; k < 10; ++k) {
        stream >> (&jobs[k].job);
        stream >> (&jobs[k].counter);
    }
    for (int k = 0; k < 10; ++k) {
        SoundSlot &slot = soundSlots[k];
        ReadByteField(stream, &slot.counter);
        ReadByteField(stream, &slot.mode);
        ReadByteField(stream, &slot.base);
        stream >> (&slot.job);
        ReadByteField(stream, &slot.limit);
        ReadByteField(stream, &slot.rate);
        ReadByteField(stream, &slot.active);
        int32_t soundId = 0;
        stream >> (&soundId);
        slot.soundId = static_cast<uint32_t>(soundId);
        ReadByteField(stream, &slot.chance);
        ReadByteField(stream, &slot.trigger);
    }
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x178u) = 0u;
    BaseImageTick() = 0;
    return this;
}

/* 0x42A630 (thiscall, one argument, unused; ret 4): virtual slot 20, the init */
void IBuildingRole::Init()
{
    uint16_t owner = ownerId;
    active = 1;
    flag05 = 0;
    targetId = 0;
    CObjectList::Instance()[owner]->RegisterForLogicUpdate(1); /* 0x470C70 */
    byte1D = 0;
}

/* 0x429520 (thiscall, one argument: the building; ret 4): virtual slot 30, the target search (see the header) */
bool IBuildingRole::AcquireTarget(game::simulation::CBuilding *building)
{
    if (targetId != 0)
        return true;
    uint32_t sector = building->CellRecordHighWord(); /* the high word of the cell's tile record: the eco sector id */
    if (sector == 0)
        return false;
    game::ecosector::CEcoSector *entry = EcoSectorEntry(sector);
    const uint8_t *typeRecord = static_cast<game::roles::TypedBuildingRole *>(this)->typeRecord;
    int32_t kindByte = static_cast<int8_t>(typeRecord[0x1DE]);
    uint16_t found = static_cast<uint16_t>(entry->SendForBuilding(building->id, kindByte));
    targetId = found;
    if (found != 0)
        return true;
    building->RegisterForLogicUpdate(0x1F);
    return false;
}

/* 0x429670 (thiscall, one argument: the object; ret 4): virtual slot 25, the release of the target (see the header) */
void IBuildingRole::ReleaseTarget(game::simulation::ObjectBase *obj)
{
    if (targetId == 0)
        return;
    game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
    game::simulation::CBuilding *owner = static_cast<game::simulation::CBuilding *>(CObjectList::Instance()[ownerId]);
    if (static_cast<int>(target->pos) == static_cast<int>(owner->pos)) {
        /* the search point is the owner's point48 (x low word, y high word) */
        game::map::MapPosition ownerPoint(owner->point48);
        int x = ownerPoint.X();
        int y = ownerPoint.Y();
        bool found = false;
        uint32_t id = EcoSectorOfCell(x, y);
        if (SectorUsable(id, target))
            found = FindSettlerCell(&x, &y, id);
        if (!found) {
            /* the second try: the argument's own position */
            uint32_t second = EcoSectorOfCell(obj->pos.X(), obj->pos.Y());
            if (SectorUsable(second, target))
                FindSettlerCell(&x, &y, second);
        }
        int packed = static_cast<int>(game::map::MapPosition::Pack(x, y));
        ((void (CC_THISCALL *)(void *, int))VFUNC(target, 13))(target, packed); /* the target's virtual slot 13 */
    }
    /* the target's flags: bit 0x100 set, bits 0x8000 and 0x80000 cleared (the names of these bits are not known) */
    target->RemoveFlag(game::simulation::ObjectFlags::Held | game::simulation::ObjectFlags::Hidden);
    target->AddFlag(game::simulation::ObjectFlags::Visible);
    targetId = 0;
}

/* 0x429800 (thiscall, one argument: the building; ret 4): virtual slot 24, the goods deposit (see the header) */
void IBuildingRole::DepositGoods(game::simulation::CBuilding *building)
{
    const game::RaceKind kind = building->Race();
    const uint8_t *record = game::roles::buildings::BuildingTypeEntry(
        static_cast<unsigned>(kind) * game::roles::buildings::kBuildingTypeKindStep + building->buildingType);
    /* the three runs: kind 7 counted by byte +3, kind 0x20 by byte +2, kind 0xE by byte +4; each count is the signed byte / 2 */
    DepositRun(building, 7, static_cast<int8_t>(record[3]) / 2);
    DepositRun(building, 0x20, static_cast<int8_t>(record[2]) / 2);
    DepositRun(building, 0xE, static_cast<int8_t>(record[4]) / 2);
}

/* 0x4297D0 (thiscall, one argument; ret 4): virtual slot 27 */
int IBuildingRole::ScaledCount(int n)
{
    if (n <= 0)
        return 0;
    int v = (n - 5) / 2;
    return v > 0 ? v : 1;
}

/* 0x4295A0 (thiscall, no arguments; ret 0): the base part of virtual slot 8 (the derived slot 8 of CTradingBuildingRole and
   CStorageBuildingRole call it by its address). The original's SEH frame (handler 0x5B27F0) has no try level: trylevel stays -1,
   and the local message has no destructor call, so the frame is not reproduced.
   The owner object (the table entry of ownerId) has its flag bit 12 (0x1000) toggled. When the bit was set it is cleared, and the
   message is event 7 with the flag 0; otherwise the bit is set and the message is event 8 with the flag 1. The message is a
   CEntityEvent (0x18 bytes; data0 is the owner id, the other data words are 0) followed by two words the original never writes
   (zeroed here) and the flag at +0x20. The owner's vtable slot 0x7C (index 31) is then called thiscall on the owner, with the
   message's address as its one argument. The owner is not checked for null, as in the original. */
void IBuildingRole::BaseSlot8()
{
    game::simulation::ObjectBase *owner = CObjectList::Instance()[ownerId];
    struct OwnerMessage {
        game::tasks::CEntityEvent event;
        uint32_t unset18;
        uint32_t unset1C;
        uint32_t flag;
    } message = {};
    message.event.vtbl = ENTITY_EVENT_VTBL;
    message.event.data0 = ownerId;
    if (owner->HasFlag(game::simulation::ObjectFlags::Working)) {
        owner->RemoveFlag(game::simulation::ObjectFlags::Working);
        message.event.event = 7;
        message.flag = 0;
    } else {
        owner->AddFlag(game::simulation::ObjectFlags::Working);
        message.event.event = 8;
        message.flag = 1;
    }
    void *const vtable = *reinterpret_cast<void *const *>(owner);
    void *const *const slots = reinterpret_cast<void *const *>(vtable);
    reinterpret_cast<void(CC_THISCALL *)(void *, void *)>(slots[0x7C / 4])(owner, &message);
}

/* the pair n of SearchCandidate: the word at +0x14 + 4n (cursor) and at +0x16 + 4n (limit). Byte offsets from word14, so n
   reaches the same words as the original's [this + n*4 + 0x14] for any n (the callers pass 0 and 1). */
uint16_t &IBuildingRole::PairStart(int n)
{
    return *reinterpret_cast<uint16_t *>(reinterpret_cast<uint8_t *>(&word14) + 4 * n);
}

uint16_t &IBuildingRole::PairLimit(int n)
{
    return *reinterpret_cast<uint16_t *>(reinterpret_cast<uint8_t *>(&word16) + 4 * n);
}

/* 0x429A50 (thiscall, two arguments: the building, n; ret 8; the result is al): virtual slot 26 (see the header).
   Name is a guess. No EH frame in the listing; the callee 0x507950 (CAIMain::AiPlayerValue, rebuilt) gives a value that is
   not used here. The callback in field20 is a function pointer, called cdecl with (cx, cy, 0). */
bool IBuildingRole::SearchCandidate(game::simulation::CBuilding *building, int n)
{
    game::ai::CAIMain::AiPlayerValue(static_cast<int32_t>(building->Player()));

    const game::map::MapPosition origin(building->point50);
    const int32_t x = origin.X();
    const int32_t y = origin.Y();

    /* the type record: byte +0x1DE is the kind (signed), the dword at +0x1EC indexes the count table 0x66E5BE (a word per
       four bytes). The row of the offset table is 11 * (kind + 70 * race) (a pointer per row, 0x72E154) */
    const uint8_t *const typeRecord = static_cast<game::roles::TypedBuildingRole *>(this)->typeRecord;
    const int32_t kind = static_cast<int8_t>(typeRecord[0x1DE]);
    const int32_t race = static_cast<int32_t>(building->Race());
    const uint32_t countRow = *reinterpret_cast<const uint32_t *>(typeRecord + 0x1EC);
    const int32_t count = GAME_VAR(uint16_t, 0x0066E5BEu + 4u * countRow);

    /* the entry n of the row: eight bytes, the offset of the search (ox at +5, oy at +6, both signed) */
    const uint32_t row = static_cast<uint32_t>(11 * (kind + 70 * race));
    const uint8_t *const entries = reinterpret_cast<const uint8_t *>(GAME_VAR(uintptr_t, 0x0072E154u + 4u * row));
    const uint8_t *const entry = entries + 8 * n;
    const int32_t ox = static_cast<int8_t>(entry[5]);
    const int32_t oy = static_cast<int8_t>(entry[6]);

    /* the eco sector of the building's own cell (CellOfPoint4C) */
    const uint32_t sector = building->CellRecordHighWord();

    int32_t found = -1;      /* the pass that found a candidate, or -1 */
    int32_t foundIndex = -1; /* the offset index of the candidate */

    if (field20 != 0) {
        /* the pair's limit is raised to the cursor plus 75 when it is lower */
        const int32_t minLimit = static_cast<int32_t>(PairStart(n)) + 0x4B;
        if (static_cast<int32_t>(PairLimit(n)) < minLimit)
            PairLimit(n) = static_cast<uint16_t>(minLimit);

        for (int pass = 0; pass < 2; ++pass) {
            uint16_t *const cursor = pass == 0 ? &PairStart(n) : &PairLimit(n);
            const int32_t margin = pass == 0 ? 0x4B : 0x32; /* 75 and 50 */
            const int32_t v = *cursor;
            const int32_t len = (v + margin < count) ? margin : count - v;

            int32_t i = 0;
            for (; i < len; ++i) {
                const uint32_t idx = static_cast<uint32_t>(v + i);
                const int32_t dx = game::movement::WalkTables::Spiral()[4u * idx];
                const int32_t dy = game::CellOffsetTable::Steps()[4u * idx];
                const int32_t cx = x + dx;
                const int32_t cy = y + dy;

                /* the candidate lies in the map (unsigned compares against the width) */
                const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
                if (!(static_cast<uint32_t>(cx) < width && static_cast<uint32_t>(cy) < width))
                    continue;
                /* its cell shifted by (ox, oy) must be in the building's eco sector */
                if (EcoSectorOfCell(cx + ox, cy + oy) != sector)
                    continue;

                const int32_t r = ((int32_t(CC_CDECL *)(int32_t, int32_t, int32_t))static_cast<uintptr_t>(field20))(cx, cy, 0);
                if (r == 0)
                    continue;
                if (r > 0) {
                    word0C = static_cast<uint16_t>(r);
                } else {
                    /* a negative answer: accepted when the shifted cell is still in the sector (read again) */
                    if (EcoSectorOfCell(cx + ox, cy + oy) != sector)
                        continue;
                    word0C = 0;
                }
                field10 = static_cast<int32_t>(static_cast<int>(game::map::MapPosition::Pack(cx + ox, cy + oy)));
                found = pass;
                foundIndex = static_cast<int32_t>(idx);
                break;
            }
            /* the cursor moves on by the steps taken (the found position, or the length) */
            *cursor = static_cast<uint16_t>(*cursor + i);
            if (found >= 0)
                break;
        }
    }

    if (found >= 0) {
        byte1C = 0;
        if (found == 0 || foundIndex <= 0x96 || static_cast<uint32_t>(PairStart(n)) >= 0x96)
            PairStart(n) = 0;
        else
            PairLimit(n) = static_cast<uint16_t>(foundIndex);
        if (n == 1) {
            PairStart(0) = 0;
            PairLimit(0) = 0;
        }
        return true;
    }

    /* nothing found: the wrap of pair 0's cursor is read before the resets of pair n */
    const bool wrapped = static_cast<int32_t>(PairStart(0)) >= count;
    if (static_cast<int32_t>(PairStart(n)) >= count) {
        PairStart(n) = 0;
        PairLimit(n) = 0;
    } else if (static_cast<int32_t>(PairLimit(n)) >= count) {
        PairLimit(n) = 0;
    }
    if (!wrapped)
        return false;
    if (byte1C == 0) {
        byte1C = 1;
        return false;
    }
    byte1C = 0;

    /* the message: text 0x9FA for the building type 1, 0x9EF for type 4, to the local player only */
    int32_t textId;
    if (building->type == 1)
        textId = 0x9FA;
    else if (building->type == 4)
        textId = 0x9EF;
    else
        return false;
    const int32_t player = static_cast<int32_t>(building->Player());
    if (player != game::CPlayerManager::LocalPlayer())
        return false;
    game::CTextMsgHandler::ShowMessageAt(textId, player, building->pos.X(), building->pos.Y());
    return false;
}

/* 0x429E00 (thiscall, one argument: the building; ret 4): virtual slot 4, the base step of the building roles.
   Ticks since the last step, then the ten sound entries (rebuilt from the disassembly; the sound and graphics calls
   are the originals' helpers 0x4F35F0, 0x586140, 0x586810, 0x4262E0). */
void IBuildingRole::BaseStep(game::simulation::CBuilding *building)
{
    uint32_t now = (uint32_t)game::CGameType::Current()->tick;
    uint16_t delta = (uint16_t)(now - building->lastStepTick);
    ticks = delta;
    if (delta == 0)
        return;
    building->lastStepTick = now;

    const game::RaceKind kind = building->Race();

    for (int i = 0; i < 10; i++) {
        Job &job = jobs[i];
        SoundSlot &slot = soundSlots[i];
        if (slot.active == 0)
            continue;

        /* the kinds 0 and 1 play only every third step */
        if (kind == game::RaceKind::Romans || kind == game::RaceKind::Vikings) {
            uint8_t r = (uint8_t)(slot.rate + 1);
            slot.rate = r;
            if (r <= 2)
                continue;
            slot.rate = 0;
        }

        switch (slot.mode) {
        case 0:
            job.counter = NextCycle(job.counter, JobCount(kind, job.job));
            break;

        case 1:
            if (slot.limit == 0) {
                /* countdown; at zero the entry activates and takes the job count as its limit */
                if (slot.counter > 0) {
                    slot.counter--;
                } else {
                    slot.active = 1;
                    slot.limit = (uint8_t)JobCount(kind, job.job);
                    job.counter = 0;
                }
            } else {
                uint32_t count = JobCount(kind, job.job);
                job.counter++;
                if (job.counter >= count) {
                    /* the job is complete: the counter restarts with a random delay, and the base step ends here */
                    job.counter = 0;
                    uint8_t base = slot.base;
                    if (base == 0)
                        return;
                    int draw = crt_rand();
                    slot.counter = (uint8_t)(draw % ((base + 1) / 2) + base);
                    slot.limit = 0;
                    return;
                }
            }
            break;

        case 2:
            if (slot.limit != 0) {
                slot.counter++;
                if (slot.counter < slot.limit) {
                    job.counter = NextCycle(job.counter, JobCount(kind, job.job));
                } else {
                    slot.active = 0;
                }
            }
            break;

        default:
            break;
        }

        /* the sound: its id (count) is set, the job counter has reached the trigger, the chance draw passes */
        if ((int32_t)slot.soundId > 0 && job.counter == slot.trigger) {
            if (ChanceHit(slot.chance))
                PlaySoundAt(slot.soundId, building->pos);
        }
    }

    /* the level part: only with a level, and while the building's state test (0x4262E0) is false */
    if (level == 0 || game::simulation::CBuilding::StateTest(building->type))
        return;

    uint8_t counted = (uint8_t)(levelCounter + 1);
    levelCounter = counted;
    if (counted >= levelLimit) {
        AdvanceLevel(this);
        return;
    }

    int frames = (int)S4R_GfxResourceFrames(resources::CGfxManager::Current(), level); /* 0x586810 */
    cycle = (uint8_t)(((int)cycle + 1) % frames);

    if ((int32_t)extraSoundId <= 0)
        return;
    if (extraTrigger != cycle)
        return;
    if (!ChanceHit(extraChance))
        return;
    PlaySoundAt(extraSoundId, building->pos);
}

void IBuildingRole::RunBaseStep(game::simulation::CBuilding &building)
{
    ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 4))(this, &building);
}

void IBuildingRole::StoreBuildingImage(game::simulation::CBuilding &building, game::simulation::DrawRecord &record, uint32_t job)
{
    GetBuildingImage(resources::CGfxManager::Current(), &record, building.Race(), job, 1, &jobs[0]);
}

void IBuildingRole::DrawBuilding(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    RunBaseStep(building);
    StoreBuildingImage(building, record, building.type);
}

void IBuildingRole::StorePlayerColour(game::simulation::DrawRecord &record, uint32_t player)
{
    record.ownerColour = static_cast<uint8_t>(::game::CPlayerManager::Info(player).colour);
}

void IBuildingRole::StoreLevelImage(game::simulation::DrawRecord &record) const
{
    if (level == 0)
        return;
    uintptr_t image[2] = {0, 0};
    S4R_GfxGetResourceImage(resources::CGfxManager::Current(), image, level, 0, cycle);
    game::simulation::DrawRecord::LevelImage &out = record.levels[0];
    out.image[0] = image[0];
    out.image[1] = image[1];
    out.x = static_cast<int16_t>(word168);
    out.y = static_cast<int16_t>(word16A);
}

/* 0x429930 (thiscall, two arguments: the draw record, the player; ret 8; see IBuildingRole.hpp). Nothing happens unless byte +0x1D
   is set. The frame count of the object job 0x220 is read once (0x72C274; bit 0 of 0x72C278 marks it). When the game tick has moved
   past the last one (0x72C27C), the ring index (0x72C280) advances modulo that count. The owner's flag Working picks the direction (1,
   else 2); the image of the player's job (the player record word at 0x7D19C4 + 0x220) goes to raceImage; the footprint's flagX and
   flagY go to the record. The original's eax (the record address, or the old eax with its low byte cleared when byte +0x1D is 0)
   is not read: its callers are the roles' slot 5 bodies, and CBuilding::StepAndDraw (0x41F8E0) overwrites eax after that call.
   The listing has no EH frame. */
void IBuildingRole::StoreBaseImages(game::simulation::DrawRecord &record, uint32_t player)
{
    if (byte1D == 0)
        return;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    if ((game::roles::IBuildingRole::BaseImagesReady() & 1) == 0) {
        game::roles::IBuildingRole::BaseImagesReady() |= 1;
        game::roles::IBuildingRole::BaseImageFrames() = static_cast<int32_t>(S4R_GfxObjectFrames(gfx, 0x220u));
    }
    const int32_t tick = game::CGameType::Current()->tick;
    if (static_cast<int32_t>(tick - game::roles::IBuildingRole::BaseImageTick()) > 0) {
        game::roles::IBuildingRole::BaseImageTick() = tick;
        game::roles::IBuildingRole::BaseImageFrame() = (game::roles::IBuildingRole::BaseImageFrame() + 1) % game::roles::IBuildingRole::BaseImageFrames();
    }

    game::simulation::ObjectBase *owner = game::simulation::CObjectList::Instance()[ownerId];
    const uint32_t direction = owner->HasFlag(game::simulation::ObjectFlags::Working) ? 1u : 2u;
    const uint32_t frame = static_cast<uint32_t>(game::roles::IBuildingRole::BaseImageFrame());
    const uint32_t job = *reinterpret_cast<const uint32_t *>(0x007D19C4u + player * 0x30u) + 0x220u;

    uint32_t image[2];
    S4R_GfxGetObjectImage(gfx, reinterpret_cast<resources::GfxImage *>(image), job, frame, static_cast<int>(direction));
    /* +0x178 is past IBuildingRole: every derived class declares its own member there (footprint or typeEntry) */
    const game::buildings::BuildingFootprint *footprint =
        *reinterpret_cast<const game::buildings::BuildingFootprint *const *>(reinterpret_cast<const char *>(this) + 0x178);
    record.raceImage[0] = image[0];
    record.raceImage[1] = image[1];
    record.flagX = footprint->flagX;
    record.flagY = footprint->flagY;
}

void IBuildingRole::StoreTargetImage(game::simulation::DrawRecord::TargetImage &at)
{
    if (byte1D == 1)
        static_cast<::game::simulation::CSettler *>(::game::simulation::CObjectList::Instance()[targetId])->StoreTargetImage(&at);
}

/* 0x42A160 (thiscall, one argument: the object; ret 4; see IBuildingRole.hpp). The object is the building of the role: its
   footprint is the record of its race and building type, and its cell word (Y * width + X of its position) gets its id. */
uint32_t IBuildingRole::BaseInit(game::simulation::ObjectBase *object)
{
    targetId = 0;
    byte1D = 0;
    flag05 = 0;
    S4R_RoleClearFields429A30(this);

    object->RemoveFlag(game::simulation::ObjectFlags::UnderConstruction);
    object->AddFlag(game::simulation::ObjectFlags::Bit25);

    const game::map::MapPosition pos = object->pos;
    const int width = game::map::Landscape::Get().Size();
    game::map::Landscape::Get().CellWords()[pos.Y() * width + pos.X()] = object->id;

    const uint32_t race = static_cast<uint32_t>(object->Race());
    const uint32_t buildingType = static_cast<game::simulation::CBuilding *>(object)->buildingType;
    /* +0x178 is past IBuildingRole: every derived class declares its own member there (footprint or typeEntry) */
    const game::buildings::BuildingFootprint *&footprint =
        *reinterpret_cast<const game::buildings::BuildingFootprint **>(reinterpret_cast<char *>(this) + 0x178);
    footprint = reinterpret_cast<const game::buildings::BuildingFootprint *>(
        static_cast<uintptr_t>(0x0068CFB0u + 848u * (83u * race + buildingType)));
    ownerId = object->id;

    /* the object's virtual slot 6, with the footprint's byte as its one argument (cdecl-free: thiscall, the object is ecx) */
    reinterpret_cast<void(CC_THISCALL *)(void *, uint32_t)>(VFUNC(object, 6))(object, footprint->byte1F4);

    /* the worker: its eax is left to our caller */
    return LoadSoundSlots();
}

/* 0x42A210 (thiscall, no arguments; ret 0). The ten sound slots (200 bytes at +0x9C) are cleared. Then for each of the ten source
   entries of the footprint (entry i at +0x1F8 + 16 i; the entry's pointer is the footprint + 16 i) that has a job: the job goes to the
   slot named by the entry's index (+4), the slot gets the mode, sound id, trigger and chance of the entry, its rate is zeroed, and a
   sound id that is negative and at least 0x6D is zeroed (the test can never hold; kept). Then by the mode:
   0: jobs[index] = {job, 0}; active = (param != 0);
   1: jobs[index] = {job, 0}; counter = param; base = param; limit = 0; active = 1;
   2: when param is nonzero: limit = param; when zero: limit = the graphics job count of the owner's race (0x586140, JobCount) for
      the job; then counter = 0 and active = 0.
   Other modes change nothing more. The eax at the return is that of the last entry: the entry pointer for an empty entry, the index
   for mode 0 and modes above 2, param for mode 1 and for mode 2 with a nonzero param, the job count for mode 2 with a zero param.
   The EH frame is not in the listing. The index is used without a bound check, as the original does. */
uint32_t IBuildingRole::LoadSoundSlots()
{
    __builtin_memset(soundSlots, 0, sizeof(soundSlots));
    const game::buildings::BuildingFootprint *footprint =
        *reinterpret_cast<const game::buildings::BuildingFootprint *const *>(reinterpret_cast<const char *>(this) + 0x178);
    const char *base = reinterpret_cast<const char *>(footprint);
    const FootprintSource *sources = reinterpret_cast<const FootprintSource *>(base + 0x1F8);
    uint32_t eax = 0;
    for (uint32_t i = 0; i < 10; ++i) {
        const FootprintSource &src = sources[i];
        eax = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(base + i * 0x10));
        if (src.job == 0)
            continue;
        eax = src.index;
        SoundSlot &slot = soundSlots[src.index];
        slot.job = src.job;
        slot.mode = src.mode;
        slot.soundId = src.soundId;
        slot.trigger = src.trigger;
        slot.chance = src.chance;
        if (static_cast<int32_t>(slot.soundId) < 0 && static_cast<int32_t>(slot.soundId) >= 0x6D)
            slot.soundId = 0;
        slot.rate = 0;
        switch (src.mode) {
        case 0:
            jobs[src.index].job = src.job;
            jobs[src.index].counter = 0;
            slot.active = src.param != 0 ? 1 : 0;
            break;
        case 1:
            jobs[src.index].job = src.job;
            jobs[src.index].counter = 0;
            eax = src.param;
            slot.counter = src.param;
            slot.base = src.param;
            slot.limit = 0;
            slot.active = 1;
            break;
        case 2:
            if (src.param != 0) {
                eax = src.param;
                slot.limit = src.param;
            } else {
                const game::simulation::ObjectBase *owner = CObjectList::Instance()[ownerId];
                eax = JobCount(owner->Race(), slot.job);
                slot.limit = static_cast<uint8_t>(eax);
            }
            slot.counter = 0;
            slot.active = 0;
            break;
        default:
            break;
        }
    }
    return eax;
}

/* 0x42A3C0 (thiscall, one argument: the kind; ret 4; the result is not read by the callers). The owner (ownerId) gives its race; the
   kind record is at 0x6E2E68 + 36 * (race * 47 + kind).
   Above zero count: the job counter jobs[index] = {count, 0}; the sound slot takes the job (count), mode 2, the sound id, trigger and
   chance (a sound id that is negative and at least 0x6D is zeroed; kept); when the sound id is above zero, the trigger is zero (the
   counter just set) and the chance hits (ChanceHit), the sound plays at the owner's position. Then, when param is zero, the limit is the
   graphics job count of the owner's race for the count; otherwise the limit is param; counter = 0 and active = 1.
   Otherwise (count not above zero): with kind - 0x11 at most 0x1D, the case table (bytes at 0x42A610, dwords at 0x42A604) gives:
   case 0 (kind - 0x11 below 10): jobs[kind - 0x11].job = the slot's job, slot active = 1;
   case 1 (below 20): the slot kind - 0x1B gets active = 0;
   case 2 (below 30): jobs[kind - 0x25] = {0, 0} and the slot kind - 0x25 gets active = 0 and counter = 0.
   Then, for every case and for a kind outside the table, the level part: when the record's level is above zero, the level = level - 1 ...
   The level record: level = the record's level; levelLimit = the record's byte; levelCounter = 0; cycle = 0; word168 and word16A from the
   record; levelFlags = the record's byte; when that is nonzero: nextLimit = the record's byte, level = level - 1 and levelLimit = the
   resource frame count of the level (0x586810); then extraSoundId, extraTrigger and extraChance from the record.
   The EH frame is not in the listing. */
void IBuildingRole::ApplyKind(int kind)
{
    game::simulation::ObjectBase *owner = CObjectList::Instance()[ownerId];
    const uint32_t race = static_cast<uint32_t>(owner->Race());
    const uint32_t entryAddress = 0x006E2E68u + 36u * (race * 47u + static_cast<uint32_t>(kind));
    const KindEntry &entry = *reinterpret_cast<const KindEntry *>(static_cast<uintptr_t>(entryAddress));

    if (entry.count > 0) {
        const uint8_t index = entry.index;
        jobs[index].job = static_cast<uint32_t>(entry.count);
        jobs[index].counter = 0;
        SoundSlot &slot = soundSlots[index];
        slot.job = static_cast<uint32_t>(entry.count);
        slot.mode = 2;
        slot.soundId = entry.soundId;
        slot.trigger = entry.trigger;
        slot.chance = entry.chance;
        if (static_cast<int32_t>(slot.soundId) < 0 && static_cast<int32_t>(slot.soundId) >= 0x6D)
            slot.soundId = 0;
        if (static_cast<int32_t>(slot.soundId) > 0 && slot.trigger == jobs[index].counter && ChanceHit(slot.chance))
            PlaySoundAt(slot.soundId, static_cast<int>(owner->pos));
        if (entry.param != 0) {
            slot.limit = entry.param;
        } else {
            slot.limit = static_cast<uint8_t>(JobCount(owner->Race(), jobs[index].job));
        }
        slot.counter = 0;
        slot.active = 1;
    } else {
        const uint32_t sub = static_cast<uint32_t>(kind) - 0x11u;
        if (sub <= 0x1Du) {
            if (sub < 10u) {
                jobs[sub].job = soundSlots[sub].job;
                soundSlots[sub].active = 1;
            } else if (sub < 20u) {
                soundSlots[kind - 0x1B].active = 0;
            } else {
                jobs[kind - 0x25].job = 0;
                jobs[kind - 0x25].counter = 0;
                soundSlots[kind - 0x25].active = 0;
                soundSlots[kind - 0x25].counter = 0;
            }
        }
    }

    /* the level part (the common tail of the original) */
    if (entry.level > 0) {
        level = static_cast<uint8_t>(entry.level);
        levelLimit = entry.levelLimit;
        levelCounter = 0;
        cycle = 0;
        word168 = entry.word14;
        word16A = entry.word16;
        levelFlags = entry.levelFlags;
        if (entry.levelFlags != 0) {
            nextLimit = entry.levelLimit;
            level = static_cast<uint8_t>(level - 1);
            levelLimit = static_cast<uint8_t>(S4R_GfxResourceFrames(resources::CGfxManager::Current(), level));
        }
        extraSoundId = entry.extraSoundId;
        extraTrigger = entry.extraTrigger;
        extraChance = entry.extraChance;
    }
}

/* 0x41CEC0 (thiscall; ret 0): virtual slot 9, empty */
void IBuildingRole::NoOpSlot9()
{
}

/* 0x41CED0 (thiscall; ret 0): virtual slot 12, empty */
void IBuildingRole::NoOpSlot12()
{
}

/* 0x41CEE0 (thiscall, one argument; ret 4): virtual slot 15, returns false */
bool IBuildingRole::ReturnFalse(int unused)
{
    (void)unused;
    return false;
}

/* 0x41CEF0 (thiscall, one argument; ret 4): virtual slot 16, calls the role's slot 14 with the value */
void IBuildingRole::ForwardSlot14(int value)
{
    ((void (CC_THISCALL *)(void *, int))VFUNC(this, 14))(this, value);
}

/* 0x41CF80 (thiscall, two arguments; ret 8): virtual slot 18, empty */
void IBuildingRole::NoOpSlot18(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x41CF90 (thiscall, two arguments; ret 8): virtual slot 19, calls the role's slot 18 with (a, 0), returns true */
bool IBuildingRole::ForwardSlot18(int a, int b)
{
    (void)b;
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(this, 18))(this, a, 0);
    return true;
}

/* 0x41CF00 (thiscall, one argument, unused; ret 4): virtual slot 21, calls the role's slot 20 with the target id */
void IBuildingRole::ForwardSlot20(int unused)
{
    (void)unused;
    ((void (CC_THISCALL *)(void *, int))VFUNC(this, 20))(this, (int)targetId);
}

/* 0x42A680 (thiscall, one argument; ret 4): virtual slot 29, empty */
void IBuildingRole::NoOpSlot29(int unused)
{
    (void)unused;
}

/* 0x41CF10 (thiscall, two arguments; ret 8): virtual slot 31, empty */
void IBuildingRole::NoOpSlot31(int a, int b)
{
    (void)a;
    (void)b;
}

}
}

/* the hook entries (thiscall; a forwarding call ends with its own ret, the barrier keeps the compiler from a jmp) */

CC_THISCALL game::roles::IBuildingRole *S4R_IBuildingRole_ScalarDeleting(game::roles::IBuildingRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x41E7C0 (thiscall, no arguments; ret 0): the constructor body of the interface, which stores the vptr only */
void game::roles::IBuildingRole::SetVtableOnly()
{
    StoreVtable<game::roles::IBuildingRole::kVtable>(this);
}

CC_THISCALL void S4R_IBuildingRole_SetVtableOnly(game::roles::IBuildingRole *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IBuildingRole_Dump(game::roles::IBuildingRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::IBuildingRole *S4R_IBuildingRole_LoadFromStream(game::roles::IBuildingRole *self, void *stream)
{
    auto result = self->LoadFromStream(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook entry of IBuildingRole::BaseInit (0x42A160, thiscall, one stack argument; ret 4) */
uint32_t CC_THISCALL S4R_IBuildingRole_BaseInit(game::roles::IBuildingRole *self, game::simulation::ObjectBase *object)
{
    const uint32_t result = self->BaseInit(object);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_IBuildingRole_BaseStep(game::roles::IBuildingRole *self, game::simulation::CBuilding *building)
{
    self->BaseStep(building);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IBuildingRole_Init(game::roles::IBuildingRole *self, int unused)
{
    (void)unused; /* the original never reads the argument */
    self->Init();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_IBuildingRole_ScaledCount(game::roles::IBuildingRole *self, int n)
{
    (void)self;
    int r = game::roles::IBuildingRole::ScaledCount(n);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_IBuildingRole_NoOpSlot9(game::roles::IBuildingRole *self)
{
    self->NoOpSlot9();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IBuildingRole_NoOpSlot12(game::roles::IBuildingRole *self)
{
    self->NoOpSlot12();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_IBuildingRole_ReturnFalse(game::roles::IBuildingRole *self, int unused)
{
    bool r = self->ReturnFalse(unused);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_IBuildingRole_ForwardSlot14(game::roles::IBuildingRole *self, int value)
{
    self->ForwardSlot14(value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IBuildingRole_NoOpSlot18(game::roles::IBuildingRole *self, int a, int b)
{
    self->NoOpSlot18(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_IBuildingRole_ForwardSlot18(game::roles::IBuildingRole *self, int a, int b)
{
    bool r = self->ForwardSlot18(a, b);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_IBuildingRole_ForwardSlot20(game::roles::IBuildingRole *self, int unused)
{
    self->ForwardSlot20(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IBuildingRole_NoOpSlot29(game::roles::IBuildingRole *self, int unused)
{
    self->NoOpSlot29(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IBuildingRole_NoOpSlot31(game::roles::IBuildingRole *self, int a, int b)
{
    self->NoOpSlot31(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_IBuildingRole_AcquireTarget(game::roles::IBuildingRole *self, game::simulation::CBuilding *building)
{
    bool r = self->AcquireTarget(building);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_IBuildingRole_ReleaseTarget(game::roles::IBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->ReleaseTarget(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IBuildingRole_DepositGoods(game::roles::IBuildingRole *self, game::simulation::CBuilding *building)
{
    self->DepositGoods(building);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_IBuildingRole_BaseSlot8(game::roles::IBuildingRole *self)
{
    self->BaseSlot8();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_IBuildingRole_SearchCandidate(game::roles::IBuildingRole *self, game::simulation::CBuilding *building, int n)
{
    bool r = self->SearchCandidate(building, n);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

/* 0x429930 (thiscall, the draw record pointer and the player; ret 8): the hook entry of StoreBaseImages */
void CC_THISCALL S4R_IBuildingRole_StoreBaseImages(game::roles::IBuildingRole *self, game::simulation::DrawRecord *record, uint32_t player)
{
    self->StoreBaseImages(*record, player);
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_THISCALL S4R_IBuildingRole_LoadSoundSlots(game::roles::IBuildingRole *self)
{
    return self->LoadSoundSlots();
}

void CC_THISCALL S4R_IBuildingRole_ApplyKind(game::roles::IBuildingRole *self, int kind)
{
    self->ApplyKind(kind);
}
