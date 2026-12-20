/**
 * @file CMapFile_Read.cpp
 * @brief CMapFile
 * @details
 *   the chunk reader CMapFile::ReadChunk (0x404EA0): the chunk (id, a) is found by the original chunk finder (0x4043E0, a scope cut: 874 bytes with the cache of decoded chunks; its tree iterators 0x405500 / 0x405190 and the reference count of the cache hit are not understood yet) and handed to the destination's deserializer (vfunc 0, stdcall) as a CMemStream; a missing chunk throws CBBException unless the last argument is set. Callers: CMapHeader::ReadAndCheckAddOns and the save loader (0x4D5C50). Checked: build and checkrets only; the save and load tests are still to be run.
 */

/*
 * CMapFile_Read.cpp - the chunk reader of CMapFile (io/CMapFile.hpp): ReadChunk (0x404EA0, called through
 * FUN_00404ea0_Archive_Read by the map header and the save loader before). The chunk is found by the chunk finder
 * (0x4043E0, still original: a scope cut, see s4.h), and the
 * data is handed to the destination object's deserializer (vfunc 0) as a memory stream.
 */
#include "s4.h"
#include "io/CMapFile.hpp"
#include "io/stream/CMemStream.hpp"

using io::CMapFile;
using io::stream::CMemStream;

namespace io {

/* 0x404ea0 - reads the chunk (id, a) into dst: a CMemStream over the chunk's data is given to dst's vfunc 0, which
 * is stdcall with the object as the first argument (the original passes it that way, ECX is not used). When the chunk is
 * missing or empty: optional == 0 throws CBBException (the original), else the result is false. */
bool CMapFile::ReadChunk(unsigned id, unsigned a, void *dst, unsigned optional)
{
    uint32_t extra = 0; /* the finder's second output: the original keeps it in its frame, the reader does not use it */
    uint32_t size  = 0;
    uint8_t *data  = FUN_004043e0_CMapFile_FindChunk(this, id, a, &extra, &size);
    if ((int32_t)size > 0 && data) {
        io::stream::CMemStream stream;
        stream.InitDefault();
        stream.InitWrap(data, size);
        ((void (CC_STDCALL *)(void *, void *))VFUNC(dst, 0))(dst, &stream);
        stream.Dtor();
        return true;
    }
    if (optional == 0)
        S4R_ThrowCBBException();
    return false;
}

}

/* hook entry point: thiscall with the file in ECX; the bool result is in AL, as the original returns it */
bool CC_THISCALL S4R_CMapFile_ReadChunk(CMapFile *self, unsigned id, unsigned a, void *dst, unsigned optional)
{
    return self->ReadChunk(id, a, dst, optional);
}

/* 0x404750 (thiscall, two stack arguments: the chunk id and a; ret 8): FindSaveChunk. The chunk finder 0x4043E0 gets the id, a,
   the extra word (zeroed, the out pointer) and no size pointer; its result is returned as it is. */
uint8_t *CMapFile::FindSaveChunk(unsigned id, unsigned a)
{
    uint32_t extra = 0;
    return FUN_004043e0_CMapFile_FindChunk(this, id, a, &extra, NULL);
}

/* hook entry point: thiscall with the file in ECX; the pointer result is in eax, as the original returns it */
uint8_t *CC_THISCALL S4R_CMapFile_FindSaveChunk(CMapFile *self, unsigned id, unsigned a)
{
    uint8_t *found = self->FindSaveChunk(id, a);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return found;
}
