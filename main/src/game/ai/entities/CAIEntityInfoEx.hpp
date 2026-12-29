/* game/ai/CAIEntityInfoEx.hpp - CAIEntityInfoEx (RTTI name in the exe; the original vtable was 0x5F61FC): the base of the AI
   entity infos (the tower info is its only derived class, CAIEntityInfoTower.hpp). Its one virtual function is slot 0, the
   scalar deleting destructor (0x508000, ret 4; bit 0 of its flag argument frees the object). The binary never constructs a
   CAIEntityInfoEx itself, so the base has no data: the derived class starts its fields at +4. A real C++ class: the vtable
   pointer is the compiler's. Namespace game::ai. */
#ifndef S4R_CAIENTITYINFOEX_HPP
#define S4R_CAIENTITYINFOEX_HPP

#include "msvc6.h"

namespace game::ai::entities {

class CAIEntityInfoEx {
public:
    /* slot 0 (0x508000, thiscall, one stack argument: flags; ret 4): the scalar deleting destructor; returns this */
    virtual CAIEntityInfoEx *ScalarDtor(uint32_t flags);
};

static_assert(sizeof(CAIEntityInfoEx) == 4, "CAIEntityInfoEx is the vtable pointer only (inferred, see the header comment)");

} /* namespace game::ai::entities */

/* hook entry points (CAIEntityInfoEx.cpp) */
game::ai::entities::CAIEntityInfoEx *CC_THISCALL S4R_CAIEntityInfoEx_ScalarDtor(game::ai::entities::CAIEntityInfoEx *self, uint32_t flags); /* 0x508000 (slot 0, ret 4) */

#endif
