/* CSimpleBuildingRole.cpp - CSimpleBuildingRole (CSimpleBuildingRole.hpp): 0x4255F0 (Destruct), 0x4255D0 (slot 2), 0x438990 (slot 1),
   0x425590 (slot 0), 0x425580 (slot 28), 0x4255A0 (slot 10), 0x4255B0 (slot 11), 0x425550 (slot 13), 0x425560 (slot 14),
   0x425570 (slot 17), 0x4255C0 (slot 23).
   0x4389F0 (slot 7, the type setter with the 0x72E154 kind table).
   0x439140 (slot 22).
   Not rebuilt yet (original code): slot 3 (0x438BF0), slot 19 (0x438B00), the stream constructor (0x438920). */
#include "s4.h"
#include "game/objects/CBuilding.hpp"
#include "msvc6.h"
#include "game/roles/buildings/CSimpleBuildingRole.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "msvc6_stream.h"
#include "game/simulation/CObjectList.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "engine/IEventEngine.hpp"
#include "resources/CGfxManager.hpp"
#include "game/CPlayerManager.hpp"

using game::BuildingKind;

using game::simulation::ObjectFlags;

/* game globals and the vtable of the base */
#define SIMPLE_TYPE_ID   GAME_VAR(int, 0x006293D8)   /* the role's type id (slot 0) */

namespace game {
namespace roles {
namespace buildings {

/* 0x4390B0 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The base step (slot 4) on the
   object; the building image (0x586370, the job counters at +0x4C); the group record's byte (the table 0x7D19C4, 48 bytes per
   group, the byte at out+0x2CB); the base's 0x429930 (the out block and the group); then, when byte +0x1D is 1 and the
   object's word +0x0C is 0x1B, the object-image record (0x4544B0) of the target object at out+0xC8. The out block's layout
   is not named yet. */
void game::roles::buildings::CSimpleBuildingRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
    const uint32_t player = building.Player();
    StorePlayerColour(record, player);
    StoreBaseImages(record, player);
    if (building.buildingKind == BuildingKind::Healerhut)
        StoreTargetImage(record.targets[0]);
}

/* 0x438A70 (thiscall, one argument: the object; ret 4): virtual slot 6, the start. The base step (0x42A160) on the object;
   the role's byte +0x17C and byte +0x1C are cleared and active is set to 1; the type setter (SetType) fills the entry and the
   dword at +0x20 from the building; 0x470C70 runs with 2; then, when the object's flag 0x200 is set, the virtual slot 22 runs
   with (the object, 0). */
void CSimpleBuildingRole::Slot6(game::simulation::ObjectBase *obj)
{
    ((void (CC_THISCALL *)(void *, void *))0x0042A160)(this, obj);
    byte17C = 0;
    byte1C = 0;
    active = 1;
    SetType(obj);
    ((void (CC_THISCALL *)(void *, int32_t))0x00470C70)(obj, 2);
    if (obj->HasFlag(ObjectFlags::Selected)) {
        void **vt = *reinterpret_cast<void ***>(this);
        ((void (CC_THISCALL *)(void *, void *, int))vt[22])(this, obj, 0);
    }
}

/* 0x4255F0 (thiscall, no arguments; ret 0): the destructor body, stores the IBuildingRole vptr */
void CSimpleBuildingRole::Destruct()
{
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x4255D0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CSimpleBuildingRole *CSimpleBuildingRole::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x438990 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump, then the constant 1 and the
   byte at +0x17C as an int, written as " 1 " then " " byte " " (the same pattern as the gather role's dump) */
void CSimpleBuildingRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    stream << (char)(' ');
    stream << (unsigned)(1);
    stream << (char)(' ');
    stream << (char)(' ');
    stream << (int)(byte17C);
    stream << (char)(' ');
}

/* 0x425590 (thiscall, no arguments; ret 0): virtual slot 0 */
int CSimpleBuildingRole::TypeId()
{
    return SIMPLE_TYPE_ID;
}

/* 0x425580 (thiscall, no arguments; ret 0): virtual slot 28 */
int CSimpleBuildingRole::ReturnOneSlot28()
{
    return 1;
}

/* 0x4255A0 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CSimpleBuildingRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x4255B0 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CSimpleBuildingRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x425550 (thiscall, one argument, unused; ret 4): virtual slot 13 */
uint32_t CSimpleBuildingRole::ReturnZeroSlot13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x425560 (thiscall, one argument, unused; ret 4): virtual slot 14 */
uint32_t CSimpleBuildingRole::ReturnZeroSlot14(int unused)
{
    (void)unused;
    return 0;
}

/* 0x425570 (thiscall, one argument, unused; ret 4): virtual slot 17 */
void CSimpleBuildingRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x4255C0 (thiscall, two arguments; ret 8): virtual slot 23 */
void CSimpleBuildingRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x4389F0 (thiscall, one argument: the building object; ret 4): virtual slot 7, the type setter (see the header) */
void CSimpleBuildingRole::SetType(game::simulation::ObjectBase *building)
{
    const game::RaceKind a = building->Race();
    uint32_t e = 83 * static_cast<unsigned>(a) + building->type;
    typeEntry = reinterpret_cast<uint8_t *>(0x0068CFB0) + 848 * e;
    if (building->buildingKind == BuildingKind::Healerhut) {
        field20 = 0;
        return;
    }
    int32_t kind = static_cast<int8_t>(reinterpret_cast<uint8_t *>(typeEntry)[0x1DE]);
    int32_t idx = 11 * kind + 770 * static_cast<int32_t>(a);
    uint32_t record = reinterpret_cast<uint32_t *>(0x0072E154)[idx];
    field20 = reinterpret_cast<uint32_t *>(record)[2];
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL void S4R_CSimpleBuildingRole_Destruct(game::roles::buildings::CSimpleBuildingRole *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::buildings::CSimpleBuildingRole *S4R_CSimpleBuildingRole_ScalarDeleting(game::roles::buildings::CSimpleBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSimpleBuildingRole_Dump(game::roles::buildings::CSimpleBuildingRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CSimpleBuildingRole_TypeId(game::roles::buildings::CSimpleBuildingRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSimpleBuildingRole_ReturnOneSlot28(game::roles::buildings::CSimpleBuildingRole *self)
{
    auto result = self->ReturnOneSlot28();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CSimpleBuildingRole_ReturnTrueSlot10(game::roles::buildings::CSimpleBuildingRole *self)
{
    auto result = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CSimpleBuildingRole_ReturnTrueSlot11(game::roles::buildings::CSimpleBuildingRole *self)
{
    auto result = self->ReturnTrueSlot11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CSimpleBuildingRole_ReturnZeroSlot13(game::roles::buildings::CSimpleBuildingRole *self, int unused)
{
    auto result = self->ReturnZeroSlot13(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CSimpleBuildingRole_ReturnZeroSlot14(game::roles::buildings::CSimpleBuildingRole *self, int unused)
{
    auto result = self->ReturnZeroSlot14(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSimpleBuildingRole_StepAndDraw(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSimpleBuildingRole_Slot6(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

namespace {

/* the message record of slot 22: the two copies are at 0x794648 (building type 0x1B, kind 0) and 0x793F20 (other types, kind 2).
   Field names are guesses from the use. The fields +0x14 and +0x15 are written only by the second copy. */
struct SimpleMessageRecord {
    const void *vtbl;       /* +0x00: not written here */
    uint32_t    kind;       /* +0x04: 0 or 2 */
    uint8_t     type;       /* +0x08: the low byte of the object's type word */
    uint8_t     race;       /* +0x09: the low nibble of the object's playerAndRace */
    uint8_t     active;     /* +0x0A: the role's byte +0x1D */
    uint8_t     one;        /* +0x0B: 1 */
    uint8_t     flagBit;    /* +0x0C: bit 0x1000 of the object's flags, as 0 or 1 */
    uint8_t     flagD;      /* +0x0D: 1 when the type entry's signed dword +0x1EC is above 0, else 0 */
    uint8_t     pad0E;      /* +0x0E: not written here */
    uint8_t     countNone;  /* +0x0F: CountOf(player, type, 0) */
    uint8_t     countBuilt; /* +0x10: CountOf(player, type, 1) */
    uint8_t     entryByte;  /* +0x11: the type entry's byte +0x1DE, written when the role's byte +0x1D is set */
    uint8_t     pad12;      /* +0x12 */
    uint8_t     pad13;      /* +0x13 */
    uint8_t     pad14;      /* +0x14: zeroed by the second copy only */
    uint8_t     pad15;      /* +0x15: zeroed by the second copy only */
};
static_assert(offsetof(SimpleMessageRecord, entryByte) == 0x11, "entryByte");
static_assert(offsetof(SimpleMessageRecord, pad15) == 0x15, "pad15");

}

/* 0x439140 (thiscall, two arguments: the object and the flag byte; ret 8): virtual slot 22. Fills one of two message records and
   sends a CEvn_Event with the type 0x25C (flag not 0) or 0x25A (flag 0). When the object's word +0x0C is 0x1B the record at 0x794648
   is used (kind 0, its byte +0x0D set only from the type entry), otherwise the record at 0x793F20 (kind 2, +0x14 and +0x15 zeroed).
   The original's EH frame only runs the event's destructor while unwinding (no catch block), and it is not reproduced here.
   The engine is not checked for null before the send, as in the original. */
void game::roles::buildings::CSimpleBuildingRole::Slot22(game::simulation::ObjectBase *obj, uint8_t flag)
{
    const bool typeIs1B = obj->type == 0x1B;
    SimpleMessageRecord &rec = *reinterpret_cast<SimpleMessageRecord *>(typeIs1B ? 0x00794648u : 0x00793F20u);
    rec.kind = typeIs1B ? 0u : 2u;
    rec.type = static_cast<uint8_t>(obj->type);
    rec.race = static_cast<uint8_t>(obj->Race());
    rec.active = byte1D;
    rec.one = 1;
    rec.flagBit = (static_cast<uint32_t>(obj->flags) & 0x1000u) != 0 ? 1 : 0;
    rec.flagD = 0;
    if (*reinterpret_cast<const int32_t *>(static_cast<const uint8_t *>(typeEntry) + 0x1EC) > 0)
        rec.flagD = 1;
    const int player = static_cast<int>(obj->Player());
    rec.countNone = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 0));
    rec.countBuilt = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 1));
    if (byte1D != 0)
        rec.entryByte = static_cast<const uint8_t *>(typeEntry)[0x1DE];
    if (!typeIs1B) {
        rec.pad14 = 0;
        rec.pad15 = 0;
    }

    const unsigned type = flag != 0 ? 0x25Cu : 0x25Au;
    engine::CEvn_Event ev(type, 0, typeIs1B ? 0x00794648u : 0x00793F20u);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

CC_THISCALL void S4R_CSimpleBuildingRole_Slot22(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::ObjectBase *obj, uint8_t flag)
{
    self->Slot22(obj, flag);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSimpleBuildingRole_NoOpSlot17(game::roles::buildings::CSimpleBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSimpleBuildingRole_NoOpSlot23(game::roles::buildings::CSimpleBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSimpleBuildingRole_SetType(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::ObjectBase *building)
{
    self->SetType(building);
    S4R_NO_TAIL_JUMP();
}
