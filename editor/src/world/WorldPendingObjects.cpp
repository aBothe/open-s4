/* WorldPendingObjects.cpp - 0x4203E0 (see WorldPendingObjects.hpp). */
#include "world/WorldPendingObjects.hpp"

#include <stdint.h>

#include "world/WorldGlobals.hpp"

namespace editor {
namespace world {

namespace {

/* the flag of a pending object: a dword at +0xC; its release clears it and calls virtual slot 0 with the object as this */
constexpr uintptr_t kPendingFlagOffset = 0xC;

using VirtualSlotZero = void(CC_THISCALL *)(void *self);

void ReleasePendingObject(void *object) {
    if (object == nullptr)
        return;
    auto &flag = *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(object) + kPendingFlagOffset);
    if (flag == 0)
        return;
    flag = 0;
    void **vtable = *reinterpret_cast<void ***>(object);
    reinterpret_cast<VirtualSlotZero>(vtable[0])(object);
}

} // namespace

/* 0x4203E0 (cdecl, no arguments; ret). The first object is released before the second. */
void CC_CDECL S4R_ReleasePendingObjects() {
    ReleasePendingObject(PendingObjectFirst());
    ReleasePendingObject(PendingObjectSecond());
}

} // namespace world
} // namespace editor
