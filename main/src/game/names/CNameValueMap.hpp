/* game/names/CNameValueMap.hpp - CNameValueMap (name is a guess): the std::map<std::string, int> from the names of the game's
 * enumeration constants ("RACE_ROMAN", "TRIGGER_START_SLOT0", "HOUSE_KIND_FARM", "SEARCH_TREE", "CDecoObjMgr::VINE", ...) to
 * their values. The object is the map itself: a msvc6::Tree (0x10 bytes). The nil node of this element type is shared under
 * std::_Lockit (0x779884, count 0x779880); the helpers of the original keep it. */
#ifndef S4R_CNAMEVALUEMAP_HPP
#define S4R_CNAMEVALUEMAP_HPP

#include "msvc6.h"
#include "msvc6_map.h"
#include "game/names/NameValuePair.hpp"
#include "game/names/NameValueInsertResult.hpp"

namespace game::names {

class CNameValueMap {
public:
    /* How the original builds a row's pair and inserts it: CopiedKey (0x496450, 38 rows) copies the name back into the
     * pair around the insert; DirectKey (0x4962D0, 135 rows) copies the pair through a second pair and inserts that. */
    enum class RowForm : uint8_t { CopiedKey, DirectKey };
    /* The string import that assigns the row's name: assign(const char *, length) (0x5C156C), operator=(const char *)
     * (0x5C13C0), assign(const char *) (0x5C1510, the row TRIGGER_STOP_SLOT4). */
    enum class NameAssign : uint8_t { Length, Operator, AssignCString };

    struct Row {
        const char *name;
        int32_t     value;
        RowForm     form;
        NameAssign  nameAssign;
    };
    static const Row kRows[];   /* 173 rows in the original's insertion order */

    /* 0x48FF30 (thiscall, no arguments, plain ret; eax = this): the map's head (_Tree constructor 0x496410), the raw 0xC object
     * that links itself to the shared list (0x495E60; vptr 0x5D6AD8, owner at +8), then the 173 inserts. Returns this */
    CNameValueMap *Build();

    /* 0x496220 (thiscall, one argument: the name, a std::string *; ret 4; eax = the value, 0 when the name is not in the map
     * or is empty). The name is a guess from its use. */
    int32_t ValueByName(const msvc6::MsvcString *name);

    msvc6::Tree<msvc6::TreeNode<NameValuePair>> map;   /* +0x00 */
};
static_assert(sizeof(CNameValueMap) == 0x10, "CNameValueMap is the 0x10-byte tree");

/* the hook thunk of CNameValueMap::Build (0x48FF30) */
CNameValueMap *CC_THISCALL S4R_CNameValueMap_Build(CNameValueMap *self);
/* the hook thunk of CNameValueMap::ValueByName (0x496220) */
int32_t CC_THISCALL S4R_CNameValueMap_ValueByName(CNameValueMap *self, const msvc6::MsvcString *name);

} // namespace game::names

#endif
