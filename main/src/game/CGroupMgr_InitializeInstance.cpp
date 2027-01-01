/* game/CGroupMgr_InitializeInstance.cpp - the constructor of CGroupMgr and the hook of 0x475020 (cdecl, no arguments; ret 0): the
 * static initialiser of the group manager at 0x733B00 (CGroupMgr::Instance). The constructor runs as placement new on Instance(): the
 * vptr is set by the compiler, then the dword at +0x68 of the 99 entries (204 bytes apart) is cleared. The flags are not touched, as in
 * the original's initialiser; the words are not touched either. */
#include "msvc6.h"
#include "game/CGroupMgr.hpp"

namespace {

constexpr uint32_t kEntryCount = 99;

} /* namespace */

CGroupMgr::CGroupMgr()
{
    for (uint32_t entry = 0; entry < kEntryCount; ++entry) {
        entries[entry].wordCount = 0;
    }
}

void CC_CDECL S4R_CGroupMgr_InitializeInstance()
{
    CGroupMgr::InitializeInstance();
    S4R_NO_TAIL_JUMP();
}
