/*
 * CSupplyKindMap.cpp - the clear-and-release part of the kind map (CSupplyKindMap.hpp), 0x48C6F0.
 *
 * Calls that stay original: 0x48E0F0 (erases the subtree of the argument), 0x48E1E0 (advances the iterator at its
 * argument), 0x48DC00 (erases one element; the result iterator goes to the first pointer). They are tree internals of
 * the same std::map instantiation, not part of this group.
 * Bug of the original kept: the check after the size test compares eax with ecx, which hold the same value (0x48C70D),
 * so its jump to the empty-tree branch is never taken (see BUGS.md).
 */
#include "s4.h"
#include "game/ecosector/CSupplyKindMap.hpp"
using game::ecosector::CSupplyKindMap;

namespace game::ecosector {

/* the tree internals of the map (outside this group) */
#define ORIG_48E0F0_EraseSubtree ((void (CC_THISCALL *)(void *, msvc6::TreeNode<msvc6::Opaque<0x10>> *))0x0048E0F0)   /* ret 4 */
#define ORIG_48E1E0_Advance      ((void (CC_THISCALL *)(msvc6::TreeNode<msvc6::Opaque<0x10>> **))0x0048E1E0)         /* ret 0 */
#define ORIG_48DC00_EraseNode    ((void (CC_THISCALL *)(void *, void *, msvc6::TreeNode<msvc6::Opaque<0x10>> *))0x0048DC00)   /* ret 8 */

/* 0x48C6F0 (thiscall, ret 0) */
void CSupplyKindMap::Destroy()
{
    if (size != 0) {                                          /* 0x48C6FB..0x48C70B: cmp ecx, ebp; je 0x48C756 */
        msvc6::TreeNode<msvc6::Opaque<0x10>> *node = head->parent;                 /* 0x48C711: mov ebx, [edi+4]: the root */
        if (node != Nil()) {                           /* 0x48C719..0x48C71D */
            do {
                ORIG_48E0F0_EraseSubtree(this, node->right);  /* 0x48C71F..0x48C72D: erase the right subtree */
                msvc6::TreeNode<msvc6::Opaque<0x10>> *left = node->left;           /* 0x48C72A: mov edi, [edi] */
                game_delete(node);                            /* 0x48C72C: push ebx; call 0x5AFEF6 */
                node = left;
            } while (node != Nil());                   /* 0x48C732..0x48C73E */
        }
        head->parent = Nil();                          /* 0x48C740..0x48C743 */
        head->left = head;                                    /* 0x48C746..0x48C74C */
        head->right = head;                                   /* 0x48C74E..0x48C751 */
        size = 0;                                             /* 0x48C749: mov [esi+0xc], ebp */
    } else {
        /* 0x48C756: no count, but the tree may still hold elements: erase them one by one */
        msvc6::TreeNode<msvc6::Opaque<0x10>> *cur = head->left;                    /* 0x48C703: the first element */
        while (cur != head) {                                 /* 0x48C756..0x48C778 */
            msvc6::TreeNode<msvc6::Opaque<0x10>> *old = cur;                       /* 0x48C75E: mov ebx, eax */
            ORIG_48E1E0_Advance(&cur);                        /* 0x48C760: call 0x48E1E0 on [esp+0x10] */
            uint32_t out = 0;                                 /* 0x48C765: lea edx, [esp+0x14] (result, not used) */
            ORIG_48DC00_EraseNode(this, &out, old);           /* 0x48C769..0x48C76D */
        }
    }

    /* 0x48C77A: the header node goes; the map is empty now */
    game_delete(head);                                        /* 0x48C77D: push [esi+4]; call 0x5AFEF6 */
    head = NULL;                                              /* 0x48C786: mov [esi+4], ebp */
    size = 0;                                                 /* 0x48C789: mov [esi+0xc], ebp */

    /* 0x48C78C..0x48C7BB: the shared nil node is released under _Lockit; the last user frees it */
    char lock[4];
    MSVCP60_Lockit_ctor(lock);                                /* 0x48C792: call [0x5C1538] */
    msvc6::TreeNode<msvc6::Opaque<0x10>> *nilToFree = NULL;                        /* 0x48C790: xor esi, esi */
    NilRefs()--;                                       /* 0x48C798..0x48C79E: dec [0x779860] */
    if (NilRefs() == 0) {                              /* 0x48C7A3: jne 0x48C7B1 */
        nilToFree = Nil();                             /* 0x48C7A5: mov esi, [0x779864] */
        Nil() = NULL;                                  /* 0x48C7AB: mov [0x779864], ebp */
    }
    MSVCP60_Lockit_dtor(lock);                                /* 0x48C7B5: call [0x5C1534] */
    if (nilToFree != NULL)                                    /* 0x48C7BB: cmp esi, ebp */
        game_delete(nilToFree);                               /* 0x48C7BF: call 0x5AFEF6 */
}

}

/* 0x48C6F0 hook entry: the object is in ECX, the function takes no stack arguments and pops none (ret 0) */
void CC_FASTCALL S4R_CSupplyKindMap_Destroy(void *self)
{
    ((game::ecosector::CSupplyKindMap *)self)->Destroy();
}
