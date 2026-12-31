/* ObjectInfoCatalog.cpp - 0x4255A0 (thiscall, no arguments; ret; returns this in eax). */
#include "info/ObjectInfoCatalog.hpp"

#include "info/DwordZero.hpp"

namespace editor {
namespace info {

namespace {

constexpr uint32_t kClearedDwordCount = 0x49u + 0xDBu; /* 0x36C bytes, then 0x124 bytes: 0x000 to 0x48F */
constexpr uint32_t kCountDwordOffset = 0x490u;

} // namespace

ObjectInfoCatalog *ObjectInfoCatalog::Reset() {
    uint8_t *bytes = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<uint32_t *>(bytes + kCountDwordOffset) = 0;
    ZeroDwords(bytes, 0, kClearedDwordCount);
    return this;
}

ObjectInfoCatalog *CC_THISCALL S4R_ObjectInfoCatalog_Reset(ObjectInfoCatalog *self) { return self->Reset(); }

} // namespace info
} // namespace editor
