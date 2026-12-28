/**
 * @file CAIConfigIntEx_Construct.cpp
 * @brief CAIConfigIntEx::Construct, the constructor 0x50EC90 (CAIConfigIntEx.hpp): base constructor, vptr, values.
 */

#include "msvc6.h"
#include "config/CConfigVar.hpp"
#include "game/ai/config/CAIConfigIntEx.hpp"

namespace game::ai::config {

namespace {

/* the section argument of the base constructor (the string at 0x628DAC) and the vptr the constructor stores (0x5F6F4C) */
const uintptr_t kSectionAddress = EXE_ADDRESS(0x00628DACu);
const uintptr_t kVtableAddress = EXE_ADDRESS(0x005F6F4Cu);
/* the value of an argument that is not given */
constexpr int32_t kNotGiven = static_cast<int32_t>(0x80000000u);

}

/* 0x50EC90 (thiscall, four stack arguments; ret 0x10; eax = this):
 *   push ebx; mov ebx, [esp+0x10] (third); push ebp; mov ebp, [esp+0x18] (fourth); push esi; push edi; mov esi, ecx
 *   if fourth is not given: if third is not given, third = fourth = value (the je path: ebp = value, ebx = value);
 *                           else fourth = third
 *   if third is not given: third = value
 *   base constructor 0x599320 (this, section 0x628DAC, key, 2, 3), then:
 *   [this+0x14] = key; [this+8] = value; [this+0xC] = third; [this+0x10] = fourth; [this] = vtable 0x5F6F4C; eax = this.
 * The base constructor pops its four arguments (ret 0x10). */
CAIConfigIntEx *CAIConfigIntEx::Construct(const char *key, int32_t value, int32_t givenThird, int32_t givenFourth)
{
    int32_t third = givenThird;
    int32_t fourth = givenFourth;
    if (fourth == kNotGiven) {
        if (third == kNotGiven) {
            third = value;
            fourth = value;
        } else {
            fourth = third;
        }
    }
    if (third == kNotGiven)
        third = value;

    /* the CConfigVar base constructor registers the variable (section, key, 2, 3); the object is its own base part */
    S4R_ConfigVarBase_ctor(reinterpret_cast<::config::CConfigVar *>(this), reinterpret_cast<const char *>(kSectionAddress), key, 2, 3);

    m_key = key;
    m_value = value;
    m_third = third;
    m_fourth = fourth;
    m_vptr = reinterpret_cast<const void *>(kVtableAddress);
    return this;
}

} /* namespace game::ai::config */

/* 0x50EC90 (thiscall, four stack arguments; ret 0x10; returns eax = this) */
game::ai::config::CAIConfigIntEx *CC_THISCALL S4R_CAIConfigIntEx_Construct(game::ai::config::CAIConfigIntEx *self, const char *key, int32_t value, int32_t third, int32_t fourth)
{
    game::ai::config::CAIConfigIntEx *r = self->Construct(key, value, third, fourth);
    S4R_NO_TAIL_JUMP();
    return r;
}
