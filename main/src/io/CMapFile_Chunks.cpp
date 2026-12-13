/**
 * @file CMapFile_Chunks.cpp
 * @brief CMapFile (chunk level of the save files)
 * @details
 *   the members WriteChunk (0x404AF0: the record, packed when the file's flag is set; the record's bytes and their order as in the original, the last dword zeroed, BUGS 79), WriteHeader (0x405020, the section header, chunk 0xFA) and WriteObjectChunk (0x404F80, an object's chunk through two passes of its virtual slot 1). Hook entries S4R_CMapFile_WriteChunk, _WriteSection, _WriteObject. Not yet run in the game after the rewrite of WriteChunk (the save and load tests are still to be done).
 */

/*
 * CMapFile_Chunks.cpp - the chunk writers of the save files, as members of CMapFile (io/CMapFile.hpp): the chunk
 * record (WriteChunk, the original 0x404AF0: compression and the file write, see README "Packed format"), the section
 * header record (WriteHeader, 0x405020) and an object's chunk (WriteObjectChunk, 0x404F80). The free functions
 * S4R_CMapFile_WriteSection and S4R_CMapFile_WriteObject are the hook entry points: they call the members.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "io/CMapFile.hpp"
#include "io/stream/CMemStream.hpp"

using io::CMapFile;
using io::stream::CMemStream;

using namespace io;

/* 0x404AF0: the chunk record. Without a data pointer the record is empty (size 0, the original's empty string).
 * The data is written as it is when the file's flag (+6) and `zero` are both clear; otherwise it is packed
 * (S4R_PackedCompress), and the record keeps the original size. The record is 0x18 bytes: the id and the flag
 * word (two words), the packed size, the original size (-1 when not packed), the checksum of the packed bytes,
 * and a zero dword. It is encrypted with the archive's key, then the file gets the record and the packed bytes.
 * Bug of the original (BUGS.md 79): the record's last dword (+0x14) is not written by the original, so it holds
 * whatever is on the stack; here it is zero. */
void CMapFile::WriteChunk(unsigned id, unsigned a, unsigned size, const void *data, unsigned zero)
{
    if (!data) {
        size = 0;
        data = (const void *)0x006829C4; /* the original's empty string */
    }
    uint8_t *buf;
    unsigned packedLen;
    unsigned origLen;
    if (inited == 0 && (uint8_t)zero == 0) {
        buf = util::NewBytes<uint8_t>(size);
        for (unsigned i = 0; i < size; i++)
            buf[i] = ((const uint8_t *)data)[i];
        packedLen = size;
        origLen = 0xFFFFFFFF;
    } else {
        buf = util::NewBytes<uint8_t>(S4R_PackedBound(size) + 0x20);
        packedLen = S4R_PackedCompress(buf, (const uint8_t *)data, size);
        origLen = size;
    }
    uint8_t rec[0x18];
    rec[0] = (uint8_t)id;        rec[1] = (uint8_t)(id >> 8);
    rec[2] = (uint8_t)a;         rec[3] = (uint8_t)(a >> 8);
    for (int i = 0; i < 4; i++) {
        rec[4 + i]  = (uint8_t)(packedLen >> (8 * i));
        rec[8 + i]  = (uint8_t)(origLen >> (8 * i));
        rec[12 + i] = 0;
        rec[16 + i] = 0;
        rec[20 + i] = 0;
    }
    uint32_t checksum = S4R_RecordChecksum(buf, packedLen);
    for (int i = 0; i < 4; i++)
        rec[12 + i] = (uint8_t)(checksum >> (8 * i));
    S4R_RecordEncrypt(rec, sizeof(rec));
    sub.Seek(0, 2);
    sub.Write(rec, sizeof(rec));
    sub.Write(buf, packedLen);
    game_delete(buf);
}

/* 0x405020: the section header, a record of 0x20 bytes written as chunk 0xFA: "!!!!", four spaces, then the
 * name cut at 20 characters (a copy stops at its terminating zero), padded with spaces. A null name leaves
 * the spaces. */
void CMapFile::WriteHeader(const char *name)
{
    char buf[0x20];
    for (unsigned i = 0; i < sizeof(buf); i++)
        buf[i] = ' ';
    buf[0] = buf[1] = buf[2] = buf[3] = '!';
    if (name) {
        for (unsigned i = 0; i < 0x14 && name[i] != 0; i++)
            buf[8 + i] = name[i];
    }
    WriteChunk(0xFA, 0, 0x20, buf, 0);
}

/* 0x404F80: an object's chunk. The object is asked twice through its virtual slot 1 (stdcall: the object, the
 * stream): first with a stream that only counts the bytes, then with a stream that owns a buffer of that size
 * and receives the bytes. The buffer is written as the chunk record. The original's cleanup frame frees the
 * stream when an exception passes through; this rebuild does not unwind it, so the buffer is leaked when the
 * object's Save or the record write throws (the save then fails either way). */
void CMapFile::WriteObjectChunk(unsigned id, unsigned a, void *obj, unsigned zero)
{
    io::stream::CMemStream s;
    io::stream::S4R_CMemStream_InitDefault(&s);
    io::stream::S4R_CMemStream_InitEmpty(&s);
    ((void (CC_STDCALL *)(void *, void *))VFUNC(obj, 1))(obj, &s);
    io::stream::S4R_CMemStream_InitOwned(&s, true);
    ((void (CC_STDCALL *)(void *, void *))VFUNC(obj, 1))(obj, &s);
    WriteChunk(id, a, s.size, s.base, zero);
    io::stream::S4R_CMemStream_Dtor(&s);
}

/* hook entry points (the original addresses are in the members' comments) */
void CC_THISCALL S4R_CMapFile_WriteChunk(CMapFile *self, unsigned id, unsigned a, unsigned size, const void *data, unsigned zero)
{
    self->WriteChunk(id, a, size, data, zero);
}

void CC_THISCALL S4R_CMapFile_WriteSection(CMapFile *self, const char *name)
{
    self->WriteHeader(name);
}

void CC_THISCALL S4R_CMapFile_WriteObject(CMapFile *self, unsigned id, unsigned a, void *obj, unsigned zero)
{
    self->WriteObjectChunk(id, a, obj, zero);
}
