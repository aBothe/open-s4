/* CBigTempleRole.cpp - CBigTempleRole (CBigTempleRole.hpp): 0x41E760 (TypeId), 0x41E750 (Kind), 0x41E7D0 (Dump),
   0x41E7A0 (ScalarDeleting), 0x41E8C0 (RunState), 0x41E9E0 (StepAndDraw), 0x41E870 (Start), 0x41E830 (SetEntry),
   0x41E970 (StartPlacement), 0x41E770, 0x41E780, 0x41E720, 0x41E730, 0x41E740, 0x41E790 (the constant and empty slots).
   0x41EA20 (slot 22, the event of the building's kind and counts; its EH frame is not reproduced).
   Not rebuilt: the stream constructor 0x41E690, the factory 0x425075. */
#include "game/buildings/CBuildingLists.hpp"
#include "engine/IEventEngine.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "msvc6_stream.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/buildings/CBigTempleRole.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/statistics/CStatistic.hpp"
#include "resources/CGfxManager.hpp"
#include "game/roles/buildings/CEyeCatcherRole.hpp"
#include "game/info/CBuildingInfoEx.hpp"

using game::simulation::ObjectFlags;

/* game globals and the original functions still called (their stack cleanup as in the disassembly) */
#define BIGTEMPLE_KIND         0x11                         /* the big temple's kind number (slot 28) */

#define BIGTEMPLE_TICKS_IDLE    0x1F                        /* the task number of the idle path (RegisterForLogicUpdate) */
#define BIGTEMPLE_TICKS_NEXT    0x0E                        /* the task number when an order is set */


/* the dump (the MSVC6 operator<< overloads, the IAT addresses as in IBuildingRole.cpp) */

namespace game {
namespace roles {
namespace buildings {

namespace {

/* the building-type entry of an object: index Y = 83 * kind + word0C (kind = the byte at +0x20 and 0xF), entry = table + 848 * Y */
uint8_t *BigTempleEntryFor(game::simulation::ObjectBase *obj)
{
    const game::RaceKind kind = obj->Race();
    unsigned y = 83 * static_cast<unsigned>(kind) + obj->type;
    return BuildingTypeEntry(y);
}

}

/* 0x41E760 (thiscall, no arguments; ret 0): virtual slot 0 */
int CBigTempleRole::TypeId()
{
    return CBigTempleRole::GlobalTypeId();
}

/* 0x41E750 (thiscall, no arguments; ret 0): virtual slot 28 */
int CBigTempleRole::Kind()
{
    return BIGTEMPLE_KIND;
}

/* 0x41E7D0 (thiscall, one argument: the stream; ret 4): virtual slot 1. The base dump, then " 2 " (the constant 2) and
   " <counter> " (the counter at +0x17C as an int). */
void CBigTempleRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(2) << (char)(' ');
    s << (char)(' ') << (int)(orders17C) << (char)(' ');
}

/* 0x41E7A0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
IBuildingRole *CBigTempleRole::ScalarDeleting(unsigned flags)
{
    IBuildingRole *self = this;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return self;
}

/* 0x41E8C0 (thiscall, one argument: the object; ret 4): virtual slot 3, the state machine. States other than 2 and 3 do
   nothing. State 2 counts the flag05 up to the entry's limit; state 3 starts a placement when the object has the flag
   0x1000, then sets the task 0x0E (with the entry's flag at 0x1E0 nonzero) or 0x1F (when the counter is below 10). */
void CBigTempleRole::RunState(game::simulation::ObjectBase *obj)
{
    /* the object's flag 0x200 makes the role call its slot 22 (the original SEH frame at 0x41EA20) with (obj, 1) first */
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 1);

    unsigned state = active;
    if (state == 2) {
        unsigned limit = entry[0x1E0];
        if (flag05 > limit) {
            flag05 = 0;
            active = 3;
            obj->RegisterForLogicUpdate(1);
            return;
        }
        flag05 = (uint8_t)(flag05 + 1);
        obj->RegisterForLogicUpdate(BIGTEMPLE_TICKS_NEXT);
        return;
    }
    if (state != 3)
        return;

    if (obj->HasFlag(ObjectFlags::Working))
        StartPlacement(obj);
    if (orders17C >= 10)
        return;
    if (entry[0x1E0] != 0) {
        flag05 = 0;
        active = 2;
        obj->RegisterForLogicUpdate(BIGTEMPLE_TICKS_NEXT);
        return;
    }
    obj->RegisterForLogicUpdate(BIGTEMPLE_TICKS_IDLE);
}

/* 0x41E9E0 (thiscall, two arguments: the object and a value; ret 8): virtual slot 5 */
void game::roles::buildings::CBigTempleRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
}

/* 0x41E870 (thiscall, one argument: the object; ret 4): virtual slot 6 */
void CBigTempleRole::Start(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);                                       /* 0x42A160 */
    active = 3;
    game::statistics::CStatistic::AddClampedAmountB(obj->Player());   /* 0x4B7480; the eax is not read */
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 0);
    obj->RegisterForLogicUpdate(BIGTEMPLE_TICKS_IDLE);
}

/* 0x41E830 (thiscall, one argument: the object; ret 4): virtual slot 7 */
void CBigTempleRole::SetEntry(game::simulation::ObjectBase *obj)
{
    entry = BigTempleEntryFor(obj);
}

/* 0x41E970 (thiscall, one argument: the object; ret 4): the placement helper of RunState. The cell index of the object
   (0x4202B0) must be free in both tables (the byte's bit 1 clear and the word zero); then 0x455370 gets the object's
   position (+0x48: x low word, y high word), the kind (byte +0x20 >> 4), the entry's byte +0x1DE, 1 and 2, and the
   counter +0x17C goes up. */
void CBigTempleRole::StartPlacement(game::simulation::ObjectBase *obj)
{
    unsigned index = static_cast<game::simulation::CBuilding *>(obj)->FootprintCellIndex();
    if ((game::map::Landscape::Get().CellFlags()[index] & 1) != 0)
        return;
    if (::game::map::Landscape::Get().CellWords()[index] != 0)
        return;

    /* the target position: the building's point48: low word x, high word y (signed) */
    uint32_t target = static_cast<uint32_t>(static_cast<game::simulation::CBuilding *>(obj)->point48);
    int x = (int)(target & 0xFFFF);
    int y = (int)((int32_t)target >> 16);
    int player = obj->Player();
    int entryValue = static_cast<int8_t>(entry[0x1DE]);
    game::simulation::CSettlers::Instance().PlaceOrder(x, y, player, entryValue, 1, 2); /* 0x455370: the player, then the kind */
    orders17C = (uint8_t)(orders17C + 1);
}

/* 0x41E770 (thiscall, no arguments; ret 0; returns true): virtual slot 10 */
bool CBigTempleRole::ReturnTrue()
{
    return true;
}

/* 0x41E780 (thiscall, no arguments; ret 0; returns true): virtual slot 11 */
bool CBigTempleRole::ReturnTrue11()
{
    return true;
}

/* 0x41E720 (thiscall, one argument; ret 4; returns 0): virtual slot 13 */
int CBigTempleRole::ReturnZero13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x41E730 (thiscall, one argument; ret 4; returns 0): virtual slot 14 */
int CBigTempleRole::ReturnZero14(int unused)
{
    (void)unused;
    return 0;
}

/* 0x41E740 (thiscall, one argument; ret 4): virtual slot 17, empty */
void CBigTempleRole::NoOp17(int unused)
{
    (void)unused;
}

/* 0x41E790 (thiscall, two arguments; ret 8): virtual slot 23, empty */
void CBigTempleRole::NoOp23(int a, int b)
{
    (void)a;
    (void)b;
}

}
}
}

/* the hook entries (thiscall, the stack cleanup of each original) */
CC_THISCALL int S4R_CBigTempleRole_TypeId(game::roles::buildings::CBigTempleRole *self)
{
    int result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CBigTempleRole_Kind(game::roles::buildings::CBigTempleRole *self)
{
    int result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x41E680 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The original enters EH state 0 after
   the base load; the unwind action is IBuildingRole::SetVtableOnly (0x41D840). Then the vtable 0x5C44F4 and the version: 1 sets
   orders17C to 0, 2 reads it (a short, the low byte kept), any other version throws the invalid-map exception. */
game::roles::buildings::CBigTempleRole *game::roles::buildings::CBigTempleRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadFromStream(stream);
    msvc6::UnwindGuard onThrow([this] { IBuildingRole::SetVtableOnly(); });
    *reinterpret_cast<uintptr_t *>(this) = EXE_ADDRESS(0x005C44F4u);

    unsigned version = 0;
    stream >> (&version);
    if (version == 1) {
        orders17C = 0;
    } else if (version == 2) {
        short raw = 0;
        stream >> (&raw);
        orders17C = static_cast<uint8_t>(raw);
    } else {
        game::persistence::ThrowInvalidEntityVersion();
    }
    onThrow.Dismiss();
    return this;
}

game::roles::buildings::CBigTempleRole *CC_THISCALL S4R_CBigTempleRole_ConstructForLoad(game::roles::buildings::CBigTempleRole *self, void *stream)
{
    game::roles::buildings::CBigTempleRole *const result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

CC_THISCALL void S4R_CBigTempleRole_Dump(game::roles::buildings::CBigTempleRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::IBuildingRole *S4R_CBigTempleRole_ScalarDeleting(game::roles::buildings::CBigTempleRole *self, unsigned flags)
{
    game::roles::IBuildingRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBigTempleRole_RunState(game::roles::buildings::CBigTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->RunState(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBigTempleRole_StepAndDraw(game::roles::buildings::CBigTempleRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBigTempleRole_Start(game::roles::buildings::CBigTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->Start(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBigTempleRole_SetEntry(game::roles::buildings::CBigTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->SetEntry(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBigTempleRole_StartPlacement(game::roles::buildings::CBigTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->StartPlacement(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CBigTempleRole_ReturnTrue(game::roles::buildings::CBigTempleRole *self)
{
    bool result = self->ReturnTrue();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CBigTempleRole_ReturnTrue11(game::roles::buildings::CBigTempleRole *self)
{
    bool result = self->ReturnTrue11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CBigTempleRole_ReturnZero13(game::roles::buildings::CBigTempleRole *self, int unused)
{
    int result = self->ReturnZero13(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CBigTempleRole_ReturnZero14(game::roles::buildings::CBigTempleRole *self, int unused)
{
    int result = self->ReturnZero14(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBigTempleRole_NoOp17(game::roles::buildings::CBigTempleRole *self, int unused)
{
    self->NoOp17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBigTempleRole_NoOp23(game::roles::buildings::CBigTempleRole *self, int a, int b)
{
    self->NoOp23(a, b);
    S4R_NO_TAIL_JUMP();
}

/* 0x41EA20 (thiscall, two arguments: the object and the flag; ret 8; returns the event engine's answer in al): virtual slot 22
   (see the header). The original's EH frame (0x5B21F9) has no catch block and no unwind action on the normal path; it is not
   reproduced. */
uint8_t game::roles::buildings::CBigTempleRole::Slot22(game::simulation::ObjectBase *obj, int flag)
{
    game::roles::buildings::CEyeCatcherRole::StatDword4() = 0;
    game::roles::buildings::CEyeCatcherRole::StatRace() = static_cast<uint8_t>(obj->Race());
    game::roles::buildings::CEyeCatcherRole::StatTypeLow() = static_cast<uint8_t>(obj->type);
    game::roles::buildings::CEyeCatcherRole::StatByteC() = 1;
    game::roles::buildings::CEyeCatcherRole::StatByteB() = 0;
    game::roles::buildings::CEyeCatcherRole::StatByteD() = 0;
    const int player = static_cast<int>(obj->Player());
    game::roles::buildings::CEyeCatcherRole::StatCount0() = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 0));
    game::roles::buildings::CEyeCatcherRole::StatCount1() = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 1));
    game::roles::buildings::CEyeCatcherRole::StatByteA() = hasTarget;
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
    ev.type = (static_cast<uint8_t>(flag) != 0) ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    ev.wParam = 0;
    ev.lParam = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&game::info::CBuildingInfoEx::Instance()));
    /* extra: the first word of the event engine's current handle, 0 when there is none (the same as the inline constructor) */
    void **target = events != nullptr ? events->CurrentHandle() : nullptr;
    ev.extra = target != nullptr ? static_cast<uint32_t>(reinterpret_cast<uintptr_t>(*target)) : 0;
    ev.handled = 0;
    ev.tail20 = 0;
    const bool sent = events->SendAMessage(*reinterpret_cast<engine::CEvn_Event *>(&ev));
    return sent ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CBigTempleRole_Slot22(game::roles::buildings::CBigTempleRole *self, game::simulation::ObjectBase *obj, int flag)
{
    uint8_t result = self->Slot22(obj, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
