/* config/TStaticConfigIntArray.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_TSTATICCONFIGINTARRAY_HPP
#define S4R_TSTATICCONFIGINTARRAY_HPP

#include "msvc6.h"
#include "config/CConfigVar.hpp"

/* The template TStaticConfigIntArray<N> of S4_Main.exe (RTTI ".?AV?$TStaticConfigIntArray@$07@@", "@$05@" and "@$03@"): a
 * configuration variable that holds N ints at +8. */
namespace config {
template <int N> class TStaticConfigIntArray final : public CConfigVar {
public:
    /* 0x4B3040 (N = 8) and 0x4F0910 (N = 4): the base registers the variable with the kind 2 and the count, then the values
       are copied */
    TStaticConfigIntArray(const char *section, const char *key, const int32_t (&values)[N]) : CConfigVar(section, key, 2, N)
    {
        for (int i = 0; i < N; ++i)
            m_values[i] = values[i];
    }
    /* slots 3 and 4: 0x4B7960 / 0x4B7950 (N = 8), 0x48C360 / 0x48C350 (6), 0x4F0C80 / 0x4F0C70 (4) */
    int32_t *ArrayStart() override { return m_values; }
    int32_t *ArrayAddress() override { return m_values; }
    /* slot 9 (0x4B30A0, 0x48B410, 0x4F0950) */
    ~TStaticConfigIntArray() override {}

    int32_t m_values[N];
};
}

/* hook thunks of the members above (file scope) */
/* the deleting destructor and the address getter are one body for every N */
config::TStaticConfigIntArray<8> *CC_THISCALL S4R_TStaticConfigIntArray_DeletingDestructor(config::TStaticConfigIntArray<8> *self,
                                                                                    uint8_t flags); /* 0x4B30A0, 0x48B410, 0x4F0950 */
void *CC_THISCALL S4R_TStaticConfigIntArray_ReturnDataAddress(config::TStaticConfigIntArray<8> *self); /* 0x4B7950, 0x4B7960, 0x4F0C70, 0x4F0C80 */
/* 0x4B3040 (thiscall, ten stack arguments: section, key, v0..v7; ret 0x28; returns self) */
config::TStaticConfigIntArray<8> *CC_THISCALL S4R_TStaticConfigIntArray_Construct(config::TStaticConfigIntArray<8> *self, const char *section,
                                                                             const char *key, int32_t v0, int32_t v1, int32_t v2,
                                                                             int32_t v3, int32_t v4, int32_t v5, int32_t v6,
                                                                             int32_t v7);
/* 0x4F0910 (the $03 instance; thiscall, six stack arguments: section, key, v0..v3; ret 0x18; returns self) */
config::TStaticConfigIntArray<4> *CC_THISCALL S4R_TStaticConfigIntArray_Construct4(config::TStaticConfigIntArray<4> *self, const char *section,
                                                                              const char *key, int32_t v0, int32_t v1, int32_t v2,
                                                                              int32_t v3);

static_assert(sizeof(config::TStaticConfigIntArray<8>) == 0x28, "TStaticConfigIntArray size");
static_assert(sizeof(config::TStaticConfigIntArray<6>) == 0x20, "TStaticConfigIntArray size");
static_assert(sizeof(config::TStaticConfigIntArray<4>) == 0x18, "TStaticConfigIntArray size");

#endif
