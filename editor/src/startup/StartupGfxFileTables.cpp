/* StartupGfxFileTables.cpp - the table lookups of the editor's GfxManager object (S4Editor.exe), see
 * StartupGfxFileTables.hpp. Each function is the listing's instructions with the same order of reads; the clamps
 * (`x < limit ? x : 0`, written `and` with `sbb` in the listing) are kept as they are.
 *
 * Not ported in this area: 0x403050 (its file objects are called through vtable slots of BaseLib), 0x403420 (the job
 * frame search, 517 bytes, used by the helpers 0x4032F0 to 0x403400 that stay original), 0x403630 (calls 0x403400 and
 * walks job tables), 0x404F10 (calls the unported 0x404730 and 0x405000, and has int3 debug breaks), 0x401BC0 (std::string
 * helper), and the SEH-framed steps of the constructor, destructor and EnableGfxFile. */
#include "startup/StartupGfxFileTables.hpp"

#include "Original.hpp"

namespace editor {
namespace startup {
namespace {

/* BBSupportTracePrintF (BB_Support.dll, cdecl; level, format, arguments) and IGfxEngine::PutAccessoryIcon (GfxEngine.dll,
 * stdcall; the engine object is the first stack argument, then an int and two pointers, bool result) */
using TracePrintFFunction = void (*)(unsigned level, const char *format, ...);
using PutAccessoryIconFunction = bool (CC_STDCALL *)(void *engine, int32_t index, uintptr_t fromTable35C, uintptr_t fromTable2A0);

/* the original helpers (thiscall, the object in ecx) that stay in S4Editor.exe */
using RecordLookupOneFunction = uintptr_t (CC_THISCALL *)(void *self, uintptr_t job);                         /* 0x4033A0, 0x4033C0 */
using RecordLookupTwoFunction = uintptr_t (CC_THISCALL *)(void *self, uintptr_t file, uintptr_t frame);       /* 0x4033E0 */
using RecordLookupThreeFunction = uintptr_t (CC_THISCALL *)(void *self, uintptr_t file, uintptr_t frame, uintptr_t direction); /* 0x4032F0 */

/* a dword at an address of the editor's memory or of an object */
inline uintptr_t WordAt(uintptr_t address)
{
    return *reinterpret_cast<const uintptr_t *>(address);
}

/* a dword of the object at byte offset `offset` (fields are not declared yet, see GfxManager.hpp) */
inline uintptr_t FieldAt(const void *self, uintptr_t offset)
{
    return WordAt(reinterpret_cast<uintptr_t>(self) + offset);
}

/* entry `index` of an array with a 0x14-byte header: the original's [base + index * 4 + 0x14] */
inline uintptr_t ArrayEntry(uintptr_t base, uintptr_t index)
{
    return WordAt(base + 0x14 + index * 4);
}

/* the editor's globals read by these functions (their owners are not known; guesses in the comments of the functions) */
inline uintptr_t &Selector4568F8()
{
    return OriginalGlobal<uintptr_t>(0x4568F8);
}

inline uintptr_t &Selector4568FC()
{
    return OriginalGlobal<uintptr_t>(0x4568FC);
}

inline uintptr_t &Selector456904()
{
    return OriginalGlobal<uintptr_t>(0x456904);
}

/* the pointer the listing writes to 0x46346C and 0x463774 in 0x403280 */
inline uintptr_t &LastRecordPointer46346C()
{
    return OriginalGlobal<uintptr_t>(0x46346C);
}

inline uintptr_t &LastRowPointer463774()
{
    return OriginalGlobal<uintptr_t>(0x463774);
}

} // namespace

/* 0x403200 (thiscall, two stack arguments: the pair and the index; ret 8; returns eax). The file is the last enabled one
 * (the dword at +0xBF8). An index above the count of that file (the table at +0x328, stride 8) zeroes 0xB4 dwords at the
 * pair and returns 0. Otherwise pair[0] = the table at +0x324 entry and pair[1] = the table at +0x284 entry, and it returns
 * the table pointer of the second one (the listing leaves it in eax). */
uintptr_t CC_THISCALL S4R_GfxManager_LastFileRecordPair(void *self, uintptr_t *pair, uintptr_t index)
{
    const uintptr_t lastEnabledFile = FieldAt(self, 0xBF8);
    const uintptr_t count = FieldAt(self, lastEnabledFile * 8 + 0x328);
    if (index > count) {
        /* the listing's rep stosd clears 0xB4 dwords (720 bytes): the caller's buffer must be that large */
        __builtin_memset(pair, 0, 0xB4 * sizeof(uintptr_t));
        return 0;
    }

    const uintptr_t firstTable = FieldAt(self, lastEnabledFile * 8 + 0x324);
    pair[0] = ArrayEntry(firstTable, index);

    const uintptr_t secondTable = FieldAt(self, lastEnabledFile * 4 + 0x284);
    pair[1] = ArrayEntry(secondTable, index);
    return secondTable;
}

/* 0x403250 (thiscall, three stack arguments: the pair, the index and a third one the code does not read; ret 0xC; returns
 * eax). pair[0] = table at +0x32C entry (index - 1, stride 8), pair[1] = the same entry of the table at +0x288; returns the
 * second value. index - 1 wraps for index 0, as in the original. */
uintptr_t CC_THISCALL S4R_GfxManager_PreviousRecordPair(void *self, uintptr_t *pair, uintptr_t index, uintptr_t unusedArgument)
{
    (void)unusedArgument;
    const uintptr_t entry = index - 1;

    const uintptr_t firstTable = FieldAt(self, 0x32C);
    pair[0] = WordAt(firstTable + entry * 8 + 0x14);

    const uintptr_t secondTable = FieldAt(self, 0x288);
    const uintptr_t second = WordAt(secondTable + entry * 8 + 0x14);
    pair[1] = second;
    return second;
}

/* 0x403280 (thiscall, five stack arguments; ret 0x14; returns eax = the table pointer of the second value, the listing's
 * last eax). `frame` is used only when it is below 0x16F, else 0. The helper 0x4032F0 (a count of the job frames of
 * file and frame, direction 2) stays in S4Editor.exe. The listing's global writes to 0x46346C and 0x463774 are kept:
 * the pointer of the row, the row's value, and the final value. The meanings of the arguments are guesses (`frame` is the
 * clamped one, `job` is compared with the helper's result). */
uintptr_t CC_THISCALL S4R_GfxManager_FrameRecordPair(void *self, uintptr_t *pair, uintptr_t file, uintptr_t frame, uintptr_t job,
                                                     uintptr_t index)
{
    const uintptr_t clampedFrame = frame < 0x16F ? frame : 0;
    const uintptr_t lookupResult = Original<RecordLookupThreeFunction>(0x4032F0)(self, file, clampedFrame, 2);

    const uintptr_t fileRows = FieldAt(self, file * 8 + 0x644);
    const uintptr_t row = ArrayEntry(fileRows, clampedFrame);
    LastRecordPointer46346C() = row;

    const uintptr_t rowValue = WordAt(row + index * 4);
    LastRowPointer463774() = rowValue;

    /* the listing selects the entry with `job < lookupResult`, else entry 0 */
    const uintptr_t selected = job < lookupResult ? job : 0;
    const uintptr_t value = WordAt(rowValue + selected * 4);
    LastRecordPointer46346C() = value;
    pair[0] = value;

    const uintptr_t secondTable = FieldAt(self, file * 4 + 0x2D4);
    pair[1] = ArrayEntry(secondTable, clampedFrame);
    return secondTable;
}

/* 0x403310 (thiscall, two stack arguments: file and job; ret 8; returns eax). The name comes from its trace text.
 * With no table for the file (+0x784), it traces once per file (the flag byte at 0x463470 + file + 0x14) and returns 1.
 * Otherwise it returns the job's frame index (table entry - 0x14) >> 2, or 0 when the entry found in the table at +0x5A4
 * equals the start of the table at +0x464 (+0x14). The trace prints file + 0x14, not the file (bug of the original kept). */
uintptr_t CC_THISCALL S4R_GfxManager_GetSettlerFirstJob(void *self, uintptr_t file, uintptr_t job)
{
    const uintptr_t entry = file + 0x14;
    const uintptr_t jobTable = FieldAt(self, file * 8 + 0x784);
    if (jobTable == 0) {
        uint8_t &traced = OriginalGlobal<uint8_t>(0x463470 + entry);
        if (traced == 0) {
            const TracePrintFFunction trace = reinterpret_cast<TracePrintFFunction>(OriginalGlobal<uintptr_t>(0x445028));
            trace(2, "GfxManager.cpp: !!! GetSettlerFirstJob() for unloaded gfx %d file called !!", static_cast<int>(entry));
            traced = 1;
        }
        return 1;
    }

    const uintptr_t frameEntry = ArrayEntry(jobTable, job);
    const uintptr_t frameIndex = (frameEntry - 0x14) >> 2;

    const uintptr_t firstFrameTable = FieldAt(self, entry * 8 + 0x5A4);
    const uintptr_t lastFrameTable = FieldAt(self, entry * 8 + 0x464) + 0x14;
    const uintptr_t firstFrame = ArrayEntry(firstFrameTable, frameIndex);
    return firstFrame != lastFrameTable ? frameIndex : 0;
}

/* 0x403380 (thiscall, one stack argument: the file; ret 4; returns eax = (entry - 0x14) >> 2, the entry being
 * table(+0x70C)[file + 5]) */
uintptr_t CC_THISCALL S4R_GfxManager_IndexOf70CEntry(void *self, uintptr_t file)
{
    const uintptr_t table = FieldAt(self, 0x70C);
    return (ArrayEntry(table, file) - 0x14) >> 2;
}

/* 0x403800 (thiscall, four stack arguments; ret 0x10; returns eax = the pair's address). The helper 0x4033C0 (one
 * argument: the file) stays in S4Editor.exe and is called with the unchanged file. The selected entry (value < result)
 * is read from the table of +0x5A4 (global 0x4568FC selects the table), and the pair gets the table at +0x284 entry. */
uintptr_t CC_THISCALL S4R_GfxManager_DirectionRecordPair(void *self, uintptr_t *pair, uintptr_t file, uintptr_t slot, uintptr_t value)
{
    const uintptr_t lookupResult = Original<RecordLookupOneFunction>(0x4033C0)(self, file);

    const uintptr_t selected = value < lookupResult ? value : 0;
    const uintptr_t selectorTable = FieldAt(self, Selector4568FC() * 8 + 0x5A4);
    const uintptr_t row = ArrayEntry(selectorTable, file);
    const uintptr_t slotIndex = (slot - 1) & 0xF;
    const uintptr_t slotTable = WordAt(row + slotIndex * 4);
    pair[0] = WordAt(slotTable + selected * 4);

    const uintptr_t secondTable = FieldAt(self, Selector4568FC() * 4 + 0x284);
    pair[1] = ArrayEntry(secondTable, file);
    return reinterpret_cast<uintptr_t>(pair);
}

/* 0x4037A0 (thiscall, four stack arguments; ret 0x10; returns eax = the pair's address). file is clamped below 0x228, the
 * helper 0x4033A0 (one argument) stays in S4Editor.exe. */
uintptr_t CC_THISCALL S4R_GfxManager_SlotRecordPair(void *self, uintptr_t *pair, uintptr_t file, uintptr_t frame, uintptr_t entryIndex)
{
    const uintptr_t clampedFile = file < 0x228 ? file : 0;
    const uintptr_t lookupResult = Original<RecordLookupOneFunction>(0x4033A0)(self, clampedFile);

    const uintptr_t selectorTable = FieldAt(self, Selector4568F8() * 8 + 0x5A4);
    const uintptr_t row = ArrayEntry(selectorTable, clampedFile);
    const uintptr_t slotTable = WordAt(row + entryIndex * 4 - 4);
    const uintptr_t selected = frame < lookupResult ? frame : 0;
    pair[0] = WordAt(slotTable + selected * 4);

    const uintptr_t secondTable = FieldAt(self, Selector4568F8() * 4 + 0x284);
    pair[1] = ArrayEntry(secondTable, clampedFile);
    return reinterpret_cast<uintptr_t>(pair);
}

/* 0x403860 (thiscall, seven stack arguments; ret 0x1C; returns eax). record[0] = the value at (row(file, frame) + entry) and
 * a pointer picked by `limit`, record[1] = the table at +0x2FC entry; when secondFrame is not zero, record[3] and record[4]
 * get the same from the second frame and second entry. The helper 0x4033E0 (two arguments) stays in S4Editor.exe. The
 * return value is the last value the listing leaves in eax: record[3] when a second frame is given, else record[0]. */
uintptr_t CC_THISCALL S4R_GfxManager_FileRecordSet(void *self, uintptr_t *record, uintptr_t file, uintptr_t frame, uintptr_t entry,
                                                   uintptr_t limit, uintptr_t secondFrame, uintptr_t secondEntry)
{
    const uintptr_t count = FieldAt(self, file * 8 + 0x698);
    const uintptr_t clampedFrame = frame < count ? frame : 0;
    const uintptr_t lookupResult = Original<RecordLookupTwoFunction>(0x4033E0)(self, file, clampedFrame);

    const uintptr_t rowTable = FieldAt(self, file * 8 + 0x694);
    const uintptr_t row = ArrayEntry(rowTable, clampedFrame);
    const uintptr_t selected = limit < lookupResult ? limit : 0;
    const uintptr_t slotTable = WordAt(row + entry * 4);
    const uintptr_t value = WordAt(slotTable + selected * 4);
    record[0] = value;

    const uintptr_t secondTable = FieldAt(self, file * 4 + 0x2FC);
    record[1] = ArrayEntry(secondTable, clampedFrame);
    uintptr_t last = value;

    if (secondFrame != 0) {
        const uintptr_t clampedSecondFrame = secondFrame < count ? secondFrame : 0;
        Original<RecordLookupTwoFunction>(0x4033E0)(self, file, clampedSecondFrame);

        const uintptr_t secondRowTable = FieldAt(self, file * 8 + 0x694);
        const uintptr_t secondRow = ArrayEntry(secondRowTable, clampedSecondFrame);
        const uintptr_t secondSlotTable = WordAt(secondRow + entry * 4);
        const uintptr_t secondValue = WordAt(secondSlotTable + secondEntry * 4);
        record[3] = secondValue;

        const uintptr_t thirdTable = FieldAt(self, file * 4 + 0x2FC);
        record[4] = ArrayEntry(thirdTable, clampedSecondFrame);
        last = secondValue;
    }
    return last;
}

/* 0x403910 (thiscall, two stack arguments: the pair and the index; ret 8; returns eax). The index is taken as 0 when it is
 * 0x60 or more. pair[0] = the dword that the entry of table(+0x5A4 selected by global 0x456904) points to, dereferenced twice;
 * pair[1] = the table at +0x284 (the same global) entry. Returns that second entry. */
uintptr_t CC_THISCALL S4R_GfxManager_FirstRecordValue(void *self, uintptr_t *pair, uintptr_t index)
{
    const uintptr_t clampedIndex = index < 0x60 ? index : 0;

    const uintptr_t selectorTable = FieldAt(self, Selector456904() * 8 + 0x5A4);
    const uintptr_t entry = ArrayEntry(selectorTable, clampedIndex);
    pair[0] = WordAt(WordAt(entry));

    const uintptr_t secondTable = FieldAt(self, Selector456904() * 4 + 0x284);
    const uintptr_t second = ArrayEntry(secondTable, clampedIndex);
    pair[1] = second;
    return second;
}

/* 0x4046E0 (thiscall, no stack arguments; ret; returns al = 1). For the 96 entries (esi = 0x14 .. 0x190, step 4) it calls
 * the engine's PutAccessoryIcon (the engine global at 0x46CE60, the import slot at 0x44514C) with the entry index and the
 * entries of the tables at +0x35C and +0x2A0. The tables' order of arguments is the listing's: the +0x35C entry is the
 * third argument, the +0x2A0 entry the fourth. */
bool CC_THISCALL S4R_GfxManager_PutAccessoryIcons(void *self)
{
    const PutAccessoryIconFunction putAccessoryIcon = reinterpret_cast<PutAccessoryIconFunction>(OriginalGlobal<uintptr_t>(0x44514C));
    for (uintptr_t offset = 0x14, index = 0; offset < 0x194; offset += 4, ++index) {
        const uintptr_t fromTable2A0 = WordAt(FieldAt(self, 0x2A0) + offset);
        const uintptr_t fromTable35C = WordAt(FieldAt(self, 0x35C) + offset);
        putAccessoryIcon(OriginalGlobal<void *>(0x46CE60), static_cast<int32_t>(index), fromTable35C, fromTable2A0);
    }
    return true;
}

} // namespace startup
} // namespace editor
