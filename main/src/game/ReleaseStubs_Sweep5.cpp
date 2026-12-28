/* ReleaseStubs_Sweep5.cpp - the free functions 0x4B7940 and 0x4B79F0 (see the header). */
#include "engine/ExeImage.hpp"
#include "game/ReleaseStubs_Sweep5.hpp"

namespace {

/* the text "Not supported in release builds!" in the game's read-only data */
const uintptr_t kNotSupportedInReleaseTextAddress = EXE_ADDRESS(0x00651518);

} // namespace

/* 0x4B7940 (cdecl, one argument that is not read; plain ret; no result). The original is a single ret. */
void CC_CDECL S4R_EmptyCdeclStub4B7940(int32_t)
{
}

/* 0x4B79F0 (no arguments; plain ret; returns the text address in eax). */
CC_CDECL const char *S4R_NotSupportedInReleaseText4B79F0()
{
    return reinterpret_cast<const char *>(kNotSupportedInReleaseTextAddress);
}
