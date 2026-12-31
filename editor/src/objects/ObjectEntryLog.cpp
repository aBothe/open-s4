/* ObjectEntryLog.cpp - 0x417060, 0x4170F0 and 0x4171D0 (thiscall). */
#include "objects/ObjectEntryLog.hpp"

#include "Original.hpp"

namespace editor {
namespace objects {

namespace {

/* Unported: 0x444568 is the allocator (cdecl, one argument: the size in bytes, returns the block or 0). */
void *AllocateBytes(uint32_t byteCount) { return Original<void *(__cdecl *)(uint32_t)>(0x444568)(byteCount); }

/* Unported: 0x4171F0 (thiscall, one argument: the buffer). Its body tail-jumps to 0x4175A7, not analysed here. */
void ReleaseEntryBuffer(ObjectEntryLog *log, void *buffer) {
    Original<void (CC_THISCALL *)(void *, void *)>(0x4171F0)(log, buffer);
}

} // namespace

/* 0x417060 (thiscall, two arguments; ret 8). The original stores the capacity before the allocation, and the
 * allocation size is capacity * 8. */
ObjectEntryLog *ObjectEntryLog::Initialize(uint32_t initialTag, uint32_t initialCapacity) {
    unknown04 = 0;
    unknown08 = 0;
    buffer = nullptr;
    unknown28 = 0;
    unknown20 = 0;
    nextIndex = 0;
    active = 1;
    capacity = initialCapacity;
    tag = initialTag;
    entries = AllocateBytes(initialCapacity * 8u);
    return this;
}

/* 0x4170F0 (thiscall, no arguments; ret). eax stays 0. */
uint32_t ObjectEntryLog::Reset() {
    active = 1;
    unknown18 = 0;
    nextIndex = 0;
    unknown08 = 0;
    unknown04 = 0;
    buffer = nullptr;
    unknown20 = 0;
    return 0;
}

/* 0x4171D0 (thiscall, no arguments; ret). The buffer pointer itself is not cleared (the original leaves it). */
void ObjectEntryLog::ReleaseBuffer() {
    if (buffer != nullptr) {
        ReleaseEntryBuffer(this, buffer);
    }
    unknown20 = 0;
}

ObjectEntryLog *CC_THISCALL S4R_ObjectEntryLog_Initialize(ObjectEntryLog *self, uint32_t tag, uint32_t capacity) {
    return self->Initialize(tag, capacity);
}

uint32_t CC_THISCALL S4R_ObjectEntryLog_Reset(ObjectEntryLog *self) { return self->Reset(); }

void CC_THISCALL S4R_ObjectEntryLog_ReleaseBuffer(ObjectEntryLog *self) { self->ReleaseBuffer(); }

} // namespace objects
} // namespace editor
