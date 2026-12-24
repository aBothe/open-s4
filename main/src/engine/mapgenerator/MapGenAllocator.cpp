/*
 * MapGenAllocator.cpp - calls the DLL's allocator thunks by their original addresses.
 */
#include "msvc6.h"
#include "engine/mapgenerator/MapGenAllocator.hpp"

namespace engine {
namespace mapgenerator {

namespace {

typedef void *(CC_CDECL *OperatorNewFn)(unsigned);
typedef void(CC_CDECL *FreeWrapperFn)(void *);

const uintptr_t kOperatorNewThunk = 0x1A807CECu;
const uintptr_t kFreeWrapperThunk = 0x1A807CE0u;
/* import slot of malloc: the original does "call dword ptr [0x1A80801C]", so the slot's value is the function */
const uintptr_t kMallocImportSlot = 0x1A80801Cu;

typedef void *(CC_CDECL *MallocFn)(unsigned);

} /* namespace */

void *MapGenAllocator::Allocate(unsigned size)
{
    return reinterpret_cast<OperatorNewFn>(kOperatorNewThunk)(size);
}

void MapGenAllocator::Free(void *block)
{
    reinterpret_cast<FreeWrapperFn>(kFreeWrapperThunk)(block);
}

void *MapGenAllocator::MallocBytes(unsigned size)
{
    const MallocFn malloc_ = *reinterpret_cast<MallocFn *>(kMallocImportSlot);
    return malloc_(size);
}

} /* namespace mapgenerator */
} /* namespace engine */
