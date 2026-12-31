/* EditingGoodsKeys.cpp - 0x42A380 (cdecl, one argument, ret). The table holds the address of the string for each index
 * (42 entries from the jump table at 0x42A494; each target is a "mov eax, imm; ret"). */
#include "editing/EditingGoodsKeys.hpp"

namespace editor {
namespace editing {

namespace {

constexpr uint32_t kFirstIndex = 1;
constexpr uint32_t kKeyCount = 42;

/* the string addresses in index order (index 1 first) */
constexpr uintptr_t kKeyAddresses[kKeyCount] = {
    0x461564, 0x461558, 0x46154c, 0x461540, 0x461530, 0x461520,
    0x461514, 0x461508, 0x4614fc, 0x4614f0, 0x4614e4, 0x4614d8,
    0x4614cc, 0x4614bc, 0x4614ac, 0x4614a0, 0x461490, 0x461480,
    0x461474, 0x461464, 0x461454, 0x461448, 0x46143c, 0x461430,
    0x461420, 0x461414, 0x461408, 0x4613fc, 0x4613ec, 0x4613e0,
    0x4613d0, 0x4613c4, 0x4613b4, 0x4613a8, 0x461398, 0x46138c,
    0x461380, 0x461368, 0x46135c, 0x461344, 0x461330, 0x461320,
};

} // namespace

const char *GoodsKeys::Key(uint32_t index) {
    uint32_t position = index - kFirstIndex;
    if (position >= kKeyCount)
        return nullptr; /* the original leaves 0 in eax */
    return reinterpret_cast<const char *>(kKeyAddresses[position]);
}

const char *CC_CDECL S4R_GoodsKeys_Key(uint32_t index) { return GoodsKeys::Key(index); }

} // namespace editing
} // namespace editor
