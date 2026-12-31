/* StartupGfxJobFrames.cpp - GetJobFrameCount of the editor's GfxManager (S4Editor.exe, 0x403420), see
 * StartupGfxJobFrames.hpp.
 *
 * Layout (guess from the listing, the fields are not declared in GfxManager.hpp yet): per file (index f) at object + 8f:
 *   +0x324 V1, +0x328 V2, +0x464 table P2 (job entries), +0x468 job count, +0x5A4 table P1 (pointers to direction arrays),
 *   +0x5A8 job count of P1. Each table has a 0x14-byte header; the value at header + 0x14 is the table's base value.
 * The global byte array at 0x463470 marks the files that were reported as unloaded; the global dwords at 0x445420 + 4f are the
 * number of directions of file f. The trace texts are literals (the exe's bytes at 0x456B1C and 0x456AE0). */
#include "startup/StartupGfxJobFrames.hpp"

#include "Original.hpp"
#include "imports/BBSupportImports.hpp"
#include "startup/UnloadedFileReportFlags.hpp"

namespace editor {
namespace startup {
namespace {

/* 0x445420: the number of directions of each GfxFile (copied from the exe) */
constexpr uintptr_t kDirectionCounts[40] = {
#include "startup/DirectionCountsInitial.inc"
};

/* BBSupportTracePrintF (BB_Support.dll, cdecl; level, format, arguments) through its IAT slot */
using TracePrintFFunction = void(CC_CDECL *)(unsigned level, const char *format, ...);

const char *const kUnloadedFileText = "GfxManager.cpp: !!! GetJobFrameCount() for unloaded gfx %d file called !!";
const char *const kInvalidJobText = "GfxManager: Invalid Job#%d for GfxFile#%d and Direction#%d";

/* the trace of a call of the editor's trace function */
inline void Trace(const char *format, uintptr_t first, uintptr_t second, uintptr_t third)
{
    const TracePrintFFunction trace = ::editor::imports::bbsupport::TracePrintF();
    trace(2, format, first, second, third);
}

/* a dword of the object at byte offset `offset` */
inline uintptr_t WordAt(void *self, uintptr_t offset)
{
    return *reinterpret_cast<uintptr_t *>(reinterpret_cast<uint8_t *>(self) + offset);
}

/* the dword of the table `table` (a pointer to a table with a 0x14-byte header) at index `index` */
inline uintptr_t EntryOf(uintptr_t table, uintptr_t index)
{
    return *reinterpret_cast<uintptr_t *>(table + 0x14 + 4 * index);
}

/* the dword at `address` */
inline uintptr_t DwordAt(uintptr_t address)
{
    return *reinterpret_cast<uintptr_t *>(address);
}

/* the frame count when the file is loaded (files 10 to 19): the job entries of P2 up to the next entry that is not the
 * value V1 + 0x14 (the listing's loop from 0x4034D6) */
uintptr_t LoadedJobFrames(void *self, uintptr_t file, uintptr_t job, uintptr_t direction)
{
    const uintptr_t fileRecord = 8 * file;
    uintptr_t count = WordAt(self, fileRecord + 0x468);
    if (job >= count) {
        Trace(kInvalidJobText, job, file, direction);
        job = 0;
    }

    const uintptr_t table = WordAt(self, fileRecord + 0x464);
    const uintptr_t firstValue = WordAt(self, fileRecord + 0x324);
    const uintptr_t secondValue = WordAt(self, fileRecord + 0x328);
    const uintptr_t jobEntry = EntryOf(table, job);
    const uintptr_t target = firstValue + 0x14;
    const uintptr_t defaultEnd = secondValue + firstValue + 5;

    uintptr_t end = defaultEnd;
    for (uintptr_t next = job + 1; next < count; ++next) {
        const uintptr_t entry = EntryOf(table, next);
        if (entry != target) {
            if (entry != 0)
                end = entry;
            break;
        }
    }
    return (end - jobEntry) >> 2;
}

/* the frame count of the other files (the listing's fallback from 0x403512): the pointer tables P1 and P2 are walked over the
 * directions and jobs of the file */
uintptr_t FallbackJobFrames(void *self, uintptr_t file, uintptr_t job, uintptr_t direction)
{
    const uintptr_t fileRecord = 8 * file;
    const uintptr_t count = WordAt(self, fileRecord + 0x5A8);
    if (job >= count) {
        Trace(kInvalidJobText, job, file, direction);
        job = 0;
    }

    const uintptr_t firstTable = WordAt(self, fileRecord + 0x5A4);
    const uintptr_t firstBase = *reinterpret_cast<uintptr_t *>(firstTable + 0x14);
    uintptr_t *slot = reinterpret_cast<uintptr_t *>(firstTable + 0x14 + 4 * job);
    const uintptr_t secondTable = WordAt(self, fileRecord + 0x464);
    const uintptr_t secondBase = *reinterpret_cast<uintptr_t *>(secondTable + 0x14);

    uintptr_t pointer = *slot;
    if (pointer == firstBase)
        return 1;
    uintptr_t *element = reinterpret_cast<uintptr_t *>(pointer + 4 * direction);
    const uintptr_t value = *element;
    if (value == secondBase)
        return 1;

    const uintptr_t directionCount = kDirectionCounts[file];
    uintptr_t currentDirection = direction;
    for (;;) {
        /* the next direction; after the last one the next job, starting at its first direction */
        ++currentDirection;
        if (currentDirection == directionCount) {
            ++job;
            slot += 1;
            if (job >= count)
                break;
            currentDirection = 0;
        }

        if (*slot == firstBase) {
            /* the job's pointer is the base of the table: the listing moves to the next job here and reads the element of
             * the previous one */
            ++job;
            slot += 1;
            currentDirection = static_cast<uintptr_t>(-1);
            if (job >= count)
                break;
        } else {
            element = reinterpret_cast<uintptr_t *>(*slot + 4 * currentDirection);
        }

        const uintptr_t found = *element;
        if (found == secondBase)
            continue;
        if (found == value)
            continue;
        return (found - value) >> 2 != 0 ? ((found - value) >> 2) : 1;
    }

    /* no further element: the file's counts give the result */
    const uintptr_t firstValue = WordAt(self, fileRecord + 0x324);
    const uintptr_t secondValue = WordAt(self, fileRecord + 0x328);
    return secondValue - ((value - firstValue - 0x14) >> 2);
}

} // namespace

/* 0x403420 */
uintptr_t CC_THISCALL S4R_GfxManager_GetJobFrameCount(void *self, uintptr_t file, uintptr_t job, uintptr_t direction)
{
    if (file == WordAt(self, 0xBF8))
        return 1;
    if (WordAt(self, 8 * file + 0x5A4) == 0) {
        uint8_t &reported = UnloadedFileReportFlags()[file];
        if (reported == 0) {
            reported = 1;
            const TracePrintFFunction trace = ::editor::imports::bbsupport::TracePrintF();
            trace(2, kUnloadedFileText, static_cast<unsigned>(file));
        }
        return 1;
    }
    if (file >= 10 && file < 20)
        return LoadedJobFrames(self, file, job, direction);
    return FallbackJobFrames(self, file, job, direction);
}

} // namespace startup
} // namespace editor
