/* game/names/NameValueInsertResult.hpp - the result of the map insert of CNameValueMap (std::pair<iterator, bool>, 8 bytes):
 * the node at +0x00 and the flag at +0x04. Written by 0x4962D0 and 0x496450 through a hidden pointer. */
#ifndef S4R_NAMEVALUEINSERTRESULT_HPP
#define S4R_NAMEVALUEINSERTRESULT_HPP

#include "msvc6.h"

namespace game::names {

struct NameValueInsertResult {
    void   *node;      /* +0x00: the iterator (the tree node) */
    uint8_t inserted;  /* +0x04: true when the key was new */
    uint8_t pad05[3];
};
static_assert(sizeof(NameValueInsertResult) == 8, "NameValueInsertResult is 8 bytes");

} // namespace game::names

#endif
