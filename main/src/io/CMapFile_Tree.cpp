/*
 * CMapFile_Tree.cpp - insert, the bounds and std::distance of the two chunk trees of io::CMapFile (VC6 std::map):
 * 0x405190 / 0x405090 (insert, tree 1), 0x405500 (insert, tree 2), 0x406610 / 0x406320 (lower_bound), 0x406650 /
 * 0x4067D0 (upper_bound), 0x406B10 / 0x406B70 (distance). The compiled _Insert (0x405C90, 0x4063A0) is part of
 * msvc6::TreeInsert.
 */
#include "msvc6.h"
#include "msvc6_tree.h"
#include "io/ChunkEntry.hpp"
#include "io/ChunkInsertResult.hpp"

namespace {

using io::ChunkEntry;
using io::MapNode;

template <int TreeNumber> struct ChunkTreeNodes {
    using Node = MapNode;
    using Value = ChunkEntry;
    static Node *Nil() { return TreeNumber == 1 ? io::CMapFile::Nil1() : io::CMapFile::Nil2(); }
    static int &Color(Node *node) { return node->color; }
    static bool Less(const Value &value, const Node *node) { return value.key < node->key; }
    static bool Less(const Node *node, const Value &value) { return node->key < value.key; }
    static void Construct(Node *node, const Value &value)
    {
        node->key = value.key;
        node->value = value.value;
    }
};

msvc6::Tree<MapNode> &AsTree(io::MapTree &tree) { return reinterpret_cast<msvc6::Tree<MapNode> &>(tree); }

template <int TreeNumber>
io::ChunkInsertResult *Insert(io::MapTree &tree, io::ChunkInsertResult *result, const ChunkEntry *entry)
{
    bool inserted;
    result->node = msvc6::TreeInsert<ChunkTreeNodes<TreeNumber>>(AsTree(tree), *entry, inserted);
    result->inserted = inserted;
    return result;
}

template <int TreeNumber> void Count(MapNode *first, MapNode *last, int *count)
{
    for (; first != last; msvc6::TreeNext<ChunkTreeNodes<TreeNumber>>(first))
        ++*count;
}

} // namespace

namespace io {

ChunkInsertResult *MapTree::Insert1(ChunkInsertResult *result, const ChunkEntry *entry)
{
    return Insert<1>(*this, result, entry);
}

ChunkInsertResult *MapTree::Insert2(ChunkInsertResult *result, const ChunkEntry *entry)
{
    return Insert<2>(*this, result, entry);
}

MapNode **MapTree::LowerBoundInto1(MapNode **out, const uint32_t *key)
{
    *out = msvc6::TreeLowerBound<ChunkTreeNodes<1>>(AsTree(*this), {*key, nullptr});
    return out;
}

MapNode **MapTree::LowerBoundInto2(MapNode **out, const uint32_t *key)
{
    *out = msvc6::TreeLowerBound<ChunkTreeNodes<2>>(AsTree(*this), {*key, nullptr});
    return out;
}

MapNode **MapTree::UpperBoundInto1(MapNode **out, const uint32_t *key)
{
    *out = msvc6::TreeUpperBound<ChunkTreeNodes<1>>(AsTree(*this), {*key, nullptr});
    return out;
}

MapNode **MapTree::UpperBoundInto2(MapNode **out, const uint32_t *key)
{
    *out = msvc6::TreeUpperBound<ChunkTreeNodes<2>>(AsTree(*this), {*key, nullptr});
    return out;
}

void MapTree::Distance1(MapNode *first, MapNode *last, int *count) { Count<1>(first, last, count); }

void MapTree::Distance2(MapNode *first, MapNode *last, int *count) { Count<2>(first, last, count); }

} /* namespace io */

io::ChunkInsertResult *CC_THISCALL S4R_MapTree_Insert1(io::MapTree *self, io::ChunkInsertResult *result, const io::ChunkEntry *entry)
{
    return self->Insert1(result, entry);
}

io::ChunkInsertResult *CC_THISCALL S4R_MapTree_Insert2(io::MapTree *self, io::ChunkInsertResult *result, const io::ChunkEntry *entry)
{
    return self->Insert2(result, entry);
}

io::MapNode **CC_THISCALL S4R_MapTree_LowerBoundInto1(io::MapTree *self, io::MapNode **out, const uint32_t *key)
{
    return self->LowerBoundInto1(out, key);
}

io::MapNode **CC_THISCALL S4R_MapTree_LowerBoundInto2(io::MapTree *self, io::MapNode **out, const uint32_t *key)
{
    return self->LowerBoundInto2(out, key);
}

io::MapNode **CC_THISCALL S4R_MapTree_UpperBoundInto1(io::MapTree *self, io::MapNode **out, const uint32_t *key)
{
    return self->UpperBoundInto1(out, key);
}

io::MapNode **CC_THISCALL S4R_MapTree_UpperBoundInto2(io::MapTree *self, io::MapNode **out, const uint32_t *key)
{
    return self->UpperBoundInto2(out, key);
}

void CC_CDECL S4R_MapTree_Distance1(io::MapNode *first, io::MapNode *last, int *count)
{
    io::MapTree::Distance1(first, last, count);
}

void CC_CDECL S4R_MapTree_Distance2(io::MapNode *first, io::MapNode *last, int *count)
{
    io::MapTree::Distance2(first, last, count);
}
