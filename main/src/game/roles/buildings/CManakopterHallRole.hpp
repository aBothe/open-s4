/* game/roles/buildings/CManakopterHallRole.hpp - the manakopter hall's building role (RTTI CManakopterHallRole, vtable 0x5C5A6C), a
   building role derived from IBuildingRole (game/roles/IBuildingRole.hpp). The object is the 0x178 bytes of IBuildingRole plus the
   field below. The object is created by the building code (not rebuilt here; the size is not confirmed: the constructor 0x431780
   stores fields up to +0x194).

   Rebuilt here (vtable slot, address): 0 (0x4314A0) type id, 2 (0x431510) scalar deleting destructor, 7 (0x431740) table entry,
   10 (0x4314E0) and 11 (0x4314F0) return true, 13 (0x4314B0) and 14 (0x4314C0) return zero, 23 (0x431500) no-op, 28 (0x4314D0)
   constant. Plus the destructor body (0x431620, not a slot: it stores the IBuildingRole vptr).

   Not rebuilt (original code): slot 1 (0x431630, the debug dump), slot 3 (0x4317F0), slot 5 (0x431A10), slot 6 (0x431780, the
   setup: the constructor-like part that stores the globals 0x72C388, 0x72C368, 0x72C378 and calls 0x470C70), slot 17 (0x431AA0),
   slot 19 (0x4317E0), slot 22 (0x431A90). Slots 4, 8, 9, 12, 15, 16, 18, 20, 21, 24-27, 29-31 are the interface's (IBuildingRole). */
#ifndef S4R_CMANAKOPTERHALLROLE_HPP
#define S4R_CMANAKOPTERHALLROLE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CManakopterHallRole.cpp */

namespace game {
namespace roles {
namespace buildings {

class CManakopterHallRole : public game::roles::IBuildingRole {
public:
    /* 0x4314A0 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x628AB8) */
    int TypeId();

    /* 0x431510 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor: runs the body
       (0x431620), then frees the object when bit 0 of the flags is set (game_delete, 0x5AFEF6). Returns the object. */
    CManakopterHallRole *ScalarDeleting(unsigned flags);

    /* 0x431620 (thiscall, no arguments; ret 0): the body of the destructor, not a slot: stores the vptr of IBuildingRole (0x5C4244) */
    void DestroyBody();

    /* 0x4314D0 (thiscall, no arguments; ret 0): virtual slot 28, a constant (0x15). Its meaning is not known. */
    int Kind();

    /* 0x431740 (thiscall, one argument: the object; ret 4): virtual slot 7, sets the table entry +0x178 from the object's kind
       nibble (byte +0x20 & 0xF), its word +0x0C and the table at 0x68CFB0 (entries of 0x350 bytes). Does nothing for null. */
    void SetTableEntry(game::simulation::ObjectBase *object);

    /* 0x4314E0 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    bool ReturnTrue();

    /* 0x4314F0 (thiscall, no arguments; ret 0): virtual slot 11, returns true */
    bool ReturnTrue11();

    /* 0x4314B0 (slot 13) and 0x4314C0 (slot 14) (thiscall, one argument, unused; ret 4): return zero */
    int ReturnZero(int unused);

    /* 0x431500 (thiscall, two arguments, unused; ret 8): virtual slot 23, no-op */
    void NoOp23(int a, int b);

    /* 0x431A90 (thiscall, two arguments, unused; ret 8; virtual slot 22): a no-op. The name is a guess. */
    void NoOp22(int a, int b);

    /* 0x4317E0 (thiscall, two arguments, unused; ret 8): virtual slot 19, returns false (xor al, al) */
    bool ReturnFalse19(int a, int b);

    /* the field after IBuildingRole (0x178 bytes), offset of the original */
    void    *tableEntry;      /* +0x178: the table entry of the object (set by SetTableEntry), a 0x350-byte record */
};

/* the field offset (the class adds a field to IBuildingRole, so it is not standard layout; the offset is the original's) */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CManakopterHallRole, tableEntry) == 0x178, "tableEntry");
#pragma clang diagnostic pop

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CManakopterHallRole_TypeId(game::roles::buildings::CManakopterHallRole *self);
game::roles::buildings::CManakopterHallRole *CC_THISCALL S4R_CManakopterHallRole_ScalarDeleting(game::roles::buildings::CManakopterHallRole *self, unsigned flags);
void CC_THISCALL S4R_CManakopterHallRole_DestroyBody(game::roles::buildings::CManakopterHallRole *self);
int CC_THISCALL S4R_CManakopterHallRole_Kind(game::roles::buildings::CManakopterHallRole *self);
void CC_THISCALL S4R_CManakopterHallRole_SetTableEntry(game::roles::buildings::CManakopterHallRole *self, game::simulation::ObjectBase *object);
uint8_t CC_THISCALL S4R_CManakopterHallRole_ReturnTrue(game::roles::buildings::CManakopterHallRole *self);
uint8_t CC_THISCALL S4R_CManakopterHallRole_ReturnTrue11(game::roles::buildings::CManakopterHallRole *self);
int CC_THISCALL S4R_CManakopterHallRole_ReturnZero13(game::roles::buildings::CManakopterHallRole *self, int unused);
int CC_THISCALL S4R_CManakopterHallRole_ReturnZero14(game::roles::buildings::CManakopterHallRole *self, int unused);
void CC_THISCALL S4R_CManakopterHallRole_NoOp23(game::roles::buildings::CManakopterHallRole *self, int a, int b);
void CC_THISCALL S4R_CManakopterHallRole_NoOp22(game::roles::buildings::CManakopterHallRole *self, int a, int b); /* 0x431A90 */
uint8_t CC_THISCALL S4R_CManakopterHallRole_ReturnFalse19(game::roles::buildings::CManakopterHallRole *self, int a, int b);

#endif
