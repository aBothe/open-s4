/* msvc6/StringMap.hpp - the compiled operations of the exe's std::map<std::string, int> instances. They differ in the
 * shared nil node of the element type only, which is the template parameter: the names of the game's constants and the
 * sections of the configuration share one (0x779884, count 0x779880), the keys of a section another (0xA32B78, 0xA32B74).
 * The maps stay in the game's memory in VC6's layout (msvc6::Tree). */
#ifndef S4R_MSVC6_STRINGMAP_HPP
#define S4R_MSVC6_STRINGMAP_HPP

#include "msvc6_tree.h"
#include "msvc6_msvcp.h"
#include "msvc6/StringMapNode.hpp"

/* the shared nil nodes and their counts (0x779884 / 0x779880 and 0xA32B78 / 0xA32B74 in the original); named symbols for the
 * inline asm that reads them */
extern "C" {
extern void *S4R_NameMapNil;
extern int S4R_NameMapNilReferences;
extern void *S4R_SectionKeyMapNil;
extern int S4R_SectionKeyMapNilReferences;
}

namespace msvc6 {

template <void **NilWord, int *NilReferencesWord> struct StringMap {
    using Node = StringMapNode;
    using Value = StringIntPair;
    using Map = msvc6::Tree<StringMapNode>;

    static Node *&Nil() { return *reinterpret_cast<Node **>(NilWord); }
    static int &NilReferences() { return *NilReferencesWord; }

    /* the policy of msvc6_tree.h */
    static int &Color(Node *node) { return node->color; }
    static bool Less(const Value &value, const Node *node) { return msvcp_string_less(&value.key, &node->element.key); }
    static bool Less(const Node *node, const Value &value) { return msvcp_string_less(&node->element.key, &value.key); }
    static void Construct(Node *node, const Value &value)
    {
        node->element.key.allocator = value.key.allocator;
        node->element.key.ptr = nullptr;
        node->element.key.len = 0;
        node->element.key.res = 0;
        node->element.key.Assign(value.key);
        node->element.value = value.value;
    }

    /* _Tree::_Init: this tree's reference to the nil node (the first one makes it), then the header node */
    static void Init(Map &map)
    {
        Node *spare = static_cast<Node *>(OperatorNew(sizeof(Node)));
        spare->parent = nullptr;
        spare->color = 1;
        {
            uint8_t lock[4];
            msvcp_lockit_ctor(lock);
            if (Nil() == nullptr) {
                Nil() = spare;
                spare->left = nullptr;
                spare = nullptr;
                Nil()->right = nullptr;
            }
            ++NilReferences();
            msvcp_lockit_dtor(lock);
        }
        if (spare != nullptr)
            OperatorDelete(spare);
        Node *const head = static_cast<Node *>(OperatorNew(sizeof(Node)));
        head->parent = Nil();
        head->color = 0;
        map.head = head;
        map.size = 0;
        head->left = head;
        head->right = map.head;
    }

    static Node *Insert(Map &map, const Value &value, bool &inserted) { return TreeInsert<StringMap>(map, value, inserted); }

    static Node *LowerBound(Map &map, const MsvcString &key)
    {
        return TreeLowerBound<StringMap>(map, reinterpret_cast<const Value &>(key));
    }

    /* the node of the key, or the header node */
    static Node *Find(Map &map, const MsvcString &key)
    {
        Node *const bound = LowerBound(map, key);
        return bound == map.head || msvcp_string_less(&key, &bound->element.key) ? map.head : bound;
    }

    static void Next(Node *&node) { TreeNext<StringMap>(node); }

    /* erase(begin(), end()): every node with its key */
    static void Clear(Map &map)
    {
        if (map.size == 0)
            return;
        EraseSubtree(map.head->parent);
        map.head->parent = Nil();
        map.size = 0;
        map.head->left = map.head;
        map.head->right = map.head;
    }

    /* _Tree::~_Tree: the nodes, the header node, then this tree's reference to the nil node */
    static void Destroy(Map &map)
    {
        Clear(map);
        OperatorDelete(map.head);
        map.head = nullptr;
        map.size = 0;
        Node *unused = nullptr;
        {
            uint8_t lock[4];
            msvcp_lockit_ctor(lock);
            if (--NilReferences() == 0) {
                unused = Nil();
                Nil() = nullptr;
            }
            msvcp_lockit_dtor(lock);
        }
        if (unused != nullptr)
            OperatorDelete(unused);
    }

private:
    /* _Tree::_Erase */
    static void EraseSubtree(Node *x)
    {
        for (Node *y = x; y != Nil(); x = y) {
            EraseSubtree(y->right);
            y = y->left;
            x->element.key.ReleaseShared();
            OperatorDelete(x);
        }
    }
};

/* the names of the game's constants (CNameValueMap) and the sections of the configuration (CConfigManager) */
using NameMap = StringMap<&S4R_NameMapNil, &S4R_NameMapNilReferences>;
/* the keys of a configuration section (ConfigSection) */
using SectionKeyMap = StringMap<&S4R_SectionKeyMapNil, &S4R_SectionKeyMapNilReferences>;

} /* namespace msvc6 */

#endif
