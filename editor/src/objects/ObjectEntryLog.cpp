/* ObjectEntryLog.cpp - 0x417060, 0x4170B0, 0x4170F0, 0x417110, 0x4171C0 and 0x4171D0 (thiscall). */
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

/* 0x4170B0 (thiscall, no arguments; ret). The original frees the entries without a test for null. */
void ObjectEntryLog::ReleaseEntries() { Original<void (CC_CDECL *)(void *)>(0x44452E)(entries); }

/* 0x4171C0 (thiscall, no arguments; ret; nextIndex in eax). */
uint32_t ObjectEntryLog::MarkBufferedAtNextIndex() {
    uint32_t index = nextIndex;
    buffer = reinterpret_cast<void *>(static_cast<uintptr_t>(1));
    unknown20 = index;
    return index;
}

/* 0x417110 (thiscall, three arguments; ret 0xC). The switch table (byte map 0x4171A4, targets 0x417198) reaches the engine
 * call only for kinds 0, 1 and 14; kinds above 14 and the others skip it. The original's eax is the field +0x28 when that
 * is nonzero, the new nextIndex otherwise, and 0 after a reset. */
uint32_t ObjectEntryLog::Append(uint32_t value, uint32_t kind, uint32_t secondary) {
    if (kind == 0 || kind == 1 || kind == 14) {
        void *engine = OriginalGlobal<void *>(0x46CE60);
        if (engine != nullptr) {
            OriginalGlobal<void (CC_STDCALL *)(void *, int32_t)>(0x445074)(engine, static_cast<int32_t>(value));
        }
    }
    if (unknown28 != 0) {
        return unknown28;
    }
    Entry *entry = &static_cast<Entry *>(entries)[nextIndex];
    entry->value = value;
    entry->secondary = static_cast<uint16_t>(secondary);
    entry->kind = static_cast<uint16_t>(kind);
    nextIndex += 1;
    uint32_t returned = nextIndex;
    if (nextIndex == capacity) {
        Reset();
        returned = 0;
    }
    active = 1;
    unknown04 = 1;
    return returned;
}

ObjectEntryLog *CC_THISCALL S4R_ObjectEntryLog_Initialize(ObjectEntryLog *self, uint32_t tag, uint32_t capacity) {
    return self->Initialize(tag, capacity);
}

uint32_t CC_THISCALL S4R_ObjectEntryLog_Reset(ObjectEntryLog *self) { return self->Reset(); }

void CC_THISCALL S4R_ObjectEntryLog_ReleaseBuffer(ObjectEntryLog *self) { self->ReleaseBuffer(); }

void CC_THISCALL S4R_ObjectEntryLog_ReleaseEntries(ObjectEntryLog *self) { self->ReleaseEntries(); }

uint32_t CC_THISCALL S4R_ObjectEntryLog_MarkBufferedAtNextIndex(ObjectEntryLog *self) { return self->MarkBufferedAtNextIndex(); }

uint32_t CC_THISCALL S4R_ObjectEntryLog_Append(ObjectEntryLog *self, uint32_t value, uint32_t kind, uint32_t secondary) {
    return self->Append(value, kind, secondary);
}

} // namespace objects
} // namespace editor
