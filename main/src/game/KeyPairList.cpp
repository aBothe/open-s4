/* game/KeyPairList.cpp - the 12-byte record table of 0x43CF50 (KeyPairContains) and 0x43D230 (KeyPairRemove); see the header.
   The original's element count is (end - begin) / 12, and it is 0 when begin is null. The loops of the original stop at that
   count, so they read only the records that exist. */
#include "s4.h"
#include "game/KeyPairList.hpp"

namespace {

struct KeyPair
{
    uint32_t key;
    uint32_t value;
    uint32_t extra;
};

KeyPair *Begin(void *self)
{
    return *reinterpret_cast<KeyPair **>(static_cast<uint8_t *>(self) + 0x2A0);
}

KeyPair *End(void *self)
{
    return *reinterpret_cast<KeyPair **>(static_cast<uint8_t *>(self) + 0x2A4);
}

}

namespace game::simulation {

/* 0x43CF50 (thiscall, the key and the value; ret 8; bool) */
bool KeyPairContains(void *self, unsigned key, unsigned value)
{
    KeyPair *begin = Begin(self);
    if (begin == nullptr)
        return false;
    KeyPair *end = End(self);
    for (KeyPair *p = begin; p != end; ++p)
    {
        if (p->key == key && p->value == value)
            return true;
    }
    return false;
}

/* 0x43D230 (thiscall, the key and the value; ret 8; bool). The original's shift loop after the copy never runs (its end
   test compares the same pointer with itself), so only the last-record copy and the shrink are reproduced. */
bool KeyPairRemove(void *self, unsigned key, unsigned value)
{
    if (!KeyPairContains(self, key, value))
        return false;

    KeyPair *begin = Begin(self);
    KeyPair *end = End(self);
    KeyPair *target = begin;
    for (KeyPair *p = begin; p != end; ++p)
    {
        if (p->key == key)
        {
            target = p;
            break;
        }
    }
    KeyPair *last = end - 1;
    *target = *last;
    *reinterpret_cast<KeyPair **>(static_cast<uint8_t *>(self) + 0x2A4) = last;
    return true;
}

}

CC_THISCALL bool S4R_KeyPairList_Contains(void *self, unsigned key, unsigned value)
{
    return game::simulation::KeyPairContains(self, key, value);
}

CC_THISCALL bool S4R_KeyPairList_Remove(void *self, unsigned key, unsigned value)
{
    return game::simulation::KeyPairRemove(self, key, value);
}
