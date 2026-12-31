/* MapGeneratorHost.cpp - the nine slots of MapGeneratorHost.hpp. The bodies are the original functions of the slots (listed in
 * the header); the ones with a port of their own call it. */
#include "views/MapGeneratorHost.hpp"

#include "tools/ToolCellFunctions.hpp"
#include "tools/ToolGlobals.hpp"

namespace editor {
namespace views {

/* 0x411330: the constant 2; the argument is not read. */
int32_t MapGeneratorHost::ReturnsTwo(int32_t ignored) {
    (void)ignored;
    return 2;
}

/* 0x411310 */
int32_t MapGeneratorHost::CallWithMapWidth(int32_t ignored) {
    return tools::S4R_ToolCallWithMapWidth(ignored);
}

/* 0x411340 */
int32_t MapGeneratorHost::CallWithMapWidthThrice() {
    return tools::S4R_ToolCallWithMapWidthThrice();
}

/* 0x41DF40: the map width global at 0x4571A0. */
int32_t MapGeneratorHost::MapWidth() {
    return tools::MapWidthGlobal();
}

/* 0x411380 */
uint8_t *MapGeneratorHost::GroundGridPointer() {
    return tools::S4R_HostGroundGridPointer();
}

/* 0x411390 */
uint8_t *MapGeneratorHost::CellInfoGridPointer() {
    return tools::S4R_HostCellInfoGridPointer();
}

/* 0x4113A0 */
bool MapGeneratorHost::TryAddEntry(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument) {
    return tools::S4R_ToolTryAddEntry(firstArgument, secondArgument, thirdArgument);
}

/* 0x4113E0 */
int32_t MapGeneratorHost::RunSetupSteps(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument) {
    return tools::S4R_ToolRunSetupSteps(firstArgument, secondArgument, thirdArgument);
}

/* 0x411410: the constant 1 in al. */
bool MapGeneratorHost::ReturnsTrue() {
    return true;
}

} // namespace views
} // namespace editor
