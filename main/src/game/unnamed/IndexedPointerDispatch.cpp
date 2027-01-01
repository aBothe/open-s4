/**
 * @file IndexedPointerDispatch.cpp
 * @brief S4R_IndexedPointerDispatch_4A1890 (IndexedPointerDispatch.hpp): table lookup, then a three-argument thiscall when not null.
 */
#include "game/ecosector/CEcoSectorManager.hpp"
#include "msvc6.h"
#include "game/unnamed/IndexedPointerDispatch.hpp"
#include "game/ecosector/CEcoSector.hpp"

namespace {

using DispatchMethod = uint32_t(CC_THISCALL *)(void *element, uint32_t firstArgument, uint32_t secondArgument, uint32_t fourthArgument);

const uintptr_t kDispatchTableAddress = reinterpret_cast<uintptr_t>(game::ecosector::CEcoSectorManager::Instance().slots);
const auto kDispatchMethodAddress = &S4R_CEcoSector_ChangeSupplyPriority; /* 0x49CC90 */

} /* namespace */

/* 0x4A1890 (cdecl; plain ret): ecx = [0x7798A4 + index * 4]; if ecx == 0 return index (eax); else the callee receives the first,
 * second and fourth stack arguments in that order (the listing pushes fourth, second, first) */
uint32_t CC_CDECL S4R_IndexedPointerDispatch_4A1890(uint32_t firstArgument, uint32_t secondArgument, uint32_t index, uint32_t fourthArgument)
{
    const uint32_t element = reinterpret_cast<const uint32_t *>(kDispatchTableAddress)[index];
    if (element == 0) {
        S4R_NO_TAIL_JUMP();
        return index;
    }
    const uint32_t result = reinterpret_cast<DispatchMethod>(reinterpret_cast<void *>(kDispatchMethodAddress))(reinterpret_cast<void *>(element), firstArgument,
                                                                                    secondArgument, fourthArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}
