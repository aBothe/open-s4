/* util/StaticRegistry.hpp - the function-local static of the object registry (0x59B3D0), a guess: its job is unknown
 * (the registry is filled by the constructor at 0x495E60, vtable 0x5D6AE0, and emptied at shutdown). The static is
 * at 0xA32CF8: a flag byte (built), then the pointer to the vector (+4); the guard byte at 0xA32D00 (bit 0). The
 * vector is a VC6 std::vector of pointers (allocator byte, begin, end, capacity); the sort of it at shutdown
 * (0x59B4C0, ShutdownVector) and its sort helpers (SortInsert, SortMedian, SortPartition, SortLoop, SortUnguarded) and the
 * exit routine (Exit, 0x59B430) are rebuilt; only the vector's clear (0x59B460) stays original. */
#ifndef S4R_STATICREGISTRY_HPP
#define S4R_STATICREGISTRY_HPP

#include "msvc6.h"
#include "msvc6_vector.h"

namespace util {

/* the vector of the registry (0x10 bytes): a std::vector<void *> (msvc6::Vector, msvc6_vector.h) */
typedef msvc6::Vector<void *> PtrVector;

/* the static (8 bytes at 0xA32CF8: built flag, the vector pointer) */
struct RegistryHolder {
    uint8_t    built;     /* +0x00: 1 when the vector was allocated */
    uint8_t    pad[3];
    util::PtrVector *vec;       /* +0x04 */

    /* the static at 0xA32CF8 (the holder of the registry, see S4R_RegistryHolder_Get) */
    static RegistryHolder &Instance() { return GAME_VAR(RegistryHolder, EXE_ADDRESS(0x00A32CF8)); }
    /* the guard byte at 0xA32D00 of the static: bit 0 is set once the vector is created */
    static uint8_t &Guard() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A32D00)); }

    /* 0x59B4C0 (thiscall; ret 0): the shutdown of the registry's vector. Sorts the pointers by the dword at +4 of each
     * object (VC6 std::sort layout, see StaticRegistry.cpp), then calls the virtual slot 0 of every object in that order. */
    static void ShutdownVector(PtrVector *vec);
    /* 0x59B460 (thiscall, no stack arguments; ret 0): the vector's clear. Every element is freed with game_delete, in order
     * (each slot is set to null after its delete), then the buffer (begin) is freed and begin, end and capacity are zeroed. */
    static void ClearVector(PtrVector *vec);

    /* 0x59B430 (cdecl; ret 0): the exit routine. Frees the vector (its clear 0x59B460, then operator delete) when the
     * built flag is set and the vector exists. */
    static void Exit();
    /* 0x59B700 (cdecl; ret 0): insertion sort of the pointers in [first, last), by the key at +4 (descending) */
    static void SortInsert(uint32_t first, uint32_t last);
    /* 0x59B770 (cdecl; ret 0): the median of three element pointers by their keys; returns the chosen pointer in eax */
    static uint32_t SortMedian(uint32_t a, uint32_t b, uint32_t c);
    /* 0x59B7C0 (cdecl; ret 0): partition of [first, last) round the pivot element; returns the cut (left scan position) */
    static uint32_t SortPartition(uint32_t first, uint32_t last, uint32_t pivot);
    /* 0x59B5D0 (cdecl; ret 0): introsort loop of [first, last). ctx is passed on to the recursion, depth is always 0 */
    static void SortLoop(uint32_t first, uint32_t last, uint32_t ctx, uint32_t depth);
    /* 0x59B6C0 (cdecl; ret 0): unguarded insertion of value at the slot pos (moves larger keys up one slot) */
    static void SortUnguarded(uint32_t pos, uint32_t value);
};

static_assert(sizeof(util::PtrVector) == 0x10, "util::PtrVector");
static_assert(__builtin_offsetof(util::RegistryHolder, vec) == 0x04, "util::RegistryHolder::vec");

}

namespace util {
/* 0x59B3D0: the static, created on the first call (the vector is allocated and an exit routine is registered) */
void *CC_CDECL S4R_RegistryHolder_Get();
/* 0x59B4C0 (thiscall, ret 0): RegistryHolder::ShutdownVector, the vector is the object (ecx) */
void CC_THISCALL S4R_RegistryHolder_ShutdownVector(void *vec);
/* 0x59B460 (thiscall, ret 0): RegistryHolder::ClearVector, the vector is the object (ecx) */
void CC_THISCALL S4R_RegistryHolder_ClearVector(void *vec);
/* 0x59B430 (cdecl, ret 0): the exit routine (RegistryHolder::Exit) */
void CC_CDECL S4R_RegistryHolder_Exit();
/* 0x59B700 (cdecl, ret 0): RegistryHolder::SortInsert */
void CC_CDECL S4R_RegistryHolder_SortInsert(uint32_t first, uint32_t last);
/* 0x59B770 (cdecl, ret 0): RegistryHolder::SortMedian, the chosen pointer in eax */
uint32_t CC_CDECL S4R_RegistryHolder_SortMedian(uint32_t a, uint32_t b, uint32_t c);
/* 0x59B7C0 (cdecl, ret 0): RegistryHolder::SortPartition, the cut in eax */
uint32_t CC_CDECL S4R_RegistryHolder_SortPartition(uint32_t first, uint32_t last, uint32_t pivot);
/* 0x59B5D0 (cdecl, ret 0): RegistryHolder::SortLoop */
void CC_CDECL S4R_RegistryHolder_SortLoop(uint32_t first, uint32_t last, uint32_t ctx, uint32_t depth);
/* 0x59B6C0 (cdecl, ret 0): RegistryHolder::SortUnguarded */
void CC_CDECL S4R_RegistryHolder_SortUnguarded(uint32_t pos, uint32_t value);
}

#endif
