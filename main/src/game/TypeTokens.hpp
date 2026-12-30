/* game/TypeTokens.hpp - the five identity tokens of the type test (TypeTokenCheck.cpp) and of COwnedObjectList::NoneToken.
 * In the exe they are the addresses of five static objects of the old XML parser (0xA32B30, 0xA32AC8, 0xA32A68, 0xA32B08,
 * 0xA32A98), which is replaced. Only the values are compared: nothing reads through them and nothing saves or sends them. So
 * they are the addresses of five bytes of our own. */
#ifndef S4R_GAME_TYPETOKENS_HPP
#define S4R_GAME_TYPETOKENS_HPP

#include <stdint.h>

namespace game {

class TypeTokens {
public:
    static constexpr unsigned kCount = 5;

    static uint32_t At(unsigned index)
    {
        static uint8_t bytes[kCount];
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&bytes[index]));
    }

    /* the token every known one resolves to (0xA32AC8 in the exe) */
    static uint32_t Canonical() { return At(1); }

    static bool IsKnown(uint32_t value)
    {
        for (unsigned index = 0; index < kCount; index++)
            if (value == At(index))
                return true;
        return false;
    }
};

} // namespace game

#endif
