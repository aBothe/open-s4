/* game/names/CNameValueMap_Lookup.cpp - CNameValueMap::ValueByName, the original 0x496220 (thiscall, one argument: the name,
 * a const std::string *; ret 4; returns eax = the value, 0 when the name is not in the map). The name is a guess from the
 * use: the map is the table of the names of the game's enumeration constants.
 *
 * The original, in order:
 *   if the name is empty: return 0. (The original compares the name with the empty literal at 0x6829C4 over the shorter of
 *       the two lengths; the literal is empty, so only an empty name ends here.)
 *   node = lower_bound(map, name);        (0x496F10, thiscall, one argument, ret 4; returns the head when none)
 *   if node == map.head or name < node->name: return 0    (operator< is the cdecl import at 0x5C1518)
 *   return node->value;
 *
 * The node layout is the one the listing reads: the links at +0x00, +0x04, +0x08, the pair at +0x0C (the name, the value at
 * +0x1C), then the colour. msvc6::TreeNode puts the element at +0x10, so this file keeps its own node type.
 */
#include "game/names/CNameValueMap.hpp"
#include "msvc6.h"
#include "msvc6_msvcp.h"

namespace game::names {

namespace {

/* a node of the name map: the links, the pair (+0x0C), the colour after the pair (1 black, 0 red) */
struct NameValueNode {
    NameValueNode *left;
    NameValueNode *parent;
    NameValueNode *right;
    NameValuePair  pair;
    int32_t        color;
};
static_assert(offsetof(NameValueNode, pair) == 0x0C, "NameValueNode::pair");
static_assert(offsetof(NameValueNode, pair) + offsetof(NameValuePair, value) == 0x1C, "NameValueNode value");

/* 0x496F10 (thiscall on the map, one argument: the key, ret 4): _Tree::lower_bound of the name map */
typedef NameValueNode *(CC_THISCALL *NameLowerBoundFn)(CNameValueMap *map, const msvc6::MsvcString *key);
const uintptr_t kNameLowerBoundAddress = EXE_ADDRESS(0x00496F10u);

} // namespace

int32_t CNameValueMap::ValueByName(const msvc6::MsvcString *name)
{
    if (name->len == 0) {
        return 0;
    }
    NameValueNode *const node = reinterpret_cast<NameLowerBoundFn>(kNameLowerBoundAddress)(this, name);
    NameValueNode *const head = reinterpret_cast<NameValueNode *>(map.head);
    if (node == head) {
        return 0;
    }
    if (msvcp_string_less(name, &node->pair.name)) {
        return 0;
    }
    return node->pair.value;
}

} // namespace game::names

/* the hook thunk of CNameValueMap::ValueByName (0x496220): the original's convention (this in ecx, the name on the stack,
 * ret 4; the value in eax) */
namespace game::names {

int32_t CC_THISCALL S4R_CNameValueMap_ValueByName(CNameValueMap *self, const msvc6::MsvcString *name)
{
    const int32_t value = self->ValueByName(name);
    S4R_NO_TAIL_JUMP();
    return value;
}

} // namespace game::names
