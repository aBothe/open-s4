/* msvc6_map.cpp - thunks of the VC6 _Tree (msvc6_map.h). */
#include "msvc6_map.h"

namespace {

/* the nil node of the tree of 0x595120 is the pointer stored at this address (read by GAME_VAR); the owner is not known yet */
constexpr uintptr_t kTreeNilOf595120 = 0x00A32B64;

}

/* 0x595120 (thiscall, the iterator in ecx, no argument, plain ret): _Tree::_Decrement of the tree whose element is 0x10 bytes */
void CC_THISCALL S4R_TreeOpaque16_DecrementNode(msvc6::TreeNode<msvc6::Opaque<0x10>> **it)
{
    msvc6::TreeNode<msvc6::Opaque<0x10>> *nil = GAME_VAR(msvc6::TreeNode<msvc6::Opaque<0x10>> *, kTreeNilOf595120);
    msvc6::TreeDecrementNode(it, nil);
    S4R_NO_TAIL_JUMP();
}
