/**
 * @file CLibraryArchive_Lifetime.cpp
 * @brief io::archive::CLibraryArchive: the set-up and tear-down part of the archive object (see CLibraryArchive.hpp)
 * @details
 *   Init (0x59BC40, thiscall, one argument, ret 4) sets the empty state: the node-list heads and the counters are
 *   cleared, the open limit is slotCount (4 when slotCount is below 2), the slot cache is a doubly linked list
 *   (the first slot made is the newest, +0x1B8; the last made is the oldest, +0x1B4; newer at +4, older at +8), the
 *   bucket table is cleared, and ClearTables runs. Returns this.
 *   CloseAll (0x59BD10) unmaps the views of the libraries (UnmapViewOfFile, CloseHandle of the mapping), then calls
 *   ReleaseNodeLists (0x59CC20: the three node lists at +0x00, +0x04 and +0x08), then
 *   ClearTables, and deletes the slots from the newest to the oldest.
 *   ClearTables (0x59D5F0) closes the library handles (0 is skipped, -1 is not closed), frees the names, the library
 *   array, the directories with their names and files, the directory array, the open nodes (with their data), sets the
 *   index of every slot to -1 and clears the bucket table. 0x59DB60 is a jump to it and reaches the rebuilt function.
 *   Deviations: a failed allocation of a second or later slot makes the original store through NULL; the rebuild stops
 *   the slot list there and keeps the slots made so far. Init with slotCount 0 leaves the newest-slot pointer as it was
 *   (as the original); with a failed first allocation it is set to NULL, as the original does.
 */
#include "s4.h"
#include "io/archive/CLibraryArchive.hpp"
#include "util/GameHeap.hpp"
#include "Win32Imports.h"

using io::archive::CLibraryArchive;
using io::archive::SArchiveDir;
using io::archive::SArchiveFile;
using io::archive::SArchiveLib;
using io::archive::SArchiveOpen;
using io::archive::SArchiveSlot;

namespace io {
namespace archive {

/* 0x59bc40: the empty state and the slot cache (see the file comment) */
CLibraryArchive *CLibraryArchive::Init(int32_t slotCount)
{
    threeStringNodes = nullptr;
    twoStringNodes = nullptr;
    oneStringNodes = nullptr;
    nextKey = 0;
    openLimit = slotCount >= 2 ? (uint32_t)slotCount : 4u;
    libCount = 0;
    libCap = 0;
    dirCap = 0;
    dirCount = 0;
    dirFlags = 0;
    libs = nullptr;
    dirs = nullptr;

    SArchiveSlot *last = nullptr;
    for (uint32_t i = (uint32_t)slotCount; i != 0; i--) {
        SArchiveSlot *node = (SArchiveSlot *)::operator new(sizeof(SArchiveSlot));
        if (!node) {
            if (!last) {
                slotNewest = nullptr;
                continue;
            }
            break; /* deviation: the original stores through the NULL pointer here */
        }
        node->index = 0xFFFFFFFFu;
        node->newer = nullptr;
        node->older = nullptr;
        if (!last) {
            slotNewest = node;
        } else {
            last->older = node;
            node->newer = last;
        }
        last = node;
    }
    slotOldest = last;

    for (uint32_t b = 0; b < 100; b++)
        buckets[b] = nullptr;
    ClearTables();
    return this;
}

/* 0x59cc20 */
void CLibraryArchive::ReleaseNodeLists()
{
    while (ThreeStringNode *node = threeStringNodes) {
        threeStringNodes = node->next;
        for (char *string : node->strings)
            ::operator delete(string);
        ::operator delete(node);
    }
    while (TwoStringNode *node = twoStringNodes) {
        twoStringNodes = node->next;
        for (char *string : node->strings)
            ::operator delete(string);
        ::operator delete(node);
    }
    while (OneStringNode *node = oneStringNodes) {
        oneStringNodes = node->next;
        ::operator delete(node->string);
        ::operator delete(node);
    }
}

/* 0x59bd10: the views are unmapped and their mappings closed, then the node lists, the tables and the slots are freed */
void CLibraryArchive::CloseAll()
{
    for (int32_t i = 0; i < (int32_t)libCount; i++) {
        SArchiveLib &lib = libs[i];
        if (lib.view) {
            winapi::kernel32::UnmapViewOfFile(lib.view);
            winapi::kernel32::CloseHandle(lib.mapping);
            lib.view = nullptr;
        }
    }
    ReleaseNodeLists();
    ClearTables();
    while (slotNewest) {
        SArchiveSlot *node = slotNewest;
        slotNewest = node->older;
        ::operator delete(node);
    }
}

/* 0x59d5f0: the libraries, the directories and the open nodes are freed; see the file comment */
void CLibraryArchive::ClearTables()
{
    for (int32_t i = 0; i < (int32_t)libCount; i++) {
        SArchiveLib &lib = libs[i];
        if (lib.name)
            ::operator delete(lib.name);
        lib.name = nullptr;
        uint32_t h = lib.handle;
        if (h != 0) {
            if (h != 0xFFFFFFFFu)
                winapi::kernel32::CloseHandle((void *)h);
            lib.handle = 0xFFFFFFFFu;
        }
    }
    if (libs)
        ::operator delete(libs);
    libs = nullptr;
    libCap = 0;
    libCount = 0;

    for (int32_t d = 0; d < (int32_t)dirCount; d++) {
        SArchiveDir &dir = dirs[d];
        if (dir.name)
            ::operator delete(dir.name);
        for (int16_t f = 0; f < (int16_t)dir.count; f++) {
            SArchiveFile &file = dir.files[f];
            if (file.name)
                ::operator delete(file.name);
            if (file.reserved) {
                ::operator delete((void *)file.reserved);
                file.reserved = 0;
            }
        }
        if (dir.files)
            ::operator delete(dir.files);
    }
    if (dirs)
        ::operator delete(dirs);
    dirs = nullptr;
    dirCap = 0;
    dirCount = 0;

    for (SArchiveSlot *s = slotNewest; s; s = s->older)
        s->index = 0xFFFFFFFFu;

    for (uint32_t b = 0; b < 100; b++) {
        SArchiveOpen *node = buckets[b];
        while (node) {
            SArchiveOpen *next = node->next;
            if (node->data)
                ::operator delete(node->data);
            ::operator delete(node);
            node = next;
        }
        buckets[b] = nullptr;
    }
    nextKey = 0;
}

/* hook entry points (thiscall, the object in ECX) */
CLibraryArchive *CC_THISCALL S4R_CLibraryArchive_Init(CLibraryArchive *self, int32_t slotCount) { return self->Init(slotCount); }
void CC_THISCALL S4R_CLibraryArchive_CloseAll(CLibraryArchive *self) { self->CloseAll(); }
void CC_THISCALL S4R_CLibraryArchive_ReleaseNodeLists(CLibraryArchive *self)
{
    self->ReleaseNodeLists();
    S4R_NO_TAIL_JUMP();
}
void CC_THISCALL S4R_CLibraryArchive_ClearTables(CLibraryArchive *self) { self->ClearTables(); }

}
}
