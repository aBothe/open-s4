/* game/roles/buildings/CBuildingSiteRole.cpp - the building role of a construction site (CBuildingSiteRole.hpp).
   Rebuilt: the default constructor 0x42A800, the stream constructor 0x42A960, the destructor body 0x42A950, the scalar deleting
   destructor 0x42A930 (slot 2), and the slots 0, 3, 5, 6, 7, 8, 10, 11, 13, 14, 17, 19, 20, 22, 23, 28 (see the header). The
   helpers 0x42BC70, 0x42BD90, 0x42BE60, 0x42BFD0, 0x42C200, 0x42CA90, 0x42CAE0, 0x42CBA0, 0x42CC60 and 0x42CCF0 are members
   (ClearFootprintWords, AssignDiggerToSite, AssignBuilderToSite, UpdateSectorsOf, MarkBuildingReady, ClearGridSlot,
   ClaimSectorFor7, ClaimSectorFor32, ClaimSectorByFlagA, ClaimSectorByFlag9). The base constructors
   0x428D10 (default) and 0x428D70 (stream) are IBuildingRole's and are called by their original addresses. */
#include "s4.h"
#include "CInputProcessor.hpp"
#include "game/simulation/ObjectIdList.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "util/Ftol.hpp"
#include "game/objects/CPile.hpp"
#include "msvc6.h"
#include "msvc6_stream.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "game/roles/TypedBuildingRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/ai/CAIMain.hpp"
#include "resources/CGfxManager.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoManager.hpp"
#include "game/objects/ObjectIdList.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/CTiling.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/simulation/CDecoObjects.hpp"

using game::simulation::SettlerKind;

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* game globals and originals */
#define SITE_VTABLE            ((void *)0x005C50E0)            /* the vptr of CBuildingSiteRole */
#define SITE_TYPE_ID           GAME_VAR(int, 0x00628974)       /* the role type id returned by slot 0 */
#define ORIG_BASE_STREAM_CTOR  ((void (CC_THISCALL *)(void *, void *))0x00428D70) /* IBuildingRole stream ctor, one argument */
#define SITE_EXC_VTBL          ((const void *)0x005C1B88)      /* the exception object's vptr (only the vptr is stored) */
#define SITE_EXC_TI            ((const void *)0x0060C650)      /* the throw info of the bad version exception */

#define SITE_ATOF(p)            ((double (CC_CDECL *)(const char *))IAT_PTR(0x005C173C))(p)                     /* MSVCRT atof */

#define SITE_PILE_AMOUNT_SLOT  10     /* 0x28: the pile object's virtual slot: the amount the pile holds (no arguments) */

/* the clobbers of the x87 blocks: the ftol call uses eax, ecx and edx; the stack of the FPU is left empty */
#define SITE_X87_CLOBBERS "eax", "ecx", "edx", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)", "memory"


namespace game {
namespace roles {
namespace buildings {

/* 0x401C90 (cdecl, three arguments: x, y, kind; ret 0; no caller reads eax). The cell's kind byte (byte +1 of its word in the
   landscape) becomes kind. When the table byte at 0x681CF8 + kind has bit 0x10, the tiling object's virtual slot 3 runs with
   (x, y); otherwise slot 5 runs with (x, y) and the cell's step byte (Landscape::StepFlags) becomes (byte & 0xFA) | 2. The
   cell index is y * width + x with the width at 0x6829A8, read on every call. Name is a guess from the use. */
void CBuildingSiteRole::SetCellKindAndTile(int32_t x, int32_t y, int32_t kind)
{
    const uint32_t cell = static_cast<uint32_t>(game::map::Landscape::Get().Size()) * static_cast<uint32_t>(y) + static_cast<uint32_t>(x);
    game::map::Landscape::Get().Bytes()[cell * 4u + 1u] = static_cast<uint8_t>(kind);
    const uint8_t kindBits = GAME_VAR(uint8_t, 0x00681CF8u + static_cast<uint32_t>(kind));
    void *const tiling = static_cast<void *>(game::map::CTiling::Current());
    void *const *const vtable = *reinterpret_cast<void *const *const *>(tiling);
    using SlotFn = void(CC_THISCALL *)(void *, int32_t, int32_t);
    if ((kindBits & 0x10) != 0) {
        reinterpret_cast<SlotFn>(vtable[3])(tiling, x, y);
    } else {
        reinterpret_cast<SlotFn>(vtable[5])(tiling, x, y);
        uint8_t *const stepFlags = game::map::Landscape::Get().StepFlags();
        stepFlags[cell] = static_cast<uint8_t>((stepFlags[cell] & 0xFA) | 2);
    }
}

/* 0x402970 (cdecl, two arguments: x, y; ret 0; the callers test eax as a bool). Returns 0 when the cell's word (CellWords,
   0x681E08) is nonzero; otherwise it checks the six neighbour offsets of the table at 0x681E5C..0x681E70 (dwords added to the
   cell index y * width + x, width at 0x6829A8): a neighbour word w with w - 1 <= 5 (unsigned) gives 0. A word of 0 passes.
   Returns 1 when no neighbour fails. The offset table is read on every call. Name is a guess from the use. */
int32_t CBuildingSiteRole::CanPlaceAt(int32_t x, int32_t y)
{
    const int32_t cell = static_cast<int32_t>(static_cast<uint32_t>(game::map::Landscape::Get().Size()) * static_cast<uint32_t>(y)
                                              + static_cast<uint32_t>(x));
    uint16_t *const words = game::map::Landscape::Get().CellWords();
    if (words[cell] != 0)
        return 0;
    for (uint32_t d = 4u; d < 0x1Cu; d += 4u) {
        const int32_t offset = GAME_VAR(int32_t, 0x00681E58u + d);
        const uint16_t w = words[static_cast<int32_t>(cell + offset)];
        if (static_cast<uint32_t>(w) - 1u <= 5u)
            return 0;
    }
    return 1;
}

namespace {

/* the exception of a bad version: an object with only its vptr, thrown with _CxxThrowException (the game's, as in CDecoObject) */
void __attribute__((noinline)) ThrowSiteVersion()
{
    struct {
        const void *vptr;
    } exc = {SITE_EXC_VTBL};
    CXX_THROW_CALL(&exc, SITE_EXC_TI);
    for (;;) {
    } /* not reached: _CxxThrowException does not return */
}

/* one byte field of the stream: read as a short and stored as its low byte (the original reads into a two byte local) */
void ReadByteField(msvc6::IStream &stream, uint8_t *dst)
{
    short value = 0;
    stream >> (&value);
    *dst = (uint8_t)value;
}

/* one bool field of the stream */
void ReadBoolField(msvc6::IStream &stream, uint8_t *dst)
{
    bool value = false;
    stream >> (bool *)(&value);
    *dst = value ? 1 : 0;
}

/* the float of the stream: a text token. Leading spaces are skipped; the characters up to and including the next space are
   read into a 0xFF byte buffer and converted with atof. The original's catch(...) around the conversion (0x42AC27, it sets the
   float to 0) is not reproduced: the stream does not throw and atof does not throw. */
float ReadFloatToken(msvc6::IStream &stream)
{
    char buf[0x100];
    for (int k = 0; k < 0xFF; k++)
        buf[k] = 0;
    /* skip the spaces: the loop ends at the first character that is not a space (0x20) */
    do {
        stream.InRead(&buf[0], 1);
    } while (buf[0] == ' ');
    bool flag = false;   /* set once the character read last is a space */
    int i = 0;
    for (;;) {
        i++;
        if (flag)
            break;
        /* bug of the original kept: there is no bound on i (0xFF bytes of buffer); a token of 0xFF or more characters, or a
           stream that ends inside the token, runs past the buffer (the read at end of stream does not change the buffer) */
        stream.InRead(&buf[i], 1);
        flag = (buf[i] == ' ');
    }
    return (float)SITE_ATOF(buf);
}

/* the amount a pile holds: its virtual slot 10 (no arguments, the result in eax) */
int PileAmount(uint16_t pileId)
{
    void *pile = CObjectList::Instance()[pileId];
    return ((int (CC_THISCALL *)(void *))VFUNC(pile, SITE_PILE_AMOUNT_SLOT))(pile);
}

/* the dword at an address of the game's memory */
uint32_t DwordAt(uintptr_t address)
{
    return *reinterpret_cast<const uint32_t *>(address);
}

/* the sector record of an id (the table 0x7798A4 of CEcoSectorManager::slots), as the other release helpers read it */
void *SectorOf(int32_t sectorId)
{
    return reinterpret_cast<void *>(game::ecosector::CEcoSectorManager::Instance().slots[sectorId]);
}

/* the sector id of the object's second point (+0x4C: x in the low word, y in the high word): the table 0x9A4124 gives the
   record word of the cell (row width 0x6829A8), and the high word of the record dword 0x9040FC + 20 * word is the id */
uint32_t PointSectorId(game::simulation::ObjectBase *obj)
{
    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t point = static_cast<game::simulation::CBuilding *>(obj)->point4C;
    const uint16_t cellWord = game::map::Landscape::Get().TerritoryIndex()[(point >> 16) * width +
                                                               static_cast<int32_t>(static_cast<uint32_t>(point) & 0xFFFFu)];
    const uint32_t recordDword = GAME_VAR(uint32_t, 0x009040FCu + 20u * cellWord);
    return recordDword >> 16;
}

/* the reach of a pile for the sector tests of 0x42BFD0: its amount (slot 10) plus the byte +0x47 of the pile object */
int32_t PileReach(uint16_t pileId)
{
    const int32_t amount = PileAmount(pileId);
    const void *pile = CObjectList::Instance()[pileId];
    return amount + static_cast<int32_t>(reinterpret_cast<const uint8_t *>(pile)[0x47]);
}

/* IGfxEngine::CanChangeGround (0x5C11F0, stdcall member: the engine, then x, y and z); the engine is IGfxEngine::Current() */
bool CanChangeGroundXY(int32_t x, int32_t y, int32_t z)
{
    return ((bool(CC_STDCALL *)(engine::IGfxEngine *, int32_t, int32_t, int32_t))IAT_PTR(0x005C11F0))(engine::IGfxEngine::Current(), x, y, z);
}

/* IGfxEngine::UpdateWorldPosition with x and y (0x5C1228, stdcall member: the engine, then x and y) */
void UpdateWorldPositionXY(int32_t x, int32_t y)
{
    ((void(CC_STDCALL *)(engine::IGfxEngine *, int32_t, int32_t))IAT_PTR(0x005C1228))(engine::IGfxEngine::Current(), x, y);
}

/* a footprint cell: its word of the table 0x6829A4 is cleared and its flag byte (0x681CF0) gets 8; the index is y * width + x, the
   width at 0x6829A8 */
void ClearCellWordAndFlag(int32_t x, int32_t y)
{
    const int32_t index = game::map::Landscape::Get().Size() * y + x;
    game::map::Landscape::Get().ObjectStore()[index] = 0;
    game::map::Landscape::Get().CellFlags()[index] = static_cast<uint8_t>(game::map::Landscape::Get().CellFlags()[index] | 8);
}

/* a cell of a list: its flag byte gets 8 (index y * width + x) */
void SetCellFlag(int32_t x, int32_t y)
{
    const int32_t index = game::map::Landscape::Get().Size() * y + x;
    game::map::Landscape::Get().CellFlags()[index] = static_cast<uint8_t>(game::map::Landscape::Get().CellFlags()[index] | 8);
}

/* the set bits of a list of dword rows: the rows are the dwords from begin (inclusive) to end (exclusive). Row r is walked by its
   bits from the top (bit 31) down; each set bit calls action(x, y) with x = x0 + (31 - bit) and y = y0 + r. The four row walks of
   0x42CEE0 (the footprint rows at +0x2D4 and the lists at +0x330 and +0x340) all use this x0 = (low word of the position) - the
   table's dx and this y0 = (high word) - the table's dy. */
template <typename Action>
void ForEachRowBit(uintptr_t begin, uintptr_t end, int32_t x0, int32_t y0, Action action)
{
    if (begin == 0 || end <= begin)
        return;
    const uint32_t count = static_cast<uint32_t>(end - begin) >> 2;
    for (uint32_t r = 0; r < count; r++) {
        const uint32_t bits = DwordAt(begin + 4 * r);
        for (int32_t bit = 31; bit >= 0; bit--) {
            if ((bits & (1u << bit)) != 0)
                action(x0 + (31 - bit), y0 + static_cast<int32_t>(r));
        }
    }
}

}

/* 0x42A800 (thiscall, no arguments; ret 0; returns the object): the default constructor. */
CBuildingSiteRole *CBuildingSiteRole::Construct()
{
    S4R_RoleBaseConstruct428D10(this);
    vtable = SITE_VTABLE;
    field17C = 0;
    gridSlot = -1;
    field184 = 0;
    field188 = 0;
    mode18C = 0;
    counter18D = 0;
    /* byte18E is not written here (as the original) */
    byte18F = 0;
    byte190 = 0;
    counter191 = 0;
    byte192 = 0;
    need7 = 0;
    delivered7 = 0;
    need32 = 0;
    delivered32 = 0;
    need14 = 0;
    delivered14 = 0;
    field19C = 0;
    field1A0 = 0;
    field1A4 = 0;
    field1A8 = 0;
    field1AC = 0;
    pile7 = 0;
    pile32 = 0;
    pile14 = 0;
    word1B6 = 0;
    flag1B8 = 0;
    flag1B9 = 0;
    flag1BA = 0;
    flag1BB = 0;
    flag1BC = 0;
    flag1BD = 0;
    field1C0 = 1;
    amount1C4 = 0.0f;
    return this;
}

/* 0x42A960 (thiscall, one argument: the stream; ret 4; returns the object): the stream constructor. The original's frame
   has an unwind action for the throw of a bad version (the base part is an IBuildingRole, nothing to destroy here). */
CBuildingSiteRole *CBuildingSiteRole::ConstructFromStream(msvc6::IStream &stream)
{
    ORIG_BASE_STREAM_CTOR(this, &stream);
    vtable = SITE_VTABLE;
    uint32_t version = 0;
    stream >> (&version);
    if (version != 1)
        ThrowSiteVersion();
    stream >> (&field17C);
    stream >> (&gridSlot);
    stream >> (&field184);
    stream >> (&field188);
    ReadByteField(stream, &mode18C);
    ReadByteField(stream, &counter18D);
    ReadByteField(stream, &byte18E);
    ReadByteField(stream, &byte18F);
    ReadByteField(stream, &counter191);
    ReadByteField(stream, &byte192);
    ReadByteField(stream, &delivered7);
    ReadByteField(stream, &delivered32);
    ReadByteField(stream, &delivered14);
    stream >> (&field19C);
    stream >> (&field1A0);
    stream >> (&field1A4);
    stream >> (&field1A8);
    stream >> (&field1AC);
    stream >> (&pile7);
    stream >> (&pile32);
    stream >> (&pile14);
    stream >> (&word1B6);
    ReadBoolField(stream, &flag1B8);
    ReadBoolField(stream, &flag1B9);
    ReadBoolField(stream, &flag1BA);
    ReadBoolField(stream, &flag1BB);
    ReadBoolField(stream, &flag1BC);
    ReadBoolField(stream, &flag1BD);
    stream >> (&field1C0);
    amount1C4 = ReadFloatToken(stream);
    return this;
}

/* 0x42A950 (thiscall, no arguments; ret 0): the destructor body (the base vptr; the site has no members to destroy) */
void CBuildingSiteRole::Destruct()
{
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x42A930 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2, the scalar deleting destructor */
CBuildingSiteRole *CBuildingSiteRole::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x42A900 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id */
int CBuildingSiteRole::TypeId()
{
    return SITE_TYPE_ID;
}

/* 0x42A910 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
bool CBuildingSiteRole::ReturnTrue()
{
    return true;
}

/* 0x42A8E0 (thiscall, one argument, unused; ret 4): virtual slot 20, the init of IBuildingRole, empty for the site */
void CBuildingSiteRole::Init(int unused)
{
    (void)unused;
}

/* 0x42A920 (thiscall, two arguments; ret 8): virtual slot 23, empty */
/* the type table record of the object (0x68CFB0, 848-byte records; index = kind * 83 + the object's byte +0x44): the record
   goes to tableEntry, and its bytes +7, +3, +2 and +4 to byte190, need7, need32 and need14. Returns the record. */
const uint8_t *CBuildingSiteRole::SelectTableEntry(game::simulation::ObjectBase *obj)
{
    const game::RaceKind kind = obj->Race();
    const uint32_t index = static_cast<unsigned>(kind) * 83u + static_cast<game::simulation::CBuilding *>(obj)->buildingType;
    const uintptr_t entryAddress = 0x0068CFB0u + index * 848u;
    const uint8_t *entry = reinterpret_cast<const uint8_t *>(entryAddress);
    tableEntry = reinterpret_cast<void *>(entryAddress);
    byte190 = entry[7];
    need7 = entry[3];
    need32 = entry[2];
    need14 = entry[4];
    return entry;
}

/* 0x42B170 (thiscall, one argument: the object; ret 4): virtual slot 6. Clears amount1C4 and the delivered amounts, takes the
   table record (SelectTableEntry), sets field1A8 from the helper 0x585FA0 (kind, 0x35, 2), sets field1A0 to 200 times the
   sum of the needs and field1A4 to 0x1FFFE divided by field1A0, then the object's flags (+0x14, bit 0x2000000 cleared,
   0x1001000 set), targetId 0 and ownerId the object's id. Then PlaceCellsAndPiles (0x42CEE0, a member) and 0x470C70 (0x10 on the
   object), and the AI manager's slot 11 with (5, the object's group, the object's id, 0). The helpers are not rebuilt; they are
   called by address. */
void CBuildingSiteRole::Slot6(game::simulation::ObjectBase *obj)
{
    amount1C4 = 0.0f;
    SelectTableEntry(obj);
    delivered7 = 0;
    delivered32 = 0;
    delivered14 = 0;

    const game::RaceKind kind = obj->Race();
    field1A8 = static_cast<int32_t>(S4R_GfxSettlerFrames(resources::CGfxManager::Current(), static_cast<int>(kind), 0x35u, 2));

    const uint32_t needSum = static_cast<uint32_t>(need7) + static_cast<uint32_t>(need32) + static_cast<uint32_t>(need14);
    const int32_t divisor = static_cast<int32_t>(needSum * 200u);
    field1A0 = divisor;
    field1A4 = 0x1FFFE / divisor;

    obj->RemoveFlag(ObjectFlags::Bit25);
    obj->AddFlag(ObjectFlags::Bit12 | ObjectFlags::Bit24);
    targetId = 0;
    ownerId = obj->id;

    PlaceCellsAndPiles(obj);
    obj->RegisterForLogicUpdate(0x10);

    void *manager = game::ai::CAIMain::Current();
    void **vt = *reinterpret_cast<void ***>(manager);
    /* Event takes four arguments (ret 0x10): the type 5, the group, the object's 16-bit id (zero-extended) and 0 (the original's ebx).
       Passing only the first two left the other two as stack leftovers; the AI event handler 0x515490 used that third value as an
       object id (an access violation in AttachRecord for a heap pointer). */
    ((void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t))vt[11])(
        manager, 5u, obj->Player(), static_cast<uint32_t>(obj->id), 0u);
}

/* 0x42C6D0 (thiscall, no arguments; ret 0): virtual slot 9. OwnerCellRecordWord (0x42AC60, no arguments) gives a count n; if n is
   positive, the flag1B8 toggle decides the group: when it is 1, it is cleared and ReleaseFlaggedSector, ReleaseSectorByFlagC,
   ReleaseSectorByFlag9 and 0x42CE40 run with n; otherwise it is set to 1 and 0x42CAE0, 0x42CBA0, 0x42CCF0 and 0x42CC60 run with
   n. The last four helpers are not rebuilt; they are called by address. */
void CBuildingSiteRole::Slot9()
{
    const int32_t n = static_cast<int32_t>(OwnerCellRecordWord());
    if (n <= 0)
        return;
    if (flag1B8 == 1) {
        flag1B8 = 0;
        ReleaseFlaggedSector(static_cast<uint32_t>(n));
        ReleaseSectorByFlagC(static_cast<uint32_t>(n));
        ReleaseSectorByFlag9(static_cast<uint32_t>(n));
        CheckDeactivateUrgentBuilder(n);
    } else {
        flag1B8 = 1;
        ClaimSectorFor7(n);
        ClaimSectorFor32(n);
        ClaimSectorByFlag9(n);
        ClaimSectorByFlagA(n);
    }
}

/* 0x42C3F0 (thiscall, no arguments; ret 0): virtual slot 8. The object is the table entry of ownerId (0x738A4C). With flag 0x1000
   (Bit12) set: "BuildingSite %u stopped" is traced, the flag is cleared, a record {vptr 0x5C2524, 7, 0, ownerId, 0, 0} goes to the
   helper 0x42C9E0 (on this), to 0x47A240 (ObjectIdList::NotifyEach on the object's list at +0x5C) and to 0x47A1D0 (on the same list);
   then the counters 0x18D and 0x191 are zeroed, the sector of the owner's cell is released by 0x49C8A0 (the sector from the
   record's high word, on the table at 0x7798A4), and 0x192 is zeroed. Without the flag: "BuildingSite %u started" is traced, a
   record with kind 8 goes to the object's virtual slot 31 (0x7C), then the flag is set and the object is registered for the logic
   update (0x470C70 with 1; the flags are read again after the virtual call).
   The original's fs:[0] frame (handler 0x5B2850) is not reproduced: its state word is set to 0 and 1 around the record, and the
   normal path destroys nothing (no destructor call), so the frame only unwinds. The helpers 0x42C9E0, 0x47A1D0 and 0x49C8A0 are
   called by address (0x49C8A0 is rebuilt as CEcoSector::CleanUpBuildingNeed; the sector table is not typed here). */
void CBuildingSiteRole::Slot8()
{
    game::simulation::ObjectBase *obj = CObjectList::Instance()[ownerId];
    if (obj->HasFlag(ObjectFlags::Bit12)) {
        S4R_Trace("BuildingSite %u stopped", static_cast<unsigned>(ownerId));
        obj->RemoveFlag(ObjectFlags::Bit12);

        uint32_t rec[6] = {0x005C2524u, 7u, 0u, static_cast<uint32_t>(ownerId), 0u, 0u};
        ReleaseOwnerCellSectors();
        void *list = reinterpret_cast<uint8_t *>(obj) + 0x5C;
        static_cast<game::simulation::ObjectIdList *>(list)->NotifyEach(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(rec)));
        static_cast<game::simulation::ObjectIdList *>(list)->RemoveNotPilesAndNotify();

        counter18D = 0;
        counter191 = 0;
        const uint32_t cell = static_cast<uint32_t>(static_cast<game::simulation::CBuilding *>(obj)->CellOfPoint4C());
        const uint16_t cellWord = game::map::Landscape::Get().TileIds()[cell];
        const uint32_t cellRecord = reinterpret_cast<const uint32_t *>(0x009040FCu)[5u * cellWord]; /* the array: 20 bytes per id at 0x9040FC */
        const uint32_t sectorId = cellRecord >> 16;
        void *sector = reinterpret_cast<void *const *>(0x007798A4u)[sectorId];
        static_cast<game::ecosector::CEcoSector *>(sector)->CleanUpBuildingNeed(static_cast<uint32_t>(ownerId));
        byte192 = 0;
    } else {
        S4R_Trace("BuildingSite %u started", static_cast<unsigned>(ownerId));
        uint32_t rec[6] = {0x005C2524u, 8u, 0u, static_cast<uint32_t>(ownerId), 0u, 0u};
        void **vt = *reinterpret_cast<void ***>(obj);
        ((void (CC_THISCALL *)(void *, void *))vt[31])(obj, rec);
        obj->AddFlag(ObjectFlags::Bit12);
        obj->RegisterForLogicUpdate(1);
    }
}

/* 0x42C560 (thiscall, no arguments; ret 0; returns true in al): virtual slot 11, the crush of the building. Traces
   "CrushBuilding for building %u " and runs ReleaseOwnerCellSectors (0x42C9E0; the record the original pushed for it, {vptr
   0x5C2524, 9, 0, ownerId, 0, 0}, is never read, so it is not built). The object is
   the table entry of ownerId; its position (+0x18: x in the low word, y in the high word, signed) and its player (high nibble of
   +0x20) are read. When the mode byte 0x18C is 2: for each of the 31 x 31 cells of the site's grid record (1025 bytes, at
   0x6E7E4E + 1025 * slot, slot = gridSlot + 30 * player; the cell at 32 * xi + yi) that is not zero, the flag 0x10 of the map
   cell (x + xi - 15, y + yi - 15) is cleared (the flag bytes at 0x681CF0, row width 0x6829A8). Then the grid record's byte before
   its first cell (0x6E7E4D + 1025 * slot) is zeroed and gridSlot becomes -1. Both paths end with 0x42BC70 (this, the object).
   No guard for gridSlot == -1 (as the original). The fs:[0] frame (handler 0x5B2868) is not reproduced: its state word is set
   to 0 for the record and the normal path destroys nothing, so the frame only unwinds. Bug of the original kept: a gridSlot of -1
   with player 0 makes the grid index negative. */
bool CBuildingSiteRole::CrushBuilding()
{
    S4R_Trace("CrushBuilding for building %u ", static_cast<unsigned>(ownerId));
    ReleaseOwnerCellSectors();

    game::simulation::ObjectBase *obj = CObjectList::Instance()[ownerId];
    const uint32_t pos = static_cast<uint32_t>(static_cast<int>(obj->pos));
    const int32_t x = static_cast<int32_t>(pos & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(pos) >> 16;

    if (mode18C == 2) {
        const int32_t slot = gridSlot + static_cast<int32_t>(obj->Player()) * 30;
        for (int32_t yi = 0; yi < 31; yi++) {
            for (int32_t xi = 0; xi < 31; xi++) {
                if (reinterpret_cast<uint8_t *>(0x006E7E4Eu)[slot * 1025 + 32 * xi + yi] == 0)
                    continue;
                const int32_t cellX = x + xi - 15;
                const int32_t cellY = y + yi - 15;
                uint8_t *cellFlags = game::map::Landscape::Get().CellFlags() + cellX + cellY * game::map::Landscape::Get().Size();
                *cellFlags &= 0xEF;
            }
        }
        reinterpret_cast<uint8_t *>(0x006E7E4Du)[slot * 1025] = 0;
        gridSlot = -1;
    }

    ClearFootprintWords(obj);
    return true;
}

namespace {

/* one material's stock gap of slot 22 (the blocks at 0x42D64D, 0x42D6C0 and 0x42D731): zero when the need is zero, else the need
   minus the delivered amount minus the pile's amount (virtual slot 10). The sector's value for the kind (0x49A960, one argument,
   the kind) is compared with the gap: when it is below the gap (signed), the gap is negated. Returns the gap as left in ebx. */
int32_t MaterialGap(uint16_t pileId, uint8_t need, uint8_t delivered, void *sector, uint32_t kind)
{
    int32_t gap = 0;
    if (need != 0)
        gap = static_cast<int32_t>(need) - static_cast<int32_t>(delivered) - PileAmount(pileId);
    const int32_t sectorValue = static_cast<int32_t>(S4R_EntryChainSum49A960(static_cast<uint8_t *>(sector), static_cast<uint32_t>(static_cast<int32_t>(kind))));
    if (sectorValue < gap)
        gap = -gap;
    return gap;
}

}

/* the statistics block of slot 22 at 0x794AF0 (the event's lParam); the names are guesses from the writes */
#define SITE_STAT_BLOCK          0x00794AF0u
#define SITE_STAT_DWORD_4        GAME_VAR(uint32_t, 0x00794AF4) /* +4: set to 1 */
#define SITE_STAT_TYPE           GAME_VAR(uint8_t, 0x00794AF8)  /* +8: low byte of the object's type word */
#define SITE_STAT_RACE           GAME_VAR(uint8_t, 0x00794AF9)  /* +9: the object's race */
#define SITE_STAT_FLAG_B         GAME_VAR(uint8_t, 0x00794AFB)  /* +0xB: set to 1 */
#define SITE_STAT_OWNER_BIT12    GAME_VAR(uint8_t, 0x00794AFC)  /* +0xC: bit 12 of the owner object's flags */
#define SITE_STAT_ENTRY_POS      GAME_VAR(uint8_t, 0x00794AFD)  /* +0xD: 1 when the type entry's dword +0x1EC is above zero */
#define SITE_STAT_CELL_FLAG      GAME_VAR(uint8_t, 0x00794AFE)  /* +0xE: the helper 0x42D460 (the site's float test) */
#define SITE_STAT_COUNT_0        GAME_VAR(uint8_t, 0x00794AFF)  /* +0xF: CountOf(player, type, 0) */
#define SITE_STAT_COUNT_1        GAME_VAR(uint8_t, 0x00794B00)  /* +0x10: CountOf(player, type, 1) */
#define SITE_STAT_ENTRY_1DE      GAME_VAR(uint8_t, 0x00794B01)  /* +0x11: the entry's signed byte +0x1DE, through 0x49A900 */
#define SITE_STAT_ENTRY_1DF      GAME_VAR(uint8_t, 0x00794B02)  /* +0x12: the entry's signed byte +0x1DF, through 0x49A960 */
#define SITE_STAT_MAT7_KIND      GAME_VAR(uint8_t, 0x00794B04)  /* +0x14: 7 when the material 7 gap is not zero, else 0 */
#define SITE_STAT_MAT7_GAP       GAME_VAR(uint8_t, 0x00794B05)  /* +0x15: the material 7 gap */
#define SITE_STAT_MAT32_KIND     GAME_VAR(uint8_t, 0x00794B06)  /* +0x16: 0x20 when the material 0x20 gap is not zero */
#define SITE_STAT_MAT32_GAP      GAME_VAR(uint8_t, 0x00794B07)  /* +0x17: the material 0x20 gap */
#define SITE_STAT_MAT14_KIND     GAME_VAR(uint8_t, 0x00794B08)  /* +0x18: 0xE when the material 0xE gap is not zero */
#define SITE_STAT_MAT14_GAP      GAME_VAR(uint8_t, 0x00794B09)  /* +0x19: the material 0xE gap */
#define SITE_STAT_PILE7_SLOT15   GAME_VAR(uint8_t, 0x00794B0A)  /* +0x1A: the pile 7's virtual slot 15 */
#define SITE_STAT_PILE7_AMOUNT   GAME_VAR(uint8_t, 0x00794B0B)  /* +0x1B: the pile 7's amount (slot 10) */
#define SITE_STAT_PILE32_SLOT15  GAME_VAR(uint8_t, 0x00794B0C)  /* +0x1C: the pile 0x20's virtual slot 15 */
#define SITE_STAT_PILE32_AMOUNT  GAME_VAR(uint8_t, 0x00794B0D)  /* +0x1D: the pile 0x20's amount (slot 10) */
#define SITE_STAT_PILE14_SLOT15  GAME_VAR(uint8_t, 0x00794B0E)  /* +0x1E: the pile 0xE's virtual slot 15 */
#define SITE_STAT_PILE14_AMOUNT  GAME_VAR(uint8_t, 0x00794B0F)  /* +0x1F: the pile 0xE's amount (slot 10) */
#define SITE_STAT_FLAG_1B8       GAME_VAR(uint8_t, 0x00794B10)  /* +0x20: the site's flag1B8 */

/* 0x42D4F0 (thiscall, two arguments: the object and the flag; ret 8): virtual slot 22, the site's statistics writer (the same shape
   as the eye catcher's slot 22). The owner's cell (CellOfPoint4C 0x420290) gives the record at 0x9040FC (sector id in the high word,
   the sector's pointer from 0x7798A4). The statistics block 0x794AF0 is filled from the object (type, race), the owner's bit 12, the
   table entry (bytes +0x1DE and +0x1DF through the sector helpers 0x49A900 and 0x49A960, the dword +0x1EC), the counts (CountOf modes
   0 and 1), the site's helper 0x42D460 and the three materials: each with a pile gives the gap (MaterialGap) and the pile's amount
   and slot-15 value. The event is 0x25C when the flag's low byte is not zero, else 0x25A; lParam is the block, wParam 0.
   The original's fs:[0] frame (handler 0x5B2969) is not reproduced: its state word is set to 0 before the event and the normal path
   destroys nothing, so the frame only unwinds. The helper 0x42D460 is ProgressPercent (x87 code, inline asm).
   Bug of the original kept: the sector ids are read from the record of the owner's cell, but the object's type entry is the site's. */
void CBuildingSiteRole::Slot22(game::simulation::ObjectBase *obj, uint8_t flag)
{
    const uint32_t cell = static_cast<uint32_t>(static_cast<game::simulation::CBuilding *>(CObjectList::Instance()[ownerId])->CellOfPoint4C());
    const uint16_t cellWord = game::map::Landscape::Get().TileIds()[cell];
    const uint32_t cellRecord = reinterpret_cast<const uint32_t *>(0x009040FCu)[5u * cellWord];
    const uint32_t sectorId = cellRecord >> 16;
    void *sector = reinterpret_cast<void *const *>(0x007798A4u)[sectorId];

    SITE_STAT_DWORD_4 = 1;
    SITE_STAT_TYPE = static_cast<uint8_t>(obj->type);
    SITE_STAT_RACE = static_cast<uint8_t>(obj->Race());
    SITE_STAT_FLAG_B = 1;
    game::simulation::ObjectBase *ownerObj = CObjectList::Instance()[ownerId];
    SITE_STAT_OWNER_BIT12 = ownerObj->HasFlag(game::simulation::ObjectFlags::Bit12) ? 1 : 0;
    SITE_STAT_FLAG_1B8 = flag1B8;

    const int8_t *entry = reinterpret_cast<const int8_t *>(tableEntry);
    const int32_t byte1DF = entry[0x1DF];
    if (byte1DF != 0) {
        const int32_t r = static_cast<int32_t>(S4R_EntryChainSum49A960(static_cast<uint8_t *>(sector), static_cast<uint32_t>(byte1DF)));
        uint8_t v = static_cast<uint8_t>(byte1DF);
        if (r <= 0)
            v = static_cast<uint8_t>(-v);
        SITE_STAT_ENTRY_1DF = v;
    }
    const int32_t byte1DE = entry[0x1DE];
    if (byte1DE != 0) {
        const int32_t r = static_cast<int32_t>(static_cast<game::ecosector::CEcoSector *>(sector)->Word24(byte1DE));
        uint8_t v = static_cast<uint8_t>(byte1DE);
        if (r <= 0)
            v = static_cast<uint8_t>(-v);
        SITE_STAT_ENTRY_1DE = v;
    }
    SITE_STAT_ENTRY_POS = 0;
    if (*reinterpret_cast<const int32_t *>(entry + 0x1EC) > 0)
        SITE_STAT_ENTRY_POS = 1;

    const int32_t player = static_cast<int32_t>(obj->Player());
    const int32_t type = static_cast<int32_t>(obj->type);
    SITE_STAT_COUNT_0 = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, type, 0));
    SITE_STAT_COUNT_1 = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, type, 1));
    SITE_STAT_CELL_FLAG = static_cast<uint8_t>(ProgressPercent());

    /* the three gaps first (0x42D64D, 0x42D6C0, 0x42D731), then the three piles' amounts and slot 15 (0x42D7A4, 0x42D7F2, 0x42D840) */
    if (pile7 != 0) {
        const int32_t gap = MaterialGap(pile7, need7, delivered7, sector, 7u);
        SITE_STAT_MAT7_GAP = static_cast<uint8_t>(gap);
        SITE_STAT_MAT7_KIND = gap != 0 ? 7 : 0;
    } else {
        SITE_STAT_MAT7_KIND = 0;
    }
    if (pile32 != 0) {
        const int32_t gap = MaterialGap(pile32, need32, delivered32, sector, 0x20u);
        SITE_STAT_MAT32_GAP = static_cast<uint8_t>(gap);
        SITE_STAT_MAT32_KIND = gap != 0 ? 0x20 : 0;
    } else {
        SITE_STAT_MAT32_KIND = 0;
    }
    if (pile14 != 0) {
        const int32_t gap = MaterialGap(pile14, need14, delivered14, sector, 0xEu);
        SITE_STAT_MAT14_GAP = static_cast<uint8_t>(gap);
        SITE_STAT_MAT14_KIND = gap != 0 ? 0xE : 0;
    } else {
        SITE_STAT_MAT14_KIND = 0;
    }
    if (pile7 != 0) {
        void *pile = CObjectList::Instance()[pile7];
        SITE_STAT_PILE7_AMOUNT = static_cast<uint8_t>(PileAmount(pile7));
        SITE_STAT_PILE7_SLOT15 = static_cast<uint8_t>(((int (CC_THISCALL *)(void *))VFUNC(pile, 15))(pile));
    } else {
        SITE_STAT_PILE7_AMOUNT = 0;
        SITE_STAT_PILE7_SLOT15 = 0;
    }
    if (pile32 != 0) {
        void *pile = CObjectList::Instance()[pile32];
        SITE_STAT_PILE32_AMOUNT = static_cast<uint8_t>(PileAmount(pile32));
        SITE_STAT_PILE32_SLOT15 = static_cast<uint8_t>(((int (CC_THISCALL *)(void *))VFUNC(pile, 15))(pile));
    } else {
        SITE_STAT_PILE32_AMOUNT = 0;
        SITE_STAT_PILE32_SLOT15 = 0;
    }
    if (pile14 != 0) {
        void *pile = CObjectList::Instance()[pile14];
        SITE_STAT_PILE14_AMOUNT = static_cast<uint8_t>(PileAmount(pile14));
        SITE_STAT_PILE14_SLOT15 = static_cast<uint8_t>(((int (CC_THISCALL *)(void *))VFUNC(pile, 15))(pile));
    } else {
        SITE_STAT_PILE14_AMOUNT = 0;
        SITE_STAT_PILE14_SLOT15 = 0;
    }

    const unsigned eventType = (flag != 0) ? 0x25Cu : 0x25Au;
    engine::CEvn_Event ev(eventType, 0u, SITE_STAT_BLOCK);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* 0x42C8F0 (thiscall, one argument: the object; ret 4): virtual slot 24. The position is the object's +0x18 dword (x in
   the low word, y in the high word, signed). Each of the three piles (pile7, pile32, pile14) that is set sends its delivered
   amount: the kind 7, 0x20 and 0xE with delivered7, delivered32 and delivered14. */
void CBuildingSiteRole::SendDeliveries(game::simulation::ObjectBase *obj)
{
    const uint32_t pos = static_cast<uint32_t>(static_cast<int>(obj->pos));
    const uint32_t x = pos & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(pos) >> 16;
    if (pile7 != 0) SendBatches(x, y, 7u, delivered7);
    if (pile32 != 0) SendBatches(x, y, 0x20u, delivered32);
    if (pile14 != 0) SendBatches(x, y, 0xEu, delivered14);
}

/* the count is delivered / 2; it is sent by 0x41B6F0 (on the fixed object at 0x68CF60; arguments x, y, kind, count; ret 0x10)
   in batches of eight, the last batch takes the rest. The helper is not rebuilt; it is called by address. */
void CBuildingSiteRole::SendBatches(uint32_t x, int32_t y, uint32_t kind, uint32_t delivered)
{
    uint32_t count = delivered >> 1;
    void *sink = game::simulation::CPileManager::Instance();
    while (count > 0) {
        const uint32_t batch = count > 8 ? 8u : count;
        static_cast<game::simulation::CPileManager *>(sink)->DepositNear(static_cast<int>(x), y, static_cast<int>(kind), static_cast<int>(batch));
        count -= batch;
    }
}

/* 0x42B0F0 (thiscall, one argument: the object; ret 4): virtual slot 7. The type table record (0x68CFB0, 848-byte records)
   of the kind (byte +0x20 low nibble) * 83 + the object's byte +0x44 goes to tableEntry. Its bytes +7, +3, +2 and +4 go to
   byte190, need7, need32 and need14. With its byte +6 set and mode18C == 5, the helper 0x42A690 runs on the role with the
   object (not rebuilt; CBuilding::Refresh calls it the same way). */
void CBuildingSiteRole::SetFrameTable(game::simulation::ObjectBase *obj)
{
    const uint8_t *entry = SelectTableEntry(obj);
    if (entry[6] != 0 && mode18C == 5)
        reinterpret_cast<game::roles::TypedBuildingRole *>(this)->MarkMaskCells(obj);
}

/* 0x42B2F0 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. No base step. The progress
   (field1AC) is kept in the window [field19C - counter191, field19C]: below field19C - counter191 it moves up by counter191,
   or to field19C when it is below field19C - 2 * counter191. The mid point (field1A0 - progress) / 2 selects the flags: below
   it, flags 2 and the step field1A4 * progress; else flags 3 and the step field1A4 * (progress - mid + 1). The value
   0xFFFF - step goes to out+0x5C (zero when it is above 0xFFFF). Then the building image (0x586370) with the object's byte
   +0x44 as the job and no job table. */
void game::roles::buildings::CBuildingSiteRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    int32_t progress = field1AC;
    const int32_t window = counter191;
    if (progress < field19C - window) {
        if (progress < field19C - 2 * window)
            progress = field19C;
        else
            progress += window;
    }
    field1AC = progress;

    const int32_t mid = field1A0 / 2;               /* 0x42B32B: cdq; sub; sar */
    uint32_t step;
    uint32_t flags;
    if (progress < mid) {
        step = static_cast<uint32_t>(field1A4) * static_cast<uint32_t>(progress);
        flags = 2;
    } else {
        step = static_cast<uint32_t>(field1A4) * static_cast<uint32_t>(progress - mid + 1);
        flags = 3;
    }
    const uint32_t value = 0xFFFFu - step;
    record.progress = value <= 0xFFFFu ? value : 0u;
    GetBuildingImage(resources::CGfxManager::Current(), &record, building.Race(), building.buildingType, flags, nullptr);
}

void CBuildingSiteRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x42A8F0 (thiscall, no arguments; ret 0): virtual slot 28, returns 0 */
int CBuildingSiteRole::ReturnZero()
{
    return 0;
}

/* 0x42C8E0 (thiscall, one argument; ret 4): virtual slot 17, empty */
void CBuildingSiteRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x42C3A0 (thiscall, two arguments; ret 8): virtual slot 19, returns true */
bool CBuildingSiteRole::ReturnTrueSlot19(int a, int b)
{
    (void)a;
    (void)b;
    return true;
}

/* 0x42C8A0 (thiscall, one argument: the kind; ret 4): virtual slot 14. The kinds 7, 0xE and 0x20 give their pile ids (+0x1B0,
   +0x1B4, +0x1B2); other kinds give 0 */
uint16_t CBuildingSiteRole::PileIdOf(int kind)
{
    if (kind == 7)
        return pile7;
    if (kind == 0xE)
        return pile14;
    if (kind == 0x20)
        return pile32;
    return 0;
}

/* 0x42C7C0 (thiscall, one argument: the kind; ret 4): virtual slot 13. The amount still needed of a material: the need minus
   the delivered amount minus the amount of its pile (the pile's virtual slot 10). Zero when the need is zero; other kinds give 0 */
int CBuildingSiteRole::Stock(int kind)
{
    if (kind == 7) {
        if (need7 == 0)
            return 0;
        return (int)need7 - (int)delivered7 - PileAmount(pile7);
    }
    if (kind == 0xE) {
        if (need14 == 0)
            return 0;
        return (int)need14 - (int)delivered14 - PileAmount(pile14);
    }
    if (kind == 0x20) {
        if (need32 == 0)
            return 0;
        return (int)need32 - (int)delivered32 - PileAmount(pile32);
    }
    return 0;
}

/* 0x42BB50 (thiscall, one stack argument: the amount; ret 4; not virtual). The work counter (+0x19C) is raised by the amount;
   below 200 times the job count (+0x1C0, signed compare) nothing else happens. Otherwise the first set pile (pile7, pile32,
   pile14) whose amount byte is above its claimed byte takes one item: its delivered byte goes up, the job count goes up and
   CPile::TakeAmount(1) runs on the pile. The three piles are tried in order and the first one taken ends the call. */
void CBuildingSiteRole::AddWork(int32_t amount)
{
    field19C += amount;
    const int32_t jobs = field1C0;
    if (field19C < jobs * 200)
        return;

    struct Slot {
        uint16_t pileId;
        uint8_t *delivered;
    };
    const Slot slots[3] = {
        { pile7, &delivered7 },
        { pile32, &delivered32 },
        { pile14, &delivered14 },
    };
    for (const Slot &slot : slots) {
        if (slot.pileId == 0)
            continue;
        game::simulation::CPile *pile = reinterpret_cast<game::simulation::CPile *>(game::simulation::CObjectList::Instance()[slot.pileId]);
        if (pile->amountByte <= pile->byte46)
            continue;
        *slot.delivered = static_cast<uint8_t>(*slot.delivered + 1);
        field1C0 = jobs + 1;
        pile->TakeAmount(1);
        return;
    }
}

/* 0x42C740 (thiscall, no arguments; ret 0; not virtual; returns 1 or 0 in full eax): true when one of the piles that are set (pile7,
   pile32, pile14, in that order) has an available item: its byte +0x45 is above its byte +0x46 (unsigned). CPile::HasAvailable
   is the same test as CPile::HasAvailable(0, 0), so the bytes are read here. The name is a guess. */
bool CBuildingSiteRole::AnyPileHasAvailable()
{
    const uint16_t piles[3] = {pile7, pile32, pile14};
    for (const uint16_t id : piles) {
        if (id == 0)
            continue;
        const uint8_t *pile = reinterpret_cast<const uint8_t *>(CObjectList::Instance()[id]);
        if (pile[0x45] > pile[0x46])
            return true;
    }
    return false;
}

/* 0x42CEE0 (thiscall, one stack argument: the object; ret 4; not virtual; no result). Called by Slot6 only (the result is not read).
   The object's type word (+0xC) 0x31 or 0x50 takes the short branch: the footprint rows (+0x2D4) clear their cell words and flags,
   the object's cell gets its id in the word table, and mode 6 is set. Otherwise:
   - the footprint rows: CanChangeGround (x, y, 0x1C) and, when it allows, 0x401C90 (x, y, 0x1C) and UpdateWorldPosition (x, y); then the
     cell word and flag, and, unless x and y are both zero (absolute, as the listing tests them), the owner ring search: the ring
     table at 0x66E6EC (4-byte records dx, dy, distance, slot) finds the offset of (x, y) from the object, and the record of the
     slot (six records) keeps the largest distance (the distance replaces the record when it is not below its value, signed);
     each record with a value of at least 1 goes to 0x40E8D0
     (object 0x682A38, five arguments; not rebuilt);
   - the cell of the object gets its id in the word table; then the piles of need7 (x+1, kind 7), need32 (x-1, kind 0x20) and need14
     (x, kind 0xE) are created by CPileManager::Create at the cell plus the entry's bytes +0x26 and +0x27 and given to the object;
   - the mode is 4 or 2 by RecordKindIsSeven (0x4262C0) on the type word; when the entry's byte +6 is zero nothing more happens;
   - the lists at +0x330 (cell words and flags) and +0x340 (flags only) are walked with the same origin.
   The ring search has no bound (as the original): a cell that is not in the ring table never ends it. The records' x and y are set
   only with their value, so the fields that are not set are never read. */
void CBuildingSiteRole::PlaceCellsAndPiles(game::simulation::ObjectBase *obj)
{
    const uint16_t objType = obj->type;
    const uint8_t *entry = static_cast<const uint8_t *>(tableEntry);
    const uintptr_t entryAddress = reinterpret_cast<uintptr_t>(entry);
    const int32_t objPos = static_cast<int32_t>(obj->pos);
    const int32_t lowX = static_cast<int32_t>(static_cast<uint32_t>(objPos) & 0xFFFFu);
    const int32_t highY = objPos >> 16;
    const int32_t x0 = lowX - static_cast<int8_t>(entry[0]);
    const int32_t y0 = highY - static_cast<int8_t>(entry[1]);

    if (objType == 0x31 || objType == 0x50) {
        ForEachRowBit(DwordAt(entryAddress + 0x2D4), DwordAt(entryAddress + 0x2D8), x0, y0, ClearCellWordAndFlag);
        game::map::Landscape::Get().ObjectStore()[static_cast<int32_t>(obj->CellIndex())] = obj->id;
        mode18C = 6;
        return;
    }

    struct CellRecord {
        int32_t value;
        int32_t x;
        int32_t y;
    };
    CellRecord best[6];
    for (CellRecord &record : best) {
        record.value = 0;
        record.x = 0;
        record.y = 0;
    }

    /* the owner ring search of one cell (x, y): the first ring offset whose cell is (x, y) when added to the object's position */
    const auto recordOwnerRing = [&](int32_t x, int32_t y) {
        for (uintptr_t a = 0x0066E6ECu;; a += 4) {
            if (static_cast<int32_t>(static_cast<int8_t>(*reinterpret_cast<const uint8_t *>(a))) + lowX != x)
                continue;
            if (static_cast<int32_t>(static_cast<int8_t>(*reinterpret_cast<const uint8_t *>(a + 1))) + highY != y)
                continue;
            const int32_t distance = *reinterpret_cast<const uint8_t *>(a + 2);
            const int32_t slot = *reinterpret_cast<const uint8_t *>(a + 3);
            if (distance >= best[slot].value) {
                best[slot].value = distance;
                best[slot].x = x;
                best[slot].y = y;
            }
            return;
        }
    };

    ForEachRowBit(DwordAt(entryAddress + 0x2D4), DwordAt(entryAddress + 0x2D8), x0, y0,
                  [&](int32_t x, int32_t y) {
                      if (CanChangeGroundXY(x, y, 0x1C)) {
                          SetCellKindAndTile(x, y, 0x1C);
                          UpdateWorldPositionXY(x, y);
                      }
                      ClearCellWordAndFlag(x, y);
                      if (x != 0 || y != 0)
                          recordOwnerRing(x, y);
                  });

    for (const CellRecord &record : best) {
        if (record.value >= 1)
            ((void(CC_THISCALL *)(void *, int32_t, int32_t, int32_t, int32_t, int32_t))0x0040E8D0)(
                static_cast<void *>(&game::simulation::CDecoObjects::Instance()), record.x, record.y, 0x7B, 0, 1);
    }

    const int32_t cell = static_cast<int32_t>(obj->CellIndex());
    game::map::Landscape::Get().ObjectStore()[cell] = obj->id;
    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t pileX = cell % width + static_cast<int8_t>(entry[0x26]);
    const int32_t pileY = cell / width + static_cast<int8_t>(entry[0x27]);

    if (need7 != 0) {
        pile7 = static_cast<uint16_t>(game::simulation::CPileManager::Instance()->Create(pileX + 1, pileY, 7, 0, 5, 0, 0, 0, 0));
        static_cast<game::simulation::CPile *>(CObjectList::Instance()[pile7])->GivePileToOwner(obj->id);
    }
    if (need32 != 0) {
        pile32 = static_cast<uint16_t>(game::simulation::CPileManager::Instance()->Create(pileX - 1, pileY, 0x20, 0, 5, 0, 0, 0, 0));
        static_cast<game::simulation::CPile *>(CObjectList::Instance()[pile32])->GivePileToOwner(obj->id);
    }
    if (need14 != 0) {
        pile14 = static_cast<uint16_t>(game::simulation::CPileManager::Instance()->Create(pileX, pileY, 0xE, 0, 5, 0, 0, 0, 0));
        static_cast<game::simulation::CPile *>(CObjectList::Instance()[pile14])->GivePileToOwner(obj->id);
    }

    mode18C = game::CInputProcessor::RecordKindIsSeven(objType) ? 4 : 2;
    if (entry[6] == 0)
        return;

    ForEachRowBit(DwordAt(entryAddress + 0x330 + 4), DwordAt(entryAddress + 0x330 + 8), x0, y0, ClearCellWordAndFlag);
    ForEachRowBit(DwordAt(entryAddress + 0x340 + 4), DwordAt(entryAddress + 0x340 + 8), x0, y0, SetCellFlag);
}

/* 0x42D460 (thiscall, no arguments; ret 0; not virtual; the value in eax). The progress of the site in percent, 0 to 100:
   1. when amount1C4 is 0 (fcomp: C3 set, equal or unordered), amount1C4 becomes (field1A0 + field188) * 0.01 (the product is
      compared unrounded, as the original does); when that compares equal as well, it becomes 1.0;
   2. the result is 100 - (field1A0 - field19C + field188) / amount1C4, truncated by _ftol (0x5B043E) and clamped to 0..100.
   The chains are inline asm that repeats the original's instructions. */
int32_t CBuildingSiteRole::ProgressPercent()
{
    uint32_t status = 0;
    __asm__ volatile("flds %[amount]\n\t"
                     "fcomps %[zero]\n\t"
                     "fnstsw %%ax\n\t"
                     "movl %%eax, %[status]\n\t"
                     : [status] "=m"(status)
                     : [amount] "m"(amount1C4), [zero] "m"(GAME_VAR(float, 0x005C5168))
                     : SITE_X87_CLOBBERS);
    if ((status & 0x4000u) != 0) {
        const int32_t sum = static_cast<int32_t>(static_cast<uint32_t>(field1A0) + static_cast<uint32_t>(field188));
        __asm__ volatile("fildl %[sum]\n\t"
                         "fmuls %[k2]\n\t"
                         "fsts %[amount]\n\t"
                         "fcomps %[zero]\n\t"
                         "fnstsw %%ax\n\t"
                         "movl %%eax, %[status]\n\t"
                         : [amount] "=m"(amount1C4), [status] "=m"(status)
                         : [sum] "m"(sum), [k2] "m"(GAME_VAR(float, 0x005C5164)), [zero] "m"(GAME_VAR(float, 0x005C5168))
                         : SITE_X87_CLOBBERS);
        if ((status & 0x4000u) != 0)
            amount1C4 = 1.0f;
    }

    const int32_t numerator = static_cast<int32_t>(static_cast<uint32_t>(field1A0) - static_cast<uint32_t>(field19C) +
                                                   static_cast<uint32_t>(field188));
    int32_t percent = 0;
    __asm__ volatile("fildl %[num]\n\t"
                     "fdivs %[amount]\n\t"
                     "fsubrs %[k3]\n\t"
                     "calll *%[ftol]\n\t"
                     "movl %%eax, %[percent]\n\t"
                     : [percent] "=m"(percent)
                     : [num] "m"(numerator), [amount] "m"(amount1C4), [k3] "m"(GAME_VAR(float, 0x005C5160)), [ftol] "m"(kFtol)
                     : SITE_X87_CLOBBERS);
    if (percent > 100)
        return 100;
    if (percent < 0)
        return 0;
    return percent;
}

/* 0x42B2A0 (thiscall, two arguments: the grid slot and the size; ret 8; not virtual): a size of 1 or less zeroes the size class
   (+0x184) and the size (+0x188) and leaves gridSlot; otherwise the slot goes to gridSlot (+0x180), the size to +0x188 and the
   size class (size + 16) / 32 + 1, at most 8, to +0x184 */
void CBuildingSiteRole::SetSiteSlotAndSize(int slot, int size)
{
    if (size <= 1) {
        field188 = 0;
        field184 = 0;
        return;
    }
    field188 = size;
    gridSlot = slot;
    int sizeClass = ((size + 16) >> 5) + 1;
    field184 = sizeClass <= 8 ? sizeClass : 8;
}

/* 0x42BC70 (thiscall, one argument: the object; ret 4; not virtual): clears the footprint words of the object. The bit rows of the
   record's list (dwords from +0x2D4 to +0x2D8) are walked; the row counter R counts every dword, zero or not. For each set bit b
   (31 down to 0) the cell is x = CellIndex % width - S8(+0) - b + 31 and y = CellIndex / width - S8(+1) + R - 1 (the CellIndex is
   read twice, as the original does). The word at y * width + x of the table 0x6829A4 is cleared unless it is non-zero and
   CPile::IdIfPile (0x402DB0, cdecl) gives a non-zero result. No return value: the callers do not read eax. The fs:[0] frame of
   the original is not in this function (no frame). */
void CBuildingSiteRole::ClearFootprintWords(game::simulation::ObjectBase *obj)
{
    const uintptr_t entryAddress = reinterpret_cast<uintptr_t>(tableEntry);
    const uint8_t *entry = static_cast<const uint8_t *>(tableEntry);
    const int32_t width = game::map::Landscape::Get().Size();
    uint16_t *words = game::map::Landscape::Get().ObjectStore();
    uint32_t elem = DwordAt(entryAddress + 0x2D4);
    if (elem == DwordAt(entryAddress + 0x2D8))
        return;
    int32_t row = 0;
    do {
        row++;
        const uint32_t bits = DwordAt(elem);
        if (bits != 0) {
            for (int32_t bit = 31; bit >= 0; bit--) {
                if ((bits & (1u << bit)) == 0)
                    continue;
                const int32_t x = static_cast<int32_t>(obj->CellIndex()) % width - static_cast<int8_t>(entry[0]) - bit + 31;
                const int32_t y = static_cast<int32_t>(obj->CellIndex()) / width - static_cast<int8_t>(entry[1]) + row - 1;
                const int32_t index = width * y + x;
                const uint32_t word = words[index];
                if (word == 0 || game::simulation::CPile::IdIfPile(word) == 0)
                    words[index] = 0;
            }
        }
        elem += 4;
    } while (elem != DwordAt(reinterpret_cast<uintptr_t>(tableEntry) + 0x2D8));
}

/* 0x42BD90 (thiscall, one argument: the object; ret 4; not virtual): a digger takes a place on the site. Nothing happens when
   field188 is not above zero, when the object is null, or when the object's sector id (PointSectorId) is zero. The sector (its
   word +0x18 against Word24(2), unless flag 0x1B9 is set), the counter18D against field188 (at least 10 per digger) and the room
   field184 - counter18D (above zero) gate the count: the helper 0x49B8F0 (sector, object id, kind 2; not rebuilt) must return
   non-zero, then counter18D is incremented. */
void CBuildingSiteRole::AssignDiggerToSite(game::simulation::ObjectBase *obj)
{
    if (field188 <= 0)
        return;
    if (obj == nullptr)
        return;
    const uint32_t sectorId = PointSectorId(obj);
    if (static_cast<int32_t>(sectorId) <= 0)
        return;
    void *sector = SectorOf(static_cast<int32_t>(sectorId));
    if (flag1B9 == 0) {
        const int32_t word24 = static_cast<int32_t>(static_cast<game::ecosector::CEcoSector *>(sector)->Word24(2));
        if (*reinterpret_cast<int16_t *>(static_cast<uint8_t *>(sector) + 0x18) >= word24)
            return;
    }
    if (counter18D != 0 && field188 / static_cast<int32_t>(counter18D) < 10)
        return;
    if (static_cast<int32_t>(field184) - static_cast<int32_t>(counter18D) <= 0)
        return;
    if (static_cast<game::ecosector::CEcoSector *>(sector)->ClaimNearest(static_cast<uint32_t>(obj->id), 2) == 0)
        return;
    counter18D = static_cast<uint8_t>(counter18D + 1);
}

/* 0x42BF30 (thiscall, xy; ret 4; returns al): see the header. The building is read from CObjectList by ownerId; the counter
   byte192 is written before the record is read, as the original does. */
uint8_t CBuildingSiteRole::NextOffset(int *xy)
{
    const uint8_t c = static_cast<uint8_t>(counter191 - 1);
    byte192 = c;
    const game::simulation::ObjectBase *building = game::simulation::CObjectList::Instance()[ownerId];
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(&building->pos);
    const int8_t *record = reinterpret_cast<const int8_t *>(tableEntry) + 3 * static_cast<int>(c);
    xy[0] = static_cast<int>(pos & 0xFFFFu) + record[8];
    xy[1] = static_cast<int>(static_cast<int32_t>(pos) >> 16) + record[9];
    xy[2] = record[10];
    const uint8_t next = static_cast<uint8_t>(c + 1);
    byte192 = next;
    return next;
}


/* 0x42BE60 (thiscall, one argument: the object; ret 4; not virtual): a builder takes a place on the site. The gate is the helper
   AnyPileHasAvailable (0x42C740, a member; its result is the gate). Then, as in AssignDiggerToSite, with the word +0x1A against
   Word24(3) (unless flag 0x1BA is set); when the mode is below 4, field188 must be below 0x28 and counter18D non-zero; the room
   byte190 - counter191 must be above zero; the helper 0x49B8F0 with kind 3 must return non-zero, then counter191 is incremented. */
void CBuildingSiteRole::AssignBuilderToSite(game::simulation::ObjectBase *obj)
{
    if (!AnyPileHasAvailable())
        return;
    if (obj == nullptr)
        return;
    const uint32_t sectorId = PointSectorId(obj);
    if (static_cast<int32_t>(sectorId) <= 0)
        return;
    void *sector = SectorOf(static_cast<int32_t>(sectorId));
    if (flag1BA == 0) {
        const int32_t word24 = static_cast<int32_t>(static_cast<game::ecosector::CEcoSector *>(sector)->Word24(3));
        if (*reinterpret_cast<int16_t *>(static_cast<uint8_t *>(sector) + 0x1A) >= word24)
            return;
    }
    if (mode18C < 4) {
        if (field188 >= 0x28)
            return;
        if (counter18D == 0)
            return;
    }
    if (static_cast<int32_t>(byte190) - static_cast<int32_t>(counter191) <= 0)
        return;
    if (static_cast<game::ecosector::CEcoSector *>(sector)->ClaimNearest(static_cast<uint32_t>(obj->id), 3) == 0)
        return;
    counter191 = static_cast<uint8_t>(counter191 + 1);
}

/* 0x42BFD0 (thiscall, one argument: the object; ret 4; not virtual): the sector flags of the object's cell. Nothing happens for a
   null object or a sector id of zero (PointSectorId). With flag1B8 set: material 7 (when its need is not zero and its gap, need
   minus delivered minus the pile amount, is not zero) claims the sector (ClaimSectorFor7), else ReleaseFlaggedSector; material
   0x20 likewise with ClaimSectorFor32, else ReleaseSectorByFlagC. Then, unless counter18D is zero and the mode is below 3, the
   piles: for pile 7, 0x20 and 0xE the reach (the amount plus the pile byte +0x47) must be below the gap and below 8; then the
   CEcoSector::PushToKindQueue (0x49C6E0; sector, object id, kind) runs: for 7 when byte +0x1C of the sector is zero or flag1BB is set,
   for 0x20 when byte +0x1D is zero or flag1BC is set, and for 0xE at once. */
void CBuildingSiteRole::UpdateSectorsOf(game::simulation::ObjectBase *obj)
{
    if (obj == nullptr)
        return;
    const int32_t n = static_cast<int32_t>(PointSectorId(obj));
    if (n <= 0)
        return;
    if (flag1B8 != 0) {
        if (need7 != 0 && static_cast<int32_t>(need7) - static_cast<int32_t>(delivered7) - PileAmount(pile7) != 0)
            ClaimSectorFor7(n);
        else
            ReleaseFlaggedSector(static_cast<uint32_t>(n));
        if (need32 != 0 && static_cast<int32_t>(need32) - static_cast<int32_t>(delivered32) - PileAmount(pile32) != 0)
            ClaimSectorFor32(n);
        else
            ReleaseSectorByFlagC(static_cast<uint32_t>(n));
    }
    if (counter18D == 0 && mode18C < 3)
        return;

    const uint32_t id = static_cast<uint32_t>(obj->id);
    if (pile7 != 0) {
        const int32_t reach = PileReach(pile7);
        if (reach < static_cast<int32_t>(need7) - static_cast<int32_t>(delivered7) && reach < 8) {
            void *sector = SectorOf(n);
            if (static_cast<uint8_t *>(sector)[0x1C] == 0 || flag1BB != 0)
                static_cast<game::ecosector::CEcoSector *>(sector)->PushToKindQueue(id, 7u);
        }
    }
    if (pile32 != 0) {
        const int32_t reach = PileReach(pile32);
        if (reach < static_cast<int32_t>(need32) - static_cast<int32_t>(delivered32) && reach < 8) {
            void *sector = SectorOf(n);
            if (static_cast<uint8_t *>(sector)[0x1D] == 0 || flag1BC != 0)
                static_cast<game::ecosector::CEcoSector *>(sector)->PushToKindQueue(id, 0x20u);
        }
    }
    if (pile14 != 0) {
        const int32_t reach = PileReach(pile14);
        if (reach < static_cast<int32_t>(need14) - static_cast<int32_t>(delivered14) && reach < 8) {
            void *sector = SectorOf(n);
            static_cast<game::ecosector::CEcoSector *>(sector)->PushToKindQueue(id, 0xEu);
        }
    }
}

/* 0x42C200 (thiscall, one argument: the object; ret 4; not virtual): the site is ready. Traces "Building nr: %u ready" with the
   object's id. The original reads the id BEFORE its null test, so a null object faults there too (bug of the original kept).
   Then the sector id of the object's point (PointSectorId; zero returns after the trace): ReleaseFlaggedSector,
   ReleaseSectorByFlagC, ReleaseSectorByFlag9 and CheckDeactivateUrgentBuilder run with it. Each pile (7, 0x20, 0xE) that is set
   gets the object's virtual slot 16 with its id and then CPileManager::KillPile (0x41B5E0). A record {0x5C2524, 9, 0, 0, 0, 0} goes
   to the object list at +0x5C (NotifyEach), then the list is cleared (0x47A160, the list in ecx). The flags of the object: bit 24
   cleared, bit 25 set; then CBuilding::BecomeOwned (0x41F3D0). The original's fs:[0] frame (handler 0x5B22C8) is not
   reproduced: its state word is set to -1 and 0 and the normal path destroys nothing, so the frame only unwinds. */
void CBuildingSiteRole::MarkBuildingReady(game::simulation::ObjectBase *obj)
{
    S4R_Trace("Building nr: %u ready", static_cast<unsigned>(obj->id));
    const uint32_t sectorId = PointSectorId(obj);
    if (static_cast<int32_t>(sectorId) <= 0)
        return;
    ReleaseFlaggedSector(sectorId);
    ReleaseSectorByFlagC(sectorId);
    ReleaseSectorByFlag9(sectorId);
    CheckDeactivateUrgentBuilder(static_cast<int32_t>(sectorId));

    if (pile7 != 0) {
        ((void(CC_THISCALL *)(void *, uint32_t))VFUNC(static_cast<void *>(obj), 16))(static_cast<void *>(obj), pile7);
        reinterpret_cast<game::simulation::CPileManager *>(0x0068CF60u)->KillPile(pile7);
    }
    if (pile32 != 0) {
        ((void(CC_THISCALL *)(void *, uint32_t))VFUNC(static_cast<void *>(obj), 16))(static_cast<void *>(obj), pile32);
        reinterpret_cast<game::simulation::CPileManager *>(0x0068CF60u)->KillPile(pile32);
    }
    if (pile14 != 0) {
        ((void(CC_THISCALL *)(void *, uint32_t))VFUNC(static_cast<void *>(obj), 16))(static_cast<void *>(obj), pile14);
        reinterpret_cast<game::simulation::CPileManager *>(0x0068CF60u)->KillPile(pile14);
    }

    uint32_t rec[6] = {0x005C2524u, 9u, 0u, 0u, 0u, 0u};
    void *list = reinterpret_cast<uint8_t *>(obj) + 0x5C;
    static_cast<game::simulation::ObjectIdList *>(list)->NotifyEach(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(rec)));
    S4R_NotifyObjectIdsAndClear(list);
    obj->RemoveFlag(ObjectFlags::Bit24);
    obj->AddFlag(ObjectFlags::Bit25);
    static_cast<game::simulation::CBuilding *>(obj)->BecomeOwned();
}

/* 0x42CA90 (thiscall, one argument: the player; ret 4; not virtual): mode 4. When gridSlot is not -1, the grid byte before the
   first cell of the slot (0x6E7E4D + 1025 * slot, slot = gridSlot + 30 * player) is zeroed and gridSlot becomes -1. Then, when the
   owner cell's record word (OwnerCellRecordWord) is positive, ReleaseSectorByFlag9 runs with it. No return value (the caller
   0x447CDA does not read eax). */
void CBuildingSiteRole::ClearGridSlot(int32_t player)
{
    mode18C = 4;
    if (gridSlot != -1) {
        const int32_t slot = gridSlot + player * 30;
        reinterpret_cast<uint8_t *>(0x006E7E4Du)[slot * 1025] = 0;
        gridSlot = -1;
    }
    const int32_t n = static_cast<int32_t>(OwnerCellRecordWord());
    if (n > 0)
        ReleaseSectorByFlag9(static_cast<uint32_t>(n));
}

/* the claim prefix shared by the four sector claims (0x42CAE0, 0x42CBA0, 0x42CC60, 0x42CCF0): the sector's byte +0x14 must be below
   10; the owner (CObjectList at ownerId) must have bit 12; then the byte +0x14 is incremented when none of the flags 0x1B9, 0x1BA,
   0x1BB and 0x1BC is set. False when the claim stops here. */
bool CBuildingSiteRole::CountIdleSector(uint8_t *record)
{
    if (record[0x14] >= 10)
        return false;
    game::simulation::ObjectBase *owner = CObjectList::Instance()[ownerId];
    if (!owner->HasFlag(ObjectFlags::Bit12))
        return false;
    if (flag1BB == 0 && flag1BC == 0 && flag1BA == 0 && flag1B9 == 0)
        record[0x14] = static_cast<uint8_t>(record[0x14] + 1);
    return true;
}

/* 0x42CAE0 (thiscall, one argument: the sector id; ret 4; not virtual): the claim of material 7. When the need of material 7 is not
   zero and the gap (need - delivered - the pile's amount) is not zero, the shared prefix (CountIdleSector) runs; then, when flag1BB
   is clear, it is set and the sector's byte +0x1C is incremented. */
void CBuildingSiteRole::ClaimSectorFor7(int32_t sectorId)
{
    if (need7 == 0)
        return;
    if (static_cast<int32_t>(need7) - static_cast<int32_t>(delivered7) - PileAmount(pile7) == 0)
        return;
    uint8_t *record = static_cast<uint8_t *>(SectorOf(sectorId));
    if (!CountIdleSector(record))
        return;
    if (flag1BB != 0)
        return;
    flag1BB = 1;
    record[0x1C] = static_cast<uint8_t>(record[0x1C] + 1);
}

/* 0x42CBA0 (thiscall, one argument: the sector id; ret 4; not virtual): the claim of material 0x20 (need32, delivered32, pile32); flag
   1BC and byte +0x1D as the claim of material 7 (0x42CAE0). */
void CBuildingSiteRole::ClaimSectorFor32(int32_t sectorId)
{
    if (need32 == 0)
        return;
    if (static_cast<int32_t>(need32) - static_cast<int32_t>(delivered32) - PileAmount(pile32) == 0)
        return;
    uint8_t *record = static_cast<uint8_t *>(SectorOf(sectorId));
    if (!CountIdleSector(record))
        return;
    if (flag1BC != 0)
        return;
    flag1BC = 1;
    record[0x1D] = static_cast<uint8_t>(record[0x1D] + 1);
}

/* 0x42CC60 (thiscall, one argument: the sector id; ret 4; not virtual): the claim by flag 0x1BA. The shared prefix (CountIdleSector)
   runs first; then, when flag1BA is clear, it is set, the sector's byte +0x16 is incremented and its word +0x1A gets the table
   entry's byte +7 (signed) added. */
void CBuildingSiteRole::ClaimSectorByFlagA(int32_t sectorId)
{
    uint8_t *record = static_cast<uint8_t *>(SectorOf(sectorId));
    if (!CountIdleSector(record))
        return;
    if (flag1BA != 0)
        return;
    flag1BA = 1;
    const int8_t entryByte7 = static_cast<const int8_t *>(tableEntry)[7];
    record[0x16] = static_cast<uint8_t>(record[0x16] + 1);
    *reinterpret_cast<uint16_t *>(record + 0x1A) = static_cast<uint16_t>(*reinterpret_cast<uint16_t *>(record + 0x1A) + entryByte7);
}

/* 0x42CCF0 (thiscall, one argument: the sector id; ret 4; not virtual): the claim by flag 0x1B9. Nothing happens when field188 is not
   above zero or when field184 - counter18D is not above zero. The shared prefix (CountIdleSector) runs; then, when flag1B9 is clear,
   it is set, the sector's word +0x18 gets field184 (low word) added and its byte +0x15 is incremented. */
void CBuildingSiteRole::ClaimSectorByFlag9(int32_t sectorId)
{
    if (field188 <= 0)
        return;
    if (static_cast<int32_t>(field184) - static_cast<int32_t>(counter18D) <= 0)
        return;
    uint8_t *record = static_cast<uint8_t *>(SectorOf(sectorId));
    if (!CountIdleSector(record))
        return;
    if (flag1B9 != 0)
        return;
    flag1B9 = 1;
    *reinterpret_cast<uint16_t *>(record + 0x18) = static_cast<uint16_t>(*reinterpret_cast<uint16_t *>(record + 0x18) + static_cast<uint16_t>(field184));
    record[0x15] = static_cast<uint8_t>(record[0x15] + 1);
}

}
}
}

/* the hook thunks of the members above (each ends in its own ret N: no tail jump) */

uint8_t CC_THISCALL S4R_CBuildingSiteRole_NextOffset(game::roles::buildings::CBuildingSiteRole *self, int *xy)
{
    const uint8_t result = self->NextOffset(xy);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuildingSiteRole_ClearFootprintWords(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    self->ClearFootprintWords(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_AssignDiggerToSite(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    self->AssignDiggerToSite(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_AssignBuilderToSite(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    self->AssignBuilderToSite(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_UpdateSectorsOf(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    self->UpdateSectorsOf(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_MarkBuildingReady(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    self->MarkBuildingReady(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_ClearGridSlot(game::roles::buildings::CBuildingSiteRole *self, int32_t player)
{
    self->ClearGridSlot(player);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_ClaimSectorFor7(game::roles::buildings::CBuildingSiteRole *self, int32_t sectorId)
{
    self->ClaimSectorFor7(sectorId);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_ClaimSectorFor32(game::roles::buildings::CBuildingSiteRole *self, int32_t sectorId)
{
    self->ClaimSectorFor32(sectorId);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_ClaimSectorByFlagA(game::roles::buildings::CBuildingSiteRole *self, int32_t sectorId)
{
    self->ClaimSectorByFlagA(sectorId);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_ClaimSectorByFlag9(game::roles::buildings::CBuildingSiteRole *self, int32_t sectorId)
{
    self->ClaimSectorByFlag9(sectorId);
    S4R_NO_TAIL_JUMP();
}

/* the hook thunks (each ends in its own ret N: no tail jump) */

CC_THISCALL game::roles::buildings::CBuildingSiteRole *S4R_CBuildingSiteRole_Construct(game::roles::buildings::CBuildingSiteRole *self)
{
    auto result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CBuildingSiteRole *S4R_CBuildingSiteRole_ConstructFromStream(game::roles::buildings::CBuildingSiteRole *self, void *stream)
{
    auto result = self->ConstructFromStream(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuildingSiteRole_Destruct(game::roles::buildings::CBuildingSiteRole *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::buildings::CBuildingSiteRole *S4R_CBuildingSiteRole_ScalarDeleting(game::roles::buildings::CBuildingSiteRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CBuildingSiteRole_TypeId(game::roles::buildings::CBuildingSiteRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CBuildingSiteRole_ReturnTrue(game::roles::buildings::CBuildingSiteRole *self)
{
    uint8_t result = self->ReturnTrue() ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuildingSiteRole_Init(game::roles::buildings::CBuildingSiteRole *self, int unused)
{
    self->Init(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_StepAndDraw(game::roles::buildings::CBuildingSiteRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_Slot6(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_SendDeliveries(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    self->SendDeliveries(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_Slot9(game::roles::buildings::CBuildingSiteRole *self)
{
    self->Slot9();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_SetFrameTable(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    self->SetFrameTable(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_NoOpSlot23(game::roles::buildings::CBuildingSiteRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CBuildingSiteRole_ReturnZero(game::roles::buildings::CBuildingSiteRole *self)
{
    auto result = self->ReturnZero();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuildingSiteRole_NoOpSlot17(game::roles::buildings::CBuildingSiteRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CBuildingSiteRole_ReturnTrueSlot19(game::roles::buildings::CBuildingSiteRole *self, int a, int b)
{
    uint8_t result = self->ReturnTrueSlot19(a, b) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint16_t S4R_CBuildingSiteRole_PileIdOf(game::roles::buildings::CBuildingSiteRole *self, int kind)
{
    auto result = self->PileIdOf(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CBuildingSiteRole_Stock(game::roles::buildings::CBuildingSiteRole *self, int kind)
{
    auto result = self->Stock(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuildingSiteRole_SetSiteSlotAndSize(game::roles::buildings::CBuildingSiteRole *self, int slot, int size)
{
    self->SetSiteSlotAndSize(slot, size);
    S4R_NO_TAIL_JUMP();
}

/* 0x42C3B0 (thiscall, one argument: the object id; ret 4; not virtual): a helper of the site's slots (see the header) */
void game::roles::buildings::CBuildingSiteRole::DecrementCountersOf(uint32_t id)
{
    game::simulation::ObjectBase *object = CObjectList::Instance()[id];
    if (object->settlerKind == SettlerKind::Digger)
        --counter18D;
    else if (object->settlerKind == SettlerKind::Builder && counter191 != 0)
        --counter191;
}

/* 0x42CDA0 (thiscall, one stack argument: the sector id; ret 4; not virtual): the four flags must be zero; then flag1B8 is
   cleared and the byte at +0x14 of the sector record (the table at 0x7798A4, by id) is decremented. */
void game::roles::buildings::CBuildingSiteRole::ReleaseSectorIfIdle(uint32_t sectorId)
{
    if (flag1BB != 0 || flag1BC != 0 || flag1BA != 0 || flag1B9 != 0)
        return;
    flag1B8 = 0;
    uint8_t *record = reinterpret_cast<uint8_t *>(game::ecosector::CEcoSectorManager::Instance().slots[sectorId]);
    record[0x14] = static_cast<uint8_t>(record[0x14] - 1);
}

CC_THISCALL void S4R_CBuildingSiteRole_ReleaseSectorIfIdle(game::roles::buildings::CBuildingSiteRole *self, uint32_t sectorId)
{
    self->ReleaseSectorIfIdle(sectorId);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x42CDE0 (thiscall, one stack argument: the sector id; ret 4; not virtual): when flag1BB is set, it is cleared, the byte at
   +0x1C of the sector record (the table at 0x7798A4, by id) is decremented, and ReleaseSectorIfIdle runs on the same object. */
void game::roles::buildings::CBuildingSiteRole::ReleaseFlaggedSector(uint32_t sectorId)
{
    if (flag1BB == 0)
        return;
    flag1BB = 0;
    uint8_t *record = reinterpret_cast<uint8_t *>(game::ecosector::CEcoSectorManager::Instance().slots[sectorId]);
    record[0x1C] = static_cast<uint8_t>(record[0x1C] - 1);
    ReleaseSectorIfIdle(sectorId);
}

CC_THISCALL void S4R_CBuildingSiteRole_ReleaseFlaggedSector(game::roles::buildings::CBuildingSiteRole *self, uint32_t sectorId)
{
    self->ReleaseFlaggedSector(sectorId);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x42CEA0 (thiscall, one stack argument: the sector id; ret 4; not virtual): when flag1B9 is set, it is cleared; the word at +0x18
   of the sector record (the table at 0x7798A4, by id) gets the negated field184 (its low word) added; the byte at +0x15 is
   decremented; and ReleaseSectorIfIdle runs on the same object. */
void game::roles::buildings::CBuildingSiteRole::ReleaseSectorByFlag9(uint32_t sectorId)
{
    if (flag1B9 == 0)
        return;
    const uint32_t negated = 0u - static_cast<uint32_t>(field184);
    flag1B9 = 0;
    uint8_t *record = reinterpret_cast<uint8_t *>(game::ecosector::CEcoSectorManager::Instance().slots[sectorId]);
    uint16_t *word18 = reinterpret_cast<uint16_t *>(record + 0x18);
    *word18 = static_cast<uint16_t>(*word18 + static_cast<uint16_t>(negated));
    record[0x15] = static_cast<uint8_t>(record[0x15] - 1);
    ReleaseSectorIfIdle(sectorId);
}

CC_THISCALL void S4R_CBuildingSiteRole_ReleaseSectorByFlag9(game::roles::buildings::CBuildingSiteRole *self, uint32_t sectorId)
{
    self->ReleaseSectorByFlag9(sectorId);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x42CE10 (thiscall, one stack argument: the sector id; ret 4; not virtual): when flag1BC is set, it is cleared, the byte at +0x1D
   of the sector record (table 0x7798A4, by id) is decremented, and ReleaseSectorIfIdle runs on the same object. */
void game::roles::buildings::CBuildingSiteRole::ReleaseSectorByFlagC(uint32_t sectorId)
{
    if (flag1BC == 0)
        return;
    flag1BC = 0;
    uint8_t *record = reinterpret_cast<uint8_t *>(game::ecosector::CEcoSectorManager::Instance().slots[sectorId]);
    record[0x1D] = static_cast<uint8_t>(record[0x1D] - 1);
    ReleaseSectorIfIdle(sectorId);
}

CC_THISCALL void S4R_CBuildingSiteRole_ReleaseSectorByFlagC(game::roles::buildings::CBuildingSiteRole *self, uint32_t sectorId)
{
    self->ReleaseSectorByFlagC(sectorId);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x42C9E0 (thiscall, one stack argument that the original never reads; ret 4; not virtual). n is OwnerCellRecordWord (0x42AC60).
   When n is positive: ReleaseFlaggedSector, ReleaseSectorByFlagC and ReleaseSectorByFlag9 run with n, then 0x42CE40 (not rebuilt)
   runs with n as a thiscall. The callers of the original push a record that is not read; the callers here pass none. */
void game::roles::buildings::CBuildingSiteRole::ReleaseOwnerCellSectors()
{
    const int32_t n = static_cast<int32_t>(OwnerCellRecordWord());
    if (n <= 0)
        return;
    ReleaseFlaggedSector(static_cast<uint32_t>(n));
    ReleaseSectorByFlagC(static_cast<uint32_t>(n));
    ReleaseSectorByFlag9(static_cast<uint32_t>(n));
    CheckDeactivateUrgentBuilder(n);
}

/* 0x42CE40 (thiscall, one stack argument: n, positive when called; ret 4; not virtual). When flag1BA is zero it returns at once.
   Otherwise flag1BA is cleared after the trace (the format is the original's, the value is ownerId, zero-extended). The sector
   record n (CEcoSectorManager slots, the table at 0x7798A4) gets its byte +0x16 decremented and its word +0x1A increased by the
   negated byte +7 of the table entry (the tile's entry, signed); then ReleaseSectorIfIdle(n) runs on this object. The original's
   EH frame is not in this function. */
void game::roles::buildings::CBuildingSiteRole::CheckDeactivateUrgentBuilder(int32_t n)
{
    if (flag1BA == 0)
        return;
    S4R_Trace("CheckDeactivateUrgentBuilder - DEACTIVATE for building %u", static_cast<uint32_t>(ownerId));
    flag1BA = 0;
    const int8_t entryByte7 = static_cast<const int8_t *>(tableEntry)[7];
    game::ecosector::CEcoSector &sector = *game::ecosector::CEcoSectorManager::Instance().slots[n];
    sector.byte16 = static_cast<int8_t>(sector.byte16 - 1);
    sector.word1A = static_cast<int16_t>(sector.word1A - entryByte7);
    ReleaseSectorIfIdle(static_cast<uint32_t>(n));
}

CC_THISCALL void S4R_CBuildingSiteRole_CheckDeactivateUrgentBuilder(game::roles::buildings::CBuildingSiteRole *self, int32_t n)
{
    self->CheckDeactivateUrgentBuilder(n);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_ReleaseOwnerCellSectors(game::roles::buildings::CBuildingSiteRole *self, const void *record)
{
    (void)record;
    self->ReleaseOwnerCellSectors();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_DecrementCountersOf(game::roles::buildings::CBuildingSiteRole *self, uint32_t id)
{
    self->DecrementCountersOf(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x42AC60 (thiscall, no arguments; ret 0; not virtual): a helper of the site's slots (see the header) */
uint32_t game::roles::buildings::CBuildingSiteRole::OwnerCellRecordWord()
{
    game::simulation::ObjectBase *owner = CObjectList::Instance()[ownerId];
    if (owner == nullptr || owner->kind != game::simulation::ObjectKind::Building)
        return 0;
    const int32_t pos = static_cast<game::simulation::CBuilding *>(owner)->point4C;
    const int32_t x = pos & 0xFFFF;
    const int32_t y = pos >> 16;
    const int32_t cell = y * game::map::Landscape::Get().Size() + x;
    const uint16_t id = (game::map::Landscape::Get().TerritoryIndex())[cell];
    return game::map::TileRecord::At(id).EcoSector();
}

CC_THISCALL uint32_t S4R_CBuildingSiteRole_OwnerCellRecordWord(game::roles::buildings::CBuildingSiteRole *self)
{
    auto result = self->OwnerCellRecordWord();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuildingSiteRole_Slot8(game::roles::buildings::CBuildingSiteRole *self)
{
    self->Slot8();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CBuildingSiteRole_CrushBuilding(game::roles::buildings::CBuildingSiteRole *self)
{
    bool result = self->CrushBuilding();
    S4R_NO_TAIL_JUMP();
    return result ? 1 : 0;
}

CC_THISCALL void S4R_CBuildingSiteRole_Slot22(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj, uint8_t flag)
{
    self->Slot22(obj, flag);
    S4R_NO_TAIL_JUMP();
}

/* ---------------------------------------------------------------------------------------------------------------------------
   virtual slot 3, 0x42B3C0 (thiscall, one argument: the object; ret 4): the mode state machine of the site. The mode (the byte at
   +0x18C) picks one of the cases 2..8 through the jump table 0x42BB30 (entries for the modes 2 to 8; any other mode leaves at
   once). A case may store the next mode. The original has no exception frame (no fs:[0]).
   The eax left at the ret is not reproduced: the only caller, CBuilding::LogicUpdate (CBuilding.cpp, the call through the
   BUILDING_ROLE_SLOT_STEP virtual), discards the result, so the port returns void.
   The helpers 0x42BD90, 0x42BFD0, 0x42BE60, 0x42BC70, 0x42C200 and 0x42CA90 are members now (AssignDiggerToSite,
   UpdateSectorsOf, AssignBuilderToSite, ClearFootprintWords, MarkBuildingReady, ClearGridSlot). Called by their original addresses
   (not rebuilt): 0x402970 (cdecl, two arguments), 0x426340 (cdecl, one argument: the building type group),
   CBuilding::BecomeOwned (0x41F3D0, thiscall, none), and the global object at 0x5F916C (slot 3) and 0xA32A28 (its +0x24 object, slot 4, seven arguments).
   Rebuilt helpers are called as C++: CBuilding::StateTest (0x4262E0), CBuilding::MarkFootprint (0x41F570), ObjectBase::CellIndex
   (0x472930), ObjectBase::RegisterForLogicUpdate (0x470C70), S4R_VectorCount420470 (0x420470), and S4R_FootprintBlockInit420250
   (0x420250, the walk block of 7 dwords: vector at +0, x at +4, y at +8, value at +0xC, index at +0x10, the x and y of the walk
   at +0x14 and +0x18). Slot 22 is called as the virtual (VFUNC) on this, as in the original.
   Stale registers (kept on purpose): in case 4 the second walk puts the map cell A (0x681E04) and the 0x402970 call on the x and
   the row that the LAST set bit of the first loop left in edi and ebx (0 when no bit was set), not on its own values.
   Case 6 falls through into case 7 when its walk is done, as in the original. */

namespace {

uint32_t Site3Addr(const void *p)
{
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
}

/* the dword at address + offset (the game's memory, read as an address value) */
uint32_t Site3Peek32(uint32_t address, uint32_t offset)
{
    return *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(address + offset));
}

/* the record byte at offset, signed (movsx) */
int32_t Site3RecS8(const uint8_t *rec, uint32_t offset)
{
    return static_cast<int8_t>(rec[offset]);
}

/* the record dword at offset */
uint32_t Site3RecU32(const uint8_t *rec, uint32_t offset)
{
    return Site3Peek32(Site3Addr(rec), offset);
}

/* case 2 (mode 2): the object gets the building role's 0x42CA90 when the field188 is not above zero; else 0x42BD90 and the
   counter18D test. The field188 is read before the call and divided after it (its local value). */
void Site3Mode2(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    const int32_t f188 = self->field188;
    if (f188 <= 0) {
        self->ClearGridSlot(static_cast<int32_t>(obj->Player()));
        return;
    }
    self->AssignDiggerToSite(obj);
    const uint32_t counter = self->counter18D;
    if (counter == 0)
        return;
    if (f188 / static_cast<int32_t>(counter) >= 0x19)
        return;
    self->mode18C = 3;
}

/* case 3 (mode 3): field188 above zero: 0x42BD90 and 0x42BFD0; else 0x42CA90 with the player */
void Site3Mode3(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    if (self->field188 > 0) {
        self->AssignDiggerToSite(obj);
        self->UpdateSectorsOf(obj);
        return;
    }
    self->ClearGridSlot(static_cast<int32_t>(obj->Player()));
}

/* case 5 (mode 5): 0x42BE60 and 0x42BFD0; then 0x42BC70 and 0x42C200 unless field19C is below field1A0 (signed) */
void Site3Mode5(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    self->AssignBuilderToSite(obj);
    self->UpdateSectorsOf(obj);
    if (self->field19C < self->field1A0)
        return;
    self->ClearFootprintWords(obj);
    self->MarkBuildingReady(obj);
}

/* case 6 (mode 6): the walk of the record's list at +0x2F4..+0x2F8 (the vector object at +0x2F0 for its count). Every set bit
   of the words marks the cells A (0x681E04) with 7 and B (0x681CF0) with 2. The walk ends at mode 7 (set here); the caller
   runs case 7. */
void Site3Mode6(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    const uint8_t *rec = static_cast<const uint8_t *>(self->tableEntry);
    const int32_t pos = static_cast<int32_t>(obj->pos);
    const int32_t x0 = (pos & 0xFFFF) - Site3RecS8(rec, 0) - 1;
    int32_t y = (pos >> 16) - Site3RecS8(rec, 1);
    uint8_t *vec = const_cast<uint8_t *>(rec) + 0x2F0;
    const uint32_t count = S4R_VectorCount420470(vec);
    uint32_t value = 0;
    if (count != 0)
        value = Site3Peek32(Site3Peek32(Site3Addr(vec), 4), 0);
    uint32_t index = 1;
    int32_t x = x0;
    for (;;) {
        if (value == 0) {
            for (;;) {
                const uint32_t begin = Site3Peek32(Site3Addr(vec), 4);
                if (begin == 0)
                    goto done;
                const int32_t n = static_cast<int32_t>(Site3Peek32(Site3Addr(vec), 8) - begin) >> 2;
                if (index >= static_cast<uint32_t>(n))
                    goto done;
                x = x0;
                y++;
                index++;
                value = Site3Peek32(begin, (index - 1) * 4);
                if (value != 0)
                    break;
            }
        }
        while ((value & 0x80000000u) == 0) {
            value <<= 1;
            x++;
        }
        x++;
        value <<= 1;
        const int32_t cell = y * game::map::Landscape::Get().Size() + x;
        game::map::Landscape::Get().StepFlags()[cell] |= 7;
        game::map::Landscape::Get().CellFlags()[cell] |= 2;
    }
done:
    self->mode18C = 7;
}

/* case 7 (mode 7): the walk of the same list; every set bit calls 0x402970 (x, y), and a zero result leaves at once. When the
   walk ends: the sub-object of 0xA32A28 gets slot 4 for the object of type 0x31; then MarkFootprint, the logic update
   registration with 1, and mode 8. */
void Site3Mode7(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    const uint8_t *rec = static_cast<const uint8_t *>(self->tableEntry);
    const int32_t pos = static_cast<int32_t>(obj->pos);
    const int32_t x0 = (pos & 0xFFFF) - Site3RecS8(rec, 0) - 1;
    int32_t y = (pos >> 16) - Site3RecS8(rec, 1);
    int32_t x = x0;
    uint32_t index = 1;
    uint32_t value = 0;
    {
        const uint32_t begin = Site3RecU32(rec, 0x2F4);
        if (begin != 0 && (static_cast<int32_t>(Site3RecU32(rec, 0x2F8) - begin) >> 2) != 0)
            value = Site3Peek32(begin, 0);
    }
    for (;;) {
        if (value == 0) {
            for (;;) {
                const uint32_t begin = Site3RecU32(rec, 0x2F4);
                if (begin == 0)
                    goto done;
                const int32_t n = static_cast<int32_t>(Site3RecU32(rec, 0x2F8) - begin) >> 2;
                if (index >= static_cast<uint32_t>(n))
                    goto done;
                y++;
                x = x0;
                index++;
                value = Site3Peek32(begin, (index - 1) * 4);
                if (value != 0)
                    break;
            }
        }
        while ((value & 0x80000000u) == 0) {
            value <<= 1;
            x++;
        }
        x++;
        value <<= 1;
        if (game::roles::buildings::CBuildingSiteRole::CanPlaceAt(x, y) == 0)
            return;
    }
done:
    if (obj->type == 0x31) {
        void *global = static_cast<void *>(game::simulation::CLogic::Current());
        void *sub = *reinterpret_cast<void **>(static_cast<uint8_t *>(global) + 0x24);
        const int32_t p = static_cast<int32_t>(obj->pos);
        ((void(CC_THISCALL *)(void *, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t))VFUNC(sub, 4))(
            sub, 0x3A, 0, p & 0xFFFF, p >> 16, 0, 0, 0);
    }
    static_cast<game::simulation::CBuilding *>(obj)->MarkFootprint();
    obj->RegisterForLogicUpdate(1);
    self->mode18C = 8;
}

/* case 8 (mode 8): the cell words of the object (id into 0x681E08, zero into 0x6829A4; the zero is the register bx, which the
   dispatch set to 0 and no code before this case changes), flags: bit 24 cleared, bit 25 set; then CBuilding::BecomeOwned (0x41F3D0) */
void Site3Mode8(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    (void)self;
    const uint32_t id = obj->id;
    const uint32_t cellId = obj->CellIndex();
    game::map::Landscape::Get().CellWords()[cellId] = static_cast<uint16_t>(id);
    const uint32_t cellZero = obj->CellIndex();
    game::map::Landscape::Get().ObjectStore()[cellZero] = 0;
    obj->RemoveFlag(ObjectFlags::Bit24);
    obj->AddFlag(ObjectFlags::Bit25);
    static_cast<game::simulation::CBuilding *>(obj)->BecomeOwned();
}

/* case 4 (mode 4): the first loop over the list (+0x2F4..+0x2F8) with the bit tests, the walk over the block at +0x330 (only
   when byte +6 of the record is set), the record's StateTest and the 0x402970 calls; then mode 5 with its cell words. */
void Site3Mode4(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    self->UpdateSectorsOf(obj);
    const uint8_t *rec = static_cast<const uint8_t *>(self->tableEntry);
    const int32_t width = game::map::Landscape::Get().Size();
    bool flag = false;
    int32_t count = 0;
    int32_t lastX = 0;   /* edi after the bit loop (the last set bit) */
    int32_t lastRow = 0; /* ebx after the bit loop (the last set bit) */

    /* first loop: each word of the list; count is the row counter, advanced for every word (zero or not) */
    uint32_t elem = Site3RecU32(rec, 0x2F4);
    if (elem != Site3RecU32(rec, 0x2F8)) {
        do {
            count++;
            if (Site3Peek32(elem, 0) != 0) {
                for (int bit = 31; bit >= 0; bit--) {
                    if ((Site3Peek32(elem, 0) & (1u << bit)) == 0)
                        continue;
                    const int32_t cellX = static_cast<int32_t>(obj->CellIndex());
                    const int32_t x = cellX % width - Site3RecS8(rec, 0) - bit + 31;
                    lastX = x;
                    const int32_t cellY = static_cast<int32_t>(obj->CellIndex());
                    const int32_t row = cellY / width - Site3RecS8(rec, 1) + count - 1;
                    lastRow = row;
                    game::map::Landscape::Get().StepFlags()[row * width + x] |= 7;
                    game::map::Landscape::Get().CellFlags()[obj->CellIndex()] |= 2;
                    if (game::roles::buildings::CBuildingSiteRole::CanPlaceAt(x, row) == 0)
                        flag = true;
                }
            }
            elem += 4;
        } while (elem != Site3RecU32(static_cast<const uint8_t *>(self->tableEntry), 0x2F8));
    }

    /* walk over the vector at +0x330, only when byte +6 of the record is set */
    if (rec[6] != 0) {
        const int32_t pos = static_cast<int32_t>(obj->pos);
        uint32_t block[7] = {0, 0, 0, 0, 0, 0, 0};
        block[0] = Site3Addr(rec + 0x330);
        block[1] = static_cast<uint32_t>((pos & 0xFFFF) - Site3RecS8(rec, 0) - 1);
        block[2] = static_cast<uint32_t>((pos >> 16) - Site3RecS8(rec, 1));
        S4R_FootprintBlockInit420250(block);
        uint32_t value = block[3];
        uint32_t index = block[4];
        int32_t yCur = static_cast<int32_t>(block[6]);
        int32_t xCur = static_cast<int32_t>(block[5]);
        for (;;) {
            if (value == 0) {
                for (;;) {
                    const uint32_t begin = Site3Peek32(block[0], 4);
                    if (begin == 0)
                        goto walk_done;
                    const int32_t n = static_cast<int32_t>(Site3Peek32(block[0], 8) - begin) >> 2;
                    if (index >= static_cast<uint32_t>(n))
                        goto walk_done;
                    xCur = static_cast<int32_t>(block[1]);
                    yCur++;
                    index++;
                    value = Site3Peek32(begin, (index - 1) * 4);
                    if (value != 0)
                        break;
                }
            }
            while ((value & 0x80000000u) == 0) {
                value <<= 1;
                xCur++;
            }
            value <<= 1;
            xCur++;
            const int32_t cell = yCur * width + xCur;
            if ((game::map::Landscape::Get().CellFlags()[cell] & 1) != 0) {
                reinterpret_cast<uint8_t *>(game::map::Landscape::Get().ShipWords())[2 * cell + 1] |= 0x10;
                if (game::map::Landscape::Get().CellWords()[cell] != 0)
                    flag = true;
            } else {
                /* bug of the original kept: the cell and the 0x402970 arguments are the x and row left in edi and ebx by the
                   first loop, not the values of this walk */
                game::map::Landscape::Get().StepFlags()[lastRow * width + lastX] |= 7;
                game::map::Landscape::Get().CellFlags()[obj->CellIndex()] |= 2;
                if (game::roles::buildings::CBuildingSiteRole::CanPlaceAt(lastX, lastRow) == 0)
                    flag = true;
            }
            game::map::Landscape::Get().ObjectStore()[cell] = 0;
            game::map::Landscape::Get().CellFlags()[cell] |= 8;
        }
    walk_done:;
        const int32_t pos2 = static_cast<int32_t>(obj->pos);
        const int32_t idx = ((pos2 >> 16) + Site3RecS8(rec, 0x2B)) * width + Site3RecS8(rec, 0x2A) + (pos2 & 0xFFFF);
        if (game::simulation::CBuilding::IsTypeGroupB(static_cast<unsigned>(static_cast<game::simulation::CBuilding *>(obj)->buildingType)))
            reinterpret_cast<uint8_t *>(game::map::Landscape::Get().ShipWords())[2 * idx + 1] |= 0x10;
    }

    /* the state test of the object's type: the cell of the object moved by the record's bytes +0x28 and +0x29 */
    if (game::simulation::CBuilding::StateTest(obj->type)) {
        const int32_t cellX = static_cast<int32_t>(obj->CellIndex());
        const int32_t x0 = cellX % width + Site3RecS8(rec, 0x28);
        const int32_t cellY = static_cast<int32_t>(obj->CellIndex());
        const int32_t y0 = cellY / width + Site3RecS8(rec, 0x29);
        game::map::Landscape::Get().StepFlags()[y0 * width + x0] |= 7;
        game::map::Landscape::Get().CellFlags()[obj->CellIndex()] |= 2;
        if (game::roles::buildings::CBuildingSiteRole::CanPlaceAt(x0, y0) == 0)
            return;
    }

    if (flag)
        return;
    if (game::simulation::CBuilding::StateTest(obj->type)) {
        const int32_t cellX = static_cast<int32_t>(obj->CellIndex());
        const int32_t x0 = cellX % width + Site3RecS8(rec, 0x28);
        const int32_t cellY = static_cast<int32_t>(obj->CellIndex());
        const int32_t y0 = cellY / width + Site3RecS8(rec, 0x29);
        void *global = static_cast<void *>(game::map::CTiling::Current());
        ((void(CC_THISCALL *)(void *, int32_t, int32_t))VFUNC(global, 3))(global, x0, y0);
    }

    /* mode 5, the cell words of the object, MarkFootprint, and the cell word 0x6829A4 cleared */
    self->mode18C = 5;
    const uint32_t id = obj->id;
    const uint32_t cellId = obj->CellIndex();
    game::map::Landscape::Get().CellWords()[cellId] = static_cast<uint16_t>(id);
    static_cast<game::simulation::CBuilding *>(obj)->MarkFootprint();
    const uint32_t cellZero = obj->CellIndex();
    game::map::Landscape::Get().ObjectStore()[cellZero] = 0;
}

}

void game::roles::buildings::CBuildingSiteRole::Slot3(game::simulation::ObjectBase *obj)
{
    /* flag 0x200 (Selected): slot 22 of this role with (obj, 1); then the logic update registration with 0xF; the flags are
       read again after both calls */
    if (obj->HasFlag(game::simulation::ObjectFlags::Selected))
        reinterpret_cast<void (CC_THISCALL *)(void *, void *, int)>(VFUNC(this, 22))(this, obj, 1);
    obj->RegisterForLogicUpdate(0xF);
    if (!obj->HasFlag(game::simulation::ObjectFlags::Bit12))
        return;

    /* the record of the object's second point (+0x4C: x low word, y high word): the sector id in the table 0x9A4124 (row width
       0x6829A8), then the dword of the record 0x9040FC + 20 * id; only its high word is used, and only for a zero test */
    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t point = static_cast<game::simulation::CBuilding *>(obj)->point4C;
    const uint16_t sector = game::map::Landscape::Get().TerritoryIndex()[(point >> 16) * width +
                                                             static_cast<int32_t>(static_cast<uint32_t>(point) & 0xFFFFu)];
    const uint32_t recordDword = GAME_VAR(uint32_t, 0x009040FCu + 20u * sector);
    const uint32_t recordHigh = recordDword >> 16;

    /* the object's type and the record word: nothing happens unless the type is 0x31 or 0x50, or the record word is set */
    if (obj->type != 0x31 && obj->type != 0x50 && recordHigh == 0)
        return;

    const uint32_t mode = this->mode18C;
    if (mode - 2u > 6u)
        return;
    switch (mode) {
    case 2:
        Site3Mode2(this, obj);
        return;
    case 3:
        Site3Mode3(this, obj);
        return;
    case 4:
        Site3Mode4(this, obj);
        return;
    case 5:
        Site3Mode5(this, obj);
        return;
    case 6:
        Site3Mode6(this, obj);
        Site3Mode7(this, obj);
        return;
    case 7:
        Site3Mode7(this, obj);
        return;
    case 8:
        Site3Mode8(this, obj);
        return;
    default:
        return;
    }
}

CC_THISCALL void S4R_CBuildingSiteRole_Slot3(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot3(obj);
    S4R_NO_TAIL_JUMP();
}

/* 0x42ACB0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump (0x429070, IBuildingRole::Dump)
   first, then the writes of the original, each item as ' ' value ' ': the list starts with ' ' 1 ' ' (an unsigned), then the
   dwords and bytes (int), the words (unsigned short), the flags (bool, through OutBoolByte: the byte is pushed as it is) and
   the int at +0x1C0. The float at +0x1C4 goes through OutFloatBits, which writes ' ', the float and ' '. The need bytes at
   +0x193, +0x195 and +0x197 and the byte at +0x190 are not printed; the table pointer at +0x178 is not printed. */
void game::roles::buildings::CBuildingSiteRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << ' ' << 1u << ' ';
    s << ' ' << static_cast<int>(field17C) << ' ';
    s << ' ' << static_cast<int>(gridSlot) << ' ';
    s << ' ' << static_cast<int>(field184) << ' ';
    s << ' ' << static_cast<int>(field188) << ' ';
    s << ' ' << static_cast<int>(mode18C) << ' ';
    s << ' ' << static_cast<int>(counter18D) << ' ';
    s << ' ' << static_cast<int>(byte18E) << ' ';
    s << ' ' << static_cast<int>(byte18F) << ' ';
    s << ' ' << static_cast<int>(counter191) << ' ';
    s << ' ' << static_cast<int>(byte192) << ' ';
    s << ' ' << static_cast<int>(delivered7) << ' ';
    s << ' ' << static_cast<int>(delivered32) << ' ';
    s << ' ' << static_cast<int>(delivered14) << ' ';
    s << ' ' << static_cast<int>(field19C) << ' ';
    s << ' ' << static_cast<int>(field1A0) << ' ';
    s << ' ' << static_cast<int>(field1A4) << ' ';
    s << ' ' << static_cast<int>(field1A8) << ' ';
    s << ' ' << static_cast<int>(field1AC) << ' ';
    s << ' ' << static_cast<uint16_t>(pile7) << ' ';
    s << ' ' << static_cast<uint16_t>(pile32) << ' ';
    s << ' ' << static_cast<uint16_t>(pile14) << ' ';
    s << ' ' << static_cast<uint16_t>(word1B6) << ' ';
    s << ' ';
    s.OutBoolByte(flag1B8);
    s << ' ';
    s << ' ';
    s.OutBoolByte(flag1B9);
    s << ' ';
    s << ' ';
    s.OutBoolByte(flag1BA);
    s << ' ';
    s << ' ';
    s.OutBoolByte(flag1BB);
    s << ' ';
    s << ' ';
    s.OutBoolByte(flag1BC);
    s << ' ';
    s << ' ';
    s.OutBoolByte(flag1BD);
    s << ' ';
    s << ' ' << static_cast<int>(field1C0) << ' ';
    uint32_t bits = 0;
    __builtin_memcpy(&bits, &amount1C4, sizeof bits);
    s.OutFloatBits(bits);
}

CC_THISCALL void S4R_CBuildingSiteRole_Dump(game::roles::buildings::CBuildingSiteRole *self, msvc6::OStream *stream)
{
    self->Dump(*stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSiteRole_AddWork(game::roles::buildings::CBuildingSiteRole *self, int32_t amount)
{
    self->AddWork(amount);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

CC_THISCALL uint32_t S4R_CBuildingSiteRole_AnyPileHasAvailable(game::roles::buildings::CBuildingSiteRole *self)
{
    uint32_t result = self->AnyPileHasAvailable() ? 1u : 0u;
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuildingSiteRole_PlaceCellsAndPiles(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj)
{
    self->PlaceCellsAndPiles(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int32_t S4R_CBuildingSiteRole_ProgressPercent(game::roles::buildings::CBuildingSiteRole *self)
{
    auto result = self->ProgressPercent();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_CDECL void S4R_CBuildingSiteRole_SetCellKindAndTile(int32_t x, int32_t y, int32_t kind)
{
    game::roles::buildings::CBuildingSiteRole::SetCellKindAndTile(x, y, kind);
    S4R_NO_TAIL_JUMP();
}

CC_CDECL int32_t S4R_CBuildingSiteRole_CanPlaceAt(int32_t x, int32_t y)
{
    const int32_t result = game::roles::buildings::CBuildingSiteRole::CanPlaceAt(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}
