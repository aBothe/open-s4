/* util/StaticRegistry.hpp - the function-local static of the object registry (0x59B3D0), a guess: its job is unknown
 * (the registry is filled by the constructor at 0x495E60, vtable 0x5D6AE0, and emptied at shutdown). The static is
 * at 0xA32CF8: a flag byte (built), then the pointer to the vector (+4); the guard byte at 0xA32D00 (bit 0). The
 * vector is a VC6 std::vector of pointers (allocator byte, begin, end, capacity); the sort of it at shutdown
 * (0x59B4C0, ShutdownVector) is rebuilt; its sort helpers are original. The destructor run at exit (0x59B430) is original too. */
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
    static RegistryHolder &Instance() { return GAME_VAR(RegistryHolder, 0x00A32CF8); }
    /* the guard byte at 0xA32D00 of the static: bit 0 is set once the vector is created */
    static uint8_t &Guard() { return GAME_VAR(uint8_t, 0x00A32D00); }

    /* 0x59B4C0 (thiscall; ret 0): the shutdown of the registry's vector. Sorts the pointers by the dword at +4 of each
     * object (VC6 std::sort layout, see StaticRegistry.cpp), then calls the virtual slot 0 of every object in that order. */
    static void ShutdownVector(PtrVector *vec);
};

static_assert(sizeof(util::PtrVector) == 0x10, "util::PtrVector");
static_assert(__builtin_offsetof(util::RegistryHolder, vec) == 0x04, "util::RegistryHolder::vec");

}

namespace util {
/* 0x59B3D0: the static, created on the first call (the vector is allocated and an exit routine is registered) */
void *CC_CDECL S4R_RegistryHolder_Get();
/* 0x59B4C0 (thiscall, ret 0): RegistryHolder::ShutdownVector, the vector is the object (ecx) */
void CC_THISCALL S4R_RegistryHolder_ShutdownVector(void *vec);
}

#endif
