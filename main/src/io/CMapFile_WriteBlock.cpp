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
 * The tree inserts (0x405190 for trees1, 0x405500 for trees2) and the tree find of trees1 (0x405090, the out pair
 * {iterator, inserted} and the key pointer; ret 8) are still original and are called by address, as FindChunk does.
 * The original's lower bound is the member LowerBound2 (the same as 0x406320 with the result in eax).
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "util/GameHeap.hpp"
#include "io/CMapFile.hpp"

using io::CMapFile;
using io::MapNode;

/* 0x405190 (trees1) and 0x405500 (trees2): VC6 _Tree::insert of the pair {key, value} (thiscall, ret 8). The first
 * argument receives the pair<iterator, bool>: the node at +0 and the "inserted" byte at +4. Returns the node. */
static MapNode *InsertPair(uint32_t address, io::MapTree *tree, const uint32_t *pair)
{
    uint32_t result[2] = {0, 0};
    ((void (CC_THISCALL *)(void *, uint32_t *, const uint32_t *))address)(tree, result, pair);
    return (MapNode *)(uintptr_t)result[0];
}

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
        const uint32_t pairZero[2] = {key, 0};
        MapNode *node1 = InsertPair(EXE_ADDRESS(0x00405190), &trees1, pairZero);
        util::Free(static_cast<uint8_t *>(node1->value));

        MapNode *node2 = InsertPair(EXE_ADDRESS(0x00405500), &trees2, pairZero);
        node2->value = reinterpret_cast<void *>(reinterpret_cast<uintptr_t>(node2->value) + 1);

        /* trees1 (0x405090, the out pair and the key pointer; ret 8) finds the node of the key */
        uint32_t out[2] = {0, 0};
        ((void (CC_THISCALL *)(void *, uint32_t *, const uint32_t *))EXE_ADDRESS(0x00405090))(&trees1, out, &key);
        MapNode *node = (MapNode *)(uintptr_t)out[0];
        node->value = block;

        if (kind < 0x100 && sub == 0)
            table[kind] = zero;
    } else {
        /* new key: trees2 gets it with one use, trees1 gets the block */
        const uint32_t pairOne[2] = {key, 1};
        InsertPair(EXE_ADDRESS(0x00405500), &trees2, pairOne);

        const uint32_t pairBlock[2] = {key, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(block))};
        InsertPair(EXE_ADDRESS(0x00405190), &trees1, pairBlock);
    }
}

/* hook entry point (thiscall on the file; five stack arguments; ret 0x14) */
void CC_THISCALL S4R_CMapFile_WriteBlock(CMapFile *self, unsigned kind, unsigned sub, const void *data, unsigned size, unsigned zero)
{
    self->WriteBlock(kind, sub, data, size, zero);
}
