/* CLookoutTowerRole.cpp - CLookoutTowerRole (CLookoutTowerRole.hpp): 0x425730 (TypeId), 0x425720 (Kind), 0x430D30 (Dump),
   0x425770 (ScalarDeleting), 0x430E30 (RunState), 0x430F30 (StepAndDraw), 0x430DD0 (Start), 0x430D90 (SetEntry), 0x430E10
   (StartTask), 0x425740, 0x425750, 0x4256F0, 0x425700, 0x425710, 0x425760 (the constant and empty slots).
   0x430F80 (slot 22, the event of the kind and counts; its EH frame is not reproduced).
   Not rebuilt: the stream constructor 0x430CA0, the factory 0x424E0F. */
#include "game/buildings/CBuildingLists.hpp"
#include "engine/IEventEngine.hpp"
#include "s4.h"
#include "msvc6_stream.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/buildings/CLookoutTowerRole.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/roles/RoleConstants.hpp"
#include "resources/CGfxManager.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/CPlayerManager.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/roles/buildings/CEyeCatcherRole.hpp"
#include "game/info/CBuildingInfoEx.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* game globals and the original functions still called (their stack cleanup as in the disassembly) */
#define LOOKOUT_KIND           9                            /* the lookout tower's kind number (slot 28) */

#define LOOKOUT_TICKS_IDLE         0x1F                     /* the task number passed to RegisterForLogicUpdate on the idle path */
#define LOOKOUT_TEXT_ID           0x992                    /* the text shown by RunState when the alert kind matches */


/* the dump (the MSVC6 operator<< overloads, the IAT addresses as in IBuildingRole.cpp) */

namespace game {
namespace roles {
namespace buildings {

namespace {

/* the building-type entry of an object: index Y = 83 * kind + word0C (kind = the byte at +0x20 and 0xF), entry = table + 848 * Y */
uint8_t *LookoutEntryFor(game::simulation::ObjectBase *obj)
{
    const game::RaceKind kind = obj->Race();
    unsigned y = 83 * static_cast<unsigned>(kind) + obj->type;
    return BuildingTypeEntry(y);
}

}

/* 0x425730 (thiscall, no arguments; ret 0): virtual slot 0 */
int CLookoutTowerRole::TypeId()
{
    return CLookoutTowerRole::GlobalTypeId();
}

/* 0x425720 (thiscall, no arguments; ret 0): virtual slot 28 */
int CLookoutTowerRole::Kind()
{
    return LOOKOUT_KIND;
}

/* 0x430D30 (thiscall, one argument: the stream; ret 4): virtual slot 1. The base dump, then " 1 " (the constant 1 as an
   unsigned) and " <flag> " (the flag at +0x17C as a bool). */
void CLookoutTowerRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (bool)(enemySighted != 0) << (char)(' ');
}

/* 0x425770 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
IBuildingRole *CLookoutTowerRole::ScalarDeleting(unsigned flags)
{
    IBuildingRole *self = this;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return self;
}

/* 0x430E30 (thiscall, one argument: the object; ret 4): virtual slot 3, the state machine. The state (the byte +4):
   1 waits for the object's slot 30 (0x478 test, a call on the role); 3 checks the area (0x51CDB0) and the flag +0x17C
   and, with the alert kind, shows the text; other states go to 3. Every path ends with the object's task (0x470C70). */
void CLookoutTowerRole::RunState(game::simulation::ObjectBase *obj)
{
    /* the object's flag 0x200 makes the role call its slot 22 (the original SEH frame at 0x430F80) with (obj, 1) first */
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 1);

    unsigned state = active;
    if (state == 1) {
        /* the state 1 waits for the role's slot 30 (0x430F13): on true it goes to state 3, else it sets the task only */
        if (AcquireTarget(static_cast<game::simulation::CBuilding *>(obj))) {
            active = 3;
            return;
        }
        obj->RegisterForLogicUpdate(LOOKOUT_TICKS_IDLE);
        return;
    }

    if (state == 3) {
        if (hasTarget == 0) {
            obj->RegisterForLogicUpdate(LOOKOUT_TICKS_IDLE);
            return;
        }
        int x = obj->pos.X();
        int y = obj->pos.Y();
        int kind = obj->Player();
        if (!S4R_AIMapCell_EnemyInArea_51CDB0(x, y, 0x20, 0x3C, kind)) {
            enemySighted = 0;
            obj->RegisterForLogicUpdate(LOOKOUT_TICKS_IDLE);
            return;
        }
        if (enemySighted != 0) {
            obj->RegisterForLogicUpdate(LOOKOUT_TICKS_IDLE);
            return;
        }
        /* the owner's role (the owner's field at +0x58) applies the kind 0x10 (IBuildingRole::ApplyKind, 0x42A3C0) */
        game::simulation::ObjectBase *owner = CObjectList::Instance()[ownerId];
        static_cast<game::simulation::CBuilding *>(owner)->role->ApplyKind(0x10);
        if (kind == game::CPlayerManager::LocalPlayer())
            game::CTextMsgHandler::ShowMessageAt(LOOKOUT_TEXT_ID, kind, x, y);
        enemySighted = 1;
        obj->RegisterForLogicUpdate(LOOKOUT_TICKS_IDLE);
        return;
    }

    /* other states: state 3, then the task */
    active = 3;
    obj->RegisterForLogicUpdate(LOOKOUT_TICKS_IDLE);
}

/* 0x430F30 (thiscall, two arguments: the object and a value; ret 8): virtual slot 5 */
void game::roles::buildings::CLookoutTowerRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
    StoreBaseImages(record, building.Player());
}

/* 0x430DD0 (thiscall, one argument: the object; ret 4): virtual slot 6 */
void CLookoutTowerRole::Start(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);                                       /* 0x42A160 */
    active = 1;
    obj->RegisterForLogicUpdate(2);
    enemySighted = 0;
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 0);
}

/* 0x430D90 (thiscall, one argument: the object; ret 4): virtual slot 7 */
void CLookoutTowerRole::SetEntry(game::simulation::ObjectBase *obj)
{
    entry = LookoutEntryFor(obj);
}

/* 0x430E10 (thiscall, two arguments: the object and an unused value; ret 8; returns true): virtual slot 19 */
bool CLookoutTowerRole::StartTask(game::simulation::ObjectBase *obj, int unused)
{
    (void)unused;
    hasTarget = 1;
    active = 3;
    obj->RegisterForLogicUpdate(LOOKOUT_TICKS_IDLE);
    return true;
}

/* 0x425740 (thiscall, no arguments; ret 0; returns true): virtual slot 10 */
bool CLookoutTowerRole::ReturnTrue()
{
    return true;
}

/* 0x425750 (thiscall, no arguments; ret 0; returns true): virtual slot 11 */
bool CLookoutTowerRole::ReturnTrue11()
{
    return true;
}

/* 0x4256F0 (thiscall, one argument; ret 4; returns 0): virtual slot 13 */
int CLookoutTowerRole::ReturnZero13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x425700 (thiscall, one argument; ret 4; returns 0): virtual slot 14 */
int CLookoutTowerRole::ReturnZero14(int unused)
{
    (void)unused;
    return 0;
}

/* 0x425710 (thiscall, one argument; ret 4): virtual slot 17, empty */
void CLookoutTowerRole::NoOp17(int unused)
{
    (void)unused;
}

/* 0x425760 (thiscall, two arguments; ret 8): virtual slot 23, empty */
void CLookoutTowerRole::NoOp23(int a, int b)
{
    (void)a;
    (void)b;
}

}
}
}

/* the hook entries (thiscall, the stack cleanup of each original) */
CC_THISCALL int S4R_CLookoutTowerRole_TypeId(game::roles::buildings::CLookoutTowerRole *self)
{
    int result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CLookoutTowerRole_Kind(game::roles::buildings::CLookoutTowerRole *self)
{
    int result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x430CA0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The original enters EH state 0 after
   the base load; the unwind action is IBuildingRole::SetVtableOnly (0x41D840). Then the vtable 0x5C4C20, the version (must be 1)
   and the bool enemySighted (stored as a byte, 0 or 1). */
game::roles::buildings::CLookoutTowerRole *game::roles::buildings::CLookoutTowerRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadFromStream(stream);
    msvc6::UnwindGuard onThrow([this] { IBuildingRole::SetVtableOnly(); });
    *reinterpret_cast<uintptr_t *>(this) = EXE_ADDRESS(0x005C4C20u);

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    stream >> (reinterpret_cast<bool *>(&enemySighted));
    onThrow.Dismiss();
    return this;
}

game::roles::buildings::CLookoutTowerRole *CC_THISCALL S4R_CLookoutTowerRole_ConstructForLoad(game::roles::buildings::CLookoutTowerRole *self, void *stream)
{
    game::roles::buildings::CLookoutTowerRole *const result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

CC_THISCALL void S4R_CLookoutTowerRole_Dump(game::roles::buildings::CLookoutTowerRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::IBuildingRole *S4R_CLookoutTowerRole_ScalarDeleting(game::roles::buildings::CLookoutTowerRole *self, unsigned flags)
{
    game::roles::IBuildingRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CLookoutTowerRole_RunState(game::roles::buildings::CLookoutTowerRole *self, game::simulation::ObjectBase *obj)
{
    self->RunState(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CLookoutTowerRole_StepAndDraw(game::roles::buildings::CLookoutTowerRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CLookoutTowerRole_Start(game::roles::buildings::CLookoutTowerRole *self, game::simulation::ObjectBase *obj)
{
    self->Start(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CLookoutTowerRole_SetEntry(game::roles::buildings::CLookoutTowerRole *self, game::simulation::ObjectBase *obj)
{
    self->SetEntry(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CLookoutTowerRole_StartTask(game::roles::buildings::CLookoutTowerRole *self, game::simulation::ObjectBase *obj, int unused)
{
    bool result = self->StartTask(obj, unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CLookoutTowerRole_ReturnTrue(game::roles::buildings::CLookoutTowerRole *self)
{
    bool result = self->ReturnTrue();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CLookoutTowerRole_ReturnTrue11(game::roles::buildings::CLookoutTowerRole *self)
{
    bool result = self->ReturnTrue11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CLookoutTowerRole_ReturnZero13(game::roles::buildings::CLookoutTowerRole *self, int unused)
{
    int result = self->ReturnZero13(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CLookoutTowerRole_ReturnZero14(game::roles::buildings::CLookoutTowerRole *self, int unused)
{
    int result = self->ReturnZero14(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CLookoutTowerRole_NoOp17(game::roles::buildings::CLookoutTowerRole *self, int unused)
{
    self->NoOp17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CLookoutTowerRole_NoOp23(game::roles::buildings::CLookoutTowerRole *self, int a, int b)
{
    self->NoOp23(a, b);
    S4R_NO_TAIL_JUMP();
}

/* 0x430F80 (thiscall, two arguments: the object and the flag; ret 8; returns the event engine's answer in al): virtual slot 22
   (see the header). The original's EH frame (0x5B2A69) has no catch block and no unwind action on the normal path; it is not
   reproduced. */
uint8_t game::roles::buildings::CLookoutTowerRole::Slot22(game::simulation::ObjectBase *obj, int flag)
{
    game::roles::buildings::CEyeCatcherRole::StatDword4() = 0;
    game::roles::buildings::CEyeCatcherRole::StatRace() = static_cast<uint8_t>(obj->Race());
    game::roles::buildings::CEyeCatcherRole::StatTypeLow() = static_cast<uint8_t>(obj->type);
    game::roles::buildings::CEyeCatcherRole::StatByteB() = 0;
    game::roles::buildings::CEyeCatcherRole::StatByteD() = 0;
    const int player = static_cast<int>(obj->Player());
    game::roles::buildings::CEyeCatcherRole::StatCount0() = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 0));
    game::roles::buildings::CEyeCatcherRole::StatCount1() = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 1));
    game::roles::buildings::CEyeCatcherRole::StatByteA() = hasTarget;
    if (hasTarget != 0)
        game::roles::buildings::CEyeCatcherRole::StatFootprint() = entry[0x1DE];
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

CC_THISCALL uint8_t S4R_CLookoutTowerRole_Slot22(game::roles::buildings::CLookoutTowerRole *self, game::simulation::ObjectBase *obj, int flag)
{
    uint8_t result = self->Slot22(obj, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
