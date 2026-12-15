/* game/ai/config/CAIConfigIntEx.hpp - CAIConfigIntEx (vtable 0x5F6F4C), an integer configuration variable of the AI derived from
   CConfigVar (the base vtable 0x5C5A40 is set back by the destructor). Only three of its slots are its own: slot 3 (0x5100A0) and
   slot 4 (0x510090) return the address of the value, slot 9 (0x50ED00) is the deleting destructor. Its other slots are the
   CConfigVar defaults (config/CConfigVar.cpp), the same as CAIConfigInt's.
   The layout is a guess from these functions: the vptr at +0, four CConfigVar flag bytes, the value at +8 (the address that slots 3
   and 4 return). The constructor is not read yet, so it is not rebuilt; the class is therefore not constructed by rebuilt code.
   Namespace game::ai::config. */
#ifndef S4R_CAICONFIGINTEX_HPP
#define S4R_CAICONFIGINTEX_HPP

#include "msvc6.h"

namespace game::ai::config {
class CAIConfigIntEx {
public:
    int32_t *ValueAddress();                              /* 0x5100A0 (slot 3) and 0x510090 (slot 4): lea eax, [ecx+8]; ret */
    CAIConfigIntEx *DeletingDestructor(int32_t flags);    /* 0x50ED00 (slot 9): ret 4 */

    const void *m_vptr;   /* +0x00: the vtable 0x5F6F4C (set by the constructor, not read) */
    uint8_t     m_flags[4]; /* +0x04: the CConfigVar flag bytes (not read yet) */
    int32_t     m_value;  /* +0x08: the value (its address is returned by slots 3 and 4) */
};
}

static_assert(offsetof(game::ai::config::CAIConfigIntEx, m_value) == 0x08, "CAIConfigIntEx layout");
static_assert(sizeof(game::ai::config::CAIConfigIntEx) == 0x0C, "CAIConfigIntEx layout");

/* hook entry points (the rebuilt code of CAIConfigIntEx.cpp; thiscall, with the stack arguments of each slot) */
int32_t *CC_THISCALL S4R_CAIConfigIntEx_ValueAddress(game::ai::config::CAIConfigIntEx *self);
game::ai::config::CAIConfigIntEx *CC_THISCALL S4R_CAIConfigIntEx_DeletingDestructor(game::ai::config::CAIConfigIntEx *self, int32_t flags);

#endif
