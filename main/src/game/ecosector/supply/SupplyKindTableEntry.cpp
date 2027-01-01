/**
 * @file SupplyKindTableEntry.cpp
 * @brief SupplyKindTableEntry
 * @details
 *   `Construct` (0x48C9C0, hook): the pair of a key and a copy of a CSupplyKindMap. Boundary: the tree internals of the copy (see `CSupplyKindMap.cpp`).
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/ecosector/supply/SupplyKindTableEntry.hpp"

namespace game::ecosector::supply {

/* 0x48C9C0: the key, then the inlined copy constructor: compare, alloc and multi bytes, a new header, the elements */
SupplyKindTableEntry *SupplyKindTableEntry::Construct(const int *kindIn, const CSupplyKindMap *source)
{
    kind = *kindIn;
    priorities.map.compare = source->map.compare;
    priorities.map.alloc = source->map.alloc;
    priorities.map.multi = source->map.multi;
    priorities.InitHeader();
    priorities.CopyElements(*source);
    return this;
}

/* 0x48C7D0 (thiscall, no arguments; ret 0): the destructor body. The steps are CSupplyKindMap::Destroy's on priorities
   (erase every element, free the header, release the shared nil node with the _Lockit). The original's SEH-free body has the
   same bug as Destroy: the size test is followed by a compare of two copies of the same value, so the empty-tree branch is
   never taken (see CSupplyKindMap.cpp). The original's call of 0x48CE00 (begin) is left out: it writes only a dead local. */
void SupplyKindTableEntry::DestroyBody()
{
    priorities.Destroy();
}

/* 0x48ED60 (thiscall, one stack argument: the flags; ret 4; eax = this): the destructor body (DestroyBody), then operator delete
   of the entry when bit 0 of flags is set. */
SupplyKindTableEntry *SupplyKindTableEntry::DeletingDestructor(uint32_t flags)
{
    DestroyBody();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x48EB80 (cdecl, two arguments; ret 0): the copy of an entry into dst (the copy constructor's body: the same steps as Construct,
   the key copied from src). A null dst is skipped. The original's SEH frame (it unwinds a partly built map) is not reproduced:
   nothing in the body catches. */
void SupplyKindTableEntry::CopyEntry(SupplyKindTableEntry *dst, const SupplyKindTableEntry *src)
{
    if (dst == nullptr)
        return;
    dst->kind = src->kind;
    dst->priorities.map.compare = src->priorities.map.compare;
    dst->priorities.map.alloc = src->priorities.map.alloc;
    dst->priorities.map.multi = src->priorities.map.multi;
    dst->priorities.InitHeader();
    dst->priorities.CopyElements(src->priorities);
}

}

game::ecosector::supply::SupplyKindTableEntry *CC_THISCALL S4R_SupplyKindTableEntry_Construct(game::ecosector::supply::SupplyKindTableEntry *self,
                                                                                      const int *kind,
                                                                                      const game::ecosector::supply::CSupplyKindMap *source)
{
    return self->Construct(kind, source);
}

void CC_THISCALL S4R_SupplyKindTableEntry_DestroyBody(game::ecosector::supply::SupplyKindTableEntry *self)
{
    self->DestroyBody();
    S4R_NO_TAIL_JUMP();
}

game::ecosector::supply::SupplyKindTableEntry *CC_THISCALL S4R_SupplyKindTableEntry_DeletingDestructor(
    game::ecosector::supply::SupplyKindTableEntry *self, uint32_t flags)
{
    game::ecosector::supply::SupplyKindTableEntry *r = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_CDECL S4R_SupplyKindTableEntry_CopyEntry(game::ecosector::supply::SupplyKindTableEntry *dst,
                                                 const game::ecosector::supply::SupplyKindTableEntry *src)
{
    game::ecosector::supply::SupplyKindTableEntry::CopyEntry(dst, src);
    S4R_NO_TAIL_JUMP();
}
