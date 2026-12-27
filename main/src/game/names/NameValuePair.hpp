/* game/names/NameValuePair.hpp - the element of CNameValueMap: a std::pair<const std::string, int> as VC6 lays it out
 * (0x14 bytes: the string at +0x00, the value at +0x10). Its name is a guess from its use: the map of the names of the game's
 * enumeration constants ("RACE_ROMAN" -> 0). */
#ifndef S4R_NAMEVALUEPAIR_HPP
#define S4R_NAMEVALUEPAIR_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace game::names {

struct NameValuePair {
    msvc6::MsvcString name;   /* +0x00 */
    int32_t           value;  /* +0x10 */
};
static_assert(sizeof(NameValuePair) == 0x14, "NameValuePair is 0x14 bytes");
static_assert(offsetof(NameValuePair, value) == 0x10, "NameValuePair::value");

} // namespace game::names

#endif
