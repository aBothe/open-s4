/* game/UnownedFunctions_Sweep2.cpp - the free functions of UnownedFunctions_Sweep2.hpp. Their owner is not known, so they are not members.
 * Each body is the original's listing; a name is a guess from the listing only. */
#include "game/info/CVehicleInfoMgr.hpp"
#include "game/UnownedFunctions_Sweep2.hpp"

/* 0x437B90 (cdecl, no arguments; ret 0; returns 0): xor eax, eax; ret. */
uint32_t CC_CDECL S4R_Unowned_ReturnZero_437B90()
{
    return 0;
}

/* 0x4485D0 (stdcall, two stack arguments; ret 8): ret 8. */
void CC_STDCALL S4R_Unowned_NoOpTwoArguments_4485D0(uint32_t firstArgument, uint32_t secondArgument)
{
    (void)firstArgument;
    (void)secondArgument;
}

/* 0x45A460 (stdcall, two stack arguments; ret 8): ret 8. */
void CC_STDCALL S4R_Unowned_NoOpTwoArguments_45A460(uint32_t firstArgument, uint32_t secondArgument)
{
    (void)firstArgument;
    (void)secondArgument;
}

/* 0x43CD00 (thiscall, no arguments; ret 0; eax = the word at +0x17C, zero-extended): xor eax, eax; mov ax, [ecx+0x17C]; ret. */
uint32_t CC_THISCALL S4R_Unowned_ReadWordAt17C_43CD00(void *object)
{
    return *reinterpret_cast<uint16_t *>(static_cast<uint8_t *>(object) + 0x17C);
}

namespace {

/* the global object pointer that 0x46C600 calls through (0x62C470; the owner is not known) */
void *GlobalObjectPointer() { return game::info::CVehicleInfoMgr::GlobalObject(); }

} /* namespace */

/* 0x46C600 (thiscall, no arguments, the ecx is not read; ret 0; eax = the result of the call):
 * mov ecx, [0x62C470]; push 0; push 0; mov eax, [ecx]; call [eax]; ret. The virtual call pops its two arguments (ret 8). */
uint32_t CC_THISCALL S4R_Unowned_CallGlobalSlotZeroWithZeros_46C600(void *unusedObject)
{
    (void)unusedObject;
    void *globalObject = GlobalObjectPointer();
    return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t)>(VFUNC(globalObject, 0))(globalObject, 0u, 0u);
}
