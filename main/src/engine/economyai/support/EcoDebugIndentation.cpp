/*
 * EcoDebugIndentation.cpp - the indentation output of EconomyAI.dll (see EcoDebugIndentation.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/support/EcoDebugIndentation.hpp"

namespace engine {
namespace economyai {

namespace {

/* the two-space string in the DLL's data (0x19818020) and the imports used to write it */
constexpr uintptr_t kIndentationStringAddress = 0x19818020u;
constexpr uintptr_t kOstreamInsertCStringImportAddress = 0x19816018u;
constexpr uintptr_t kCoutImportAddress = 0x1981601Cu;

using OstreamInsertCStringFn = void *(CC_THISCALL *)(void *, const char *);

} /* namespace */

/* 0x198011F0 (stdcall, ret 4):
 *   eax = levels; esi = levels + 1; if (esi <= 0) ret; do { edi = [0x19816018]; ecx = [0x1981601C]; push 0x19818020; call edi; esi--; } while (esi != 0) */
void CC_STDCALL S4R_PrintEconomyIndentation(int32_t levels)
{
    const uint32_t count = static_cast<uint32_t>(levels) + 1u;
    for (int32_t remaining = static_cast<int32_t>(count); remaining > 0; --remaining) {
        const OstreamInsertCStringFn insert = (OstreamInsertCStringFn)IAT_PTR(kOstreamInsertCStringImportAddress);
        insert(IAT_PTR(kCoutImportAddress), reinterpret_cast<const char *>(kIndentationStringAddress));
    }
    S4R_NO_TAIL_JUMP();
}

} /* namespace economyai */
} /* namespace engine */
