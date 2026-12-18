/* game/objects/CTree.hpp - a tree of the decorative objects (RTTI CTree, vtable 0x5C2E44), derived from ObjectBase.
   Rebuilt and hooked: the class word of slot 0 (0x412C30, ClassWord), the destructor helper 0x412C60 (Destruct: the vtable
   is set, then the decorative interface's destructor 0x40D800 (CDecoObject::DestructInterface) runs) and the scalar deleting
   destructor of slot 2 (0x412C40, ScalarDeleting; the pool free is the same code as CDecoObject's, 0x412EE0 = 0x40DD40).
   Not rebuilt (still original): the constructor 0x412C70 and the load 0x412D00 (both with an EH frame and stream operators),
   the save of slot 1 (0x412DC0, MSVCP60 stream operators), and the tick and other slots (0x412F20, 0x413230, ...). The class
   has the same member layout as CDecoObject (the interface part at +0x38 to +0x4C), so Destruct reuses CDecoObject's
   destructor on this object by a cast. The class word 0x626CE0 is read from the game global. */
#ifndef S4R_CTREE_HPP
#define S4R_CTREE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"

namespace game::simulation {

class CTree : public ObjectBase {
public:
    /* 0x412C30 (thiscall, no arguments; ret 0): virtual slot 0. The dword at 0x626CE0 (the meaning is not known) */
    int ClassWord();
    /* 0x412C40 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Destruct; with
       bit 0 of the flags the object goes back to the deco pool (CDecoObjects::FreeBlock). Returns the object. */
    CTree *ScalarDeleting(unsigned flags);

    /* 0x413230 (thiscall, one argument; ret 4; virtual slot 6): returns the constant 1 */
    int32_t ReturnOne(int32_t unused);

    /* 0x413280 (thiscall, no arguments; ret 0; virtual slot 15): returns the constant 22 */
    int32_t ReturnTwentyTwo();

    /* 0x413240 (thiscall, one argument: the flag, its low byte; ret 4; virtual slot 28). The lookup CDecoObject::LookupWord0C
       (0x40DA00, the flag as a bool) gives r; w is the word at +0x0C. Returns r when r == w; r when buildOver (+0x44) is
       nonzero; w when the byte flag49 (+0x49) is 1; else 0. The name is a guess. */
    int32_t ResolveWord0C(int32_t flag);
    /* 0x412C60 (thiscall, no arguments; ret 0): sets the vtable to CTree's and runs the decorative interface's destructor */
    void Destruct();
    /* 0x4131A0 (thiscall, one argument, not read; ret 4; virtual slot 8): the tree's per-step update. When flag49 is 3 the
       terrain byte of the object's cell (CellIndex, the terrain pointer at 0x681E0C) is cleared. Then flag49 counts up, byte24
       is zeroed, word26 becomes the sequence job of word0C plus flag49, byte4A the object-frames result of that frame; at flag49 4
       the object registers for the logic update with byte4A - 1, at flag49 9 with task 0x1F. The name is a guess. */
    void AdvanceStage(int32_t unused);
};

}

/* the hook entries (thiscall) */
int CC_THISCALL S4R_CTree_ClassWord(game::simulation::CTree *self);
game::simulation::CTree *CC_THISCALL S4R_CTree_ScalarDeleting(game::simulation::CTree *self, unsigned flags);
int32_t CC_THISCALL S4R_CTree_ReturnOne(game::simulation::CTree *self, int32_t unused);
int32_t CC_THISCALL S4R_CTree_ReturnTwentyTwo(game::simulation::CTree *self);
int32_t CC_THISCALL S4R_CTree_ResolveWord0C(game::simulation::CTree *self, int32_t flag); /* 0x413240 */
void CC_THISCALL S4R_CTree_Destruct(game::simulation::CTree *self);
void CC_THISCALL S4R_CTree_AdvanceStage(game::simulation::CTree *self, int32_t unused); /* 0x4131A0 */

#endif
