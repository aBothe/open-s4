/**
 * @file StaticRegistry.cpp
 * @brief util (RegistryHolder, PtrVector: guesses)
 * @details
 *   `src/util/StaticRegistry.cpp` / `.hpp`
 *   the function-local static of the object registry (getter 0x59B3D0): the first call allocates the vector, sets the guard bit and registers the exit routine (RegistryHolder::Exit, 0x59B430). The shutdown sort of the vector (0x59B4C0, RegistryHolder::ShutdownVector) and its VC6 sort helpers (0x59B700 SortInsert, 0x59B770 SortMedian, 0x59B7C0 SortPartition, 0x59B5D0 SortLoop, 0x59B6C0 SortUnguarded) are rebuilt. Checked: read against the listing only (not run).
 */

/*
 * StaticRegistry.cpp - the function-local static of the object registry (util/StaticRegistry.hpp): 0x59B3D0.
 * The guard byte (bit 0) makes the creation run once; the exit routine (RegistryHolder::Exit) destroys the vector.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "util/StaticRegistry.hpp"
#include "msvc6_crt.h"

using util::PtrVector;
using util::RegistryHolder;

namespace util {

/* 0x59B3D0 - the static's address; the first call creates the vector (game_new of 0x10 bytes) and registers the exit routine.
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
        game_atexit(S4R_RegistryHolder_Exit);
    }
    return h;
}

namespace {

typedef uint32_t Addr;

inline Addr LoadAddr(Addr at)
{
    return *reinterpret_cast<const Addr *>(static_cast<uintptr_t>(at));
}

inline void StoreAddr(Addr at, Addr value)
{
    *reinterpret_cast<Addr *>(static_cast<uintptr_t>(at)) = value;
}

/* the signed key at +4 of the object the pointer names (the sort compares it with jg/jle) */
inline int32_t KeyOf(Addr object)
{
    return static_cast<int32_t>(LoadAddr(object + 4));
}

}

/* 0x59B430 (cdecl; ret 0): the exit routine. When the built flag (+0) is set and the vector exists, the vector is cleared
 * (0x59B460) and freed with operator delete (game_delete). */
void RegistryHolder::Exit()
{
    RegistryHolder &h = Instance();
    if (h.built == 0)
        return;
    PtrVector *vec = h.vec;
    if (vec == NULL)
        return;
    RegistryHolder::ClearVector(vec);
    game_delete(static_cast<void *>(vec));
}

/* 0x59B460 (thiscall, no stack arguments; ret 0). The loop frees the element at index i (the count is (last - first) / 4 as a
 * signed value, compared unsigned), stores null in its slot, and goes on; the buffer is freed after the loop, also when it is
 * null (the original calls operator delete with null). Then the three words are zeroed. The original's eax at the ret is not
 * reproduced (void). */
void RegistryHolder::ClearVector(PtrVector *vec)
{
    for (uint32_t i = 0;; ++i) {
        const uintptr_t begin = reinterpret_cast<uintptr_t>(vec->first);
        if (begin == 0)
            break;
        const uint32_t count = static_cast<uint32_t>(static_cast<int32_t>(reinterpret_cast<uintptr_t>(vec->last) - begin) >> 2);
        if (i >= count)
            break;
        void *element = vec->first[i];
        game_delete(element);
        vec->first[i] = nullptr;
    }
    game_delete(static_cast<void *>(vec->first));
    vec->first = nullptr;
    vec->last = nullptr;
    vec->end = nullptr;
}

/* 0x59B700 (cdecl; ret 0): insertion sort of [first, last) by the key at +4, descending. A value larger than the first
 * element goes to the front; otherwise it moves down past the smaller keys. */
void RegistryHolder::SortInsert(uint32_t first, uint32_t last)
{
    if (first == last)
        return;
    Addr it = first + 4;
    if (it == last)
        return;

    for (; it != last; it += 4) {
        const Addr value = LoadAddr(it);
        if (KeyOf(value) > KeyOf(LoadAddr(first))) {
            /* the value is the largest: [first, it) moves up one slot, the value takes the first */
            for (Addr p = it; p != first; p -= 4)
                StoreAddr(p, LoadAddr(p - 4));
            StoreAddr(first, value);
        } else {
            Addr pos   = it;        /* edx: the slot being filled */
            Addr probe = it - 4;    /* eax */
            Addr prev  = LoadAddr(probe);   /* ecx */
            if (KeyOf(value) > KeyOf(prev)) {
                do {
                    StoreAddr(pos, prev);
                    prev  = LoadAddr(probe - 4);
                    pos   = probe;
                    probe -= 4;
                } while (KeyOf(value) > KeyOf(prev));
            }
            StoreAddr(pos, value);
        }
    }
}

/* 0x59B770 (cdecl; ret 0): the median of the three element pointers a, b, c by their keys. */
uint32_t RegistryHolder::SortMedian(uint32_t a, uint32_t b, uint32_t c)
{
    const int32_t ka = KeyOf(a);
    const int32_t kb = KeyOf(b);
    const int32_t kc = KeyOf(c);
    if (ka > kb) {
        if (kb > kc)
            return b;
        if (ka > kc)
            return c;
        return a;
    }
    if (ka > kc)
        return a;
    if (kb > kc)
        return c;
    return b;
}

/* 0x59B7C0 (cdecl; ret 0): partition of [first, last) round the pivot element. The left scan stops at a key <= the pivot's,
 * the right scan at a key >= it; the pairs are swapped until the scans cross. Returns the left position (the cut). */
uint32_t RegistryHolder::SortPartition(uint32_t first, uint32_t last, uint32_t pivot)
{
    Addr left  = first;     /* eax */
    Addr right = last;      /* ecx */
    for (;;) {
        const int32_t pk = KeyOf(pivot);
        while (KeyOf(LoadAddr(left)) > pk)
            left += 4;
        do {
            right -= 4;
        } while (pk > KeyOf(LoadAddr(right)));
        if (right <= left)      /* unsigned: jbe */
            return left;
        const Addr tmp = LoadAddr(left);
        StoreAddr(left, LoadAddr(right));
        StoreAddr(right, tmp);
        left += 4;
    }
}

/* 0x59B5D0 (cdecl; ret 0): introsort loop of [first, last). Ranges of at most 0x40 bytes are left to the caller's insertion
 * sort. The median of the first, middle and last pointer is the pivot; the smaller side is recursed, the larger one is
 * looped over. The third argument is only passed on to the recursion; the fourth is always 0 and not read. */
void RegistryHolder::SortLoop(uint32_t first, uint32_t last, uint32_t ctx, uint32_t depth)
{
    (void)depth;
    while (static_cast<int32_t>((last - first) & ~static_cast<Addr>(3)) > 0x40) {
        /* the middle pointer: index n / 2 of the n pointers (cdq corrects negative counts) */
        int32_t n = static_cast<int32_t>(last - first) >> 2;
        if (n < 0)
            n += 1;
        const int32_t half = n >> 1;

        const Addr pivot = SortMedian(LoadAddr(first), LoadAddr(first + static_cast<Addr>(half) * 4), LoadAddr(last - 4));
        const Addr cut   = SortPartition(first, last, pivot);

        const int32_t right = static_cast<int32_t>((last - cut) & ~static_cast<Addr>(3));
        const int32_t left  = static_cast<int32_t>((cut - first) & ~static_cast<Addr>(3));
        if (right > left) {
            SortLoop(first, cut, ctx, 0);   /* the smaller left part is recursed */
            first = cut;
        } else {
            SortLoop(cut, last, ctx, 0);    /* the smaller right part is recursed */
            last = cut;
        }
    }
}

/* 0x59B6C0 (cdecl; ret 0): unguarded insertion of value at the slot pos. The slots before pos are moved up while their
 * key is smaller than the value's (the caller guarantees a stop before the start of the range). */
void RegistryHolder::SortUnguarded(uint32_t pos, uint32_t value)
{
    Addr slot  = pos;           /* edx */
    Addr probe = pos - 4;       /* eax */
    Addr prev  = LoadAddr(probe);   /* ecx */
    if (KeyOf(value) > KeyOf(prev)) {
        do {
            StoreAddr(slot, prev);
            prev  = LoadAddr(probe - 4);
            slot  = probe;
            probe -= 4;
        } while (KeyOf(value) > KeyOf(prev));
    }
    StoreAddr(slot, value);
}

/* 0x59B4C0 (thiscall; ret 0): RegistryHolder::ShutdownVector. The pointers are sorted by the dword at +4 of each object; a
 * range of at most 0x40 bytes (16 pointers, the low two bits of the byte count masked) is sorted by one insertion sort. */
void RegistryHolder::ShutdownVector(PtrVector *self)
{
    const Addr origFirst = static_cast<Addr>(reinterpret_cast<uintptr_t>(self->first));  /* [this+4] */
    const Addr origLast  = static_cast<Addr>(reinterpret_cast<uintptr_t>(self->last));   /* [this+8] */
    const Addr thisAddr  = static_cast<Addr>(reinterpret_cast<uintptr_t>(self));

    if ((static_cast<int32_t>(origLast - origFirst) & ~3) <= 0x40) {
        SortInsert(origFirst, origLast);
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
            const Addr pivot    = SortMedian(firstVal, mid, lastVal);

            const Addr cut = SortPartition(cur, hi, pivot);   /* ebx */

            const int32_t right = static_cast<int32_t>((hi - cut) & ~static_cast<Addr>(3));
            const int32_t left  = static_cast<int32_t>((cut - cur) & ~static_cast<Addr>(3));
            if (right > left) {
                SortLoop(cur, cut, thisAddr, 0);    /* the smaller left part is recursed */
                cur = cut;
            } else {
                SortLoop(cut, hi, thisAddr, 0);     /* the smaller right part is recursed */
                hi = cut;
            }

            if ((static_cast<int32_t>(hi - cur) & ~3) <= 0x40)
                break;
        }

        /* the original restores the entry range here: the final insertion sort runs over all of it */
        SortInsert(origFirst, origFirst + 0x40);
        for (Addr p = origFirst + 0x40; p != origLast; p += 4)
            SortUnguarded(p, LoadAddr(p));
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

/* 0x59B460 as a hook: the vector is the object (ecx) */
void CC_THISCALL S4R_RegistryHolder_ClearVector(void *vec)
{
    RegistryHolder::ClearVector(static_cast<PtrVector *>(vec));
    S4R_NO_TAIL_JUMP();
}

/* hooks of the exit routine and the sort helpers: the original calling conventions (cdecl, ret 0) */
void CC_CDECL S4R_RegistryHolder_Exit()
{
    RegistryHolder::Exit();
}

void CC_CDECL S4R_RegistryHolder_SortInsert(uint32_t first, uint32_t last)
{
    RegistryHolder::SortInsert(first, last);
}

uint32_t CC_CDECL S4R_RegistryHolder_SortMedian(uint32_t a, uint32_t b, uint32_t c)
{
    return RegistryHolder::SortMedian(a, b, c);
}

uint32_t CC_CDECL S4R_RegistryHolder_SortPartition(uint32_t first, uint32_t last, uint32_t pivot)
{
    return RegistryHolder::SortPartition(first, last, pivot);
}

void CC_CDECL S4R_RegistryHolder_SortLoop(uint32_t first, uint32_t last, uint32_t ctx, uint32_t depth)
{
    RegistryHolder::SortLoop(first, last, ctx, depth);
}

void CC_CDECL S4R_RegistryHolder_SortUnguarded(uint32_t pos, uint32_t value)
{
    RegistryHolder::SortUnguarded(pos, value);
}

}
