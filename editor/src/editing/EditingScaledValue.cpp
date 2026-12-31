/* EditingScaledValue.cpp - 0x42A360 (cdecl). The listing is fld [0x44857C]; fmul [0x4455A0]; call 0x44455C (float to int,
 * truncating); mov [0x4A474C], eax. The product of two floats is exact in a double, so C++ gives the same value. */
#include "editing/EditingScaledValue.hpp"

#include "Original.hpp"

namespace editor {
namespace editing {

namespace {

constexpr float kFactor = 1.65f;
constexpr float kScale = 256.0f;
constexpr uintptr_t kGlobalAddress = 0x4A474C;

} // namespace

int32_t CC_CDECL S4R_ScaledValueToGlobal4A474C() {
    const int32_t value = static_cast<int32_t>(static_cast<double>(kFactor) * static_cast<double>(kScale));
    OriginalGlobal<int32_t>(kGlobalAddress) = value;
    return value;
}

} // namespace editing
} // namespace editor
