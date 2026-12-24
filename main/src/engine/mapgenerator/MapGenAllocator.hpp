/*
 * MapGenAllocator.hpp - the allocation helpers of MapGenerator.dll (image base 0x1A800000). The DLL's own thunks are called,
 * so the memory comes from and goes to the same heap as the original code.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENALLOCATOR_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENALLOCATOR_HPP

namespace engine {
namespace mapgenerator {

class MapGenAllocator {
public:
    /* 0x1A807CEC: jmp [0x1A808018] = ??2@YAPAXI@Z (operator new, cdecl) */
    static void *Allocate(unsigned size);
    /* 0x1A807CE0: push arg; call 0x1A807D50 = jmp [0x1A808000] free (cdecl) */
    static void Free(void *block);
    /* the DLL's malloc, called through its import slot 0x1A80801C (cdecl, no NULL check, as the original) */
    static void *MallocBytes(unsigned size);
};

} /* namespace mapgenerator */
} /* namespace engine */

#endif
