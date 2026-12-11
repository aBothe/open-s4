/*
 * CPersistence.cpp - the base part of the persistent objects (CPersistence.hpp).
 *
 * The constructor 0x488090 of CBuildingSupplyPriority (CBuildingSupplyPriority.cpp) calls this first. The
 * original does it inline; the steps are the same and in the same order as the original's instructions.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "game/CPersistence.hpp"

namespace game::simulation {

/* 0x488090, the base part: vtable, the bytes, the map header; thiscall, two arguments (the caller's single argument
 * is the kind, its low byte is passed twice: see CBuildingSupplyPriority.cpp) */
void CPersistence::ConstructBase(uint8_t a, uint8_t b)
{
    vtable = VTBL_CPersistence;                          /* 0x4880B8: mov [esi], 0x5C2224 */
    byte4 = a;                                           /* 0x4880C4: mov [esi+4], al */
    byte5 = b;                                           /* 0x4880C7: mov [esi+5], cl */
    byteC = 0;                                           /* 0x4880CA: mov [esi+0xC], bl (bl = 0) */

    /* 0x4880BE-0x4880DD: the first node of 0x24 bytes. If the nil node does not exist yet it becomes the nil node,
     * otherwise this node is a spare that is freed after the lock (0x48811F). */
    msvc6::TreeNode<msvc6::Opaque<0x10>> *node = util::Alloc<msvc6::TreeNode<msvc6::Opaque<0x10>>>();   /* 0x4880CD: call 0x5B0242 */
    msvc6::TreeNode<msvc6::Opaque<0x10>> *unneeded = node;
    node->parent = NULL;                                 /* 0x4880DD: mov [edi+4], ebx */
    msvc6::TreeColor(node) = 1;                                     /* 0x4880E0: mov [edi+0x20], 1 (black) */

    char lock[4];                                        /* the std::_Lockit of the map code */
    MSVCP60_Lockit_ctor(lock);                           /* 0x4880E7: call [0x5C1538] */
    if (!g_persistenceMapNil) {                          /* 0x4880ED: cmp [0x77985C], ebx */
        g_persistenceMapNil = node;                      /* 0x4880F5: mov [0x77985C], edi */
        node->left = NULL;                               /* 0x4880FB: mov [edi], ebx */
        unneeded = NULL;                                 /* 0x488103: xor ebp, ebp (the node is kept) */
        g_persistenceMapNil->right = NULL;               /* 0x488105: mov [edx+8], ebx */
    }
    g_persistenceMapNilRefs++;                           /* 0x488108: inc dword [0x779858] */
    MSVCP60_Lockit_dtor(lock);                           /* 0x488119: call [0x5C1534] */
    if (unneeded)                                        /* 0x48811F: cmp ebp, ebx */
        util::Free(unneeded);                           /* 0x488124: call 0x5AFEF6 */

    /* 0x48812C-0x488147: the header node of the map (0x24 bytes): parent = the nil node, colour red, left and right
     * point to the node itself (as the constructor of CConfigManager's map header does) */
    msvc6::TreeNode<msvc6::Opaque<0x10>> *nil = g_persistenceMapNil;          /* 0x48812C: mov edi, [0x77985C] */
    msvc6::TreeNode<msvc6::Opaque<0x10>> *header = util::Alloc<msvc6::TreeNode<msvc6::Opaque<0x10>>>();   /* 0x488134: call 0x5B0242 */
    header->parent = nil;                                /* 0x488139: mov [eax+4], edi */
    msvc6::TreeColor(header) = 0;                                   /* 0x48813C: mov [eax+0x20], ebx */
    mapHead = header;                                    /* 0x48813F: mov [esi+8], eax */
    mapSize = 0;                                         /* 0x488142: mov [esi+0x10], ebx */
    header->left = header;                               /* 0x488145: mov [eax], eax */
    mapHead->right = header;                             /* 0x48814D: mov [eax+8], eax */
}

}
