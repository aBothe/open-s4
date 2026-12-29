/* game/ai/darktribe/IAIDarkTribeEcoAI.hpp - IAIDarkTribeEcoAI (RTTI name, vtable 0x5F57B0: four pure slots), the base of
   CAIDarkTribe: IAIUnknown and two queries, stdcall with the object. */
#ifndef S4R_GAME_AI_DARKTRIBE_IAIDARKTRIBEECOAI_HPP
#define S4R_GAME_AI_DARKTRIBE_IAIDARKTRIBEECOAI_HPP

#include "game/ai/IAIUnknown.hpp"

namespace game::ai::darktribe {
class IAIDarkTribeEcoAI : public game::ai::IAIUnknown {
public:
    /* slot 2 (ret 8): a list id or a cell near the packed position, 0 when there is none */
    virtual uint32_t CC_STDCALL Slot2(uint32_t packed) = 0;
    /* slot 3 (ret 4): removes and returns the first id of the list */
    virtual uint32_t CC_STDCALL Slot3() = 0;
};
}

#endif
