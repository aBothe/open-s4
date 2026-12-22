/* game/roles/buildings/CBuildingSiteRole.cpp - the building role of a construction site (CBuildingSiteRole.hpp).
   Rebuilt: the default constructor 0x42A800, the stream constructor 0x42A960, the destructor body 0x42A950, the scalar deleting
   destructor 0x42A930 (slot 2), and the slots 0, 5, 6, 7, 10, 13, 14, 17, 19, 20, 23, 28 (see the header). The base constructors
   0x428D10 (default) and 0x428D70 (stream) are IBuildingRole's and are called by their original addresses. */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_stream.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "game/CObjectList.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/CPileManager.hpp"
#include "game/ai/CAIMain.hpp"
#include "resources/CGfxManager.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/map/Landscape.hpp"

using game::simulation::SettlerKind;

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* game globals and originals */
#define SITE_VTABLE            ((void *)0x005C50E0)            /* the vptr of CBuildingSiteRole */
#define SITE_TYPE_ID           GAME_VAR(int, 0x00628974)       /* the role type id returned by slot 0 */
#define ORIG_BASE_DEFAULT_CTOR ((void (CC_THISCALL *)(void *))0x00428D10)        /* IBuildingRole default ctor, no arguments */
#define ORIG_BASE_STREAM_CTOR  ((void (CC_THISCALL *)(void *, void *))0x00428D70) /* IBuildingRole stream ctor, one argument */
#define ORIG_THROW             ((void (CC_STDCALL *)(void *, const void *))0x005B0280) /* _CxxThrowException (stdcall) */
#define SITE_EXC_VTBL          ((const void *)0x005C1B88)      /* the exception object's vptr (only the vptr is stored) */
#define SITE_EXC_TI            ((const void *)0x0060C650)      /* the throw info of the bad version exception */

#define SITE_ATOF(p)            ((double (CC_CDECL *)(const char *))IAT_PTR(0x005C173C))(p)                     /* MSVCRT atof */

#define SITE_PILE_AMOUNT_SLOT  10     /* 0x28: the pile object's virtual slot: the amount the pile holds (no arguments) */


namespace game {
namespace roles {
namespace buildings {

namespace {

/* the exception of a bad version: an object with only its vptr, thrown with _CxxThrowException (the game's, as in CDecoObject) */
void __attribute__((noinline)) ThrowSiteVersion()
{
    struct {
        const void *vptr;
    } exc = {SITE_EXC_VTBL};
    ORIG_THROW(&exc, SITE_EXC_TI);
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

}

/* 0x42A800 (thiscall, no arguments; ret 0; returns the object): the default constructor. */
CBuildingSiteRole *CBuildingSiteRole::Construct()
{
    ORIG_BASE_DEFAULT_CTOR(this);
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
    const uint32_t kind = obj->byte20 & 0xFu;
    const uint32_t index = kind * 83u + static_cast<game::simulation::CBuilding *>(obj)->buildingType;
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
   0x1001000 set), targetId 0 and ownerId the object's id. Then the helpers 0x42CEE0 (the object) and 0x470C70 (0x10 on the
   object), and the AI manager's slot 11 with (5, the object's group, the object's id, 0). The helpers are not rebuilt; they are
   called by address. */
void CBuildingSiteRole::Slot6(game::simulation::ObjectBase *obj)
{
    amount1C4 = 0.0f;
    SelectTableEntry(obj);
    delivered7 = 0;
    delivered32 = 0;
    delivered14 = 0;

    const uint32_t kind = obj->byte20 & 0xFu;
    field1A8 = static_cast<int32_t>(((uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x00585FA0)(resources::CGfxManager::Current(), kind, 0x35u, 2u));

    const uint32_t needSum = static_cast<uint32_t>(need7) + static_cast<uint32_t>(need32) + static_cast<uint32_t>(need14);
    const int32_t divisor = static_cast<int32_t>(needSum * 200u);
    field1A0 = divisor;
    field1A4 = 0x1FFFE / divisor;

    obj->RemoveFlag(ObjectFlags::Bit25);
    obj->AddFlag(ObjectFlags::Bit12 | ObjectFlags::Bit24);
    targetId = 0;
    ownerId = obj->id;

    ((void (CC_THISCALL *)(void *, void *))0x0042CEE0)(this, obj);
    ((void (CC_THISCALL *)(void *, uint32_t))0x00470C70)(obj, 0x10u);

    void *manager = game::ai::CAIMain::Current();
    void **vt = *reinterpret_cast<void ***>(manager);
    /* Event takes four arguments (ret 0x10): the type 5, the group, the object's 16-bit id (zero-extended) and 0 (the original's ebx).
       Passing only the first two left the other two as stack leftovers; the AI event handler 0x515490 used that third value as an
       object id (an access violation in AttachRecord for a heap pointer). */
    ((void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t))vt[11])(
        manager, 5u, static_cast<uint32_t>(obj->byte20 >> 4), static_cast<uint32_t>(obj->id), 0u);
}

/* 0x42C6D0 (thiscall, no arguments; ret 0): virtual slot 9. The helper 0x42AC60 (no arguments) gives a count n; if n is
   positive, the flag1B8 toggle decides the group: when it is 1, it is cleared and 0x42CDE0, 0x42CE10, 0x42CEA0 and 0x42CE40
   run with n; otherwise it is set to 1 and 0x42CAE0, 0x42CBA0, 0x42CCF0 and 0x42CC60 run with n. The helpers are not
   rebuilt; they are called by address. */
void CBuildingSiteRole::Slot9()
{
    const int32_t n = ((int32_t (CC_THISCALL *)(void *))0x0042AC60)(this);
    if (n <= 0)
        return;
    if (flag1B8 == 1) {
        flag1B8 = 0;
        ((void (CC_THISCALL *)(void *, int32_t))0x0042CDE0)(this, n);
        ((void (CC_THISCALL *)(void *, int32_t))0x0042CE10)(this, n);
        ((void (CC_THISCALL *)(void *, int32_t))0x0042CEA0)(this, n);
        ((void (CC_THISCALL *)(void *, int32_t))0x0042CE40)(this, n);
    } else {
        flag1B8 = 1;
        ((void (CC_THISCALL *)(void *, int32_t))0x0042CAE0)(this, n);
        ((void (CC_THISCALL *)(void *, int32_t))0x0042CBA0)(this, n);
        ((void (CC_THISCALL *)(void *, int32_t))0x0042CCF0)(this, n);
        ((void (CC_THISCALL *)(void *, int32_t))0x0042CC60)(this, n);
    }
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
        ((void (CC_THISCALL *)(void *, uint32_t, int32_t, uint32_t, uint32_t))0x0041B6F0)(sink, x, y, kind, batch);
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
        ((void (CC_THISCALL *)(void *, void *))0x0042A690)(this, obj);
}

/* 0x42B2F0 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. No base step. The progress
   (field1AC) is kept in the window [field19C - counter191, field19C]: below field19C - counter191 it moves up by counter191,
   or to field19C when it is below field19C - 2 * counter191. The mid point (field1A0 - progress) / 2 selects the flags: below
   it, flags 2 and the step field1A4 * progress; else flags 3 and the step field1A4 * (progress - mid + 1). The value
   0xFFFF - step goes to out+0x5C (zero when it is above 0xFFFF). Then the building image (0x586370) with the object's byte
   +0x44 as the job and no job table. */
void CBuildingSiteRole::Slot5(game::simulation::ObjectBase *obj, uintptr_t *out)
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

    const int32_t mid = (field1A0 - progress) >> 1;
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
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(out) + 0x5C) = value <= 0xFFFFu ? value : 0u;
    GetBuildingImage(resources::CGfxManager::Current(), out, obj->byte20 & 0xF, static_cast<game::simulation::CBuilding *>(obj)->buildingType, flags, nullptr);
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

}
}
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

CC_THISCALL void S4R_CBuildingSiteRole_Slot5(game::roles::buildings::CBuildingSiteRole *self, game::simulation::ObjectBase *obj, uintptr_t *out)
{
    self->Slot5(obj, out);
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
    return *reinterpret_cast<const uint32_t *>(0x009040FC + 20u * id) >> 16;
}

CC_THISCALL uint32_t S4R_CBuildingSiteRole_OwnerCellRecordWord(game::roles::buildings::CBuildingSiteRole *self)
{
    auto result = self->OwnerCellRecordWord();
    S4R_NO_TAIL_JUMP();
    return result;
}
