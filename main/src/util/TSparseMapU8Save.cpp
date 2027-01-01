/* util/TSparseMapU8Save.cpp - TSparseMapU8::Save (vtable slot 1, 0x4034F0; thiscall, two stack arguments: the chunk file and the chunk
 * id; ret 8; returns 1). It writes the bucket lists as 12-byte records into a buffer and hands the buffer to CMapFile::WriteChunk
 * (0x404AF0). The bug of the original is kept (BUGS.md row 177): see the record loop below.
 *
 * Listing 0x4034F0..0x4035C5, in the order of the rebuilt steps:
 *   count = nodeCount + 1; recordBytes = count * 12; buffer = operator new(recordBytes * 4)   (lea eax, [ebp*4]: four times the size)
 *   for each bucket (begin to end): if the first node after the sentinel has no next, the bucket is skipped; otherwise the record loop
 *   runs. After the buckets: one terminal record (value 0) at the write pointer; WriteChunk(id, 0, recordBytes, buffer, 0); delete.
 */
#include "msvc6.h"
#include "util/TSparseMapU8.hpp"
#include "io/CMapFile.hpp"

namespace util {

/* 0x4034F0 (thiscall, two stack arguments: the chunk file and the chunk id; ret 8; returns 1; vtable slot 1) */
uint8_t TSparseMapU8::Save(io::CMapFile *file, uint32_t id)
{
    /* the record count is the node count plus one; the records are 12 bytes; the original allocates four times that many bytes and
     * writes only recordBytes of them (the size passed to WriteChunk) */
    const uint32_t entryCount = nodeCount + 1u;
    const uint32_t recordBytes = entryCount * 12u;
    uint8_t *const buffer = static_cast<uint8_t *>(msvc6::OperatorNew(recordBytes * 4u));
    uint8_t *writePointer = buffer;

    /* The original loads these two dwords from its own stack slots before the bucket loop (never written there) and uses them for the
     * terminal record only: when no bucket has a node, they are what the terminal record holds. The port writes 0 there. LoadChunk
     * never reads the key or the bucket of the terminal record, so the file loads the same. */
    uint32_t terminalKey = 0;
    uint32_t terminalBucket = 0;

    uint32_t bucketIndex = 0;
    for (Node **bucket = bucketsBegin; bucket != bucketsEnd; ++bucket, ++bucketIndex) {
        Node *node = (*bucket)->next;
        if (node->next == nullptr) {
            /* the bucket holds no node (only the terminal sentinel follows its head): nothing is written */
            continue;
        }
        /* bug of the original kept: the loop never advances node. It reloads node->next for the test and writes the same node again,
         * so a bucket with a node never ends. Each pass writes a record at the write pointer and moves the pointer by 4 only (the
         * records overlap; the original's buffer is overrun). The value's dword keeps three stale bytes of the original's stack in its
         * upper part; the port writes them as 0 (the save of such a bucket never completes, so no file is written). */
        do {
            const uint32_t value = node->value;
            const uint32_t key = node->key;
            volatile uint32_t *record = reinterpret_cast<volatile uint32_t *>(writePointer);
            record[0] = value;
            record[1] = key;
            record[2] = bucketIndex;
            writePointer += 4;
        } while (node->next != nullptr);
    }

    /* the terminal record: a zero value byte (the end mark LoadChunk reads), then the two dwords above */
    volatile uint32_t *terminal = reinterpret_cast<volatile uint32_t *>(writePointer);
    terminal[0] = 0u;
    terminal[1] = terminalKey;
    terminal[2] = terminalBucket;

    /* 0x404AF0 (thiscall on the file, five stack arguments: the id, 0, the size, the buffer, 0; ret 0x14) */
    file->WriteChunk(id, 0u, recordBytes, buffer, 0u);
    msvc6::OperatorDelete(buffer);
    return 1;
}

}

/* 0x4034F0 (thiscall, two stack arguments; ret 8; returns 1): the thunk keeps the original convention */
uint8_t CC_THISCALL S4R_TSparseMapU8_Save(util::TSparseMapU8 *self, io::CMapFile *file, uint32_t id)
{
    const uint8_t result = self->Save(file, id);
    /* not a tail call: a jump at the end would hide this slot's ret 8 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}
