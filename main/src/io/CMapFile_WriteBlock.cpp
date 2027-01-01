/**
 * @file CMapFile_WriteBlock.cpp
 * @brief CMapFile (io): the block writer WriteBlock (0x404950)
 * @details
 *   WriteBlock stores one block of a save or map file under the key (sub << 16) + kind. The block is copied to the
 *   heap; trees2 counts the uses of the key and trees1 holds the block (its value), the same two trees as the chunk
 *   finder FindChunk (CMapFile_Read.cpp). A key that is new is inserted into both trees. A key that is known replaces
 *   the block of trees1 (the old one is freed) and counts one use more, and when kind is below 0x100 and sub is 0 the
 *   table entry of kind takes the zero argument (the extra word that FindChunk returns).
 */

/*
 * CMapFile_WriteBlock.cpp - CMapFile::WriteBlock (0x404950), called four times by CMapGeneratorHost::WriteBlocks.
 */
#include "msvc6.h"
#include "util/GameHeap.hpp"
#include "io/CMapFile.hpp"
#include "io/ChunkEntry.hpp"
#include "io/ChunkInsertResult.hpp"

using io::ChunkEntry;
using io::ChunkInsertResult;
using io::CMapFile;
using io::MapNode;

/* 0x404950 (thiscall on the file, five stack arguments: kind, sub, data, size, zero; ret 0x14) */
void CMapFile::WriteBlock(unsigned kind, unsigned sub, const void *data, unsigned size, unsigned zero)
{
    const uint32_t key = (static_cast<uint32_t>(sub) << 16) + kind;

    /* the block is a copy of the data on the heap */
    uint8_t *block = util::NewBytes<uint8_t>(size);
    memcpy(block, data, size);

    /* the key is known when the lower bound in trees2 is not the head and its key is not above the key */
    MapNode *head  = trees2.head;
    MapNode *found = trees2.LowerBound2(&key);
    if (found == head || key < found->key)
        found = head;

    if (found != head) {
        /* known key: trees1 gives the old block, which is freed and replaced; trees2 counts one use more */
        const ChunkEntry pairZero = {key, nullptr};
        ChunkInsertResult result;
        MapNode *node1 = trees1.Insert1(&result, &pairZero)->node;
        util::Free(static_cast<uint8_t *>(node1->value));

        MapNode *node2 = trees2.Insert2(&result, &pairZero)->node;
        node2->value = reinterpret_cast<void *>(reinterpret_cast<uintptr_t>(node2->value) + 1);

        /* 0x405090, another copy of trees1's insert, finds the node of the key */
        MapNode *node = trees1.Insert1(&result, &pairZero)->node;
        node->value = block;

        if (kind < 0x100 && sub == 0)
            table[kind] = zero;
    } else {
        /* new key: trees2 gets it with one use, trees1 gets the block */
        const ChunkEntry pairOne = {key, reinterpret_cast<void *>(1)};
        ChunkInsertResult result;
        trees2.Insert2(&result, &pairOne);

        const ChunkEntry pairBlock = {key, block};
        trees1.Insert1(&result, &pairBlock);
    }
}

/* hook entry point (thiscall on the file; five stack arguments; ret 0x14) */
void CC_THISCALL S4R_CMapFile_WriteBlock(CMapFile *self, unsigned kind, unsigned sub, const void *data, unsigned size, unsigned zero)
{
    self->WriteBlock(kind, sub, data, size, zero);
}
