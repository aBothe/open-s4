/* util/TSparseMapU8.cpp - the chain walk of TSparseMapU8 (0x4AF420, part) and the pool free it uses */
#include "s4.h"
#include "util/TSparseMapU8.hpp"
#include "util/BlockPool.hpp"

namespace util {

namespace {

/* the pool of the nodes at 0xA34540 (a util::BlockPool; its init wrapper 0x4036E0 and the atexit dtor 0x4036C0 are original).
 * The init runs once, on the first free: the guard is bit 0 of the byte at 0xA340FC. */
void FreeNode(TSparseMapU8::Node *node)
{
    uint8_t guard = *reinterpret_cast<const uint8_t *>(0x00A340FC);
    if ((guard & 1) == 0) {
        *reinterpret_cast<uint8_t *>(0x00A340FC) = static_cast<uint8_t>(guard | 1);
        /* 0x4036E0 (thiscall, two stack arguments: perChunk 0x10, debug 0; ret 8) */
        ((void (CC_THISCALL *)(void *, int, int))0x004036E0)(reinterpret_cast<void *>(0x00A34540), 0x10, 0);
        /* 0x5B0204 (cdecl atexit) with the pool's dtor 0x4036C0 */
        ((int (CC_CDECL *)(void *))0x005B0204)(reinterpret_cast<void *>(0x004036C0));
    }
    GAME_VAR(BlockPool, 0x00A34540).FreeBlock(node);
}

}

/* 0x4AF420, the walk over the buckets. A node is freed only when another node follows it in its chain, so the last node of
 * each chain stays (as the original). A null bucket or a null first node is skipped: the original would read through it. */
void TSparseMapU8::FreeChainsButLast()
{
    for (uint32_t i = 0; i < bucketCount; ++i) {
        Node *bucket = bucketsBegin[i];
        if (bucket == nullptr) {
            continue;
        }
        Node *node = bucket->next;
        if (node == nullptr) {
            continue;
        }
        while (node->next != nullptr) {
            bucket->next = node->next; /* unlink the node: the chain now starts at its successor */
            FreeNode(node);
            node = bucket->next;
        }
    }
}

}
