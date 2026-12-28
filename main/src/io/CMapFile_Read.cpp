/**
 * @file CMapFile_Read.cpp
 * @brief CMapFile
 * @details
 *   the chunk finder CMapFile::FindChunk (0x4043E0), the chunk reader CMapFile::ReadChunk (0x404EA0) and FindSaveChunk (0x404750).
 *   The finder keeps the decoded chunks in two VC6 trees: trees2 counts the uses of a key (a << 16) + id, trees1 holds the data.
 *   A chunk that is not in memory is read from the file (header, packed data, CRC, packed decoder). The ReadChunk hands the
 *   data to the destination's deserializer (vfunc 0, stdcall) as a CMemStream; a missing chunk throws CBBException unless the last
 *   argument is set. Callers: CMapHeader::ReadAndCheckAddOns and the save loader (0x4D5C50). Checked: build, checkrets, save and load
 *   tests (FindChunk was hit).
 */

/*
 * CMapFile_Read.cpp - the chunk finder and the chunk reader of CMapFile (io/CMapFile.hpp): FindChunk (0x4043E0), ReadChunk
 * (0x404EA0, called through CMapFile::ReadChunk (0x404EA0) by the map header and the save loader before) and FindSaveChunk (0x404750).
 * The tree inserts (0x405190 for trees1, 0x405500 for trees2) are still original and are called by address; their pair argument
 * is {key, value} with value 0.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "io/CMapFile.hpp"
#include "io/PackedDecoder.hpp"
#include "io/stream/CMemStream.hpp"
#include "util/GameHeap.hpp"
#include "BBSupportImports.h"

using io::CMapFile;
using io::MapNode;
using io::stream::CMemStream;

/* 0x405190 (trees1) and 0x405500 (trees2): the VC6 _Tree::insert of the pair {key, value} (thiscall, two stack arguments;
 * ret 8). The first argument receives a pair<iterator, bool>: the node at +0 and the "inserted" byte at +4, so the caller's
 * slot has two dwords. */
static MapNode *CallInsert(uint32_t address, io::MapTree *tree, const uint32_t *pair)
{
    uint32_t result[2] = {0, 0};
    ((void (CC_THISCALL *)(void *, uint32_t *, const uint32_t *))address)(tree, result, pair);
    return (MapNode *)(uintptr_t)result[0];
}

namespace io {

/* 0x4043e0 - the chunk finder (thiscall, four stack arguments; ret 0x10). The key is ((a & 0xFFFF) << 16) + (id & 0xFFFF).
 * A chunk that is in trees2 gets a use more (its value is the count) and its trees1 node's data is returned; with id < 0x100
 * and a low word of a == 0, *extra gets the chunk table's entry for id. Otherwise the chunk is read from the file: the
 * closed file gives NULL; else the file is searched from position + 8 for the key, record by record (a 0x18-byte header,
 * decrypted with the archive key: the key, the packed size, the unpacked size (-1 = stored), the CRC of the packed bytes and
 * the extra word). A matching record is read, checked and decoded (or copied when stored) and both trees get it. An invalid CRC
 * or a failed decoding throws CBBException (without freeing the buffers, as the original does). */
uint8_t *CMapFile::FindChunk(uint32_t id, uint32_t a, uint32_t *extra, uint32_t *size)
{
    const uint32_t id16 = id & 0xFFFF;
    const uint32_t key  = ((a & 0xFFFF) << 16) + id16;

    /* the lower bound of the key in trees2; it is found when the node is not the head and its key is not above the key */
    MapNode *head  = trees2.head;
    MapNode *found = trees2.LowerBound2(&key);
    MapNode *iter  = head;
    if (found != head && !(key < found->key))
        iter = found;

    if (iter != head) {
        /* cache hit: one use more; trees1 gives the data */
        uint32_t pair[2] = {key, 0};
        iter = CallInsert(EXE_ADDRESS(0x00405500), &trees2, pair);
        iter->value = (void *)((uintptr_t)iter->value + 1);
        if (id16 < 0x100 && (a & 0xFFFF) == 0)
            *extra = table[id16];
        return (uint8_t *)CallInsert(EXE_ADDRESS(0x00405190), &trees1, pair)->value;
    }

    /* cache miss */
    if (closed)
        return NULL;

    uint8_t *data = NULL;
    uint32_t hdr[6]; /* the 0x18-byte record: key (dword 0 = the two words), packed size, unpacked size, CRC, 0, extra */
    sub.Seek((long)(position + 8), 0);
    for (;;) {
        const int got = sub.Read(hdr, 0x18);
        S4R_RecordEncrypt(hdr, 0x18);
        if (got == 0x18) {
            if (hdr[0] == key) {
                data = util::NewBytes<uint8_t>(hdr[1]);
                if (sub.Read(data, hdr[1]) != (int)hdr[1]) {
                    util::Free(data);
                    data = NULL;
                }
            } else {
                sub.Seek((long)hdr[1], 1);
            }
        }
        if (S4R_CFile_IsEof(&sub.file) != 0)
            break;
        if (got != 0x18)
            break;
        if (hdr[0] == key)
            break;
    }
    if (data == NULL)
        return NULL;

    *extra = hdr[5];
    if (S4R_RecordChecksum(data, hdr[1]) != hdr[3]) {
        BBSupportTracePrintF(3, "Invalid chunk CRC!");
        S4R_ThrowCBBException();
    }

    uint32_t sizeOut;
    uint8_t *out;
    if (hdr[2] == 0xFFFFFFFFu) {
        /* stored: copied as it is */
        sizeOut = hdr[1];
        out     = util::NewBytes<uint8_t>(hdr[1]);
        memcpy(out, data, hdr[1]);
    } else {
        /* packed: decoded by the packed decoder; it works in steps until the input is used up */
        sizeOut = hdr[2];
        out     = util::NewBytes<uint8_t>(hdr[2]);
        int outLeft = (int)hdr[2];
        int inLeft  = (int)hdr[1];
        uint8_t *outEnd = out + hdr[2];
        uint8_t *inEnd  = data + hdr[1];
        io::PackedDecoder *dec = S4R_PackedDecoder_New();
        int ok = S4R_PackedDecoder_Core(dec, out, &outLeft, data, &inLeft);
        if (ok == 0) {
            BBSupportTracePrintF(3, "Decompression of chunk failed!");
            S4R_ThrowCBBException();
        }
        while (inLeft != 0) {
            ok = S4R_PackedDecoder_Core(dec, outEnd - outLeft, &outLeft, inEnd - inLeft, &inLeft);
            if (ok == 0) {
                BBSupportTracePrintF(3, "Decompression of chunk failed!");
                S4R_ThrowCBBException();
            }
        }
        S4R_PackedDecoder_Delete(dec);
    }

    if (size != NULL)
        *size = sizeOut;
    util::Free(data);

    uint32_t pair[2] = {key, 0};
    CallInsert(EXE_ADDRESS(0x00405190), &trees1, pair)->value = out;
    CallInsert(EXE_ADDRESS(0x00405500), &trees2, pair)->value = (void *)1;
    return out;
}

/* 0x404ea0 - reads the chunk (id, a) into dst: a CMemStream over the chunk's data is given to dst's vfunc 0, which
 * is stdcall with the object as the first argument (the original passes it that way, ECX is not used). When the chunk is
 * missing or empty: optional == 0 throws CBBException (the original), else the result is false. */
bool CMapFile::ReadChunk(unsigned id, unsigned a, void *dst, unsigned optional)
{
    uint32_t extra = 0; /* the finder's second output: the original keeps it in its frame, the reader does not use it */
    uint32_t size  = 0;
    uint8_t *data  = FindChunk(id, a, &extra, &size);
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

/* hook entry point: thiscall with the file in ECX; the pointer result is in eax, as the original returns it */
uint8_t *CC_THISCALL S4R_CMapFile_FindChunk(CMapFile *self, uint32_t id, uint32_t a, uint32_t *extra, uint32_t *size)
{
    uint8_t *found = self->FindChunk(id, a, extra, size);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return found;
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
    return FindChunk(id, a, &extra, NULL);
}

/* hook entry point: thiscall with the file in ECX; the pointer result is in eax, as the original returns it */
uint8_t *CC_THISCALL S4R_CMapFile_FindSaveChunk(CMapFile *self, unsigned id, unsigned a)
{
    uint8_t *found = self->FindSaveChunk(id, a);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return found;
}
