/* StartupGfxJobRecord.cpp - the job record filler of the editor's GfxManager (S4Editor.exe, 0x403630), see
 * StartupGfxJobRecord.hpp.
 *
 * Per kind k (dword records at object + 8k): +0x5F4 table B, +0x5F8 count of its entries (the index limit), +0x4B4 table of
 * values, +0x4B8 the key limit. Per kind k (dword) at object + 4k + 0x2AC: a table of frame entries indexed by the clamped
 * index. The global cursors G1 at 0x463780, G2 at 0x463778 and G3 at 0x46377C are written as the listing writes them.
 * The call of 0x403400 (thiscall, kind and key) is the original code; it is not ported in this area. */
#include "startup/StartupGfxJobRecord.hpp"

#include "Original.hpp"

namespace editor {
namespace startup {
namespace {

/* the cursor globals of the editor (debug state of the frame tables) */
uintptr_t &CurrentEntry() { return OriginalGlobal<uintptr_t>(0x463780); }
uintptr_t &CursorSecond() { return OriginalGlobal<uintptr_t>(0x463778); }
uintptr_t &CursorThird() { return OriginalGlobal<uintptr_t>(0x46377C); }

/* 0x403400 (thiscall; the kind, then the key; not ported, same instructions as S4_Main.exe 0x586140) */
using KeyLookupFunction = uintptr_t(CC_THISCALL *)(void *self, uintptr_t kind, uintptr_t key);

/* a dword of the object at byte offset `offset` */
inline uintptr_t WordAt(void *self, uintptr_t offset)
{
    return *reinterpret_cast<uintptr_t *>(reinterpret_cast<uint8_t *>(self) + offset);
}

/* a dword at `address` */
inline uintptr_t DwordAt(uintptr_t address)
{
    return *reinterpret_cast<uintptr_t *>(address);
}

/* entry `index` of a table with a 0x14-byte header */
inline uintptr_t EntryOf(uintptr_t table, uintptr_t index)
{
    return DwordAt(table + 0x14 + 4 * index);
}

} // namespace

/* 0x403630 */
uintptr_t CC_THISCALL S4R_GfxManager_FillJobRecord(void *self, uint8_t *record, uintptr_t kind, uintptr_t index, uintptr_t flags,
                                                   uintptr_t *list)
{
    /* the index is clamped to the kind's count: 0 when it is not below the count */
    const uintptr_t countLimit = WordAt(self, kind * 8 + 0x5F8);
    const uintptr_t table = WordAt(self, kind * 8 + 0x5F4);
    if (!(index < countLimit))
        index = 0;

    const uintptr_t entry = EntryOf(table, index);
    CurrentEntry() = entry;

    const bool copyFirst = (flags & 1) != 0;
    const bool copySecond = (flags & 2) != 0;
    const bool copyThird = (flags & 8) != 0;

    if (copyFirst) {
        /* the entry's pointer at +4 is the first source (its value goes to the record at 0) */
        const uintptr_t source = DwordAt(entry + 4);
        CursorSecond() = source;
        CursorThird() = DwordAt(source);
        *reinterpret_cast<uintptr_t *>(record) = DwordAt(source);
        if (copySecond) {
            /* the entry's first pointer is the second source (its value goes to the record at 0x58) */
            const uintptr_t second = DwordAt(entry);
            CursorSecond() = second;
            CursorThird() = DwordAt(second);
            *reinterpret_cast<uintptr_t *>(record + 0x58) = DwordAt(second);
        }
    } else if (copySecond) {
        const uintptr_t second = DwordAt(entry);
        CursorSecond() = second;
        CursorThird() = DwordAt(second);
        *reinterpret_cast<uintptr_t *>(record) = DwordAt(second);
    }

    /* ten (key, value) pairs: the key selects a value table, the value selects a dword of it into the list at 0x20 */
    uintptr_t *destination = reinterpret_cast<uintptr_t *>(record + 0x20);
    if (list != nullptr) {
        for (int pairIndex = 0; pairIndex < 10; ++pairIndex, list += 2, ++destination) {
            uintptr_t key = list[0];
            if (key == 0)
                continue;
            key = key < WordAt(self, kind * 8 + 0x4B8) ? key : 0;
            list[0] = key;

            const uintptr_t firstValue = list[1];
            const uintptr_t lookedUp = Original<KeyLookupFunction>(0x403400)(self, kind, key);
            const uintptr_t value = firstValue < lookedUp ? firstValue : 0;
            list[1] = value;

            const uintptr_t valueTable = WordAt(self, kind * 8 + 0x4B4);
            const uintptr_t valueArray = EntryOf(valueTable, key);
            CursorThird() = valueArray;
            const uintptr_t selected = DwordAt(valueArray + 4 * value);
            CursorSecond() = selected;
            *destination = selected;
        }
    }

    if (copyThird) {
        const uintptr_t third = DwordAt(entry + 8);
        CursorSecond() = third;
        CursorThird() = DwordAt(third);
        *reinterpret_cast<uintptr_t *>(record + 0x34) = DwordAt(third);
    }

    /* the frame table of the kind, at the clamped index, goes to the record at +4 and is returned */
    const uintptr_t frameTable = WordAt(self, kind * 4 + 0x2AC);
    const uintptr_t frameEntry = EntryOf(frameTable, index);
    *reinterpret_cast<uintptr_t *>(record + 4) = frameEntry;
    return frameEntry;
}

} // namespace startup
} // namespace editor
