/*
 * MapGenAllocator.cpp - MSVCRT's allocation functions, through the DLL's own import slots (main/imports/msvcrt.def). MSVCRT's operator
 * new is its malloc plus the new handler, so it serves where the original calls malloc.
 */
#include "msvc6.h"
#include "engine/mapgenerator/MapGenAllocator.hpp"

namespace engine {
namespace mapgenerator {

void *MapGenAllocator::Allocate(unsigned size)
{
    return reinterpret_cast<void *(CC_CDECL *)(unsigned)>(s4r_slot_crt_new)(size);
}

void MapGenAllocator::Free(void *block)
{
    reinterpret_cast<void(CC_CDECL *)(void *)>(s4r_slot_crt_free)(block);
}

void *MapGenAllocator::MallocBytes(unsigned size)
{
    return Allocate(size);
}

} /* namespace mapgenerator */
} /* namespace engine */
