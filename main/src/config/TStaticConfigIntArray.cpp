/*
 * TStaticConfigIntArray.cpp - the template TStaticConfigIntArray<N> of S4_Main.exe (see TStaticConfigIntArray.hpp)
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "config/TStaticConfigIntArray.hpp"

/* 0x4F0910: thiscall, six stack arguments, ret 0x18; eax = the object */
config::TStaticConfigIntArray<4> *CC_THISCALL S4R_TStaticConfigIntArray_Construct4(config::TStaticConfigIntArray<4> *self, const char *section,
                                                                              const char *key, int32_t value0, int32_t value1, int32_t value2,
                                                                              int32_t value3)
{
    const int32_t values[4] = {value0, value1, value2, value3};
    auto *const result = ::new (self) config::TStaticConfigIntArray<4>(section, key, values);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B3040: thiscall, ten stack arguments, ret 0x28; eax = the object */
config::TStaticConfigIntArray<8> *CC_THISCALL S4R_TStaticConfigIntArray_Construct(config::TStaticConfigIntArray<8> *self, const char *section,
                                                                             const char *key, int32_t value0, int32_t value1, int32_t value2,
                                                                             int32_t value3, int32_t value4, int32_t value5, int32_t value6,
                                                                             int32_t value7)
{
    const int32_t values[8] = {value0, value1, value2, value3, value4, value5, value6, value7};
    auto *const result = ::new (self) config::TStaticConfigIntArray<8>(section, key, values);
    S4R_NO_TAIL_JUMP();
    return result;
}

config::TStaticConfigIntArray<8> *CC_THISCALL S4R_TStaticConfigIntArray_DeletingDestructor(config::TStaticConfigIntArray<8> *self,
                                                                                    uint8_t flags)
{
    self->~TStaticConfigIntArray();
    if ((flags & 1) != 0)
        game_delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

void *CC_THISCALL S4R_TStaticConfigIntArray_ReturnDataAddress(config::TStaticConfigIntArray<8> *self)
{
    void *const result = self->ArrayAddress();
    S4R_NO_TAIL_JUMP();
    return result;
}
