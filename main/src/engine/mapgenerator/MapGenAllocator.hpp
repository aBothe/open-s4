/*
 * MapGenAllocator.hpp - the allocation helpers of MapGenerator.dll (image base 0x1A800000). MSVCRT's operator new and free are
 * called through this DLL's own import slots, so the memory is on the same heap as in the original.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENALLOCATOR_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENALLOCATOR_HPP

namespace engine {
namespace mapgenerator {

class MapGenAllocator {
public:
    /* 0x1A807CEC: MSVCRT's operator new */
    static void *Allocate(unsigned size);
    /* 0x1A807CE0: MSVCRT's free */
    static void Free(void *block);
    /* the original's malloc call (no NULL check): the same MSVCRT heap, taken with operator new */
    static void *MallocBytes(unsigned size);
};

} /* namespace mapgenerator */
} /* namespace engine */

#endif
