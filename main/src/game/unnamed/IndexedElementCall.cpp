/**
 * @file IndexedElementCall.cpp
 * @brief game::unnamed::CallIndexedElement (IndexedElementCall.hpp): table lookup, then one thiscall when the entry is not null.
 */
#include "msvc6.h"
#include "game/unnamed/IndexedElementCall.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/map/CellObjectList.hpp"

namespace {

using ElementMethod = uint32_t(CC_THISCALL *)(void *element, uint32_t secondArgument, uint32_t thirdArgument);


} /* namespace */

namespace game::unnamed {

/* listing: ecx = [this + index * 4 + 0x14]; if ecx == 0 the function returns (eax still holds index); else pushes third and second
 * and calls the method with ecx = element */
uint32_t CallIndexedElement(void *self, uint32_t index, uint32_t secondArgument, uint32_t thirdArgument, uintptr_t calleeAddress)
{
    /* self is the eco sector manager, the elements are its sector slots */
    game::ecosector::CEcoSector *const element = static_cast<game::ecosector::CEcoSectorManager *>(self)->slots[index];
    if (element == nullptr) {
        return index;
    }
    return reinterpret_cast<ElementMethod>(calleeAddress)(element, secondArgument, thirdArgument);
}

} /* namespace game::unnamed */

uint32_t CC_THISCALL S4R_IndexedElementCall_4A0980(void *self, uint32_t index, uint32_t secondArgument, uint32_t thirdArgument)
{
    const uint32_t result = game::unnamed::CallIndexedElement(self, index, secondArgument, thirdArgument, reinterpret_cast<uintptr_t>(&S4R_CEcoSector_Push)); /* 0x49A730 */
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_IndexedElementCall_4A09A0(void *self, uint32_t index, uint32_t secondArgument, uint32_t thirdArgument)
{
    const uint32_t result = game::unnamed::CallIndexedElement(self, index, secondArgument, thirdArgument, reinterpret_cast<uintptr_t>(&S4R_CellListInsertHead)); /* 0x49A9C0 */
    S4R_NO_TAIL_JUMP();
    return result;
}
