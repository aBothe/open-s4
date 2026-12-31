/*
 * MapGenAllocator.cpp - operator new and delete for the map generator. MSVCRT's operator new was its malloc plus the new
 * handler, so it serves where the original calls malloc.
 */
#include "msvc6.h"
#include "engine/mapgenerator/MapGenAllocator.hpp"

namespace engine {
namespace mapgenerator {

void *MapGenAllocator::Allocate(unsigned size)
{
    return msvc6::OperatorNew(size);
}

void MapGenAllocator::Free(void *block)
{
    msvc6::OperatorDelete(block);
}

void *MapGenAllocator::MallocBytes(unsigned size)
{
    return Allocate(size);
}

} /* namespace mapgenerator */
} /* namespace engine */
