/* game/ai/config/CAIConfigInt.hpp - CAIConfigInt (vtable 0x5C5A14; the base CConfigVar has the vtable 0x5C5A40 and is set back by
   the destructor). An integer configuration variable of the AI: the CConfigVar base (8 bytes: vptr and four flag bytes), then the
   value at +8. Its constructor 0x431150 (ret 8; the key and the default) registers the variable with the configuration manager.
   Rebuilt: slot 0 (GetValue 0x431290), slot 1 (GetFloat 0x4312A0, a float return on the x87 stack), slot 3 (0x431260, returns 0),
   slot 4 (0x431250, returns 0), slot 5 (0x431280, ret 4), slot 6 (0x431270, ret 4), slot 7 (SetFromFloat 0x4312C0, the float
   argument truncated like _ftol, stored at +8), slot 8 (SetValue 0x4312B0), slot 9 (the deleting destructor 0x4312E0).
   Stays original: the constructor 0x431150, slot 2 (0x431180, an empty std::string through the hidden pointer; the same code is
   the slot 2 of CAIConfigIntEx) and the base destructor body 0x431300 (inlined in the rebuilt destructor).
   Namespace game::ai::config. */
#ifndef S4R_CAICONFIGINT_HPP
#define S4R_CAICONFIGINT_HPP

#include "msvc6.h"

namespace game::ai::config {
class CAIConfigInt {
public:
    int32_t GetValue();                              /* 0x431290 (slot 0, ret 0) */
    float   GetFloat();                              /* 0x4312A0 (slot 1, ret 0; x87 return) */
    uint32_t ReturnZeroSlot3();                      /* 0x431260 (slot 3, ret 0) */
    uint32_t ReturnZeroSlot4();                      /* 0x431250 (slot 4, ret 0) */
    void NoOpSlot5(uint32_t arg);                    /* 0x431280 (slot 5, ret 4) */
    void NoOpSlot6(uint32_t arg);                    /* 0x431270 (slot 6, ret 4) */
    void SetFromFloat(float value);                  /* 0x4312C0 (slot 7, ret 4) */
    void SetValue(int32_t value);                    /* 0x4312B0 (slot 8, ret 4) */
    CAIConfigInt *DeletingDestructor(int32_t flags); /* 0x4312E0 (slot 9, ret 4) */

    const void *m_vptr;   /* +0x00: the vtable 0x5C5A14 (set by the constructor) */
    uint8_t     m_valid;  /* +0x04: the CConfigVar base flags */
    uint8_t     m_flag5, m_flag6, m_flag7;
    int32_t     m_value;  /* +0x08: the value (GetValue and the setters) */
};
}

static_assert(offsetof(game::ai::config::CAIConfigInt, m_value) == 0x08, "CAIConfigInt layout");
static_assert(sizeof(game::ai::config::CAIConfigInt) == 0x0C, "CAIConfigInt layout");

/* hook entry points (the rebuilt code of CAIConfigInt.cpp; thiscall, with the stack arguments of each slot) */
int32_t CC_THISCALL S4R_CAIConfigInt_GetValue(game::ai::config::CAIConfigInt *self);
float CC_THISCALL S4R_CAIConfigInt_GetFloat(game::ai::config::CAIConfigInt *self);
uint32_t CC_THISCALL S4R_CAIConfigInt_ReturnZeroSlot3(game::ai::config::CAIConfigInt *self);
uint32_t CC_THISCALL S4R_CAIConfigInt_ReturnZeroSlot4(game::ai::config::CAIConfigInt *self);
void CC_THISCALL S4R_CAIConfigInt_NoOpSlot5(game::ai::config::CAIConfigInt *self, uint32_t arg);
void CC_THISCALL S4R_CAIConfigInt_NoOpSlot6(game::ai::config::CAIConfigInt *self, uint32_t arg);
void CC_THISCALL S4R_CAIConfigInt_SetFromFloat(game::ai::config::CAIConfigInt *self, float value);
void CC_THISCALL S4R_CAIConfigInt_SetValue(game::ai::config::CAIConfigInt *self, int32_t value);
game::ai::config::CAIConfigInt *CC_THISCALL S4R_CAIConfigInt_DeletingDestructor(game::ai::config::CAIConfigInt *self, int32_t flags);

#endif
