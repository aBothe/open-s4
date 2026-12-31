/* MapGeneratorHost.cpp - the nine slots of MapGeneratorHost.hpp. The bodies are the original functions of the slots (listed in
 * the header); the ones with a port of their own call it. */
#include "views/MapGeneratorHost.hpp"

#include "tools/ToolCellFunctions.hpp"
#include "tools/ToolGlobals.hpp"

namespace editor {
namespace views {

/* 0x411330: the constant 2; the argument is not read. */
int32_t MapGeneratorHost::Slot0(int32_t unused) {
    (void)unused;
    return 2;
}

/* 0x411310 */
int32_t MapGeneratorHost::Init(uint32_t unused) {
    return tools::S4R_ToolCallWithMapWidth(static_cast<int32_t>(unused));
}

/* 0x411340 */
void MapGeneratorHost::MarkCellsByKindTable() {
    tools::S4R_ToolCallWithMapWidthThrice();
}

/* 0x41DF40: the map width global at 0x4571A0. */
int32_t MapGeneratorHost::Side() {
    return tools::MapWidthGlobal();
}

/* 0x411380 */
void *MapGeneratorHost::PrimaryGrid() {
    return tools::S4R_HostGroundGridPointer();
}

/* 0x411390 */
void *MapGeneratorHost::SecondaryGrid() {
    return tools::S4R_HostCellInfoGridPointer();
}

/* 0x4113A0 */
bool MapGeneratorHost::TryPlaceKind(uint32_t x, uint32_t y, uint32_t kind) {
    return tools::S4R_ToolTryAddEntry(static_cast<int32_t>(x), static_cast<int32_t>(y), static_cast<int32_t>(kind));
}

/* 0x4113E0 */
void MapGeneratorHost::SetTablePair(int32_t index, int32_t valueA, int32_t valueB) {
    tools::S4R_ToolRunSetupSteps(index, valueA, valueB);
}

/* 0x411410: the constant 1 in al. */
bool MapGeneratorHost::ReturnFalse() {
    return true;
}

engine::mapgenerator::IMapGeneratorHost *MapGeneratorHost::ScalarDeletingDtor(uint32_t flags) {
    (void)flags;
    return this;
}

} // namespace views
} // namespace editor
