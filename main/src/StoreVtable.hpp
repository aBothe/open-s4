/* util/StoreVtable.hpp - the base-part vptr store shared by the SetVtableOnly functions.
   A rebuilt SetVtableOnly writes one vptr at offset 0 of its object and does nothing else; kVTable is the vtable address the
   original stores there. Each class keeps its own SetVtableOnly member and its own hook thunk. */
#ifndef S4R_STOREVTABLE_HPP
#define S4R_STOREVTABLE_HPP

#include "msvc6.h"

template <uint32_t kVTable>
inline void StoreVtable(void *self)
{
    *reinterpret_cast<uint32_t *>(self) = kVTable;
}

/* the same store for a vtable address that is not a compile-time constant */
inline void StoreVtable(void *self, const void *vtable)
{
    *reinterpret_cast<uint32_t *>(self) = reinterpret_cast<uint32_t>(vtable);
}

#endif
