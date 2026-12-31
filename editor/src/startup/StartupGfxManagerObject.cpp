/* StartupGfxManagerObject.cpp - the life cycle of the editor's GfxManager object (S4Editor.exe), see
 * StartupGfxManagerObject.hpp. Each function follows the listing's order of reads and writes.
 *
 * The object has no vtable in the rebuild. The original stores the vptr 0x4454E8 at +0 in the constructor and resets it in the
 * destructor; nothing reads it: no code calls a slot through the object (the callers of the object are listed in
 * StartupGfxManagerObject.hpp), no code compares that word, and the exe's only references to 0x4454E8 are those two stores.
 * The rebuild keeps the word (GfxManager::reservedWord) and writes 0.
 * Layout used here (guess from the listings, the object's fields are declared in GfxManager.hpp): +0 reserved word;
 * per file (40 files, index i) a 16-byte record at +0x824 + 16i (pointer, flag byte, object), another at +0x4 + 16i
 * (pointer, flag byte, object), 4-byte pointers at +0x284 + 4i, and 8-byte records at +0x464 + 8i (the pointers at
 * -0x140, +0 and +0x140 and +0x280 of that record). The strings are std::string at +0xBE4 (the path prefix "Gfx") and +0xBFC.
 *
 * The CRT free of the editor is the function at 0x44452E (cdecl, one argument) and is called through Original. BBSupportTracePrintF
 * (BB_Support.dll) is read from its IAT slot at 0x445028 through OriginalGlobal, as the other editor areas do. */
#include "startup/StartupGfxManagerObject.hpp"

#include <stdlib.h>

#include "Original.hpp"
#include "imports/BBSupportImports.hpp"
#include "startup/UnloadedFileReportFlags.hpp"

namespace editor {
namespace startup {
namespace {

/* the file's assertion in BaseLib (thiscall, the file name and the line; the caller pushes the line first) and the deleting
 * destructor of a file object (thiscall, one argument: 1 = delete) */
using FileExAssertFunction = void(CC_THISCALL *)(void *self, const char *fileName, int32_t line);
using DeletingDestructorFunction = void(CC_THISCALL *)(void *self, int32_t deleteFlag);

/* BBSupportTracePrintF (BB_Support.dll, cdecl; level, format, arguments) */
using TracePrintFFunction = void(CC_CDECL *)(unsigned level, const char *format, ...);

/* the file that BaseLib's FileEx.h assertion names (line 0x92 of the call in 0x403050 and 0x4042D0) */
const char kFileExHeader[] = ".\\..\\BaseLib\\Include\\FileEx.h";
constexpr int32_t kFileExHeaderLine = 0x92;

/* the string at byte offset `offset` of the object */
inline msvc6::MsvcString &StringAt(void *self, uintptr_t offset)
{
    return *reinterpret_cast<msvc6::MsvcString *>(reinterpret_cast<uint8_t *>(self) + offset);
}

/* a dword of the object at byte offset `offset` */
inline uintptr_t &WordAt(void *self, uintptr_t offset)
{
    return *reinterpret_cast<uintptr_t *>(reinterpret_cast<uint8_t *>(self) + offset);
}

/* a byte of the object at byte offset `offset` */
inline uint8_t &ByteAt(void *self, uintptr_t offset)
{
    return *reinterpret_cast<uint8_t *>(reinterpret_cast<uint8_t *>(self) + offset);
}

/* the word-sized values of `count` dwords from `address`, set to zero (rep stosd with eax = 0) */
inline void ZeroDwords(void *self, uintptr_t offset, uintptr_t count)
{
    uintptr_t *words = reinterpret_cast<uintptr_t *>(reinterpret_cast<uint8_t *>(self) + offset);
    for (uintptr_t index = 0; index < count; ++index)
        words[index] = 0;
}

/* the object of a base class at the virtual base of `object` (MSVC: a vbptr at +0x30, its displacement at +4 of the table).
 * The listing: sub = object + 0x30 + [[object + 0x30] + 4] */
inline uint8_t *VirtualBaseOfObject(void *object)
{
    uint8_t *base = reinterpret_cast<uint8_t *>(object);
    uintptr_t virtualBaseTable = *reinterpret_cast<uintptr_t *>(base + 0x30);
    int32_t displacement = *reinterpret_cast<int32_t *>(virtualBaseTable + 4);
    return base + 0x30 + displacement;
}

/* the file object's assertion through its virtual base (vtable slot 8, the line 0x92 of FileEx.h) */
inline void AssertThroughVirtualBase(void *object)
{
    uint8_t *subobject = VirtualBaseOfObject(object);
    uintptr_t *vtable = *reinterpret_cast<uintptr_t **>(subobject);
    FileExAssertFunction assertion = reinterpret_cast<FileExAssertFunction>(vtable[8]);
    assertion(subobject, kFileExHeader, kFileExHeaderLine);
}

/* a file object's deleting destructor (vtable slot 6, flag 1) */
inline void DeleteFileObject(void *object)
{
    uintptr_t *vtable = *reinterpret_cast<uintptr_t **>(object);
    DeletingDestructorFunction deleter = reinterpret_cast<DeletingDestructorFunction>(vtable[6]);
    deleter(object, 1);
}

/* free a pointer of the editor's heap when it is set, and clear it (the listing's `test; je; push; call 0x44452E; add esp, 4`) */
inline void FreeIfSet(uintptr_t *pointer)
{
    if (*pointer != 0) {
        free(reinterpret_cast<void *>(*pointer));
        *pointer = 0;
    }
}

} // namespace

/* 0x401100 */
uintptr_t CC_THISCALL S4R_GfxManager_Construct(void *self, uint32_t firstFlag, uint32_t secondFlag)
{
    const uint8_t first = static_cast<uint8_t>(firstFlag);
    const uint8_t second = static_cast<uint8_t>(secondFlag);

    /* the string at +0xBE4: allocator byte, then zero pointer, length and reserve (no release) */
    msvc6::MsvcString &pathPrefix = StringAt(self, 0xBE4);
    pathPrefix.allocator = first;
    pathPrefix.ptr = nullptr;
    pathPrefix.len = 0;
    pathPrefix.res = 0;

    /* the string at +0xBFC: allocator byte, then _Tidy(false) */
    msvc6::MsvcString &name = StringAt(self, 0xBFC);
    name.allocator = first;
    name.Tidy(false);

    ByteAt(self, 0xBF4) = first;
    WordAt(self, 0) = 0; /* the original stores its vptr here (0x4454E8); nothing reads it, see the file's comment */

    /* the file records and the tables: zeroed dword by dword, as the listing's rep stosd calls */
    ZeroDwords(self, 0x824, 0xA0);
    ZeroDwords(self, 4, 0xA0);
    ZeroDwords(self, 0x284, 0x28);
    ZeroDwords(self, 0x324, 0x50);
    ZeroDwords(self, 0x464, 0x50);
    ZeroDwords(self, 0x5A4, 0x50);
    ZeroDwords(self, 0x6E4, 0x50);
    ZeroDwords(self, 0xAA4, 0x28);

    /* the path prefix "Gfx": a temporary string (the allocator byte of the listing is the first flag), copied into +0xBE4 and
     * released */
    static const char kPathPrefix[] = "Gfx";
    msvc6::MsvcString temporary;
    temporary.allocator = first;
    temporary.Tidy(false);
    temporary.Assign(kPathPrefix, 3);
    pathPrefix.Assign(temporary, 0, msvc6::MsvcString::npos);
    temporary.Free();

    WordAt(self, 0xBF8) = 0xFFFFFFFFu;

    /* ten dwords of the editor's report flags (0x463470 in the exe) */
    ZeroDwords(UnloadedFileReportFlags(), 0, 10);

    ByteAt(self, 0xC0C) = second;
    return reinterpret_cast<uintptr_t>(self);
}

/* 0x401390 */
uintptr_t CC_THISCALL S4R_GfxManager_Destruct(void *self)
{
    S4R_GfxManager_DisableGfxFile(self, -1);

    /* the string at +0xBFC: a shared buffer is copied first (_Split), then the text is cut to nothing (erase(0, min(len, npos))) */
    msvc6::MsvcString &name = StringAt(self, 0xBFC);
    char *shared = name.ptr;
    if (shared != nullptr && shared[-1] != 0 && static_cast<uint8_t>(shared[-1]) != 0xFF) {
        name.Tidy(true);
        name.Assign(shared);
    }
    unsigned count = msvc6::MsvcString::npos;
    if (name.len < count)
        count = name.len;
    if (count != 0) {
        unsigned remaining = name.len - count;
        __builtin_memmove(name.ptr, name.ptr + count, remaining);
        if (name.Grow(remaining, false))
            name.Eos(remaining);
    }
    name.Free();

    /* the string at +0xBE4 is released the same way */
    StringAt(self, 0xBE4).Free();
    return 0;
}

/* 0x403050 */
bool CC_THISCALL S4R_GfxManager_DisableGfxFile(void *self, int32_t file)
{
    if (file != -1) {
        const TracePrintFFunction trace = ::editor::imports::bbsupport::TracePrintF();
        trace(2, "GfxManager.cpp: Disabling GfxFile %d", file);
    }

    /* the files to clear: every one of the 40 for -1, otherwise only `file` */
    const int32_t start = file == -1 ? 0 : file;
    const int32_t end = file == -1 ? 0x28 : file + 1;
    uint8_t *object = reinterpret_cast<uint8_t *>(self);

    for (int32_t index = start; index < end; ++index) {
        uint8_t *recordHigh = object + 0x82C + 16 * index; /* esi of the listing */
        uintptr_t *pointerHigh = reinterpret_cast<uintptr_t *>(recordHigh - 8);
        uint8_t *flagHigh = recordHigh - 4;
        uintptr_t *objectHigh = reinterpret_cast<uintptr_t *>(recordHigh);
        uintptr_t *pointerLow = reinterpret_cast<uintptr_t *>(recordHigh - 0x828);
        uint8_t *flagLow = recordHigh - 0x824;
        uintptr_t *objectLow = reinterpret_cast<uintptr_t *>(recordHigh - 0x820);
        uintptr_t *pointerPerFile = reinterpret_cast<uintptr_t *>(object + 0x284 + 4 * index);
        uintptr_t *tableA = reinterpret_cast<uintptr_t *>(object + 0x324 + 8 * index);
        uintptr_t *tableB = reinterpret_cast<uintptr_t *>(object + 0x464 + 8 * index);
        uintptr_t *tableC = reinterpret_cast<uintptr_t *>(object + 0x5A4 + 8 * index);
        uintptr_t *tableD = reinterpret_cast<uintptr_t *>(object + 0x6E4 + 8 * index);

        /* the object of the first record: an object (flag 1) is asserted and deleted, a plain pointer is freed */
        if (*pointerHigh != 0) {
            if (*flagHigh == 1) {
                /* the listing asserts the object without a test, then deletes it when it is set */
                AssertThroughVirtualBase(reinterpret_cast<void *>(*objectHigh));
                if (*objectHigh != 0)
                    DeleteFileObject(reinterpret_cast<void *>(*objectHigh));
            } else {
                free(reinterpret_cast<void *>(*pointerHigh));
            }
            *flagHigh = 0;
            *objectHigh = 0;
            *pointerHigh = 0;
        }

        /* the second record: its object is always handled as an object */
        if (*pointerLow != 0) {
            AssertThroughVirtualBase(reinterpret_cast<void *>(*objectLow));
            if (*objectLow != 0)
                DeleteFileObject(reinterpret_cast<void *>(*objectLow));
            *flagLow = 0;
            *objectLow = 0;
            *pointerLow = 0;
        }

        FreeIfSet(pointerPerFile);
        FreeIfSet(tableA);
        FreeIfSet(tableB);
        FreeIfSet(tableC);
        FreeIfSet(tableD);
    }

    /* the last file loaded is forgotten when it is this file */
    if (file != -1 && static_cast<int32_t>(WordAt(self, 0xBF8)) == file)
        WordAt(self, 0xBF8) = 0xFFFFFFFFu;
    return true;
}

/* 0x401BC0 */
uintptr_t CC_THISCALL S4R_MsvcString_InitSubstring(void *self, const void *source, uintptr_t position, uintptr_t count)
{
    msvc6::MsvcString &result = *reinterpret_cast<msvc6::MsvcString *>(self);
    const msvc6::MsvcString &text = *reinterpret_cast<const msvc6::MsvcString *>(source);
    /* the allocator byte of the listing is the low byte of `position` (it is not read) */
    result.InitSubstring(text, static_cast<unsigned>(position), static_cast<unsigned>(count),
                         static_cast<uint8_t>(position));
    return reinterpret_cast<uintptr_t>(self);
}

} // namespace startup
} // namespace editor
