/* CBarrackRole.cpp - CBarrackRole (CBarrackRole.hpp): 0x41E030 (slot 5), 0x41D6E0 (slot 2, the scalar deleting destructor), 0x41D700 (its body),
   0x41D6A0 (slot 0), 0x41D6B0 (slot 10), 0x41D6C0 (slot 11), 0x41D680 (slot 17), 0x41DAF0 (slot 19), 0x41E3B0 (slot 20),
   0x41D6D0 (slot 23), 0x41D690 (slot 28), 0x41D920 (slot 7, the footprint lookup), 0x41D850 (slot 1, the dump),
   0x41D960 (slot 6, the start with the piles), 0x41E220 (slot 22, the event). Not rebuilt: the step 0x41DB60 (slot 3), see the header. */
#include "s4.h"
#include "game/objects/CBuilding.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CBarrackRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CPile.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "engine/IEventEngine.hpp"

/* game globals and original functions */
#define BARRACK_TYPE_ID        GAME_VAR(int, 0x00628138)                /* the role's type id (slot 0) */
#define BARRACK_FOOTPRINTS     ((uint8_t *)0x0068CFB0)                  /* the footprint table, 0x350-byte records (CBuilding.cpp) */
#define BARRACK_FOOTPRINT_SIZE 0x350u                                   /* the size of a footprint record */
#define BARRACK_FOOTPRINT_KIND 83u                                      /* the index step of the object's kind (byte +0x20 & 0xF) */
#define BARRACK_SLOT28_VALUE   11                                       /* the value of slot 28 */

namespace game {
namespace roles {
namespace buildings {

/* 0x41D700 (thiscall, no arguments; ret 0): the destructor body */
void CBarrackRole::DestructorBody()
{
    CALL_OPERATOR_DELETE((void *)ids);
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x41D6E0 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2 */
game::roles::IBuildingRole *CBarrackRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if (flags & 1)
        CALL_OPERATOR_DELETE((void *)this);
    return this;
}

/* 0x41D850 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump (0x429070, IBuildingRole::Dump),
   then " 3 ", " mode " (the byte at +0x17C as an int), " count " (the number of ids; 0 when the vector is empty), then
   " id " for each id (16-bit values). */
void CBarrackRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(3) << (char)(' ');
    s << (char)(' ') << (int)mode << (char)(' ');
    uint8_t count = ids ? (uint8_t)(idsEnd - ids) : 0;
    s << (char)(' ') << (int)count << (char)(' ');
    for (int i = 0; i < count; i++)
        s << (char)(' ') << (unsigned short)ids[i] << (char)(' ');
}

/* 0x41D6A0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CBarrackRole::TypeId()
{
    return BARRACK_TYPE_ID;
}

/* 0x41D6B0 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CBarrackRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x41D6C0 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CBarrackRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x41D680 (thiscall, one argument; ret 4): virtual slot 17 */
void CBarrackRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x41DAF0 (thiscall, two arguments; ret 8): virtual slot 19 */
bool CBarrackRole::ReturnTrueSlot19(int a, int b)
{
    (void)a;
    (void)b;
    return true;
}

/* 0x41E3B0 (thiscall, one argument; ret 4): virtual slot 20 */
void CBarrackRole::NoOpSlot20(int unused)
{
    (void)unused;
}

/* 0x41D6D0 (thiscall, two arguments; ret 8): virtual slot 23 */
void CBarrackRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x41D690 (thiscall, no arguments; ret 0): virtual slot 28 */
int CBarrackRole::ReturnConstSlot28()
{
    return BARRACK_SLOT28_VALUE;
}

/* 0x41D920 (thiscall, one argument: the object; ret 4): virtual slot 7. The index is 83 * (byte +0x20 & 0xF) + the word at
   +0xC of the object; the record is 848 (0x350) bytes. */
void CBarrackRole::SelectFootprint(game::simulation::ObjectBase *obj)
{
    const game::RaceKind kind = obj->Race();
    uint16_t word0C = obj->type;
    uint32_t index = BARRACK_FOOTPRINT_KIND * static_cast<unsigned>(kind) + word0C;
    footprint = BARRACK_FOOTPRINTS + BARRACK_FOOTPRINT_SIZE * index;
}

}
}
}

/* the hook entries (thiscall; a forwarding call ends with its own ret, the barrier keeps the compiler from a jmp) */

CC_THISCALL game::roles::IBuildingRole *S4R_CBarrackRole_ScalarDeleting(game::roles::buildings::CBarrackRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CBarrackRole_DestructorBody(game::roles::buildings::CBarrackRole *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CBarrackRole_TypeId(game::roles::buildings::CBarrackRole *self)
{
    int r = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL uint8_t S4R_CBarrackRole_ReturnTrueSlot10(game::roles::buildings::CBarrackRole *self)
{
    bool r = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CBarrackRole_ReturnTrueSlot11(game::roles::buildings::CBarrackRole *self)
{
    bool r = self->ReturnTrueSlot11();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CBarrackRole_NoOpSlot17(game::roles::buildings::CBarrackRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CBarrackRole_ReturnTrueSlot19(game::roles::buildings::CBarrackRole *self, int a, int b)
{
    bool r = self->ReturnTrueSlot19(a, b);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CBarrackRole_Dump(game::roles::buildings::CBarrackRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBarrackRole_NoOpSlot20(game::roles::buildings::CBarrackRole *self, int unused)
{
    self->NoOpSlot20(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBarrackRole_NoOpSlot23(game::roles::buildings::CBarrackRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

/* 0x41DB00 (thiscall, one argument: the key; ret 4): virtual slot 13 (see the header) */
uint32_t game::roles::buildings::CBarrackRole::FindIdWhereValue(int key)
{
    if (ids == nullptr)
        return 0;
    const uint32_t count = static_cast<uint32_t>(idsEnd - ids);
    for (uint32_t i = 0; i < count; ++i) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[ids[i]];
        void **vt = *reinterpret_cast<void ***>(object);
        if (((int32_t (CC_THISCALL *)(void *))vt[15])(object) == key)
            return ids[i];
    }
    return 0;
}

CC_THISCALL uint32_t S4R_CBarrackRole_FindIdWhereValue(game::roles::buildings::CBarrackRole *self, int key)
{
    auto result = self->FindIdWhereValue(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CBarrackRole_ReturnConstSlot28(game::roles::buildings::CBarrackRole *self)
{
    int r = self->ReturnConstSlot28();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CBarrackRole_SelectFootprint(game::roles::buildings::CBarrackRole *self, game::simulation::ObjectBase *obj)
{
    self->SelectFootprint(obj);
    S4R_NO_TAIL_JUMP();
}

/* 0x41E030 (thiscall, two arguments: the object, the out block; ret 8): virtual slot 5 (see the header) */
void game::roles::buildings::CBarrackRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
    game::simulation::DrawRecord::PileImage *next = record.piles;
    AddListedRecords(ids, idsEnd, next);
}

CC_THISCALL void S4R_CBarrackRole_StepAndDraw(game::roles::buildings::CBarrackRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

/* 0x41D960 (thiscall, one argument: the object; ret 4): virtual slot 6 (see the header). The original's EH frame (0x5B2158)
   only guards the local object of the flag 0x1000 branch; it has no catch block, so it is not reproduced. */
void game::roles::buildings::CBarrackRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);                                                      /* 0x42A160 */
    mode = 2;
    for (int i = 0; i < static_cast<int8_t>(footprint[0x39]); ++i) {
        const int recX = static_cast<int8_t>(footprint[0x3C + 0x10 * i]);
        const int recY = static_cast<int8_t>(footprint[0x3D + 0x10 * i]);
        const int recKind = static_cast<int8_t>(footprint[0x3E + 0x10 * i]);
        const int recRole = static_cast<int8_t>(footprint[0x3F + 0x10 * i]);
        const int x = recX + obj->pos.X();
        const int y = recY + obj->pos.Y();
        const uint32_t pile = static_cast<uint32_t>(game::simulation::CPileManager::Instance()->Create(
            x, y, static_cast<uint8_t>(recKind), 0, static_cast<unsigned>(recRole), 0, 0, 0, 0));
        GivePileToOwner(game::simulation::CObjectList::Instance()[pile], obj->id);   /* 0x41A400 */
        /* the cell word of the pile's cell (the table at 0x6829A4, the row stride at 0x6829A8) goes to 0x402DB0 when nonzero */
        const int32_t width = GAME_VAR(int32_t, 0x006829A8);
        const uint16_t cellWord = GAME_VAR(uint16_t *, 0x006829A4)[y * width + x];
        if (cellWord != 0)
            ((uint32_t(CC_CDECL *)(uint32_t))0x00402DB0)(cellWord);                /* the result is not used */
        InsertOneWord(reinterpret_cast<uint8_t *>(this) + 0x180, idsEnd, static_cast<int>(pile));
    }
    if (obj->HasFlag(game::simulation::ObjectFlags::Selected))
        ((void (CC_THISCALL *)(void *, void *, int))VFUNC(this, 22))(this, obj, 0);
    if (obj->HasFlag(game::simulation::ObjectFlags::Bit12)) {
        /* the local object of the original: vptr 0x5C2524, 8, 0, the owner id, 0, 0 (its type is not known) */
        struct {
            void    *vtable;
            uint32_t cap;
            uint32_t zero08;
            uint32_t ownerId;
            uint32_t zero10;
            uint32_t zero14;
        } local;
        local.vtable = reinterpret_cast<void *>(0x005C2524);
        local.cap = 8;
        local.zero08 = 0;
        local.ownerId = ownerId;
        local.zero10 = 0;
        local.zero14 = 0;
        ((void (CC_THISCALL *)(void *, void *))VFUNC(obj, 31))(obj, &local);
    }
    obj->RegisterForLogicUpdate(0x1F);
}

/* 0x41E220 (thiscall, two arguments: the object and the flag; ret 8; returns the event engine's answer in al): virtual slot 22
   (see the header). The original's EH frame (0x5B21B9) has no catch block and no unwind action on the normal path; it is not
   reproduced. */
uint8_t game::roles::buildings::CBarrackRole::Slot22(game::simulation::ObjectBase *obj, int flag)
{
    GAME_VAR(uint32_t, 0x00794234) = 7;
    GAME_VAR(uint8_t, 0x00794239) = static_cast<uint8_t>(obj->Race());
    GAME_VAR(uint8_t, 0x00794238) = static_cast<uint8_t>(obj->type);
    GAME_VAR(uint8_t, 0x0079423B) = 1;
    GAME_VAR(uint8_t, 0x0079423C) = obj->HasFlag(game::simulation::ObjectFlags::Bit12) ? 1 : 0;
    GAME_VAR(uint8_t, 0x0079423D) = 0;
    const int player = static_cast<int>(obj->Player());
    GAME_VAR(uint8_t, 0x0079423F) = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 0));
    GAME_VAR(uint8_t, 0x00794240) = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 1));
    GAME_VAR(uint8_t, 0x0079423A) = byte1D;
    if (byte1D != 0)
        GAME_VAR(uint8_t, 0x00794241) = footprint[0x1DE];
    /* the ids: slot 10 and slot 15 of each id's object (the bytes go two apart, the first at 0x794245, the second at 0x794244) */
    for (uint32_t i = 0; ids != nullptr; ++i) {
        if (i >= static_cast<uint32_t>(idsEnd - ids))
            break;
        game::simulation::ObjectBase *first = game::simulation::CObjectList::Instance()[ids[i]];
        reinterpret_cast<uint8_t *>(0x00794245)[2 * i] =
            static_cast<uint8_t>(((uint8_t(CC_THISCALL *)(void *))VFUNC(first, 10))(first));
        game::simulation::ObjectBase *second = game::simulation::CObjectList::Instance()[ids[i]];
        reinterpret_cast<uint8_t *>(0x00794244)[2 * i] =
            static_cast<uint8_t>(((uint8_t(CC_THISCALL *)(void *))VFUNC(second, 15))(second));
    }
    /* the event: a CEvn_Event of the original's stack layout (0x24 bytes: the 0x18 of CEvn_Event, then the dword at +0x20) */
    struct {
        void    *vtable;
        uint32_t type;
        uint32_t wParam;
        uint32_t lParam;
        uint32_t extra;
        uint8_t  handled;
        uint8_t  pad15[0x0B];
        uint32_t tail20;
    } ev;
    engine::IEventEngine *events = engine::IEventEngine::Current();
    ev.vtable = CEvn_Event_vftable;
    ev.type = (static_cast<uint8_t>(flag) != 0) ? 0x25C : 0x25A;
    ev.wParam = 0;
    ev.lParam = 0x00794230;
    /* extra: the first word of the event engine's current handle, 0 when there is none (the same as the inline constructor) */
    void **target = events != nullptr ? events->CurrentHandle() : nullptr;
    ev.extra = target != nullptr ? static_cast<uint32_t>(reinterpret_cast<uintptr_t>(*target)) : 0;
    ev.handled = 0;
    ev.tail20 = 0;
    const bool sent = events->SendAMessage(*reinterpret_cast<engine::CEvn_Event *>(&ev));
    return sent ? 1 : 0;
}

CC_THISCALL void S4R_CBarrackRole_Slot6(game::roles::buildings::CBarrackRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CBarrackRole_Slot22(game::roles::buildings::CBarrackRole *self, game::simulation::ObjectBase *obj, int flag)
{
    uint8_t result = self->Slot22(obj, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
