/* game/ai/CAIEntityInfoEx.hpp - CAIEntityInfoEx (RTTI, vtable 0x5F61FC): the base of the AI entity infos (the tower info
   is its only derived class, CAIEntityInfoTower.hpp). The vtable has one virtual function: slot 0, the scalar deleting
   destructor (0x508000, ret 4; bit 0 of its flag argument frees the object). The base body (0x507FF0) only stores the vtable;
   it is the destructor body that CAIEntityInfoTower's destructor calls, and the constructor of the base. The binary never
   constructs a CAIEntityInfoEx itself (no call of 0x507FF0 outside the tower's destructor), so the base has no data: the
   derived class starts its fields at +4. The vtable's dword after slot 0 (0x5F6200) is 1, not code: the vtable ends there.
   Namespace game::ai. */
#ifndef S4R_CAIENTITYINFOEX_HPP
#define S4R_CAIENTITYINFOEX_HPP

#include "msvc6.h"

namespace game::ai::entities {

#define VTBL_CAIEntityInfoEx  ((const void *)EXE_ADDRESS(0x005F61FC))

class CAIEntityInfoEx {
public:
    /* the logic of the hook entries below (each S4R_ function is a thunk to its member) */
    CAIEntityInfoEx *ScalarDtor(uint32_t flags);                        /* 0x508000 (slot 0, ret 4) */
    /* virtual dispatch of slot 0 (the scalar deleting destructor, ScalarDtor's hook; thiscall, one stack argument: flags; ret 4) */
    CAIEntityInfoEx *CallScalarDtor(uint32_t flags) {
        return reinterpret_cast<CAIEntityInfoEx *(CC_THISCALL *)(void *, uint32_t)>(VFUNC(this, 0))(this, flags);
    }

    const void *vtable;     /* +0x00: VTBL_CAIEntityInfoEx; the base body stores it, the derived constructor stores its own */

    /* 0x507FF0 (thiscall, no arguments; ret 0): the base body: stores the vtable. Used as the destructor body of the tower info. */
    void DtorBody();
};

static_assert(sizeof(CAIEntityInfoEx) == 4, "CAIEntityInfoEx is the vtable pointer only (inferred, see the header comment)");
static_assert(offsetof(CAIEntityInfoEx, vtable) == 0x00, "CAIEntityInfoEx::vtable");

} /* namespace game::ai::entities */

/* hook entry points (CAIEntityInfoEx.cpp) */
void CC_THISCALL S4R_CAIEntityInfoEx_DtorBody(game::ai::entities::CAIEntityInfoEx *self);                                        /* 0x507FF0 (ret 0) */
game::ai::entities::CAIEntityInfoEx *CC_THISCALL S4R_CAIEntityInfoEx_ScalarDtor(game::ai::entities::CAIEntityInfoEx *self, uint32_t flags); /* 0x508000 (slot 0, ret 4) */

#endif
