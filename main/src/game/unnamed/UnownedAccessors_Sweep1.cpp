/**
 * @file UnownedAccessors_Sweep1.cpp
 * @brief game::unnamed accessors, constant returns and a forwarding method of game code with no known owner (UnownedAccessors_Sweep1.hpp).
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/unnamed/UnownedAccessors_Sweep1.hpp"

namespace game::unnamed {

/* 0x5890D0 (thiscall, no argument; ret 0; returns eax): eax = [[self + 0x2C] + 0xC] & 0x10 */
typedef uint32_t(CC_THISCALL *FlagWordTestFn)(void *self);

/* slot 4 of a vtable, called with no stack argument */
typedef uint32_t(CC_THISCALL *NoArgumentMethodFn)(void *self);

/* 0x404C80 (thiscall; ret 0; returns eax): eax = [self + 0x58] */
uint32_t ReadDwordAtFiftyEight(const void *self)
{
    return *reinterpret_cast<const uint32_t *>(static_cast<const uint8_t *>(self) + 0x58);
}

/* 0x4141D0 (thiscall, one stack argument; ret 4; leaves the argument in eax) */
uint32_t SetDwordAtOffsetTwelve(void *self, uint32_t value)
{
    *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + 0xC) = value;
    return value;
}

/* 0x40FC60 and 0x40FC70 (thiscall, one stack argument; ret 4; eax = 0x17) */
uint32_t ReturnTwentyThree(const void *self, uint32_t ignoredArgument)
{
    (void)self;
    (void)ignoredArgument;
    return 0x17;
}

/* 0x41B9C0 (thiscall, one stack argument; ret 4; eax = 0) */
uint32_t ReturnZero(const void *self, uint32_t ignoredArgument)
{
    (void)self;
    (void)ignoredArgument;
    return 0;
}

/* 0x420B40 (thiscall, two stack arguments; ret 8; al = 1) */
bool ReturnTrue(const void *self, uint32_t ignoredFirstArgument, uint32_t ignoredSecondArgument)
{
    (void)self;
    (void)ignoredFirstArgument;
    (void)ignoredSecondArgument;
    return true;
}

/* 0x4075B0 (thiscall; ret 0; eax = (0x5890D0(self + 4) != 0)) */
uint32_t IsFlagAtSecondBaseSet(void *self)
{
    const FlagWordTestFn testFlagWord = reinterpret_cast<FlagWordTestFn>(EXE_ADDRESS(0x005890D0u));
    const uint32_t flagWordTest = testFlagWord(static_cast<uint8_t *>(self) + 4);
    return flagWordTest != 0 ? 1u : 0u;
}

/* 0x4075A0 (thiscall; no stack argument; the callee's ret is the original's): eax = [self + 4]; ecx = self + 4; jmp [eax + 0x10] */
uint32_t ForwardThroughVtableSlotFourOfSecondBase(void *self)
{
    void *const vtable = *reinterpret_cast<void *const *>(static_cast<uint8_t *>(self) + 4); /* the vptr at self + 4 */
    void *const slotFour = reinterpret_cast<void *const *>(vtable)[4];
    return reinterpret_cast<NoArgumentMethodFn>(slotFour)(static_cast<uint8_t *>(self) + 4);
}

} /* namespace game::unnamed */

uint32_t CC_THISCALL S4R_ReadDwordAtFiftyEight_404C80(void *self)
{
    const uint32_t value = game::unnamed::ReadDwordAtFiftyEight(self);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint32_t CC_THISCALL S4R_SetDwordAtOffsetTwelve_4141D0(void *self, uint32_t value)
{
    const uint32_t stored = game::unnamed::SetDwordAtOffsetTwelve(self, value);
    S4R_NO_TAIL_JUMP();
    return stored;
}

uint32_t CC_THISCALL S4R_ReturnTwentyThree_40FC60(void *self, uint32_t ignoredArgument)
{
    const uint32_t value = game::unnamed::ReturnTwentyThree(self, ignoredArgument);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint32_t CC_THISCALL S4R_ReturnTwentyThree_40FC70(void *self, uint32_t ignoredArgument)
{
    const uint32_t value = game::unnamed::ReturnTwentyThree(self, ignoredArgument);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint32_t CC_THISCALL S4R_ReturnZero_41B9C0(void *self, uint32_t ignoredArgument)
{
    const uint32_t value = game::unnamed::ReturnZero(self, ignoredArgument);
    S4R_NO_TAIL_JUMP();
    return value;
}

bool CC_THISCALL S4R_ReturnTrue_420B40(void *self, uint32_t ignoredFirstArgument, uint32_t ignoredSecondArgument)
{
    const bool value = game::unnamed::ReturnTrue(self, ignoredFirstArgument, ignoredSecondArgument);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint32_t CC_THISCALL S4R_IsFlagAtSecondBaseSet_4075B0(void *self)
{
    const uint32_t value = game::unnamed::IsFlagAtSecondBaseSet(self);
    S4R_NO_TAIL_JUMP();
    return value;
}

__attribute__((naked)) uint32_t CC_THISCALL S4R_ForwardThroughVtableSlotFourOfSecondBase_4075A0(void *self)
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n"
        "mov eax, dword ptr [ecx + 4]\n"
        "add ecx, 4\n"
        "jmp dword ptr [eax + 0x10]\n"
        ".att_syntax\n");
}
