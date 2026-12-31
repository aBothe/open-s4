/* TickMeasurement.cpp - 0x4267F0. The globals belong to the original editor until its code is ported, so they are
 * accessed through OriginalGlobal. */
#include "info/TickMeasurement.hpp"

#include <windows.h>

#include "Original.hpp"

namespace editor {
namespace info {

namespace {

constexpr uintptr_t kStartTickAddress = 0x48ED50;
constexpr uintptr_t kCounterAddress = 0x48ED54;

} // namespace

void StartTickMeasurement() {
    OriginalGlobal<uint32_t>(kStartTickAddress) = GetTickCount();
    OriginalGlobal<uint32_t>(kCounterAddress) = 0;
}

} // namespace info
} // namespace editor
