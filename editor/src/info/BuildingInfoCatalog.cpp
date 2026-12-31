/* BuildingInfoCatalog.cpp - 0x425820 (thiscall, no arguments; ret; returns this in eax). */
#include "info/BuildingInfoCatalog.hpp"

#include "info/DwordZero.hpp"

namespace editor {
namespace info {

namespace {

constexpr uint32_t kLowDwordCount = 0x1467Cu;       /* bytes 0x000 to 0x519EF */
constexpr uint32_t kTailDwordOffset = 0x519F0u;     /* bytes 0x519F0 to 0x51B93 */
constexpr uint32_t kTailDwordCount = 0x69u;
constexpr uint32_t kCountDwordOffset = 0x51B94u;

} // namespace

BuildingInfoCatalog *BuildingInfoCatalog::Reset() {
    uint8_t *bytes = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<uint32_t *>(bytes + kCountDwordOffset) = 0;
    ZeroDwords(bytes, kTailDwordOffset, kTailDwordCount);
    ZeroDwords(bytes, 0, kLowDwordCount);
    return this;
}

BuildingInfoCatalog *CC_THISCALL S4R_BuildingInfoCatalog_Reset(BuildingInfoCatalog *self) { return self->Reset(); }

} // namespace info
} // namespace editor
