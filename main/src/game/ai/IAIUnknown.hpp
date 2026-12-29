/* game/ai/IAIUnknown.hpp - IAIUnknown (RTTI name, vtable 0x5F6114: two pure slots), the root interface of the AI objects
   (CAIPlayerAI, CAISectorAI, CAIDarkTribe). Both slots are stdcall with the object (ret 4). The method names are guesses. */
#ifndef S4R_GAME_AI_IAIUNKNOWN_HPP
#define S4R_GAME_AI_IAIUNKNOWN_HPP

#include "msvc6.h"

namespace game::ai {
class IAIUnknown {
public:
    /* slot 0: ends the object's life (CAIPlayerAI returns its pool node, the others are freed) */
    virtual void CC_STDCALL Release() = 0;
    /* slot 1: the tick */
    virtual void CC_STDCALL Update() = 0;
};
}

#endif
