/* game/CGroupMgr_InitializeInstance.cpp - 0x475020 (cdecl, no arguments; ret 0): the static initialiser of the group manager at 0x733B00
 * (CGroupMgr::Instance). The dword at +0x68 of the 99 entries (204 bytes apart, from +0x68) is cleared, then the vptr at +0 is set to
 * vtable 0x5CC298. The clearing covers the same dwords as the second half of ClearEntries (0x474610); the flags are not touched. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/CGroupMgr.hpp"

namespace {

constexpr uintptr_t kEntriesOffset = 0x68;
constexpr uint32_t kEntryCount = 99;
constexpr uint32_t kEntryStride = 204;
const uintptr_t kVtableCGroupMgr = EXE_ADDRESS(0x005CC298u);

} /* namespace */

void CGroupMgr::InitializeInstance()
{
    uint8_t *const entries = reinterpret_cast<uint8_t *>(&Instance()) + kEntriesOffset;
    for (uint32_t entry = 0; entry < kEntryCount; ++entry) {
        *reinterpret_cast<uint32_t *>(entries + entry * kEntryStride) = 0;
    }
    *reinterpret_cast<const void **>(&Instance()) = reinterpret_cast<const void *>(kVtableCGroupMgr);
}

void CC_CDECL S4R_CGroupMgr_InitializeInstance()
{
    CGroupMgr::InitializeInstance();
    S4R_NO_TAIL_JUMP();
}
