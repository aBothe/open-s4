/**
 * @file WordKeyListContains.cpp
 * @brief game::unnamed::WordKeyListContains (WordKeyListContains.hpp): searches a circular list by a word key.
 */
#include "game/unowned/UnownedObject47A2C0.hpp"
#include "msvc6.h"
#include "game/unnamed/WordKeyListContains.hpp"
#include "game/unnamed/WordKeyListNode.hpp"

namespace game::unnamed {

/* 0x47A2C0 (thiscall; ret 4): sentinel = [this + 4]; node = [sentinel]; if node == sentinel return false; loop: if word [node + 8]
 * == key return true; node = [node]; until node == sentinel; return false */
bool WordKeyListContains(void *self, uint32_t key)
{
    WordKeyListNode *sentinel = static_cast<::game::unowned::UnownedObject47A2C0 *>(self)->sentinel;
    WordKeyListNode *node = sentinel->next;
    if (node == sentinel) {
        return false;
    }
    do {
        if (static_cast<uint32_t>(node->key) == key) {
            return true;
        }
        node = node->next;
    } while (node != sentinel);
    return false;
}

} /* namespace game::unnamed */

bool CC_THISCALL S4R_WordKeyListContains_47A2C0(void *self, uint32_t key)
{
    const bool found = game::unnamed::WordKeyListContains(self, key);
    S4R_NO_TAIL_JUMP();
    return found;
}
