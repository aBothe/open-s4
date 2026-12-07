/*
 * CMapFile_Chunks.cpp - the chunk writers of the save files (io/CMapFile.hpp): the section header record
 * (0x405020) and an object's chunk (0x404F80). The chunk record writer 0x404AF0 (compression and the
 * file write, see README "Packed format") is still original and called through ORIG_WriteChunk.
 */
#include "s4.h"
#include "io/CMapFile.hpp"
#include "io/stream/CMemStream.hpp"

using namespace io;

/* 0x405020: the section header, a record of 0x20 bytes written as chunk 0xFA: "!!!!", four spaces, then the
 * name cut at 20 characters (a copy stops at its terminating zero), padded with spaces. A null name leaves
 * the spaces. */
void CC_THISCALL S4R_CMapFile_WriteSection(CMapFile *self, const char *name)
{
    char buf[0x20];
    for (unsigned i = 0; i < sizeof(buf); i++)
        buf[i] = ' ';
    buf[0] = buf[1] = buf[2] = buf[3] = '!';
    if (name) {
        for (unsigned i = 0; i < 0x14 && name[i] != 0; i++)
            buf[8 + i] = name[i];
    }
    ORIG_CMapFile_WriteChunk(self, 0xFA, 0, 0x20, buf, 0);
}

/* 0x404F80: an object's chunk. The object is asked twice through its virtual slot 1 (stdcall: the object, the
 * stream): first with a stream that only counts the bytes, then with a stream that owns a buffer of that size
 * and receives the bytes. The buffer is written as the chunk record. The original's cleanup frame frees the
 * stream when an exception passes through; this rebuild does not unwind it, so the buffer is leaked when the
 * object's Save or the record write throws (the save then fails either way). */
void CC_THISCALL S4R_CMapFile_WriteObject(CMapFile *self, unsigned id, unsigned a, void *obj, unsigned zero)
{
    io::stream::CMemStream s;
    io::stream::S4R_CMemStream_InitDefault(&s);
    io::stream::S4R_CMemStream_InitEmpty(&s);
    ((void (CC_STDCALL *)(void *, void *))VFUNC(obj, 1))(obj, &s);
    io::stream::S4R_CMemStream_InitOwned(&s, true);
    ((void (CC_STDCALL *)(void *, void *))VFUNC(obj, 1))(obj, &s);
    ORIG_CMapFile_WriteChunk(self, id, a, s.size, s.base, zero);
    io::stream::S4R_CMemStream_Dtor(&s);
}
