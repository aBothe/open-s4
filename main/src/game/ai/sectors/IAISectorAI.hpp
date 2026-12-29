/* game/ai/sectors/IAISectorAI.hpp - IAISectorAI (RTTI name, vtable 0x5F7090: four pure slots), the base of CAISectorAI:
   IAIUnknown (slot 1 is the sector's tick) and two slots that no sector class overrides. */
#ifndef S4R_GAME_AI_SECTORS_IAISECTORAI_HPP
#define S4R_GAME_AI_SECTORS_IAISECTORAI_HPP

#include "game/ai/IAIUnknown.hpp"

namespace game::ai::sectors {
class IAISectorAI : public game::ai::IAIUnknown {
public:
    /* slot 2 (ret 0x14): writes a pair through the last argument */
    virtual void Slot2(uint32_t unusedArg1, uint32_t unusedArg2, uint32_t unusedArg3, uint32_t unusedArg4, uint32_t *out) = 0;
    /* slot 3 (ret 0xC) */
    virtual uint32_t Slot3(uint32_t a, uint32_t b, uint32_t c) = 0;
};
}

#endif
