/* CWorkshopBuildingRole.cpp - CWorkshopBuildingRole (CWorkshopBuildingRole.hpp): 0x442980 (slot 2, the scalar deleting
   destructor), 0x4429A0 (its body), 0x442950 (slot 0), 0x442960 (slot 10), 0x443100 (slot 17), 0x442970 (slot 23),
   0x442940 (slot 28), 0x442B40 (slot 1, the dump), 0x443630 (slot 5), 0x443370 (AdjustField194), 0x4439C0 (ReleaseHolder),
   0x4428D0 (the constructor, Construct) and 0x442D40 (ResetState, also used by slot 6).
   Not rebuilt: see the header. */
#include "game/simulation/OwnerTables.hpp"
#include "game/objects/CBuilding.hpp"
#include "util/PointAcceptedForKind.hpp"
#include "CInputProcessor.hpp"
#include "s4.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CWorkshopBuildingRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CPile.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/info/CVehicleProductionInfo.hpp"
#include "game/objects/CVehicle.hpp"
#include "engine/IEventEngine.hpp"
#include "game/simulation/CLogic.hpp"
#include "resources/CGfxManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/CPlayerManager.hpp"
#include "game/info/CAddVehicleBarInfo.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/objects/VehicleTypeData.hpp"

using game::simulation::ObjectFlags;

/* game globals and original functions */
#define WORKSHOP_KIND          5                                        /* the kind number of the workshop (slot 28) */

namespace game {
namespace roles {
namespace buildings {

// BEGIN exe table kField194Kinds
/* exe 0x629460: the kinds of the five field-194 bytes, indexed by the kind cursor */
static constexpr uint32_t kField194Kinds[5] = {
    0x00000001u, 0x00000002u, 0x00000003u, 0x00000004u,
    0x00000005u,
};
// END exe table kField194Kinds

// BEGIN exe table kKeyIndexPairs
/* exe 0x629408: (key, index) pairs; the walk stops at the pair with key 0 (entry 5) */
static constexpr uint32_t kKeyIndexPairs[12] = {
    0x00000001u, 0x00000000u, 0x00000002u, 0x00000001u,
    0x00000003u, 0x00000002u, 0x00000004u, 0x00000003u,
    0x00000005u, 0x00000004u, 0x00000000u, 0xFFFFFFFFu,
};
// END exe table kKeyIndexPairs

// BEGIN exe table kFillKeysType17
/* exe 0x62944C: the three keys of the fill for building type 0x17 */
static constexpr uint32_t kFillKeysType17[3] = {
    0x00000004u, 0x00000005u, 0x00000000u,
};
// END exe table kFillKeysType17

// BEGIN exe table kFillKeysOther
/* exe 0x629438: the three keys of the fill for the other building types */
static constexpr uint32_t kFillKeysOther[3] = {
    0x00000001u, 0x00000002u, 0x00000003u,
};
// END exe table kFillKeysOther

/* 0x4435D0 (thiscall, no stack arguments; ret 0; returns al): true when one of the five bytes of kindShares is not zero. */
bool CWorkshopBuildingRole::AnyField194Set()
{
    for (int32_t i = 0; i < 5; ++i) {
        if (kindShares[i] != 0)
            return true;
    }
    return false;
}

/* 0x443400 (thiscall, no stack arguments; ret 0; returns al): the round robin over kindShares, from the index in kindCursor (mod 5). The
   first nonzero byte, at index, sets currentKind to the table 0x629460 entry at index (1 to 5), moves kindCursor to the index after it and
   returns true. When no byte is nonzero, currentKind becomes 0 and the answer is false (kindCursor is kept). */
bool CWorkshopBuildingRole::TakeNextField194Kind()
{
    uint32_t index = kindCursor % 5u;
    for (int32_t i = 0; i < 5; ++i) {
        if (kindShares[index] != 0) {
            currentKind = static_cast<uint8_t>(kField194Kinds[index]);
            index = (index + 1) % 5u;
            kindCursor = static_cast<uint8_t>(index);
            return true;
        }
        index = (index + 1) % 5u;
    }
    currentKind = 0;
    return false;
}

/* 0x4434B0 (thiscall, two stack arguments after the object: the x and y pointers; ret 0xC; void): the footprint point of the object.
   The signed bytes +0x2A and +0x2B of tableEntry are added to the object's cell x (unsigned low word of pos) and cell y (signed high
   word of pos). */
void CWorkshopBuildingRole::FootprintPoint(game::simulation::ObjectBase *obj, int32_t *x, int32_t *y)
{
    const int32_t dx = static_cast<int8_t>(static_cast<uint8_t *>(tableEntry)[0x2A]);
    const int32_t dy = static_cast<int8_t>(static_cast<uint8_t *>(tableEntry)[0x2B]);
    *x = dx + obj->pos.X();
    *y = dy + obj->pos.Y();
}

/* 0x443460 (thiscall, two stack arguments: the object and the index; ret 8; returns al): false for an index below 1 or from 6 on.
   Else the footprint point goes to the pool at 0x731EF8 (0x46C1F0; it takes the point and the index as three stack arguments and
   ignores ecx); the low byte of its answer is the result. */
uint8_t CWorkshopBuildingRole::CheckPoolPosition(game::simulation::ObjectBase *obj, int32_t index)
{
    if (index < 1 || index >= 6)
        return 0;
    int32_t x = 0;
    int32_t y = 0;
    FootprintPoint(obj, &x, &y);
    return util::PointAcceptedForKind(static_cast<uint32_t>(x), static_cast<uint32_t>(y), static_cast<uint32_t>(index));
}

/* 0x4434F0 (stdcall, one stack argument: the object; ret 4; returns eax): the product kind of the building, from its type (+0x44,
   the building type less 0x3A). Two tables: the class of each type (the byte table at 0x443564, types 0x3A to 0x4D) and the result of
   each class (the jump table at 0x443544: class 0 gives 4, class 1 gives -1, 2 gives 5, 3 gives 1, 4 gives 2, 5 gives 0, 6 gives 3,
   7 gives 2). A type outside 0x3A to 0x4D gives 2. */
int32_t CWorkshopBuildingRole::ProductKindOfBuilding(game::simulation::ObjectBase *obj)
{
    static const uint8_t kClassOfType[20] = {0, 1, 2, 3, 1, 4, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 5, 6};
    static const int32_t kResultOfClass[8] = {4, -1, 5, 1, 2, 0, 3, 2};
    const uint32_t k = static_cast<uint32_t>(static_cast<game::simulation::CBuilding *>(obj)->buildingType) - 0x3Au;
    if (k > 0x13u)
        return 2;
    return kResultOfClass[kClassOfType[k]];
}

/* 0x443110 (thiscall, one argument: the object; ret 4): virtual slot 3, the state machine. The EH frame of the original (fs:[0],
   handler 0x5B3148, no catch block) is not reproduced: it only unwinds plain locals. Selected objects get slot 22 with the flag 1
   first. The states (the byte +0x04 of the role):
   1: slot 30 (obj): true makes the state 3, false registers the object with 0x1F.
   2: byte +0x05 is compared (unsigned) with the entry's byte +0x1E0: above it, +0x05 = 0, the state 3 and RegisterForLogicUpdate(1);
      else +0x05 is incremented and RegisterForLogicUpdate(0x0E).
   3: needs byte +0x1D and the object's Working flag, else 0x1F. Then:
      holderId == 0 (no producer yet): 0x443400 (the role's check) and 0x443460 (obj, currentKind) must pass, else 0x1F. The out pair
         (0x4434B0 on obj) and the kind of the object (0x4434F0, stdcall) go to 0x46BD00 (ecx 0x731EF8; the pair, the player, currentKind,
         the kind and 1) which gives a 16-bit id into holderId. When it is zero, 0x1F. Else 0x443370 (currentKind, -1), then 0x1F.
      holderId != 0: for each of the entry's count (signed byte +0x39) kinds (signed byte at +0x3E + 16 * i): the holder (holderId)
         must have IsCounterPending(kind); the id of the kind (slot 14) gives a building whose byte +0x45 is above its byte +0x46 (unsigned):
         then the target gets slot 20 {4, 0, 0, the byte at +0x2C4 + i, holderId} and slot 18 (obj, 1) runs, and the step ends.
         After the loop: when the holder has no bit 0x1000000, holderId = 0; then 0x1F.
   Other values of the switch do nothing. */
void game::roles::buildings::CWorkshopBuildingRole::Step(game::simulation::ObjectBase *obj)
{
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 1);

    switch (active) {
    case 1:
        if (AcquireTarget(static_cast<game::simulation::CBuilding *>(obj)))
            active = 3;
        else
            obj->RegisterForLogicUpdate(0x1F);
        return;
    case 2: {
        const uint8_t limit = reinterpret_cast<const uint8_t *>(tableEntry)[0x1E0];
        if (flag05 > limit) {
            flag05 = 0;
            active = 3;
            obj->RegisterForLogicUpdate(1);
        } else {
            flag05 = static_cast<uint8_t>(flag05 + 1);
            obj->RegisterForLogicUpdate(0x0E);
        }
        return;
    }
    case 3:
        break;
    default:
        return;
    }

    if (hasTarget == 0 || !obj->HasFlag(ObjectFlags::Working)) {
        obj->RegisterForLogicUpdate(0x1F);
        return;
    }

    if (holderId == 0) {
        if (!TakeNextField194Kind()) {
            obj->RegisterForLogicUpdate(0x1F);
            return;
        }
        if (!CheckPoolPosition(obj, currentKind)) {
            obj->RegisterForLogicUpdate(0x1F);
            return;
        }
        int32_t a = 0;
        int32_t b = 0;
        FootprintPoint(obj, &a, &b);
        const uint32_t kind = static_cast<uint32_t>(ProductKindOfBuilding(obj));
        const uint32_t player = obj->Player();
        const uint16_t result = reinterpret_cast<uint16_t (CC_THISCALL *)(void *, int32_t, int32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(
            0x0046BD00u)(static_cast<void *>(&game::simulation::OwnerTables::Instance()), a, b, player, currentKind, kind, 1u);
        holderId = result;
        if (result != 0)
            AdjustField194(currentKind, -1);
        obj->RegisterForLogicUpdate(0x1F);
        return;
    }

    const uint8_t *entry = reinterpret_cast<const uint8_t *>(tableEntry);
    const int32_t count = static_cast<int8_t>(entry[0x39]);
    for (int32_t i = 0; i < count; ++i) {
        const uint32_t kind = static_cast<uint32_t>(static_cast<int8_t>(entry[0x3E + 16 * i]));
        game::simulation::ObjectBase *holder = game::simulation::CObjectList::Instance()[holderId];
        if (!static_cast<game::simulation::CVehicle *>(holder)->IsCounterPending(kind))
            continue;
        const uint32_t id = CallSlot14(kind);
        auto *building = static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[id]);
        if (static_cast<uint8_t>(building->byte45) > static_cast<uint8_t>(building->word46)) {
            const uint8_t dataByte = (*reinterpret_cast<const uint8_t *const *>(entry + 0x2C4))[i];   /* +0x2C4: a pointer to the values */
            game::tasks::CEntityEvent event(4, 0, 0, dataByte, holderId);
            game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
            target->CallPostEvent(&event);
            CallSlot18(obj, 1);
            return;
        }
    }

    if (!game::simulation::CObjectList::Instance()[holderId]->HasFlag(ObjectFlags::UnderConstruction))
        holderId = 0;
    obj->RegisterForLogicUpdate(0x1F);
}

/* 0x443630 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The base step (slot 4) on the
   object; the building image (0x586370, the job counters at +0x4C; the job is the object's byte +0x44, whose meaning is not
   known); the group record's byte (the table 0x7D19C4) at out+0x2CB; the level image (StoreLevelImage, when the level is not
   zero); the base's 0x429930; when the role's byte +0x1D is 1, the record 0x4544B0 for the target (targetId) at
   out+0xC8 + 16 * (the signed byte +0x1DC of the table entry); then the listed ids (the vector begin and end), one record each
   at out+0x218. */
void game::roles::buildings::CWorkshopBuildingRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    RunBaseStep(building);
    StoreBuildingImage(building, record, building.buildingType);   /* the byte +0x44, not the word +0x0C */
    const uint32_t player = building.Player();
    StorePlayerColour(record, player);
    StoreLevelImage(record);
    StoreBaseImages(record, player);
    if (hasTarget == 1) /* the table entry is read only then; its signed byte +0x1DC picks the place */
        StoreTargetImage(*(record.targets + static_cast<int8_t>(reinterpret_cast<const uint8_t *>(tableEntry)[0x1DC])));
    game::simulation::DrawRecord::PileImage *next = record.piles;
    AddListedRecords(ids, idsEnd, next);
}

/* 0x4429A0 (thiscall, no arguments; ret 0): the destructor body */
CWorkshopBuildingRole::~CWorkshopBuildingRole()
{
    CALL_OPERATOR_DELETE((void *)ids);
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
}

/* 0x442980 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2 */
game::roles::IBuildingRole *CWorkshopBuildingRole::ScalarDeleting(unsigned flags)
{
    this->CWorkshopBuildingRole::~CWorkshopBuildingRole();
    if (flags & 1)
        CALL_OPERATOR_DELETE((void *)this);
    return this;
}

/* 0x4428D0 (thiscall, no arguments; ret 0; returns this): the constructor. See the header. The original's SEH frame has
   states -1 (base constructor), 0 and 1; nothing after the base constructor can throw, so no unwind action is kept. */
CWorkshopBuildingRole::CWorkshopBuildingRole(Created created)
    : IBuildingRole(created)
{
    idsAllocator = 0; /* the original stores an uninitialized stack byte here; the allocator byte is not read (see the header) */
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    ResetState();
}

/* 0x4429E0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor, see the header. The order of the
   original's reads: version (must be 1), short to +0x17D, short to +0x17C, word +0x17E, dword +0x180, count and the words of the id
   vector, count again and the shorts into kindShares (low bytes, no bound check: the original's write runs on past the five bytes). */
CWorkshopBuildingRole *CWorkshopBuildingRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadFromStream(stream);

    idsAllocator = 0; /* the original stores an uninitialized argument byte here (the allocator); it is never read */
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    msvc6::UnwindGuard onIds([this] {
        CALL_OPERATOR_DELETE((void *)ids);
        ids = nullptr;
        idsEnd = nullptr;
        idsCap = nullptr;
    });

    uint32_t version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();

    short value = 0;
    stream >> (&value);
    kindCursor = static_cast<uint8_t>(value);
    stream >> (&value);
    currentKind = static_cast<uint8_t>(value);
    stream >> (&holderId);

    uint32_t dword = 0;
    stream >> (&dword);
    field180 = static_cast<int32_t>(dword);

    uint32_t count = 0;
    stream >> (&count);
    for (uint32_t i = 0; i < count; ++i) {
        uint16_t id = 0;
        stream >> (&id);
        InsertOneWord(&idsAllocator, idsEnd, id);
    }

    stream >> (&count);
    uint8_t *bytes = kindShares; /* bug of the original kept: it writes at +0x194 + i with no bound check on the count read from the stream */
    for (uint32_t i = 0; i < count; ++i) {
        short low = 0;
        stream >> (&low);
        bytes[i] = static_cast<uint8_t>(low);
    }

    onIds.Dismiss();
    return this;
}

/* 0x442D40 (thiscall, no arguments; ret 0): the reset of the state, see the header. The id copy loop of the original
   copies from the end to the end (nothing), then the end becomes the begin. */
void CWorkshopBuildingRole::ResetState()
{
    currentKind = 0;
    kindCursor = 0;
    holderId = 0;
    field180 = 0;
    idsEnd = ids;
    for (uint8_t &b : kindShares)
        b = 0;
}

/* 0x442950 (thiscall, no arguments; ret 0): virtual slot 0 */
int CWorkshopBuildingRole::TypeId()
{
    return CWorkshopBuildingRole::GlobalTypeId();
}

/* 0x442960 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CWorkshopBuildingRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x443100 (thiscall, one argument; ret 4): virtual slot 17 */
void CWorkshopBuildingRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x442970 (thiscall, two arguments; ret 8): virtual slot 23 */
void CWorkshopBuildingRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x442B40 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump is IBuildingRole::Dump (0x429070);
   then " 1 ", the byte +0x17D, the byte +0x17C, the word +0x17E, the dword +0x180 (unsigned), the id vector (begin +0x188, end +0x18C:
   its count, unsigned, (end - begin) / 2, 0 for a null begin, and its values), " 5 " and the five bytes at +0x194. */
void CWorkshopBuildingRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (int)kindCursor << (char)(' ');
    s << (char)(' ') << (int)currentKind << (char)(' ');
    s << (char)(' ') << (unsigned short)holderId << (char)(' ');
    s << (char)(' ') << (unsigned)field180 << (char)(' ');
    int32_t n = ids ? (int32_t)(idsEnd - ids) : 0;
    s << (char)(' ') << (unsigned)n << (char)(' ');
    for (int32_t i = 0; i < n; i++)
        s << (char)(' ') << (unsigned short)ids[i] << (char)(' ');
    s << (char)(' ') << (unsigned)(5) << (char)(' ');
    for (int i = 0; i < 5; i++)
        s << (char)(' ') << (int)kindShares[i] << (char)(' ');
}

/* 0x442940 (thiscall, no arguments; ret 0): virtual slot 28 */
int CWorkshopBuildingRole::KindSlot28()
{
    return WORKSHOP_KIND;
}

/* 0x442CB0 (thiscall, one argument: the object; ret 4): virtual slot 7, the table entry setter. */
void CWorkshopBuildingRole::SetTableEntry(game::simulation::ObjectBase *obj)
{
    const game::RaceKind kind = obj->Race();
    const uint32_t job = static_cast<game::simulation::CBuilding *>(obj)->buildingType;
    const uint32_t index = 83u * static_cast<unsigned>(kind) + job;
    uint8_t *entry = game::roles::buildings::BuildingTypeEntry(index);
    tableEntry = const_cast<uint8_t *>(entry);
    if (entry[6] == 0)
        return;
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(&obj->pos);
    const int32_t x = (int32_t)(pos & 0xFFFFu);
    const int32_t y = (int32_t)pos >> 16;
    const int32_t cell = (y + (int8_t)entry[0x2B]) * game::map::Landscape::Get().Size() + (int8_t)entry[0x2A] + x;
    uint16_t *cells = game::map::Landscape::Get().ShipWords();
    if (cells[cell] < 0xC000)
        return;
    if (game::simulation::CBuilding::IsTypeGroupB(job) == false)
        return;
    reinterpret_cast<uint8_t *>(game::map::Landscape::Get().ShipWords())[cell * 2 + 1] |= 0x10;
}

/* 0x443950 (thiscall, no arguments; ret 0): virtual slot 11. A set id (+0x17E) is released: the object of that id gets the
   message (type 0x3E, subtype 3, its position, three zeros) on the logic object's sub-object (virtual slot 4), 0x46C350 releases
   the id from the table at 0x731EF8, and +0x17E is cleared. Returns true. */
bool CWorkshopBuildingRole::Slot11()
{
    const uint16_t id = holderId;
    if (id != 0) {
        void *logic = game::simulation::CLogic::Current();
        void *sub = *(void **)((uint8_t *)logic + 0x24);
        const game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[id];
        const uint32_t pos = static_cast<uint32_t>(static_cast<int>(target->pos));
        const int x = (int)(pos & 0xFFFFu);
        const int y = (int)pos >> 16;
        ((void (CC_THISCALL *)(void *, int, int, int, int, int, int, int))VFUNC(sub, 4))(sub, 0x3E, 3, x, y, 0, 0, 0);
        S4R_CInputProcessor_RemoveAndKill46C350(static_cast<unsigned>(id)); /* 0x46C350 (its ecx, 0x731EF8, is not read) */
        holderId = 0;
    }
    return true;
}

/* the id walk of slots 14, 15 and 16: the vector entries, in order; the object of each id is in the table, and its slot 15
   (no arguments) gives the value that the key is compared with */
static inline int32_t WorkshopSlot15Of(game::simulation::ObjectBase *obj)
{
    void **vt = *reinterpret_cast<void ***>(obj);
    return ((int32_t (CC_THISCALL *)(void *))vt[15])(obj);
}

/* 0x443770 (thiscall, one argument: the key; ret 4): virtual slot 14. */
uint32_t CWorkshopBuildingRole::FindIdWhereValue(int key)
{
    if (ids == nullptr)
        return 0;
    const uint32_t count = (uint32_t)(idsEnd - ids);
    for (uint32_t i = 0; i < count; ++i) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[ids[i]];
        if (WorkshopSlot15Of(object) == key)
            return ids[i];
    }
    return 0;
}

/* 0x4437D0 (thiscall, one argument: the key; ret 4): virtual slot 15. */
bool CWorkshopBuildingRole::HasIdWhereValue(int key)
{
    if (ids == nullptr)
        return false;
    const uint32_t count = (uint32_t)(idsEnd - ids);
    for (uint32_t i = 0; i < count; ++i) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[ids[i]];
        if (WorkshopSlot15Of(object) == key)
            return true;
    }
    return false;
}

/* 0x443820 (thiscall, one argument: the key; ret 4): virtual slot 16. The byte +0x45 and the byte +0x47 of the object (both
   unsigned, their sum is compared with 8; the names of the two bytes are not known yet). */
uint32_t CWorkshopBuildingRole::FindIdWhereValueAndByteSum(int key)
{
    if (ids == nullptr)
        return 0;
    const uint32_t count = (uint32_t)(idsEnd - ids);
    for (uint32_t i = 0; i < count; ++i) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[ids[i]];
        if (WorkshopSlot15Of(object) != key)
            continue;
        const game::simulation::CPile *pile = static_cast<const game::simulation::CPile *>(object);
        const uint32_t sum = (uint32_t)pile->reservedRoomCount + (uint32_t)pile->amountByte;
        if (sum < game::simulation::CPile::kCapacity)
            return ids[i];
    }
    return 0;
}

/* 0x4438F0 (thiscall, two arguments: an unused int, the flag; ret 8; void): virtual slot 18. The loop reads the vector's
   count and begin again on every pass; the same values, so it is read once here. */
void CWorkshopBuildingRole::SetIdsFlag10(int unused, uint8_t set)
{
    (void)unused;
    if (ids == nullptr)
        return;
    /* the original compares the index unsigned (cmp edx, ebp; jae): an end before the begin gives a huge count */
    const uint32_t count = (uint32_t)(idsEnd - ids);
    for (uint32_t i = 0; i < count; i++) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[ids[i]];
        if (set != 0)
            object->AddFlag(ObjectFlags::Marked);
        else
            object->RemoveFlag(ObjectFlags::Marked);
    }
}

/* the answers of slot 22 for each listed object, two bytes each from the record's +0x14: the slot 15 value, then the slot 10 value */
struct WorkshopAnswer {
    uint8_t slot15;
    uint8_t slot10;
};

/* the info record CVehicleProductionInfo (0x794698, 0x28 bytes) as slot 22 fills it; the global is read through Instance() */
struct WorkshopProductionRecord {
    const void *vtable;                   /* +0x00: the record's vtable (set by the game, not written here) */
    uint32_t    mode;                     /* +0x04: 9 */
    uint8_t     objectType;               /* +0x08: the low byte of the object's type (word +0x0C) */
    uint8_t     race;                     /* +0x09: the object's race (ObjectBase::Race) */
    uint8_t     roleFlag;                 /* +0x0A: the role's byte +0x1D */
    uint8_t     one;                      /* +0x0B: 1 */
    uint8_t     selected;                 /* +0x0C: 1 when the object's flag 0x1000 is set */
    uint8_t     zero;                     /* +0x0D: 0 */
    uint8_t     unwritten;                /* +0x0E: not written by this code (cleared by the record's Reset) */
    uint8_t     countUnderConstruction;   /* +0x0F: CountOf(player, type, mode 0) */
    uint8_t     countFinished;            /* +0x10: CountOf(player, type, mode 1) */
    uint8_t     tableByte;                /* +0x11: the table entry's byte +0x1DE, when the role's byte +0x1D is not 0 */
    uint8_t     pad12[0x14 - 0x12];
    uint8_t     answerBytes[0x20 - 0x14]; /* +0x14: the WorkshopAnswer pairs, one per listed id */
    uint32_t    progress;                 /* +0x20: CVehicle::UpdateProgress of the object of word +0x17E */
    uint32_t    roleByte17C;              /* +0x24: the role's byte +0x17C, when the object of +0x17E was found */
};
static_assert(sizeof(WorkshopProductionRecord) == 0x28, "CVehicleProductionInfo is 0x28 bytes");
static_assert(offsetof(WorkshopProductionRecord, progress) == 0x20, "progress");

/* the virtual slot 10 of an object, as the byte the original stores (al) */
static uint8_t WorkshopSlot10Of(game::simulation::ObjectBase *obj)
{
    void **vt = *reinterpret_cast<void ***>(obj);
    return ((uint8_t (CC_THISCALL *)(void *))vt[10])(obj);
}

/* the number of entries of an id vector: (end - begin) / 2 as a signed shift, compared unsigned by the callers */
static uint32_t WorkshopIdCount(const uint16_t *begin, const uint16_t *end)
{
    const int32_t bytes = static_cast<int32_t>(reinterpret_cast<uintptr_t>(end) - reinterpret_cast<uintptr_t>(begin));
    return static_cast<uint32_t>(bytes >> 1);
}

/* 0x443BA0 (thiscall, two arguments: the object and the flag; ret 8): virtual slot 22. The original's EH frame is not reproduced: its
   only unwind action destroys the local CEvn_Event, which the normal path never destroys (the event is a plain value here). The
   record CVehicleProductionInfo (0x794698) is reset (CInfoExchange::Reset) and filled: the object's type, race, the role's byte +0x1D,
   the flag 0x1000 of the object, the building counts of 0x4261D0 (player, type; mode 0 and mode 1), and the table byte when +0x1D is set.
   Then each listed id gets its answers (slot 15, then slot 10). When the id of word +0x17E is not above the peak id, the object of it
   gives the walk progress (CVehicle::UpdateProgress, 0x46A990) and the role's byte +0x17C is stored. The event 0x25C (flag not 0) or
   0x25A (flag 0) with the record's address as lParam goes to the event engine. */
void game::roles::buildings::CWorkshopBuildingRole::Slot22(game::simulation::ObjectBase *obj, uint8_t flag)
{
    game::info::CVehicleProductionInfo &record = game::info::CVehicleProductionInfo::Instance();
    record.Reset();
    WorkshopProductionRecord &info = *reinterpret_cast<WorkshopProductionRecord *>(&record);
    info.mode = 9;
    info.objectType = static_cast<uint8_t>(obj->type);
    info.race = static_cast<uint8_t>(obj->Race());
    info.roleFlag = hasTarget;
    info.one = 1;
    info.selected = obj->HasFlag(ObjectFlags::Working) ? 1 : 0;
    info.zero = 0;
    game::buildings::CBuildingLists &lists = game::buildings::CBuildingLists::Instance();
    const int player = static_cast<int>(obj->Player());
    info.countUnderConstruction = static_cast<uint8_t>(lists.CountOf(player, obj->type, 0));
    info.countFinished = static_cast<uint8_t>(lists.CountOf(player, obj->type, 1));
    if (hasTarget != 0)
        info.tableByte = reinterpret_cast<const uint8_t *>(tableEntry)[0x1DE];

    WorkshopAnswer *answers = reinterpret_cast<WorkshopAnswer *>(info.answerBytes);
    for (uint32_t i = 0; ids != nullptr && i < WorkshopIdCount(ids, idsEnd); ++i) {
        /* the original looks the object up again for the second call; the list is read again each time as well */
        answers[i].slot10 = WorkshopSlot10Of(game::simulation::CObjectList::Instance()[ids[i]]);
        answers[i].slot15 = static_cast<uint8_t>(WorkshopSlot15Of(game::simulation::CObjectList::Instance()[ids[i]]));
    }

    const uint16_t id = holderId;
    if (id != 0 && static_cast<uint32_t>(id) <= static_cast<uint32_t>(game::simulation::CObjectList::PeakId())) {
        game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[id];
        info.progress = static_cast<uint32_t>(static_cast<game::simulation::CVehicle *>(target)->UpdateProgress());
        info.roleByte17C = currentKind;
    }

    engine::CEvn_Event ev(flag != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(&record)));
    engine::IEventEngine::Current()->SendAMessage(ev);
}

}
}
}

/* the hook thunks end in their own ret N (a forwarding call is followed by the barrier, so no tail jump is made) */
CC_THISCALL game::roles::IBuildingRole *S4R_CWorkshopBuildingRole_ScalarDeleting(game::roles::buildings::CWorkshopBuildingRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CWorkshopBuildingRole_DestructorBody(game::roles::buildings::CWorkshopBuildingRole *self)
{
    self->game::roles::buildings::CWorkshopBuildingRole::~CWorkshopBuildingRole();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CWorkshopBuildingRole_TypeId(game::roles::buildings::CWorkshopBuildingRole *self)
{
    int r = self->game::roles::buildings::CWorkshopBuildingRole::TypeId();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL uint8_t S4R_CWorkshopBuildingRole_ReturnTrueSlot10(game::roles::buildings::CWorkshopBuildingRole *self)
{
    bool r = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

/* 0x442DB0 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the workshop. The base init (0x42A160); the
   list of ids is cleared (the reset of 0x442D40); then, for each item of the type entry (the count at +0x39, items of 16 bytes from
   +0x3C), a pile is created at the object's cell plus the item's offsets (CPileManager::Create), the pile gets the role's owner id
   (0x41A400, the role's ownerId, not the object's id), it is hidden when the item's byte +0x41 is 1, and its id joins the id list.
   Then the object is registered for the logic update with 2; when selected, slot 22 runs. Last, the object's point +0x50 is the
   position plus the entry's offsets, the role's fields are cleared (0x429A30), and the two cell maps get their marks (|= 7, |= 2). */
void game::roles::buildings::CWorkshopBuildingRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);
    ResetState();
    active = 1;

    const uint8_t *tbl = reinterpret_cast<const uint8_t *>(tableEntry);
    int32_t count = static_cast<int8_t>(tbl[0x39]);
    int32_t width = game::map::Landscape::Get().Size();
    for (int32_t i = 0; i < count; ++i) {
        const uint8_t *item = tbl + 16 * i;
        int32_t cell = static_cast<int32_t>(obj->CellIndex());
        int32_t x = cell % width;
        int32_t y = cell / width;
        int id = game::simulation::CPileManager::Instance()->Create(
            x + static_cast<int8_t>(item[0x3C]),
            y + static_cast<int8_t>(item[0x3D]),
            static_cast<uint8_t>(static_cast<int8_t>(item[0x3E])),
            0,
            static_cast<unsigned>(static_cast<int8_t>(item[0x3F])),
            static_cast<uint8_t>(static_cast<int8_t>(item[0x40])),
            static_cast<uint8_t>(static_cast<int8_t>(item[0x41])),
            static_cast<uint16_t>(*reinterpret_cast<const uint32_t *>(item + 0x44)),
            static_cast<uint16_t>(*reinterpret_cast<const uint32_t *>(item + 0x48)));
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[id];
        GivePileToOwner(pile, ownerId);
        if (item[0x41] == 1)
            pile->RemoveFlag(game::simulation::ObjectFlags::Visible);
        InsertOneWord(&idsAllocator, idsEnd, id); /* the vector starts at +0x184 (its allocator byte), as in the original */
    }

    obj->RegisterForLogicUpdate(2);
    if (obj->HasFlag(game::simulation::ObjectFlags::Selected))
        CallSlot22(obj, 0);

    game::simulation::CBuilding *building = static_cast<game::simulation::CBuilding *>(obj);
    uint32_t pos = *reinterpret_cast<const uint32_t *>(&obj->pos);
    building->point50 = static_cast<int32_t>(pos) + static_cast<int8_t>(tbl[0x2A])
                      + (static_cast<int32_t>(static_cast<int8_t>(tbl[0x2B])) << 16);
    S4R_RoleClearFields429A30(building->role);

    int32_t mark = building->CellOfPoint4C();
    game::map::Landscape::Get().StepFlags()[mark] |= 7;
    mark = building->CellOfPoint4C();
    game::map::Landscape::Get().CellFlags()[mark] |= 2;
}

CC_THISCALL void S4R_CWorkshopBuildingRole_Slot6(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CWorkshopBuildingRole_Step(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Step(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CWorkshopBuildingRole_StepAndDraw(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->game::roles::buildings::CWorkshopBuildingRole::StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CWorkshopBuildingRole_NoOpSlot17(game::roles::buildings::CWorkshopBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CWorkshopBuildingRole_NoOpSlot23(game::roles::buildings::CWorkshopBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::buildings::CWorkshopBuildingRole *S4R_CWorkshopBuildingRole_Construct(game::roles::buildings::CWorkshopBuildingRole *self)
{
    game::roles::buildings::CWorkshopBuildingRole *r = ::new (self) game::roles::buildings::CWorkshopBuildingRole(game::roles::IBuildingRole::Created{});
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CWorkshopBuildingRole_ResetState(game::roles::buildings::CWorkshopBuildingRole *self)
{
    self->ResetState();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CWorkshopBuildingRole_Dump(game::roles::buildings::CWorkshopBuildingRole *self, void *stream)
{
    self->game::roles::buildings::CWorkshopBuildingRole::Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CWorkshopBuildingRole_KindSlot28(game::roles::buildings::CWorkshopBuildingRole *self)
{
    int r = self->KindSlot28();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CWorkshopBuildingRole_SetTableEntry(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->SetTableEntry(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL bool S4R_CWorkshopBuildingRole_Slot11(game::roles::buildings::CWorkshopBuildingRole *self)
{
    auto result = self->Slot11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CWorkshopBuildingRole_FindIdWhereValue(game::roles::buildings::CWorkshopBuildingRole *self, int key)
{
    auto result = self->FindIdWhereValue(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CWorkshopBuildingRole_HasIdWhereValue(game::roles::buildings::CWorkshopBuildingRole *self, int key)
{
    auto result = self->HasIdWhereValue(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CWorkshopBuildingRole_FindIdWhereValueAndByteSum(game::roles::buildings::CWorkshopBuildingRole *self, int key)
{
    auto result = self->FindIdWhereValueAndByteSum(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CWorkshopBuildingRole_SetIdsFlag10(game::roles::buildings::CWorkshopBuildingRole *self, int unused, uint8_t set)
{
    self->SetIdsFlag10(unused, set);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CWorkshopBuildingRole_Slot22(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj, uint8_t flag)
{
    self->Slot22(obj, flag);
    S4R_NO_TAIL_JUMP();
}

/* 0x443370 (thiscall, two arguments: the key and the delta; ret 8; void; not virtual). The table walk and the byte rule are in the
   header comment. The table at 0x629408 has 8-byte entries (key, index); the byte is this + index + 0x194 (the index is not checked). */
void game::roles::buildings::CWorkshopBuildingRole::AdjustField194(uint32_t key, int32_t delta)
{
    const uint32_t *table = kKeyIndexPairs;
    uint32_t i = 0;
    if (table[0] != 0) {
        for (;;) {
            if (table[2 * i] == key)
                break;
            ++i;
            if (table[2 * i] == 0)
                break;
        }
    }
    if (table[2 * i] == 0xFFFFFFFFu)
        return;

    uint8_t *const cell = kindShares + static_cast<int32_t>(table[2 * i + 1]);
    const uint32_t b = *cell;
    if (delta == 0) {
        *cell = 0;
        return;
    }
    if (delta == 100) {
        *cell = 100;
        return;
    }
    if (b >= 100) {
        *cell = 100;
        return;
    }
    const int32_t sum = static_cast<int32_t>(b + static_cast<uint32_t>(delta));
    if (sum < 0) {
        *cell = 0;
        return;
    }
    if (sum >= 100) {
        *cell = 99;
        return;
    }
    *cell = static_cast<uint8_t>(sum);
}

/* 0x4439C0 (thiscall, no arguments; ret 0; not virtual). The same message and release as slot 11 (0x443950, above), but the owner gets
   RegisterForLogicUpdate(1) at the end, and nothing runs when the holder id is zero (the result is 0 then as well). The owner is read
   without a null check, as the original does. */
uint8_t game::roles::buildings::CWorkshopBuildingRole::ReleaseHolder()
{
    const uint16_t id = holderId;
    if (id == 0)
        return 0;
    void *logic = game::simulation::CLogic::Current();
    void *sub = *(void **)((uint8_t *)logic + 0x24);
    const game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[id];
    const uint32_t pos = static_cast<uint32_t>(static_cast<int>(target->pos));
    const int x = (int)(pos & 0xFFFFu);
    const int y = (int)pos >> 16;
    ((void (CC_THISCALL *)(void *, int, int, int, int, int, int, int))VFUNC(sub, 4))(sub, 0x3E, 3, x, y, 0, 0, 0);
    S4R_CInputProcessor_RemoveAndKill46C350(static_cast<unsigned>(id)); /* 0x46C350 (its ecx, 0x731EF8, is not read) */
    holderId = 0;
    game::simulation::ObjectBase *const owner = game::simulation::CObjectList::Instance()[ownerId];
    owner->RegisterForLogicUpdate(1);
    return 0;
}

/* 0x442F40 (thiscall, two arguments: the object and the target id; ret 8; returns true): virtual slot 19 (see the header) */
bool game::roles::buildings::CWorkshopBuildingRole::Slot19(game::simulation::ObjectBase *obj, uint32_t id)
{
    game::simulation::CSettler &settler = *static_cast<game::simulation::CSettler *>(game::simulation::CObjectList::Instance()[id]);
    NoteEnteredSettler(*this, *obj, id);
    HideEnteredSettler(settler);
    SetWalkTargetFromFootprint(settler, *static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[ownerId]));

    /* the holder field +0x17E: a vehicle without the flag 0x1000000 is released */
    if (holderId != 0) {
        game::simulation::ObjectBase *holder = game::simulation::CObjectList::Instance()[holderId];
        if (holder != nullptr
            && (holder->kind == game::simulation::ObjectKind::Vehicle || holder->kind == game::simulation::ObjectKind::VehicleAlt)
            && !holder->HasFlag(game::simulation::ObjectFlags::UnderConstruction)) {
            holderId = 0;
            currentKind = 0;
        }
    }
    /* AnyField194Set (0x4435D0): when it answers false, the AI manager gets the event (7, the player, the object id, 0) */
    if (!AnyField194Set())
        game::ai::CAIMain::Current()->Event(7, static_cast<int>(obj->Player()), static_cast<int>(obj->id), 0);
    StartEnteredWork(*this, *obj, tableEntry);
    CallSlot18(obj, 0);
    return true;
}

uint8_t CC_THISCALL S4R_CWorkshopBuildingRole_AnyField194Set(game::roles::buildings::CWorkshopBuildingRole *self)
{
    const uint8_t result = self->AnyField194Set() ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

uint8_t CC_THISCALL S4R_CWorkshopBuildingRole_TakeNextField194Kind(game::roles::buildings::CWorkshopBuildingRole *self)
{
    const uint8_t result = self->TakeNextField194Kind() ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CWorkshopBuildingRole_FootprintPoint(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj, int32_t *x, int32_t *y)
{
    self->FootprintPoint(obj, x, y);
    S4R_NO_TAIL_JUMP();
}

uint8_t CC_THISCALL S4R_CWorkshopBuildingRole_CheckPoolPosition(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj, int32_t index)
{
    const uint8_t result = self->CheckPoolPosition(obj, index);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_STDCALL S4R_CWorkshopBuildingRole_ProductKindOfBuilding(game::simulation::ObjectBase *obj)
{
    const int32_t result = game::roles::buildings::CWorkshopBuildingRole::ProductKindOfBuilding(obj);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint8_t CC_THISCALL S4R_CWorkshopBuildingRole_Slot19(game::roles::buildings::CWorkshopBuildingRole *self, game::simulation::ObjectBase *obj, uint32_t id)
{
    uint8_t result = self->Slot19(obj, id) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CWorkshopBuildingRole_AdjustField194(game::roles::buildings::CWorkshopBuildingRole *self, uint32_t key, int32_t delta)
{
    self->AdjustField194(key, delta);
    S4R_NO_TAIL_JUMP();
}

uint8_t CC_THISCALL S4R_CWorkshopBuildingRole_ReleaseHolder(game::roles::buildings::CWorkshopBuildingRole *self)
{
    uint8_t result = self->ReleaseHolder();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x443A40 (see the header). The workshop's byte is taken at the table entry's number (kindShares + i), not at the entry's index value as
   in AdjustField194. */
uint32_t game::roles::buildings::CWorkshopBuildingRole::FillVehicleBarInfo(game::info::CAddVehicleBarInfo &info, uint8_t flag)
{
    const uint32_t *const table = kKeyIndexPairs; /* (key, index) pairs */
    for (int i = 0; i < 3; ++i) {
        const game::simulation::ObjectBase *const building = game::simulation::CObjectList::Instance()[ownerId];
        const uint32_t key = building->type == 0x17 ? kFillKeysType17[i]
                                                    : kFillKeysOther[i];
        uint32_t n = 0;
        if (table[0] != 0) {
            for (;;) {
                if (table[2 * n] == key)
                    break;
                ++n;
                if (table[2 * n] == 0)
                    break;
            }
        }
        if (table[2 * n] == 0xFFFFFFFFu)
            continue;
        game::info::CAddVehicleBarInfo::Entry &entry = info.entries[i];
        entry.kind = static_cast<uint8_t>(key);
        entry.count = *(kindShares + n);
        if (key == 0)
            continue;
        const uint32_t index = key + 6u * static_cast<uint32_t>(game::CPlayerManager::Info(game::CPlayerManager::LocalPlayer()).race);
        const game::simulation::VehicleTypeData &type = game::simulation::VehicleTypeData::At(index);
        entry.boards = type.boards;
        entry.ironbars = type.ironbars;
    }

    info.kind = 0x11;
    engine::CEvn_Event event(flag != 0 ? engine::EvnEventType::kInfoSubPanelRefresh : engine::EvnEventType::kInfoSubPanelOpen, 0, static_cast<unsigned>(reinterpret_cast<uintptr_t>(&info)));
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    if (events == NULL)
        return 0;
    /* IEventEngine::SendAMessage, keeping the whole eax */
    return events->SendAMessageEax(event);
}

CC_THISCALL uint32_t S4R_CWorkshopBuildingRole_FillVehicleBarInfo(game::roles::buildings::CWorkshopBuildingRole *self, game::info::CAddVehicleBarInfo *info, uint8_t flag)
{
    uint32_t result = self->FillVehicleBarInfo(*info, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CWorkshopBuildingRole *S4R_CWorkshopBuildingRole_ConstructForLoad(game::roles::buildings::CWorkshopBuildingRole *self, void *stream)
{
    game::roles::buildings::CWorkshopBuildingRole *result = (::new (self) game::roles::buildings::CWorkshopBuildingRole)->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
