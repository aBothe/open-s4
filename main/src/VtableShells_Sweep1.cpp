/**
 * @file VtableShells_Sweep1.cpp
 * @brief Destructor bodies and vtable-only constructor shells of CWorldManager, CS4InvalidMapException and the CPersistence errors
 *        (VtableShells_Sweep1.hpp).
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "VtableShells_Sweep1.hpp"

/* 0x4015D0: stores the vtable 0x5C1A54 and runs ReleaseGlobals (0x4018E0, hooked); the original tail-jumps to it */
void CC_THISCALL S4R_CWorldManager_DtorBody_4015D0(CWorldManager *self)
{
    self->DtorBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x4041D0: stores the vtable 0x5C1B88, then the base destructor through the import slot 0x5C1068 (the original tail-jumps) */
__attribute__((naked)) void CC_THISCALL S4R_CS4InvalidMapException_DtorBody_4041D0(CS4InvalidMapException *self)
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n"
        "mov dword ptr [ecx], offset _S4R_ExeImage+0x1C1B88\n"
        "jmp dword ptr [_S4R_ExeImage+0x1C1068]\n"
        ".att_syntax\n");
}

/* 0x404210 (thiscall, one stack argument, unused; ret 4): mov eax, ecx; mov [eax], 0x5C1B88; ret 4 */
void *CC_THISCALL S4R_CS4InvalidMapException_StoreVtableReturnThis_404210(CS4InvalidMapException *self, uint32_t ignoredArgument)
{
    (void)ignoredArgument;
    *reinterpret_cast<const void **>(self) = reinterpret_cast<const void *>(EXE_ADDRESS(0x005C1B88u));
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x408990 (thiscall, one stack argument, unused; ret 4): mov eax, ecx; mov [eax], 0x5C1F8C (SerialError); ret 4 */
void *CC_THISCALL S4R_SerialErrorStoreVtableReturnThis_408990(void *self, uint32_t ignoredArgument)
{
    (void)ignoredArgument;
    *reinterpret_cast<const void **>(self) = reinterpret_cast<const void *>(EXE_ADDRESS(0x005C1F8Cu));
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x4089A0 (thiscall, one stack argument, unused; ret 4): mov eax, ecx; mov [eax], 0x5C1F94 (Error); ret 4 */
void *CC_THISCALL S4R_ErrorStoreVtableReturnThis_4089A0(void *self, uint32_t ignoredArgument)
{
    (void)ignoredArgument;
    *reinterpret_cast<const void **>(self) = reinterpret_cast<const void *>(EXE_ADDRESS(0x005C1F94u));
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x4089B0 (thiscall, one stack argument, unused; ret 4): mov eax, ecx; mov [eax], 0x5C1F84 (BadClassID); ret 4 */
void *CC_THISCALL S4R_BadClassIdStoreVtableReturnThis_4089B0(void *self, uint32_t ignoredArgument)
{
    (void)ignoredArgument;
    *reinterpret_cast<const void **>(self) = reinterpret_cast<const void *>(EXE_ADDRESS(0x005C1F84u));
    S4R_NO_TAIL_JUMP();
    return self;
}
