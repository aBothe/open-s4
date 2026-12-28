/**
 * @file ScriptDebugAccessViolation.cpp
 * @brief the Lua command "av" of the debug library dbg of S4_Main.exe (0x482B70; namespace game::script)
 * @details
 *   The name is from the registration table of the dbg library (0x62F7C0, read by 0x487750). The Debug table (0x62F920)
 *   has the same function as AccessViolation (0x62F934). The command is a test of the crash handling: the first call raises
 *   an access violation on purpose, and only the first call does, because the flag bit is set before the faulting read.
 *
 *   Listing of the original (0x482B70 to its ret at 0x482B8E; the nops after it are padding):
 *   482B70  mov cl, [0x7792C6]               ; the flag byte
 *   482B76  mov al, 1
 *   482B78  test al, cl
 *   482B7A  jne 0x482B8E                     ; bit 0 set: return
 *   482B7C  or cl, al
 *   482B7E  mov [0x7792C6], cl               ; set bit 0
 *   482B84  mov eax, [0]                     ; read address 0: access violation
 *   482B89  mov [0x7792C0], eax
 *   482B8E  ret
 *
 *   The read is inline asm, so that the compiler cannot treat a null pointer load as undefined behaviour: the same
 *   instruction as the original stands in the function.
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/script/ScriptDebugAccessViolation.hpp"

namespace game::script {

namespace {

const uint32_t kFlagAddress = EXE_ADDRESS(0x007792C6);  /* the flag byte of the command; bit 0 means the command has run */
const uint32_t kValueAddress = EXE_ADDRESS(0x007792C0); /* the dword the command stores after its read */

/* the flag byte of the command (kFlagAddress) */
uint8_t &RunFlag()
{
    return GAME_VAR(uint8_t, kFlagAddress);
}

/* the dword the command stores after its read (kValueAddress) */
uint32_t &ReadValue()
{
    return GAME_VAR(uint32_t, kValueAddress);
}

} /* namespace */

/* 0x482B70 (cdecl, no arguments, plain ret; dbg.av): the access violation of the first call, see the file comment */
void CC_CDECL S4R_LuaDbgAccessViolation(void)
{
    uint8_t &flags = RunFlag();
    if ((flags & 1u) != 0)
        return;
    flags = static_cast<uint8_t>(flags | 1u);
    uint32_t value;
    __asm__ volatile("movl 0, %%eax\n\t"
                     "movl %%eax, %0"
                     : "=m"(value)
                     :
                     : "eax");
    ReadValue() = value;
}

} /* namespace game::script */
