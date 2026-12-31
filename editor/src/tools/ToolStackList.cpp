/* ToolStackList.cpp - the constructor of ToolStackList (0x411B10, thiscall, no arguments; ret; returns this in eax). */
#include "tools/ToolStackList.hpp"

#include "tools/ToolGlobals.hpp"

namespace editor {
namespace tools {

namespace {

/* the capacity of the stack list: MapWidth squared, rounded down to a multiple of eight by the signed shift (the sign fix-up
 * is the mask 7 for a negative value), divided by eight, plus one. The listing is cdq; and edx, 7; add; sar 3; inc. */
int32_t StackListCapacityForMapCells() {
    uint32_t squareBits = uint32_t(MapWidthGlobal()) * uint32_t(MapWidthGlobal());
    int32_t square = int32_t(squareBits);
    return ((square + ((square >> 31) & 7)) >> 3) + 1;
}

} // namespace

/* 0x411B10: the entries are 8 bytes each (shl eax, 3 before the allocation) and the allocation is the editor's heap. */
ToolStackList *ToolStackList::Construct() {
    vtableAddress = 0x445BF4;
    unknownC = 0;
    count = 0;
    capacity = StackListCapacityForMapCells();
    entries = static_cast<ToolEntry8 *>(AllocateEntryBytes(uint32_t(capacity) * sizeof(ToolEntry8)));
    return this;
}

ToolStackList *CC_THISCALL S4R_ToolStackList_Construct(ToolStackList *self) { return self->Construct(); }

} // namespace tools
} // namespace editor
