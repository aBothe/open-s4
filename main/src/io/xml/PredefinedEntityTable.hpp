/* io/xml/PredefinedEntityTable.hpp - the five predefined entities of XML (lt, gt, amp, apos, quot) and their characters: the
 * std::map<std::string, char> at 0x00A32A50 that the entity lookup (0x5914A0, not rebuilt) fills on first use. The class name is a
 * guess from the content of the map.
 *
 *   0x591110 (no this, no arguments; ret 0): inserts the five entities in the order lt, gt, amp, apos, quot. The insert helpers
 *            0x594690 (lt, gt, amp) and 0x5943D0 (apos, quot) are the map's own insert code; they are called by their addresses.
 *
 * Map layout: the header of the tree at +0x04 (head), the element count at +0x0C, the nil node at 0x00A32B64 (inside the helpers).
 */
#ifndef S4R_IO_XML_PREDEFINEDENTITYTABLE_HPP
#define S4R_IO_XML_PREDEFINEDENTITYTABLE_HPP

#include "msvc6.h"
#include "msvc6_map.h"
#include "msvc6_string.h"

namespace io {
namespace xml {

class PredefinedEntityTable {
public:
    /* a node of the map: the links (+0x00, +0x04, +0x08), the element pair<const std::string, char> at +0x0C (the name, then the
       character at +0x1C) and the colour after it (1 black, 0 red) */
    struct Node {
        Node *left;
        Node *parent;
        Node *right;
        msvc6::MsvcString name;
        uint8_t character;
        uint8_t pad1D[3];
        int32_t color;
    };

    /* the result of the map's insert, pair<iterator, bool>: the node of the name and whether it was added */
    struct InsertResult {
        Node   *node;
        uint8_t inserted;
        uint8_t pad05[3];
    };

    static_assert(sizeof(Node) == 0x24, "PredefinedEntityTable::Node is 0x24 bytes");
    static_assert(offsetof(Node, name) == 0x0C, "PredefinedEntityTable::Node::name");
    static_assert(offsetof(Node, character) == 0x1C, "PredefinedEntityTable::Node::character");
    static_assert(offsetof(Node, color) == 0x20, "PredefinedEntityTable::Node::color");
    static_assert(sizeof(InsertResult) == 0x8, "PredefinedEntityTable::InsertResult is 8 bytes");

    /* the map object at 0x00A32A50 (msvc6::Tree: head at +0x04, size at +0x0C) */
    static msvc6::Tree<Node> &Map() { return GAME_VAR(msvc6::Tree<Node>, 0x00A32A50); }

    /* 0x591110 (no this, no arguments; ret 0): the five predefined entities */
    static void Initialize();

    /* 0x590FD0 (no this, no arguments; ret 0): constructs the map object at 0x00A32A50 empty, with two dummy bytes for the
     * allocator and the comparator (passed as zeros; their values are not used). The map's constructor 0x5942D0 is called by its address. */
    static void ConstructMap();
};

}
}

/* hook thunk of PredefinedEntityTable::Initialize (0x591110): no arguments, ret 0 */
void CC_CDECL S4R_PredefinedEntityTable_Initialize(void);
/* hook thunk of PredefinedEntityTable::ConstructMap (0x590FD0): no arguments, ret 0 */
void CC_CDECL S4R_PredefinedEntityTable_ConstructMap(void);

#endif
