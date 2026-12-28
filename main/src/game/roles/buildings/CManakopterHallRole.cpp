/* CManakopterHallRole.cpp - CManakopterHallRole (CManakopterHallRole.hpp): 0x4314A0 (TypeId), 0x431510 (ScalarDeleting), 0x431620
   (DestroyBody), 0x4314D0 (Kind), 0x431740 (SetTableEntry), 0x4314E0 and 0x4314F0 (ReturnTrue, ReturnTrue11), 0x4314B0 and 0x4314C0
   (ReturnZero, slots 13 and 14), 0x431500 (NoOp23).
   Also rebuilt: slot 1 0x431630 (Dump), slot 3 0x4317F0 (Step), slot 5 0x431A10. Not rebuilt (original code): slot 6 0x431780 (rebuilt,
   see below), slot 17 0x431AA0, slot 19 0x4317E0, slot 22 0x431A90 (see the header). */
#include "game/ai/AIMaskTables.hpp"
#include "s4.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/objects/CBuilding.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/buildings/CManakopterHallRole.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/simulation/FlyingEntityBuckets.hpp"
#include "resources/CGfxManager.hpp"
#include "game/roles/settlers/CShamanRole.hpp"
#include "BBSupportImports.h"

/* game globals and constants */
#define MANA_KIND             0x15                         /* the constant of slot 28 (its meaning is not known) */

/* the IBuildingRole vptr (0x5C4244) that the destructor body stores */

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

namespace game {
namespace roles {
namespace buildings {

/* 0x431460 (thiscall, no arguments; ret 0; returns this): the constructor. The base constructor S4R_RoleBaseConstruct428D10
   (0x428D10), the vptr 0x5C5A6C, then zero in the seven dwords +0x17C to +0x194 (eax is zero and the object is returned). */
CManakopterHallRole *CManakopterHallRole::Construct()
{
    S4R_RoleBaseConstruct428D10(this);
    vtable = reinterpret_cast<void *>(EXE_ADDRESS(0x005C5A6C));
    field17C = 0;
    counter180 = 0;
    counter184 = 0;
    field188 = 0;
    field18C = 0;
    field190 = 0;
    field194 = 0;
    return this;
}

/* 0x4314A0 (thiscall, no arguments; ret 0) */
int CManakopterHallRole::TypeId()
{
    return CManakopterHallRole::GlobalTypeId();
}

/* 0x431510 (thiscall, one argument: the flags; ret 4) */
CManakopterHallRole *CManakopterHallRole::ScalarDeleting(unsigned flags)
{
    DestroyBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x431620 (thiscall, no arguments; ret 0) */
void CManakopterHallRole::DestroyBody()
{
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x4314D0 (thiscall, no arguments; ret 0) */
int CManakopterHallRole::Kind()
{
    return MANA_KIND;
}

/* 0x431740 (thiscall, one argument: the object; ret 4) */
void CManakopterHallRole::SetTableEntry(game::simulation::ObjectBase *object)
{
    if (object == nullptr)
        return;
    uint32_t kindPart = (uint32_t)(static_cast<unsigned>(object->Race()));
    uint32_t index = kindPart * kBuildingTypeKindStep + object->type;
    tableEntry = BuildingTypeEntry(index);
}

/* 0x4314E0 (thiscall, no arguments; ret 0) */
bool CManakopterHallRole::ReturnTrue()
{
    return true;
}

/* 0x4314F0 (thiscall, no arguments; ret 0) */
bool CManakopterHallRole::ReturnTrue11()
{
    return true;
}

/* 0x4314B0 and 0x4314C0 (thiscall, one argument, unused; ret 4) */
int CManakopterHallRole::ReturnZero(int unused)
{
    return 0;
}

/* 0x431500 (thiscall, two arguments, unused; ret 8) */
void CManakopterHallRole::NoOp23(int a, int b)
{
}

void CManakopterHallRole::NoOp22(int a, int b)
{
}

}
}
}

/* the hook thunks (thiscall; each ends in its own ret N) */
CC_THISCALL game::roles::buildings::CManakopterHallRole *S4R_CManakopterHallRole_Construct(game::roles::buildings::CManakopterHallRole *self)
{
    auto result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CManakopterHallRole_TypeId(game::roles::buildings::CManakopterHallRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CManakopterHallRole *S4R_CManakopterHallRole_ScalarDeleting(game::roles::buildings::CManakopterHallRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CManakopterHallRole_DestroyBody(game::roles::buildings::CManakopterHallRole *self)
{
    self->DestroyBody();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CManakopterHallRole_Kind(game::roles::buildings::CManakopterHallRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CManakopterHallRole_SetTableEntry(game::roles::buildings::CManakopterHallRole *self, game::simulation::ObjectBase *object)
{
    self->SetTableEntry(object);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CManakopterHallRole_ReturnTrue(game::roles::buildings::CManakopterHallRole *self)
{
    auto result = self->ReturnTrue();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CManakopterHallRole_ReturnTrue11(game::roles::buildings::CManakopterHallRole *self)
{
    auto result = self->ReturnTrue11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CManakopterHallRole_ReturnZero13(game::roles::buildings::CManakopterHallRole *self, int unused)
{
    auto result = self->ReturnZero(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CManakopterHallRole_ReturnZero14(game::roles::buildings::CManakopterHallRole *self, int unused)
{
    auto result = self->ReturnZero(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CManakopterHallRole_NoOp23(game::roles::buildings::CManakopterHallRole *self, int a, int b)
{
    self->NoOp23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CManakopterHallRole_NoOp22(game::roles::buildings::CManakopterHallRole *self, int a, int b)
{
    self->NoOp22(a, b);
    S4R_NO_TAIL_JUMP();
}

/* 0x4317E0 (thiscall, two arguments, unused; ret 8): virtual slot 19, returns false (xor al, al) */
bool game::roles::buildings::CManakopterHallRole::ReturnFalse19(int a, int b)
{
    (void)a;
    (void)b;
    return false;
}

uint8_t CC_THISCALL S4R_CManakopterHallRole_ReturnFalse19(game::roles::buildings::CManakopterHallRole *self, int a, int b)
{
    const uint8_t result = self->ReturnFalse19(a, b);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x431780 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup (see the header) */
void game::roles::buildings::CManakopterHallRole::Setup(game::simulation::ObjectBase *object)
{
    RoleBaseInit(this, object);                                   /* 0x42A160 */
    active = 2;
    field17C = game::roles::buildings::CManakopterHallRole::SavedField17C();
    counter180 = game::roles::buildings::CManakopterHallRole::SavedCounter180();
    counter184 = game::roles::buildings::CManakopterHallRole::SavedCounter184();
    field194 = 0;
    field188 = 0;
    field18C = 0;
    field190 = 0;
    object->RegisterForLogicUpdate(0x0E);
}

CC_THISCALL void S4R_CManakopterHallRole_Setup(game::roles::buildings::CManakopterHallRole *self, game::simulation::ObjectBase *object)
{
    self->Setup(object);
    S4R_NO_TAIL_JUMP();
}

/* 0x431B90 (thiscall, one argument: the building; ret 4; the result is al). The check of the hall's building. With active 3 the
   result is 1 at once. Otherwise field17C, counter180 and counter184 must each be at least the globals 0x72C388, 0x72C368 and
   0x72C378 (signed compares; a smaller one gives 0), and the dword of the table at 0x732BC8 for the building's player (the table
   has eight-byte entries) must be zero. Then active becomes 3, the building is registered for the logic update with 1, and the
   result is 1. The original leaves eax = this on the first path; callers read al only, so the port returns the byte. */
uint8_t game::roles::buildings::CManakopterHallRole::CheckBuilding(game::simulation::ObjectBase *building)
{
    if (active == 3)
        return 1;
    if (static_cast<int32_t>(field17C) < static_cast<int32_t>(game::roles::buildings::CManakopterHallRole::SavedField17C()))
        return 0;
    if (static_cast<int32_t>(counter180) < static_cast<int32_t>(game::roles::buildings::CManakopterHallRole::SavedCounter180()))
        return 0;
    if (static_cast<int32_t>(counter184) < static_cast<int32_t>(game::roles::buildings::CManakopterHallRole::SavedCounter184()))
        return 0;
    const unsigned player = building->Player();
    if (reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x00732BC8))[player * 2] != 0)
        return 0;
    active = 3;
    building->RegisterForLogicUpdate(1);
    return 1;
}

uint8_t CC_THISCALL S4R_CManakopterHallRole_CheckBuilding(game::roles::buildings::CManakopterHallRole *self, game::simulation::ObjectBase *building)
{
    return self->CheckBuilding(building);
}

/* 0x431C00 (thiscall, one argument: the building; ret 4; the result is al): see the header. The table 0x732BC8 is read at player * 8
   (the dword of its eight-byte entry), the race table 0x807724 at player * 4. The point is the building's +0x4C: the low word is x,
   the high word is y (an arithmetic shift). The finder gets pointers to both and may change them; they are not used afterwards.
   The globals are read again after the finder call, as the original does. */
bool game::roles::buildings::CManakopterHallRole::FindPlacement(game::simulation::ObjectBase *building)
{
    const unsigned player = building->Player();
    if (reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x00732BC8))[player * 2] != 0)
        return false;
    if (static_cast<int32_t>(field17C) >= static_cast<int32_t>(game::roles::buildings::CManakopterHallRole::SavedField17C())
        && static_cast<int32_t>(counter180) >= static_cast<int32_t>(game::roles::buildings::CManakopterHallRole::SavedCounter180())
        && static_cast<int32_t>(counter184) >= static_cast<int32_t>(game::roles::buildings::CManakopterHallRole::SavedCounter184()))
        return false;
    if (active == 3)
        return false;

    const int32_t packed = static_cast<game::simulation::CBuilding *>(building)->point4C;
    uint32_t x = static_cast<uint32_t>(packed) & 0xFFFFu;
    uint32_t y = static_cast<uint32_t>(packed >> 16);

    void *const finder = game::roles::settlers::CShamanRole::Manager();
    void **const finderVtable = *reinterpret_cast<void ***>(finder);
    const uint32_t raceEntry = game::ai::AIMaskTables::SearchMasks()[player];
    const uint8_t found = reinterpret_cast<uint8_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t *, uint32_t *, uint32_t)>(finderVtable[0])(
        finder, static_cast<uint32_t>(player), raceEntry, &x, &y, 0u);
    if (found != 0)
        return false;

    this->field17C = game::roles::buildings::CManakopterHallRole::SavedField17C();
    this->counter180 = game::roles::buildings::CManakopterHallRole::SavedCounter180();
    this->counter184 = game::roles::buildings::CManakopterHallRole::SavedCounter184();
    this->CheckBuilding(building);
    return true;
}

bool CC_THISCALL S4R_CManakopterHallRole_FindPlacement(game::roles::buildings::CManakopterHallRole *self, game::simulation::ObjectBase *building)
{
    return self->FindPlacement(building);
}

/* 0x4317F0 (thiscall, one argument: the building; ret 4): virtual slot 3 (see the header). The name is a guess.
   State 2: field17C goes up by one when it is below counter180, counter184 and the global 0x72C388 (signed compares); then
   RegisterForLogicUpdate(0x1F). State 3: the three counts left are 0x72C388 - field188 (index 0), 0x72C378 - field190 (index 2)
   and 0x72C368 - field18C (index 1); the largest wins, tested in the order 0, 2, 1, and a later one wins a tie. When it is
   above zero, the count at +0x188 + 4*index goes up and the one at +0x17C + 4*index goes down (field17C/counter180/counter184),
   sound entries 5 and 6 get their graphics counts (0x586140 with the building's race index and the job of the entry), entry 3's
   limit is the count with its job, field194 = (field188 + field18C + field190) * (count3 - 2) / (0x72C388 + 0x72C368 + 0x72C378),
   and RegisterForLogicUpdate(3 * entry 5's limit - 1). Otherwise: 0x46F280 (thiscall on the global at 0x732BC0, five arguments:
   1, the point4C low word, its high word, the owner nibble, 1; ret 0x14; not rebuilt, its meaning is not known), then field188,
   field18C, field190, field194 and the entries' active and counter bytes are zeroed, state = 2, RegisterForLogicUpdate(0x1F). */
void game::roles::buildings::CManakopterHallRole::Step(game::simulation::CBuilding *building)
{
    if (active == 2)
    {
        const int32_t limitA = static_cast<int32_t>(game::roles::buildings::CManakopterHallRole::SavedField17C());
        const int32_t cur = static_cast<int32_t>(field17C);
        if (cur < static_cast<int32_t>(counter180) && cur < static_cast<int32_t>(counter184) && cur < limitA)
            ++field17C;
        building->RegisterForLogicUpdate(0x1F);
        return;
    }
    if (active != 3)
        return;

    int32_t remaining = static_cast<int32_t>(game::roles::buildings::CManakopterHallRole::SavedField17C() - field188);
    unsigned index = 0;
    const int32_t remaining2 = static_cast<int32_t>(game::roles::buildings::CManakopterHallRole::SavedCounter184() - field190);
    if (remaining2 >= remaining)
    {
        remaining = remaining2;
        index = 2;
    }
    const int32_t remaining1 = static_cast<int32_t>(game::roles::buildings::CManakopterHallRole::SavedCounter180() - field18C);
    if (remaining1 >= remaining)
    {
        remaining = remaining1;
        index = 1;
    }

    if (remaining <= 0)
    {
        const int lo = static_cast<int>(static_cast<uint32_t>(building->point4C) & 0xFFFFu);
        const int hi = building->point4C >> 16;
        game::simulation::FlyingEntityBuckets::Instance().Spawn(1, static_cast<uint32_t>(lo), static_cast<uint32_t>(hi),
            static_cast<int>(building->Player()), 1);
        field188 = 0;
        field18C = 0;
        field190 = 0;
        field194 = 0;
        soundSlots[5].active = 0;
        soundSlots[5].counter = 0;
        soundSlots[6].active = 0;
        soundSlots[6].counter = 0;
        active = 2;
        building->RegisterForLogicUpdate(0x1F);
        return;
    }

    /* the count of the index goes up, the left count of the index goes down */
    uint32_t *count = (index == 0) ? &field188 : ((index == 1) ? &field18C : &field190);
    uint32_t *left = (index == 0) ? &field17C : ((index == 1) ? &counter180 : &counter184);
    ++*count;
    --*left;

    soundSlots[5].active = 1;
    jobs[5].job = soundSlots[5].job;
    const game::RaceKind kind = building->Race();
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    soundSlots[5].limit = static_cast<uint8_t>(S4R_GfxBuildingFrames(gfx, static_cast<unsigned>(kind), soundSlots[5].job));
    soundSlots[5].counter = 0;
    soundSlots[5].base = 0;
    soundSlots[5].rate = 0;
    soundSlots[6].active = 1;
    jobs[6].job = soundSlots[6].job;
    soundSlots[6].limit = static_cast<uint8_t>(S4R_GfxBuildingFrames(gfx, static_cast<unsigned>(kind), soundSlots[6].job));
    soundSlots[6].counter = 0;
    soundSlots[6].base = 0;
    soundSlots[6].rate = 0;
    soundSlots[3].limit = static_cast<uint8_t>(S4R_GfxBuildingFrames(gfx, static_cast<unsigned>(kind), soundSlots[3].job));

    const uint32_t sum = field18C + field190 + field188;
    const int32_t factor = static_cast<int32_t>(soundSlots[3].limit) - 2;
    const int32_t product = static_cast<int32_t>(sum * static_cast<uint32_t>(factor));
    const int32_t total = static_cast<int32_t>(game::roles::buildings::CManakopterHallRole::SavedCounter184() + game::roles::buildings::CManakopterHallRole::SavedCounter180()
        + game::roles::buildings::CManakopterHallRole::SavedField17C());
    field194 = static_cast<uint32_t>(product / total);

    building->RegisterForLogicUpdate(3 * static_cast<int>(soundSlots[5].limit) - 1);
}

CC_THISCALL void S4R_CManakopterHallRole_Step(game::roles::buildings::CManakopterHallRole *self, game::simulation::CBuilding *building)
{
    self->Step(building);
    S4R_NO_TAIL_JUMP();
}

/* 0x431A10 (thiscall, two arguments: the object, the out block; ret 8): virtual slot 5 (see the header) */
void game::roles::buildings::CManakopterHallRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    soundSlots[5].rate = 3;
    soundSlots[6].rate = 3;
    RunBaseStep(building);
    if (active == 3) {
        jobs[3].job = soundSlots[3].job;
        jobs[3].counter = field194;
    } else {
        jobs[3].job = 0;
        jobs[5].counter = 0;
        jobs[6].counter = 0;
    }
    jobs[0].job = soundSlots[0].job;
    jobs[0].counter = field17C;
    StoreBuildingImage(building, record, building.type);
}

CC_THISCALL void S4R_CManakopterHallRole_StepAndDraw(game::roles::buildings::CManakopterHallRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

/* 0x431AA0 (thiscall, one argument: the good index; ret 4): virtual slot 17 (see the header) */
void game::roles::buildings::CManakopterHallRole::OnGoodTeleported(int good)
{
    if (good == 7)
    {
        ++counter180;
        return;
    }
    if (good == 0x14)
    {
        ++counter184;
        return;
    }
    const uint32_t *names = reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x005C58B8));
    BBSupportTracePrintF(1, "Shaman teleported invalid good %s to ManakopterHall.",
        reinterpret_cast<const char *>(names[good * 2]), reinterpret_cast<const char *>(names[good * 2 + 1]));
}

void CC_THISCALL S4R_CManakopterHallRole_OnGoodTeleported(game::roles::buildings::CManakopterHallRole *self, int good)
{
    self->OnGoodTeleported(good);
    S4R_NO_TAIL_JUMP();
}

/* 0x431B30 (thiscall, two stack arguments: good, amount; ret 8). The name is a guess (see the header). */
void game::roles::buildings::CManakopterHallRole::OnGoodsTeleported(int good, uint32_t amount)
{
    if (good == 7)
    {
        counter180 += amount;
        return;
    }
    if (good == 0x14)
    {
        counter184 += amount;
        return;
    }
    const uint32_t *names = reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x005C58B8));
    BBSupportTracePrintF(1, "Shaman teleported %d invalid goods %s to ManakopterHall.",
        static_cast<int>(amount), reinterpret_cast<const char *>(names[good * 2]), reinterpret_cast<const char *>(names[good * 2 + 1]));
}

void CC_THISCALL S4R_CManakopterHallRole_OnGoodsTeleported(game::roles::buildings::CManakopterHallRole *self, int good, uint32_t amount)
{
    self->OnGoodsTeleported(good, amount);
    S4R_NO_TAIL_JUMP();
}

/* 0x431630 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump (see the header) */
void game::roles::buildings::CManakopterHallRole::Dump(msvc6::OStream &os)
{
    game::roles::IBuildingRole::Dump(os);
    os << ' '; os << 3u; os << ' ';
    os << ' '; os << static_cast<int>(field188); os << ' ';
    os << ' '; os << static_cast<int>(field18C); os << ' ';
    os << ' '; os << static_cast<int>(field190); os << ' ';
    os << ' '; os << static_cast<int>(field194); os << ' ';
    os << ' '; os << static_cast<int>(field17C); os << ' ';
    os << ' '; os << static_cast<int>(counter180); os << ' ';
    os << ' '; os << static_cast<int>(counter184); os << ' ';
}

void CC_THISCALL S4R_CManakopterHallRole_Dump(game::roles::buildings::CManakopterHallRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x431530 (thiscall, one argument: the stream; ret 4; returns this): the load constructor (see CManakopterHallRole.hpp). The base
   load IBuildingRole::LoadFromStream runs first; its unwind action is IBuildingRole::SetVtableOnly (0x41D840). */
game::roles::buildings::CManakopterHallRole *game::roles::buildings::CManakopterHallRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadFromStream(stream);

    msvc6::UnwindGuard onThrow([this] { IBuildingRole::SetVtableOnly(); });
    vtable = reinterpret_cast<void *>(EXE_ADDRESS(0x005C5A6Cu));

    unsigned version = 0;
    stream >> (&version);
    field194 = 0;
    if (version < 1 || version > 3)
        game::persistence::ThrowInvalidEntityVersion();
    auto readDword = [&stream](uint32_t &field) {
        int32_t value = 0;
        stream >> (&value);
        field = static_cast<uint32_t>(value);
    };
    if (version >= 3) {
        readDword(field188);
        readDword(field18C);
        readDword(field190);
    }
    if (version >= 2)
        readDword(field194);
    readDword(field17C);
    readDword(counter180);
    readDword(counter184);
    onThrow.Dismiss();
    return this;
}

game::roles::buildings::CManakopterHallRole *CC_THISCALL S4R_CManakopterHallRole_ConstructForLoad(game::roles::buildings::CManakopterHallRole *self, void *stream)
{
    game::roles::buildings::CManakopterHallRole *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
