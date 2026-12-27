/* game/persistence/IdTreeConstruct.hpp - the constructor body of a std::map<uint32_t, V> of the persistence (VC6 _Tree).
   The nodes are 0x18 bytes: the links at +0x00, +0x04, +0x08, the key at +0x0C, the value at +0x10 and the colour int at
   +0x14 (sizeof(Node) == 0x14, the colour follows). msvc6_map.h has no constructor and no insert for it, so the tree is built
   here; its _Decrement is msvc6::TreeDecrementNode on the same node (TreeNode<Opaque<4>> has the colour at +0x14). The nil
   node is shared by the trees of one node type and reference counted under _Lockit. Used by CPersistenceRegistry_Construct.cpp
   (0x408E60) and CLoadedObjectMap_Construct.cpp (0x40C560). */
#ifndef S4R_GAME_PERSISTENCE_IDTREECONSTRUCT_HPP
#define S4R_GAME_PERSISTENCE_IDTREECONSTRUCT_HPP

#include "msvc6.h"
#include "msvc6_map.h"
#include "msvc6_msvcp.h"
#include "util/GameHeap.hpp"

namespace game::persistence {

/* the colour of a node: the int after the key-value pair (1 black, 0 red) */
template <class Node> int &IdTreeColor(Node *node)
{
    return *reinterpret_cast<int *>(reinterpret_cast<uint8_t *>(node) + sizeof(Node));
}

/* the body of the constructor (thiscall; ret 8; the caller returns the tree as this). firstByte goes to the alloc byte (+1),
   secondByte to the compare byte (+0). nil and nilRefs are the shared nil node and its reference count. The original's
   order of the allocations and the lock is kept: the first node becomes the nil node when there is none, else it is freed
   after the lock; the header node is allocated after that. */
template <class Node>
msvc6::Tree<Node> *ConstructIdTree(msvc6::Tree<Node> *tree, const uint8_t *firstByte, const uint8_t *secondByte,
                                   Node *&nil, int &nilRefs)
{
    static_assert(sizeof(Node) == 0x14, "a map node: the links and the key-value pair; the colour int follows");

    tree->compare = *secondByte;   /* mov [esi], cl (cl = *second) */
    tree->alloc = *firstByte;      /* mov [esi+1], al (al = *first) */
    tree->multi = 0;               /* mov [esi+8], bl (bl = 0) */

    Node *spare = util::NewBytes<Node>(0x18);
    Node *unneeded = spare;
    spare->parent = nullptr;       /* mov [edi+4], ebx */
    IdTreeColor(spare) = 1;        /* mov [edi+0x14], 1 (black) */

    char lock[4];                  /* the std::_Lockit of the map code */
    MSVCP60_Lockit_ctor(lock);     /* call [0x5C1538] */
    if (nil == nullptr) {          /* cmp [nil], ebx */
        nil = spare;               /* mov [nil], edi */
        spare->left = nullptr;     /* mov [edi], ebx */
        unneeded = nullptr;        /* xor ebp, ebp: the node is kept */
        nil->right = nullptr;      /* mov [ecx+8], ebx */
    }
    nilRefs++;                     /* inc [nil refs] */
    MSVCP60_Lockit_dtor(lock);     /* call [0x5C1534] */
    if (unneeded != nullptr)       /* cmp ebp, ebx */
        util::Free(unneeded);      /* call 0x5AFEF6 */

    Node *const nilOfHeader = nil; /* mov edi, [nil] is read before the allocation below */
    Node *header = util::NewBytes<Node>(0x18);   /* push 0x18; call 0x5B0242 */
    header->parent = nilOfHeader;  /* mov [eax+4], edi */
    IdTreeColor(header) = 0;       /* mov [eax+0x14], ebx (red) */
    tree->head = header;           /* mov [esi+4], eax */
    tree->size = 0;                /* mov [esi+0xC], ebx */
    header->left = header;         /* mov [eax], eax */
    tree->head->right = header;    /* mov [eax+8], eax */
    return tree;
}

}

#endif
