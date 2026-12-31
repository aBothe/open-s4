/* EditingBuildingKeys.cpp - 0x42A540 (cdecl, one argument, ret). The table holds the address of the string for each index
 * (82 entries from the jump table at 0x42A6E4; each target is a "mov eax, imm; ret"). */
#include "editing/EditingBuildingKeys.hpp"

namespace editor {
namespace editing {

namespace {

constexpr uint32_t kFirstIndex = 1;
constexpr uint32_t kKeyCount = 82;

/* the string addresses in index order (index 1 first) */
constexpr uintptr_t kKeyAddresses[kKeyCount] = {
    0x461b68, 0x461b50, 0x461b3c, 0x461b20, 0x461b08, 0x461af4,
    0x461ae0, 0x461ac4, 0x461ab4, 0x461aa0, 0x461a8c, 0x461a74,
    0x461a5c, 0x461a48, 0x461a34, 0x461a20, 0x461a0c, 0x4619f4,
    0x4619e0, 0x4619cc, 0x4619b8, 0x4619a0, 0x461988, 0x461974,
    0x46195c, 0x461940, 0x46192c, 0x461914, 0x4618f8, 0x4618dc,
    0x4615dc, 0x4615cc, 0x4618c4, 0x4618ac, 0x461898, 0x46187c,
    0x461860, 0x461848, 0x461830, 0x461814, 0x4617f8, 0x4617e0,
    0x4617c8, 0x4617b4, 0x46179c, 0x461780, 0x461768, 0x461754,
    0x46173c, 0x461724, 0x461710, 0x4615cc, 0x4615cc, 0x4615cc,
    0x4615cc, 0x4615cc, 0x4615cc, 0x4615dc, 0x4615dc, 0x4615dc,
    0x4615dc, 0x4615dc, 0x4615dc, 0x4616f8, 0x4616e0, 0x4616c8,
    0x4616b0, 0x461698, 0x461680, 0x461668, 0x461650, 0x461638,
    0x461620, 0x461608, 0x4615f0, 0x4615dc, 0x4615dc, 0x4615cc,
    0x4615cc, 0x4615b0, 0x461590, 0x461570,
};

} // namespace

const char *BuildingKeys::Key(uint32_t index) {
    uint32_t position = index - kFirstIndex;
    if (position >= kKeyCount)
        return nullptr; /* the original leaves 0 in eax */
    return reinterpret_cast<const char *>(kKeyAddresses[position]);
}

const char *CC_CDECL S4R_BuildingKeys_Key(uint32_t index) { return BuildingKeys::Key(index); }

} // namespace editing
} // namespace editor
