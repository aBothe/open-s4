/* ViewRegionGrid.cpp - 0x424FA0 (Initialize), 0x425020 (LabelRegions) and 0x425080 (LabelRun), all thiscall.
 * The listings of S4Editor.exe were followed branch by branch; the helpers below name the index sums they stand for. */
#include "views/ViewRegionGrid.hpp"

#include "Original.hpp"

namespace editor {
namespace views {

namespace {

/* the game's allocation wrapper (0x444568): cdecl, one argument (the byte count), null when out of memory */
using AllocateFunction = void *(CC_CDECL *)(uint32_t byteCount);
constexpr uintptr_t kAllocateAddress = 0x444568;

constexpr uintptr_t kCellKindsOffset = 0x0C;     /* the kind byte of cell i is at this + 0x0C + i */
constexpr uint32_t kCellKindsClearBytes = 0x100000; /* 0x424FA0 clears 0x40000 dwords from +0x0C */
constexpr uint16_t kUnlabelledWord = 0x0F0F;     /* a word that the labelling has not written */
constexpr uint8_t kUnlabelledFillByte = 0x0F;    /* 0x424FA0 fills the words with this byte (0x0F0F0F0F pattern) */

} // namespace

uint8_t *ViewRegionGrid::CellKindBytes() { return reinterpret_cast<uint8_t *>(this) + kCellKindsOffset; }

uint8_t ViewRegionGrid::CellKind(int32_t index) { return CellKindBytes()[index]; }

/* kind test first, then the word, as the listing does (the word is read only for a cell of the kind) */
bool ViewRegionGrid::IsUnlabelledOfKind(int32_t index, int32_t kind)
{
    return static_cast<int32_t>(CellKind(index)) == kind && CellWords[index] == kUnlabelledWord;
}

/* 0x424FA0 (thiscall, one stack argument: the width; ret 4; returns this in eax) */
ViewRegionGrid *ViewRegionGrid::Initialize(int32_t width)
{
    Width = width;
    Count = 0;
    CellWords = nullptr;
    __builtin_memset(CellKindBytes(), 0, kCellKindsClearBytes);

    const uint32_t wordBytes = static_cast<uint32_t>(width) * static_cast<uint32_t>(width) * 2u;
    CellWords = static_cast<uint16_t *>(Original<AllocateFunction>(kAllocateAddress)(wordBytes));
    if (CellWords != nullptr)
        __builtin_memset(CellWords, kUnlabelledFillByte, wordBytes);
    return this;
}

/* 0x425020 (thiscall, one stack argument: the kind; ret 4) */
void ViewRegionGrid::LabelRegions(int32_t kind)
{
    const int32_t cellCount = Width * Width;
    for (int32_t index = 0; index < cellCount; ++index) {
        if (!IsUnlabelledOfKind(index, kind))
            continue;
        ++Count;
        LabelRun(index % Width, index / Width, Count, kind);
    }
}

/* 0x425080 (thiscall, four stack arguments: x, y, label, kind; ret 0x10). The run goes from left to
 * right (exclusive); the four neighbours tested per column are above left, above, below and below right. */
void ViewRegionGrid::LabelRun(int32_t x, int32_t y, int32_t label, int32_t kind)
{
    const int32_t width = Width;

    /* scan left while the cell to the left is of the kind and unlabelled */
    if (x > 0) {
        do {
            if (!IsUnlabelledOfKind(width * y + x - 1, kind))
                break;
            --x;
        } while (x > 0);
    }
    const int32_t left = x;
    if (left >= width)
        return;

    /* label to the right, stopping at the first cell that does not qualify or at the right edge */
    for (;;) {
        if (!IsUnlabelledOfKind(width * y + x, kind))
            break;
        CellWords[width * y + x] = static_cast<uint16_t>(label);
        ++x;
        if (!(x < width))
            break;
    }
    const int32_t right = x;
    if (left >= right)
        return;

    for (int32_t column = left; column < right; ++column) {
        const int32_t next = column + 1;
        if (y > 0) {
            if (next > 1 && IsUnlabelledOfKind(width * (y - 1) + column - 1, kind))
                LabelRun(column - 1, y - 1, label, kind);
            if (IsUnlabelledOfKind(width * (y - 1) + column, kind))
                LabelRun(column, y - 1, label, kind);
        }
        if (y < width - 1) {
            if (IsUnlabelledOfKind(width * (y + 1) + column, kind))
                LabelRun(column, y + 1, label, kind);
            if (right < width - 1 && IsUnlabelledOfKind(width * (y + 1) + column + 1, kind))
                LabelRun(next, y + 1, label, kind);
        }
    }
}

/* hook entries: the thiscall thunks of the three members */
ViewRegionGrid *CC_THISCALL S4R_ViewRegionGrid_Initialize(ViewRegionGrid *self, int32_t width) { return self->Initialize(width); }

void CC_THISCALL S4R_ViewRegionGrid_LabelRegions(ViewRegionGrid *self, int32_t kind) { self->LabelRegions(kind); }

void CC_THISCALL S4R_ViewRegionGrid_LabelRun(ViewRegionGrid *self, int32_t x, int32_t y, int32_t label, int32_t kind)
{
    self->LabelRun(x, y, label, kind);
}

} // namespace views
} // namespace editor
