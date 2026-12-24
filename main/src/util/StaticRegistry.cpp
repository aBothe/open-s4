/**
 * @file StaticRegistry.cpp
 * @brief util (RegistryHolder, PtrVector: guesses)
 * @details
 *   `src/util/StaticRegistry.cpp` / `.hpp`
 *   the function-local static of the object registry (getter 0x59B3D0): the first call allocates the vector, sets the guard bit and registers the original exit routine (0x59B430). The shutdown sort of the vector (0x59B4C0, RegistryHolder::ShutdownVector) is rebuilt; its VC6 sort helpers (0x59B700, 0x59B770, 0x59B7C0, 0x59B5D0, 0x59B6C0) stay original. Checked: read against the listing only (not run).
 */

/*
 * StaticRegistry.cpp - the function-local static of the object registry (util/StaticRegistry.hpp): 0x59B3D0.
 * The guard byte (bit 0) makes the creation run once; the exit routine 0x59B430 (original) destroys the vector.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "util/StaticRegistry.hpp"

using util::PtrVector;
using util::RegistryHolder;

namespace util {

#define REGISTRY_EXIT      ((void (CC_CDECL *)(void))0x0059B430) /* the original exit routine (sort, delete, flag) */

/* 0x59B3D0 - the static's address; the first call creates the vector (game_new of 0x10 bytes) and registers REGISTRY_EXIT.
 * The original writes the vector's allocator byte from an unset stack slot: it has no meaning and is zero here. */
void *CC_CDECL S4R_RegistryHolder_Get()
{
    RegistryHolder *h = &RegistryHolder::Instance();
    if (!(RegistryHolder::Guard() & 1)) {
        RegistryHolder::Guard() |= 1;
        PtrVector *v = util::Alloc<PtrVector>();
        if (v) {
            v->alloc = 0;
            v->first = NULL;
            v->last  = NULL;
            v->end   = NULL;
        }
        h->built = (v != NULL);
        h->vec   = v;
        game_atexit(REGISTRY_EXIT);
    }
    return h;
}

/* The shutdown sort of the vector (0x59B4C0, thiscall, ret 0). It is VC6's std::sort over pointers, with the key at +4 of
 * each object: an introsort loop (median of three by 0x59B770, partition 0x59B7C0, recursion 0x59B5D0 on the smaller part),
 * then the insertion sort 0x59B700 of the first 16 pointers and the unguarded insertion 0x59B6C0 of the rest. The helpers stay
 * original and are called by their addresses with the arguments the listing pushes (the vector's address stands in for the
 * empty comparison object).
 * After the sort, the virtual slot 0 of every object is called in the sorted order (the exit routine 0x59B430 frees them). */
namespace {

typedef uint32_t Addr;

#define REG_SORT_INSERT     ((void (CC_CDECL *)(Addr, Addr, Addr, Addr))0x0059B700)          /* insertion sort of [first, last) */
#define REG_SORT_MEDIAN     ((Addr (CC_CDECL *)(Addr, Addr, Addr, Addr))0x0059B770)    /* median of three element values */
#define REG_SORT_PARTITION  ((Addr (CC_CDECL *)(Addr, Addr, Addr, Addr))0x0059B7C0)    /* partition of [first, last) round a pivot: the cut */
#define REG_SORT_LOOP       ((void (CC_CDECL *)(Addr, Addr, Addr, Addr))0x0059B5D0) /* introsort loop of [first, last) (4th argument 0) */
#define REG_SORT_UNGUARDED  ((void (CC_CDECL *)(Addr, Addr, Addr))0x0059B6C0)    /* unguarded insertion of the value at the position */

inline Addr LoadAddr(Addr at)
{
    return *reinterpret_cast<const Addr *>(static_cast<uintptr_t>(at));
}

}

/* 0x59B4C0 (thiscall; ret 0): RegistryHolder::ShutdownVector. The pointers are sorted by the dword at +4 of each object; a
 * range of at most 0x40 bytes (16 pointers, the low two bits of the byte count masked) is sorted by one insertion sort. */
void RegistryHolder::ShutdownVector(PtrVector *self)
{
    const Addr origFirst = static_cast<Addr>(reinterpret_cast<uintptr_t>(self->first));  /* [this+4] */
    const Addr origLast  = static_cast<Addr>(reinterpret_cast<uintptr_t>(self->last));   /* [this+8] */
    const Addr thisAddr  = static_cast<Addr>(reinterpret_cast<uintptr_t>(self));

    if ((static_cast<int32_t>(origLast - origFirst) & ~3) <= 0x40) {
        REG_SORT_INSERT(origFirst, origLast, thisAddr, 0);
    } else {
        Addr cur = origFirst;   /* esi */
        Addr hi  = origLast;    /* edi */
        for (;;) {
            /* the middle pointer: index n / 2 of the n pointers (cdq corrects negative counts) */
            int32_t n = static_cast<int32_t>(hi - cur) >> 2;
            if (n < 0)
                n += 1;
            const int32_t half = n >> 1;

            const Addr firstVal = LoadAddr(cur);
            const Addr mid      = LoadAddr(cur + static_cast<Addr>(half) * 4);
            const Addr lastVal  = LoadAddr(hi - 4);
            const Addr pivot    = REG_SORT_MEDIAN(firstVal, mid, lastVal, thisAddr);

            const Addr cut = REG_SORT_PARTITION(cur, hi, pivot, thisAddr);   /* ebx */

            const int32_t right = static_cast<int32_t>((hi - cut) & ~static_cast<Addr>(3));
            const int32_t left  = static_cast<int32_t>((cut - cur) & ~static_cast<Addr>(3));
            if (right > left) {
                REG_SORT_LOOP(cur, cut, thisAddr, 0);   /* the smaller left part is recursed */
                cur = cut;
            } else {
                REG_SORT_LOOP(cut, hi, thisAddr, 0);    /* the smaller right part is recursed */
                hi = cut;
            }

            if ((static_cast<int32_t>(hi - cur) & ~3) <= 0x40)
                break;
        }

        /* the original restores the entry range here: the final insertion sort runs over all of it */
        REG_SORT_INSERT(origFirst, origFirst + 0x40, thisAddr, 0);
        for (Addr p = origFirst + 0x40; p != origLast; p += 4)
            REG_SORT_UNGUARDED(p, LoadAddr(p), thisAddr);
    }

    /* the virtual slot 0 of each object in the sorted order (the vector is read again for every object) */
    for (uint32_t i = 0;; ++i) {
        const Addr begin = static_cast<Addr>(reinterpret_cast<uintptr_t>(self->first));
        if (begin == 0)
            break;
        const int32_t count = static_cast<int32_t>(static_cast<Addr>(reinterpret_cast<uintptr_t>(self->last)) - begin) >> 2;
        if (i >= static_cast<uint32_t>(count))
            break;
        const Addr obj  = LoadAddr(begin + i * 4);
        const Addr vtbl = LoadAddr(obj);
        const Addr slot0 = LoadAddr(vtbl);
        ((void (CC_THISCALL *)(void *))static_cast<uintptr_t>(slot0))(reinterpret_cast<void *>(static_cast<uintptr_t>(obj)));
    }
}

/* 0x59B4C0 as a hook: the vector is the object (ecx) */
void CC_THISCALL S4R_RegistryHolder_ShutdownVector(void *vec)
{
    RegistryHolder::ShutdownVector(static_cast<PtrVector *>(vec));
}

}
