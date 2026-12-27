/* game/unnamed/EmptyVectorRecords.cpp - the empty vector constructors of EmptyVectorRecords.hpp */
#include "s4.h"
#include "msvc6_vector.h"
#include "game/unnamed/EmptyVectorRecords.hpp"

namespace {

constexpr uintptr_t kNineVectorsOffset = 0x2C0;
constexpr uint32_t kNineVectorCount = 9;
constexpr uintptr_t kVectorStride = 0x10;

/* the allocator byte (written as 0, see the header), then first, last and end are null */
void ConstructEmptyVector(msvc6::Vector<uint8_t> *vector)
{
    vector->alloc = 0;
    vector->first = nullptr;
    vector->last = nullptr;
    vector->end = nullptr;
}

} /* namespace */

void *CC_THISCALL S4R_EmptyVector_Construct49FDD0(void *self)
{
    ConstructEmptyVector(static_cast<msvc6::Vector<uint8_t> *>(self));
    S4R_NO_TAIL_JUMP();
    return nullptr;
}

void *CC_THISCALL S4R_NineEmptyVectors_Construct4206B0(void *self)
{
    uint8_t *const base = static_cast<uint8_t *>(self) + kNineVectorsOffset;
    for (uint32_t index = 0; index < kNineVectorCount; ++index) {
        ConstructEmptyVector(reinterpret_cast<msvc6::Vector<uint8_t> *>(base + index * kVectorStride));
    }
    S4R_NO_TAIL_JUMP();
    return self;
}
