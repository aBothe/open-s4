/* util/StaticRegistry.hpp - the function-local static of the object registry (0x59B3D0), a guess: its job is unknown
 * (the registry is filled by the constructor at 0x495E60, vtable 0x5D6AE0, and emptied at shutdown). The static is
 * at 0xA32CF8: a flag byte (built), then the pointer to the vector (+4); the guard byte at 0xA32D00 (bit 0). The
 * vector is a VC6 std::vector of pointers (allocator byte, begin, end, capacity); the sort of it at shutdown
 * (0x59B4C0) is still original. The destructor run at exit (0x59B430) is original too. */
#ifndef S4R_STATICREGISTRY_HPP
#define S4R_STATICREGISTRY_HPP

#include "msvc6.h"

namespace util {

/* the vector of the registry (0x10 bytes) */
struct PtrVector {
    uint8_t  allocator;   /* +0x00: VC6 allocator byte (empty class) */
    void   **begin;       /* +0x04 */
    void   **end;         /* +0x08 */
    void   **capacity;    /* +0x0C */
};

/* the static (8 bytes at 0xA32CF8: built flag, the vector pointer) */
struct RegistryHolder {
    uint8_t    built;     /* +0x00: 1 when the vector was allocated */
    uint8_t    pad[3];
    util::PtrVector *vec;       /* +0x04 */
};

static_assert(sizeof(util::PtrVector) == 0x10, "util::PtrVector");
static_assert(__builtin_offsetof(util::RegistryHolder, vec) == 0x04, "util::RegistryHolder::vec");

}

namespace util {
/* 0x59B3D0: the static, created on the first call (the vector is allocated and an exit routine is registered) */
void *CC_CDECL S4R_RegistryHolder_Get();
}

#endif
