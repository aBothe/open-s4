/*
 * game/ObjectBase_Slots.cpp - the virtual slots of ObjectBase (vtable 0x5CBEE0) and its destructor body (0x472570).
 * Slot 1 (0x472720) is the object's Save and stays original; slot 5 (0x5B037A) is a CRT thunk (_purecall / memmove), not ours.
 * Slots 0, 4, 9, 15, 16, 17, 20, 21 to 24 are stubs at 0x40C510, 0x40D6xx and 0x40D7xx; the stubs are shared with other
 * vtables, so the same function serves them too. Names of the slots are guesses from what they do.
 * Not rebuilt (other subsystems): 0x507EE0 (the destructor of the object at +0x10), 0x525CD0 (the destructor of the link at
 * +0x1C), 0x526010 and 0x526040 (the object table's register and unregister, cdecl), 0x476070 (the object manager's
 * update, thiscall, two arguments), 0x5AFEF6 (the free, as game_delete).
 */
#include "s4.h"
#include "game/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"

namespace game::simulation {

#define OBJ_VTBL          ((void *)0x005CBEE0)
#define OBJ_MANAGER       GAME_VAR(void *, 0x00A32A2C)       /* the object manager (0x476070) */
#define OBJ_NOTIFY_VALUE  GAME_VAR(int, 0x00732F68)          /* the value passed to slot 8 by NotifyWithValue */
#define OBJ_STAMP         GAME_VAR(int, 0x006829F0)          /* the global returned by slot 0 */
#define OBJ_CELL_WORDS    GAME_VAR(uint16_t *, 0x00681E08)   /* one word per cell (the object id of the cell) */
#define OBJ_GRID_W        GAME_VAR(int, 0x006829A8)          /* the map width */

#define OBJ_DESTROY_FIELD10(p) (((void (CC_THISCALL *)(void *))0x00507EE0)((p)))
#define OBJ_LINK_DTOR(p)       (((void (CC_THISCALL *)(void *))0x00525CD0)((p)))
#define OBJ_TABLE_REGISTER(p)  S4R_CWalking_Reregister(reinterpret_cast<game::movement::CWalking *>(p)) /* 0x526010 */
#define OBJ_TABLE_UNREGISTER(p) S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(p)) /* 0x526040 */
#define OBJ_MANAGER_UPDATE(mgr, id, value) (((void (CC_THISCALL *)(void *, int, int))0x00476070)((mgr), (id), (value)))
#define OBJ_NOTIFY_SLOT(self, value) (((void (CC_THISCALL *)(void *, int))VFUNC((self), 8))((self), (value)))

/* the cell of an encoded position (x in the low word, y in the high word) */
static int ObjCellOf(int p)
{
    return (p >> 16) * OBJ_GRID_W + (p & 0xFFFF);
}

/* 0x472930 (thiscall, no arguments; ret 0): the cell index of the position (+0x18) */
unsigned ObjectBase::CellIndex()
{
    return (unsigned)ObjCellOf(pos);
}

/* 0x40C510 (thiscall, no arguments; ret 0): virtual slot 0. The global dword at 0x6829F0 */
int ObjectBase::StampValue()
{
    return OBJ_STAMP;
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
   bit 30 of +4 is set, +0x14 is 0, and the link at +0x1C is destroyed (0x525CD0). The original's EH frame is not reproduced. */
void ObjectBase::Destruct()
{
    vtbl = OBJ_VTBL;
    if (field1C != 0xFFFF)
        OBJ_TABLE_UNREGISTER(this);
    if (field10 != 0) {
        void *object = (void *)(uintptr_t)field10;
        OBJ_DESTROY_FIELD10(object);
        game_delete(object);
        field10 = 0;
    }
    serial = (int)((uint32_t)serial | 0x40000000u);
    field14 = 0;
    OBJ_LINK_DTOR((void *)&field1C);
    __asm__ __volatile__("" ::: "memory");   /* keeps the link destructor's ret 0 in this function (no tail jump) */
}

/* 0x472840 (thiscall, no arguments; ret 0): virtual slot 3. Bits 9 and 10 of the flags (+0x14) are cleared */
void ObjectBase::ClearFlagBits9And10()
{
    field14 = (int)((uint32_t)field14 & 0xFFFFF9FFu);
}

/* 0x40D6D0 (thiscall, no arguments; ret 0): virtual slot 4. Nothing (a stub shared with other vtables) */
void ObjectBase::NoOp()
{
}

/* 0x472890 (thiscall, one argument: the amount; ret 4): virtual slot 6. The byte at +0x21 grows by the amount; when the sum
   is above 0xFF it becomes 0xFF. The byte is returned. */
unsigned ObjectBase::AddByte21(int amount)
{
    unsigned cur = byte21;
    int sum = (int)cur + amount;
    if (sum <= 0xFF) {
        byte21 = (uint8_t)(cur + (uint8_t)amount);
    } else {
        byte21 = 0xFF;
    }
    return byte21;
}

/* 0x472910 (thiscall, two arguments: the value, the first argument; ret 8): virtual slot 7. The global at 0x732F68 holds the
   second argument while slot 8 runs with the first argument; then the global is 0 */
void ObjectBase::NotifyWithValue(int first, int value)
{
    OBJ_NOTIFY_VALUE = value;
    OBJ_NOTIFY_SLOT(this, first);
    OBJ_NOTIFY_VALUE = 0;
}

/* 0x4728D0 (thiscall, one argument: the amount; ret 4): virtual slot 8. A positive amount is taken from the byte at +0x21:
   when it is not above that byte, the byte drops by the amount; otherwise the byte becomes 0 and the object manager
   (0x476070, at 0xA32A2C) gets the object id and the global value. */
void ObjectBase::SubByte21(int amount)
{
    if (amount <= 0)
        return;
    unsigned cur = byte21;
    if (amount < (int)cur) {
        byte21 = (uint8_t)(cur - (uint8_t)amount);
        return;
    }
    byte21 = 0;
    OBJ_MANAGER_UPDATE(OBJ_MANAGER, (int)id, OBJ_NOTIFY_VALUE);
}

/* 0x40D6E0 (thiscall, one argument; ret 4): virtual slot 9. Nothing (a shared stub) */
void ObjectBase::NoOp4(int unused)
{
    (void)unused;
}

/* 0x472A60 (thiscall, no arguments; ret 0): virtual slot 10. The byte at +0x21 */
unsigned ObjectBase::GetByte21()
{
    return byte21;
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
    field14 = (int)((uint32_t)field14 & 0xFFFF7FFFu);
    if (p >= 0)
        pos = p;
    OBJ_CELL_WORDS[ObjCellOf(pos)] = id;
    OBJ_TABLE_REGISTER(this);
}

/* 0x4729B0 (thiscall, no arguments; ret 0): virtual slot 14. The flag bit 15 of +0x14 is set; the cell of the position gets
   no object id; the table unregistration (0x526040) follows. */
void ObjectBase::UnregisterAndHold()
{
    field14 = (int)((uint32_t)field14 | 0x8000u);
    OBJ_CELL_WORDS[ObjCellOf(pos)] = 0;
    OBJ_TABLE_UNREGISTER(this);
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
    if ((uint32_t)field14 & 0x2000000u)
        OBJ_TABLE_REGISTER(this);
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
unsigned CC_THISCALL S4R_ObjectBase_AddByte21(game::simulation::ObjectBase *self, int amount) { return self->AddByte21(amount); }
void CC_THISCALL S4R_ObjectBase_NotifyWithValue(game::simulation::ObjectBase *self, int first, int value) { self->NotifyWithValue(first, value); }
void CC_THISCALL S4R_ObjectBase_SubByte21(game::simulation::ObjectBase *self, int amount) { self->SubByte21(amount); }
void CC_THISCALL S4R_ObjectBase_NoOp4(game::simulation::ObjectBase *self, int unused) { self->NoOp4(unused); }
unsigned CC_THISCALL S4R_ObjectBase_GetByte21(game::simulation::ObjectBase *self) { return self->GetByte21(); }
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
