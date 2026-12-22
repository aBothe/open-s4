/**
 * @file CPersistence.cpp
 * @brief CPersistence (CPersistence.hpp, guess: the base of the persistent objects, vtable 0x5C2224)
 * @details
 *   `ConstructBase` (the base part of 0x488090): the vtable, the two bytes (+4, +5), the map header with the shared nil node (guess: the std::map pattern of CConfigManager, nil at 0x77985C, refcount 0x779858 under _Lockit).
 */

/*
 * CPersistence.cpp - the base part of the persistent objects (CPersistence.hpp).
 *
 * The constructor 0x488090 of CBuildingSupplyPriority (CBuildingSupplyPriority.cpp) calls this first. The
 * original does it inline; the steps are the same and in the same order as the original's instructions.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "game/persistence/CPersistence.hpp"
#include "game/persistence/PersistenceMapNil.hpp"

namespace game::persistence {

/* a node of the map of this base: 0x14 bytes of links and element, the colour int after the element (0x24 bytes) */
static_assert(sizeof(PersistenceMapNode) + 4 == 0x24, "the map node is 0x24 bytes");

/* 0x488090, the base part: vtable, the bytes, the map header; thiscall, two arguments (the caller's single argument
 * is the kind, its low byte is passed twice: see CBuildingSupplyPriority.cpp) */
void CPersistence::ConstructBase(uint8_t a, uint8_t b)
{
    vtable = VTBL_CPersistence;                          /* 0x4880B8: mov [esi], 0x5C2224 */
    map.compare = a;                                     /* 0x4880C4: mov [esi+4], al */
    map.alloc   = b;                                     /* 0x4880C7: mov [esi+5], cl */
    map.multi   = 0;                                     /* 0x4880CA: mov [esi+0xC], bl (bl = 0) */

    /* 0x4880BE-0x4880DD: the first node of 0x24 bytes. If the nil node does not exist yet it becomes the nil node,
     * otherwise this node is a spare that is freed after the lock (0x48811F). */
    PersistenceMapNode *node = util::NewBytes<PersistenceMapNode>(0x24);   /* 0x4880CD: call 0x5B0242 */
    PersistenceMapNode *unneeded = node;
    node->parent = NULL;                                 /* 0x4880DD: mov [edi+4], ebx */
    msvc6::TreeColor(node) = 1;                          /* 0x4880E0: mov [edi+0x20], 1 (black) */

    char lock[4];                                        /* the std::_Lockit of the map code */
    MSVCP60_Lockit_ctor(lock);                           /* 0x4880E7: call [0x5C1538] */
    if (!PersistenceMapNil::Node()) {                    /* 0x4880ED: cmp [0x77985C], ebx */
        PersistenceMapNil::Node() = node;                /* 0x4880F5: mov [0x77985C], edi */
        node->left = NULL;                               /* 0x4880FB: mov [edi], ebx */
        unneeded = NULL;                                 /* 0x488103: xor ebp, ebp (the node is kept) */
        node->right = NULL;                              /* 0x488105: mov [edx+8], ebx */
    }
    PersistenceMapNil::Refs()++;                         /* 0x488108: inc dword [0x779858] */
    MSVCP60_Lockit_dtor(lock);                           /* 0x488119: call [0x5C1534] */
    if (unneeded)                                        /* 0x48811F: cmp ebp, ebx */
        util::Free(unneeded);                            /* 0x488124: call 0x5AFEF6 */

    /* 0x48812C-0x488147: the header node of the map (0x24 bytes): parent = the nil node, colour red, left and right
     * point to the node itself (as the constructor of CConfigManager's map header does) */
    PersistenceMapNode *nil = PersistenceMapNil::Node();                    /* 0x48812C: mov edi, [0x77985C] */
    PersistenceMapNode *header = util::NewBytes<PersistenceMapNode>(0x24);  /* 0x488134: call 0x5B0242 */
    header->parent = nil;                                /* 0x488139: mov [eax+4], edi */
    msvc6::TreeColor(header) = 0;                        /* 0x48813C: mov [eax+0x20], ebx */
    map.head = header;                                   /* 0x48813F: mov [esi+8], eax */
    map.size = 0;                                        /* 0x488142: mov [esi+0x10], ebx */
    header->left = header;                               /* 0x488145: mov [eax], eax */
    map.head->right = header;                            /* 0x48814D: mov [eax+8], eax */
}

}

/* 0x488090, the thunk of ConstructBase for the hook */
void CC_THISCALL S4R_CPersistence_ConstructBase(game::persistence::CPersistence *self, uint32_t kind)
{
    const uint8_t low = static_cast<uint8_t>(kind);
    self->ConstructBase(low, low);
    S4R_NO_TAIL_JUMP();
}
