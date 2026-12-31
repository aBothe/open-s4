/* CellWordGrid.cpp - 0x425000 (thiscall, no arguments; ret). */
#include "info/CellWordGrid.hpp"

#include "Original.hpp"

namespace editor {
namespace info {

namespace {

constexpr uintptr_t kReleaseFunctionAddress = 0x44452E; /* cdecl, one argument: the pointer; the game's free wrapper */
constexpr uintptr_t kCellWordsOffset = 0x08;

} // namespace

void CellWordGrid::ReleaseCellWords() {
    void **cellWords = reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + kCellWordsOffset);
    if (*cellWords != nullptr) {
        Original<void(CC_CDECL *)(void *)>(kReleaseFunctionAddress)(*cellWords);
    }
    *cellWords = nullptr;
}

void CC_THISCALL S4R_CellWordGrid_ReleaseCellWords(CellWordGrid *self) { self->ReleaseCellWords(); }

} // namespace info
} // namespace editor
