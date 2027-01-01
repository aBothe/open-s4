/**
 * @file CountedHandle.cpp
 * @brief S4R_CountedHandle_Release (0x589AC0), see CountedHandle.hpp.
 */
#include "msvc6.h"
#include "game/CountedHandle.hpp"
#include "msvc6_runtime.hpp"

void *CC_THISCALL S4R_CountedHandle_Release(game::CountedHandle *self, uint8_t flags)
{
    if (self->data != nullptr) {
        uint8_t *count = self->data - 1;
        uint8_t value = *count;
        if (value == 0 || value == 0xFF) {
            /* operator delete of the block, which starts at the count byte */
            msvc6::OperatorDelete(count);
        } else {
            *count = static_cast<uint8_t>(value - 1);
        }
    }
    self->data = nullptr;
    self->extra8 = 0;
    self->extraC = 0;
    if (flags & 1) {
        msvc6::OperatorDelete(self);
    }
    return self;
}
