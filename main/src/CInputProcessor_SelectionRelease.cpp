/**
 * @file CInputProcessor_SelectionRelease.cpp
 * @brief The release of the selection id vector at exit (0x4A96D0), registered with atexit by the code at 0x4A96C1.
 */

/*
 * CInputProcessor_SelectionRelease.cpp - 0x4A96D0 (cdecl, no argument, ret). It runs once: when bit 0 of the flag byte at
 * 0x794B88 is set it returns at once (eax = 1). Otherwise it sets that bit, frees the block at the selection's begin (0x794C0C,
 * operator delete 0x5AFEF6, called even when the begin is null) and zeroes begin (0x794C0C), end (0x794C10) and the capacity end
 * (0x794C14). The first path returns with eax = 1 and the second with eax = 0. Nothing reads eax: the only reference to 0x4A96D0
 * is the atexit registration (push 0x4A96D0 at 0x4A96C1), so the rebuild returns nothing.
 */
#include "msvc6.h"
#include "CInputProcessor.hpp"

namespace {

/* the flag byte of the one-time selection release (0x794B88; bit 0 is the "already released" bit) */
uint8_t &SelectionReleaseFlags() { static uint8_t value{}; return value; } /* 0x794B88 */

} /* namespace */

/* 0x4A96D0 (cdecl, no argument, ret; the flag byte at 0x794B88 bit 0 makes it a one-time release) */
void CC_CDECL S4R_CInputProcessor_ReleaseSelectionIds(void)
{
    uint8_t &flags = SelectionReleaseFlags();
    if ((flags & 1u) != 0)
        return;
    flags = static_cast<uint8_t>(flags | 1u);

    game::CInputProcessor &input = game::CInputProcessor::Instance();
    void *const begin = input.selectedIds.first;
    msvc6::OperatorDelete(begin);
    input.selectedIds.first = nullptr;
    input.selectedIds.last = nullptr;
    input.selectedIds.end = nullptr;
    S4R_NO_TAIL_JUMP();
}
