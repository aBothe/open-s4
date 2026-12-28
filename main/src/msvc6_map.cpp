/* msvc6_map.cpp - thunks of the VC6 _Tree (msvc6_map.h). */
#include "msvc6_map.h"

namespace {

/* the nil node of the tree of 0x595120 is the pointer stored at 0x00A32B64; the owner of that tree is not known yet */
msvc6::TreeNode<msvc6::Opaque<0x10>> *&TreeNilOf595120()
{
    return GAME_VAR(msvc6::TreeNode<msvc6::Opaque<0x10>> *, EXE_ADDRESS(0x00A32B64));
}

}

/* 0x595120 (thiscall, the iterator in ecx, no argument, plain ret): _Tree::_Decrement of the tree whose element is 0x10 bytes */
void CC_THISCALL S4R_TreeOpaque16_DecrementNode(msvc6::TreeNode<msvc6::Opaque<0x10>> **it)
{
    msvc6::TreeDecrementNode(it, TreeNilOf595120());
    S4R_NO_TAIL_JUMP();
}
