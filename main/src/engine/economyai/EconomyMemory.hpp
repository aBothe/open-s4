/*
 * EconomyMemory.hpp - operator new and operator delete of EconomyAI.dll (the DLL's thunks to its MSVCRT imports, so that
 * blocks are allocated and freed on the heap the DLL's original code uses). The DLL loads at its preferred base 0x19800000.
 */
#ifndef S4R_ECONOMYAI_ECONOMYMEMORY_HPP
#define S4R_ECONOMYAI_ECONOMYMEMORY_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

/* 0x19814828 (cdecl): operator new of the DLL */
inline void *EconomyNew(uint32_t size)
{
    return reinterpret_cast<void *(CC_CDECL *)(uint32_t)>(0x19814828u)(size);
}

/* 0x19814822 (cdecl): operator delete of the DLL */
inline void EconomyDelete(void *block)
{
    reinterpret_cast<void (CC_CDECL *)(void *)>(0x19814822u)(block);
}

} /* namespace engine::economyai */

#endif
