/*
 * game/objects/ObjectBase_Slots.cpp - the virtual slots of ObjectBase (vtable 0x5CBEE0) and its destructor body (0x472570).
 * Slot 1 (0x472720) is the object's Save and stays original; slot 5 (0x5B037A) is a CRT thunk (_purecall / memmove), not ours.
 * Slots 0, 4, 9, 15, 16, 17, 20, 21 to 24 are stubs at 0x40C510, 0x40D6xx and 0x40D7xx; the stubs are shared with other
 * vtables, so the same function serves them too. Names of the slots are guesses from what they do.
 * Not rebuilt (other subsystems): 0x507EE0 (the destructor of the object at +0x10), 0x526010 and 0x526040 (the object table's register and unregister, cdecl), 0x476070 (the object manager's
 * update, thiscall, two arguments), 0x5AFEF6 (the free, as game_delete).
 */
#include "game/cheats/NonOriginalCheatsFlag.hpp"
#include "game/cheats/ChatCheats.hpp"
#include "game/map/Landscape.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/WalkRegistry.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"
#include "game/simulation/CMapObjectMgr.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

/* the cell of an encoded position (x in the low word, y in the high word) */
static int ObjCellOf(int p)
{
    return (p >> 16) * game::map::Landscape::Get().Size() + (p & 0xFFFF);
}

/* 0x472930 (thiscall, no arguments; ret 0): the cell index of the position (+0x18) */
unsigned ObjectBase::CellIndex()
{
    return (unsigned)ObjCellOf(pos);
}

/* the virtual slots of the classes that do not override them; each forwards to the body below */
int ObjectBase::SaveClassId() { return StampValue(); }
void ObjectBase::WriteSaveRecord(io::stream::TextWriter &stream) { Save(stream); }
void ObjectBase::ClearSelectionMarks() { ClearFlagBits9And10(); }
void ObjectBase::EntitySlot4() { NoOp(); }
DrawRecord *ObjectBase::UpdateImage() { return nullptr; }
unsigned ObjectBase::ApplyHealing(int amount) { return AddHealth(amount); }
void ObjectBase::ApplyAttack(int first, int value) { NotifyWithValue(first, value); }
void ObjectBase::ApplyDamage(int amount) { SubHealth(amount); }
void ObjectBase::EntitySlot9(int value) { NoOp4(value); }
unsigned ObjectBase::HitPoints() { return GetHealth(); }
unsigned ObjectBase::EntitySlot11() { return ReturnZero(); }
void ObjectBase::EntitySlot12(int first, int second) { NoOp8(first, second); }
void ObjectBase::PlaceAt(int position) { SetPosAndRegister(position); }
void ObjectBase::TakeOffMap() { UnregisterAndHold(); }
unsigned ObjectBase::EntitySlot15() { return ReturnZero15(); }
void ObjectBase::EntitySlot16(int value) { NoOp4b(value); }
void ObjectBase::EntitySlot17(int first, int second) { NoOp8b(first, second); }
unsigned ObjectBase::EntitySlot18(int value) { return ReturnZero4(value); }
void ObjectBase::RegisterCellIfFlagged() { RegisterIfFlag25(); }
uint32_t ObjectBase::ReceiveEvent(void *event)
{
    NoOp4c(static_cast<int>(reinterpret_cast<uintptr_t>(event)));
    return 0;
}
unsigned ObjectBase::EntitySlot21() { return ReturnZero21(); }
unsigned ObjectBase::EntitySlot22(int value) { return ReturnZero22(value); }
unsigned ObjectBase::EntitySlot23(int value) { return ReturnZero23(value); }
unsigned ObjectBase::EntitySlot24(int value) { return ReturnZero24(value); }

/* 0x40C510 (thiscall, no arguments; ret 0): virtual slot 0. The global dword at 0x6829F0 */
int ObjectBase::StampValue()
{
    return Stamp();
}

/* 0x472550 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Destruct; with bit 0
   of the flags the object is freed (game_delete). Returns the object. */
ObjectBase *ObjectBase::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x472570 (thiscall, no arguments; ret 0): the destructor body. The vtable is ObjectBase's; the table registration is
   released (cdecl 0x526040) when the entry at +0x1C is listed; the object at +0x10 is destroyed (0x507EE0) and freed;
   bit 30 of +4 is set and +0x14 is 0. The original ends with the destructor of the link at +0x1C (0x525CD0), which is a bare ret
   in the binary and is not called here. The original's EH frame is not reproduced. */
void ObjectBase::Destruct()
{
    if (IsListed())
        game::movement::WalkRegistry::UnregisterIfListed(Properties());
    if (aiMember != nullptr) {
        game::ai::taskforce::CAITaskForceMember *object = aiMember;
        object->Release();
        game_delete(object);
        aiMember = nullptr;
    }
    serial = (int)((uint32_t)serial | 0x40000000u);
    this->flags = ObjectFlags{};
}

/* 0x472840 (thiscall, no arguments; ret 0): virtual slot 3. Bits 9 and 10 of the flags (+0x14) are cleared */
void ObjectBase::ClearFlagBits9And10()
{
    this->RemoveFlag(ObjectFlags::Selected | ObjectFlags::SelectedAux);
}

/* 0x40D6D0 (thiscall, no arguments; ret 0): virtual slot 4. Nothing (a stub shared with other vtables) */
void ObjectBase::NoOp()
{
}

/* 0x472890 (thiscall, one argument: the amount; ret 4): virtual slot 6. The byte at +0x21 grows by the amount; when the sum
   is above 0xFF it becomes 0xFF. The byte is returned. */
unsigned ObjectBase::AddHealth(int amount)
{
    unsigned cur = health;
    int sum = (int)cur + amount;
    if (sum <= 0xFF) {
        health = (uint8_t)(cur + (uint8_t)amount);
    } else {
        health = 0xFF;
    }
    return health;
}

/* 0x472910 (thiscall, two arguments: the value, the first argument; ret 8): virtual slot 7. The global at 0x732F68 holds the
   second argument while slot 8 runs with the first argument; then the global is 0 */
void ObjectBase::NotifyWithValue(int first, int value)
{
    Attacker() = value;
    CallSubHealth(first);
    Attacker() = 0;
}

/* 0x4728D0 (thiscall, one argument: the amount; ret 4): virtual slot 8. A positive amount is taken from the byte at +0x21:
   when it is not above that byte, the byte drops by the amount; otherwise the byte becomes 0 and the object manager
   (0x476070, at 0xA32A2C) gets the object id and the global value. */
void ObjectBase::SubHealth(int amount)
{
    if (amount <= 0)
        return;
#if S4R_NON_ORIGINAL_CHEATS
    /* not in the original (the cheat "!god") */
    if (game::cheats::ChatCheats::HasGodMode(*this))
        return;
#endif
    unsigned cur = health;
    if (amount < (int)cur) {
        health = (uint8_t)(cur - (uint8_t)amount);
        return;
    }
    health = 0;
    game::simulation::CMapObjectMgr::Current()->Kill((int)id, Attacker());
}

/* 0x40D6E0 (thiscall, one argument; ret 4): virtual slot 9. Nothing (a shared stub) */
void ObjectBase::NoOp4(int unused)
{
    (void)unused;
}

/* 0x472A60 (thiscall, no arguments; ret 0): virtual slot 10. The byte at +0x21 */
unsigned ObjectBase::GetHealth()
{
    return health;
}

/* 0x472A50 (thiscall, no arguments; ret 0): virtual slot 11. Zero */
unsigned ObjectBase::ReturnZero()
{
    return 0;
}

/* 0x472950 (thiscall, two arguments; ret 8): virtual slot 12. Nothing */
void ObjectBase::NoOp8(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x472960 (thiscall, one argument: the position; ret 4): virtual slot 13. The flag bit 15 of +0x14 is cleared; a position
   of zero or more is stored at +0x18; the cell of that position gets the object id, and the table registration (0x526010)
   follows. */
void ObjectBase::SetPosAndRegister(int p)
{
    this->RemoveFlag(ObjectFlags::Held);
    if (p >= 0)
        pos = p;
    game::map::Landscape::Get().CellWords()[ObjCellOf(pos)] = id;
    Reregister();
}

/* 0x4729B0 (thiscall, no arguments; ret 0): virtual slot 14. The flag bit 15 of +0x14 is set; the cell of the position gets
   no object id; the table unregistration (0x526040) follows. */
void ObjectBase::UnregisterAndHold()
{
    this->AddFlag(ObjectFlags::Held);
    game::map::Landscape::Get().CellWords()[ObjCellOf(pos)] = 0;
    game::movement::WalkRegistry::UnregisterIfListed(Properties());
}

/* 0x40D6F0 (thiscall, no arguments; ret 0): virtual slot 15. Zero (a shared stub) */
unsigned ObjectBase::ReturnZero15()
{
    return 0;
}

/* 0x472A00 (thiscall, one argument; ret 4): virtual slot 16. Nothing */
void ObjectBase::NoOp4b(int unused)
{
    (void)unused;
}

/* 0x472A10 (thiscall, two arguments; ret 8): virtual slot 17. Nothing */
void ObjectBase::NoOp8b(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x472A20 (thiscall, one argument; ret 4): virtual slot 18. Zero */
unsigned ObjectBase::ReturnZero4(int unused)
{
    (void)unused;
    return 0;
}

/* 0x472A70 (thiscall, no arguments; ret 0): virtual slot 19. With flag bit 25 of +0x14 the table registration (0x526010)
   follows */
void ObjectBase::RegisterIfFlag25()
{
    if ((uint32_t)this->HasFlag(ObjectFlags::Bit25))
        Reregister();
}

/* 0x472540 (thiscall, one argument; ret 4): virtual slot 20. Nothing */
void ObjectBase::NoOp4c(int unused)
{
    (void)unused;
}

/* 0x40D700 (thiscall, no arguments; ret 0): virtual slot 21. Zero */
unsigned ObjectBase::ReturnZero21()
{
    return 0;
}

/* 0x40D710 (thiscall, one argument; ret 4): virtual slot 22. Zero */
unsigned ObjectBase::ReturnZero22(int unused)
{
    (void)unused;
    return 0;
}

/* 0x40D720 (thiscall, one argument; ret 4): virtual slot 23. Zero */
unsigned ObjectBase::ReturnZero23(int unused)
{
    (void)unused;
    return 0;
}

/* 0x40D730 (thiscall, one argument; ret 4): virtual slot 24. Zero */
unsigned ObjectBase::ReturnZero24(int unused)
{
    (void)unused;
    return 0;
}

}

/* the hook entries (thiscall) */
int CC_THISCALL S4R_ObjectBase_StampValue(game::simulation::ObjectBase *self) { return self->StampValue(); }
unsigned CC_THISCALL S4R_ObjectBase_CellIndex(game::simulation::ObjectBase *self) { return self->CellIndex(); }
game::simulation::ObjectBase *CC_THISCALL S4R_ObjectBase_ScalarDeleting(game::simulation::ObjectBase *self, unsigned flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_ObjectBase_Destruct(game::simulation::ObjectBase *self) { self->Destruct(); }
void CC_THISCALL S4R_ObjectBase_ClearFlagBits9And10(game::simulation::ObjectBase *self) { self->ClearFlagBits9And10(); }
void CC_THISCALL S4R_ObjectBase_NoOp(game::simulation::ObjectBase *self) { self->NoOp(); }
unsigned CC_THISCALL S4R_ObjectBase_AddHealth(game::simulation::ObjectBase *self, int amount) { return self->AddHealth(amount); }
void CC_THISCALL S4R_ObjectBase_NotifyWithValue(game::simulation::ObjectBase *self, int first, int value) { self->NotifyWithValue(first, value); }
void CC_THISCALL S4R_ObjectBase_SubHealth(game::simulation::ObjectBase *self, int amount) { self->SubHealth(amount); }
void CC_THISCALL S4R_ObjectBase_NoOp4(game::simulation::ObjectBase *self, int unused) { self->NoOp4(unused); }
unsigned CC_THISCALL S4R_ObjectBase_GetHealth(game::simulation::ObjectBase *self) { return self->GetHealth(); }
unsigned CC_THISCALL S4R_ObjectBase_ReturnZero(game::simulation::ObjectBase *self) { return self->ReturnZero(); }
void CC_THISCALL S4R_ObjectBase_NoOp8(game::simulation::ObjectBase *self, int a, int b) { self->NoOp8(a, b); }
void CC_THISCALL S4R_ObjectBase_SetPosAndRegister(game::simulation::ObjectBase *self, int p) { self->SetPosAndRegister(p); }
void CC_THISCALL S4R_ObjectBase_UnregisterAndHold(game::simulation::ObjectBase *self) { self->UnregisterAndHold(); }
unsigned CC_THISCALL S4R_ObjectBase_ReturnZero15(game::simulation::ObjectBase *self) { return self->ReturnZero15(); }
void CC_THISCALL S4R_ObjectBase_NoOp4b(game::simulation::ObjectBase *self, int unused) { self->NoOp4b(unused); }
void CC_THISCALL S4R_ObjectBase_NoOp8b(game::simulation::ObjectBase *self, int a, int b) { self->NoOp8b(a, b); }
unsigned CC_THISCALL S4R_ObjectBase_ReturnZero4(game::simulation::ObjectBase *self, int unused) { return self->ReturnZero4(unused); }
void CC_THISCALL S4R_ObjectBase_RegisterIfFlag25(game::simulation::ObjectBase *self) { self->RegisterIfFlag25(); }
void CC_THISCALL S4R_ObjectBase_NoOp4c(game::simulation::ObjectBase *self, int unused) { self->NoOp4c(unused); }
unsigned CC_THISCALL S4R_ObjectBase_ReturnZero21(game::simulation::ObjectBase *self) { return self->ReturnZero21(); }
unsigned CC_THISCALL S4R_ObjectBase_ReturnZero22(game::simulation::ObjectBase *self, int unused) { return self->ReturnZero22(unused); }
unsigned CC_THISCALL S4R_ObjectBase_ReturnZero23(game::simulation::ObjectBase *self, int unused) { return self->ReturnZero23(unused); }
unsigned CC_THISCALL S4R_ObjectBase_ReturnZero24(game::simulation::ObjectBase *self, int unused) { return self->ReturnZero24(unused); }
