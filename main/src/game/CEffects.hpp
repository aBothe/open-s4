/* game/CEffects.hpp - the CEffects class (RTTI CEffects, vtable 0x5D6F74; the table at 0x5D6F60 is the same class's other
   vtable). Only the table accessors are declared here: the class's fields are not mapped yet. The tables are read by index
   at this + 0x441B8 and this + 0x401B0. */
#ifndef S4R_CEFFECTS_HPP
#define S4R_CEFFECTS_HPP

#include "msvc6.h"

class CEffects {
public:
    /* 0x4A3B40 (thiscall, one argument, ret 4; the entry at 0x5D6F74 index 12 by the slot scan): returns the int32 at
       this + index * 4 + 0x441B8 (the table is not named yet) */
    int32_t ReadTable441B8(int32_t index);

    /* 0x4A3D50 (thiscall, one argument, ret 4; the entry at 0x5D6F60 index 23 by the slot scan): returns the int32 at
       this + index * 4 + 0x401B0 (the table is not named yet) */
    int32_t ReadTable401B0(int32_t index);

    /* 0x4A3590 (thiscall, one argument, ret 4): links the entry at this + 0x41B0 + index * 60 into the grid cell of its
       position (x at +0x10, y at +0x14; cell = (y >> 4) * 64 + (x >> 4), the word table at +0x20B0). On first use the
       entry's in-use byte is set and its +0x34 dword takes the global at 0x650074. The entry is put at the head of the
       cell's list: +0x38 is the previous index, +0x3A the next index. */
    void LinkEntry(int32_t index);

    /* 0x4A3600 (thiscall, one argument, ret 4): the inverse of LinkEntry: takes the entry at this + 0x41B0 + index * 60 out
       of its cell's list (the grid word at +0x20B0 when it is the head) and clears its +0x38 and +0x3A links. */
    void UnlinkEntry(int32_t index);
};

/* the hook entries (thiscall) */
int32_t CC_THISCALL S4R_CEffects_ReadTable441B8(CEffects *self, int32_t index);
int32_t CC_THISCALL S4R_CEffects_ReadTable401B0(CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_LinkEntry(CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_UnlinkEntry(CEffects *self, int32_t index);

#endif
