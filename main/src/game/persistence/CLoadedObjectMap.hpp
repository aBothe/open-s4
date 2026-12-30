/* game/persistence/CLoadedObjectMap.hpp - a std::map from an id read from a stream to the object that read it (a guess: no
   RTTI; the only caller is the constructor at 0x40C4E0, which reads the id through 0x408BD0). The tree object is at
   0x682A08 (msvc6::Tree layout), its shared nil node is the pointer at 0x682A20. */
#ifndef S4R_CLOADEDOBJECTMAP_HPP
#define S4R_CLOADEDOBJECTMAP_HPP

#include "msvc6.h"
#include "msvc6_map.h"
#include "io/stream/TextReader.hpp"

namespace game::persistence {

class CLoadedObjectMap {
public:
    struct Node {
        Node    *left;   /* +0x00 */
        Node    *parent; /* +0x04 */
        Node    *right;  /* +0x08 */
        uint32_t id;     /* +0x0C: the key */
        void    *object; /* +0x10: the value */
    };
    struct Entry { /* the map's value_type */
        uint32_t id;
        void    *object;
    };

    static msvc6::Tree<Node> &Tree() { alignas(4) static uint8_t storage[0x10]; return *reinterpret_cast<msvc6::Tree<Node> *>(storage); }
    /* the nil node itself (written by the tree constructor) and its reference count (under _Lockit) */
    static Node *&NilSlot() { static Node *nil; return nil; }
    static int &NilRefs() { static int references; return references; }
    static Node *Nil() { return NilSlot(); }

    /* 0x40C090 (cdecl, two stack arguments: the id and the object; plain ret): map[id] = object. */
    static void Set(uint32_t id, void *object);

    /* 0x408BD0 (cdecl, one argument: the input stream; plain ret): reads an id (`>>` unsigned long) and returns it. Throws
       the (de)-serialisation error when the stream's fail or bad bits are set. */
    static uint32_t ReadId(io::stream::TextReader &in);

    /* 0x40C310 (cdecl, one stack argument: the id; plain ret): the object of the id. When no node has the id, the value slot of
       the header node is returned (the original reads it without a test). */
    static void *Get(uint32_t id);

    /* 0x40C360 (cdecl, one stack argument: the id; plain ret): the object of the id, or nullptr when the map has no such id. */
    static void *Find(uint32_t id);

    /* 0x40C2D0 (cdecl, one stack argument: the input stream; plain ret): Get(ReadId(in)) */
    static void *ReadGetObject(io::stream::TextReader &in);
    /* 0x40C2F0 (cdecl, one stack argument: the input stream; plain ret): Find(ReadId(in)) */
    static void *ReadFindObject(io::stream::TextReader &in);
};

static_assert(offsetof(CLoadedObjectMap::Node, id) == 0x0C, "key");
static_assert(offsetof(CLoadedObjectMap::Node, object) == 0x10, "value");

}

void CC_CDECL S4R_CLoadedObjectMap_Set(uint32_t id, void *object); /* 0x40C090 (plain ret) */
uint32_t CC_CDECL S4R_CLoadedObjectMap_ReadId(io::stream::TextReader *in);   /* 0x408BD0 (plain ret) */
void *CC_CDECL S4R_CLoadedObjectMap_Get(uint32_t id);   /* 0x40C310 (plain ret) */
void *CC_CDECL S4R_CLoadedObjectMap_Find(uint32_t id);  /* 0x40C360 (plain ret) */
void *CC_CDECL S4R_CLoadedObjectMap_ReadGetObject(io::stream::TextReader *in);  /* 0x40C2D0 (cdecl; plain ret) */
void *CC_CDECL S4R_CLoadedObjectMap_ReadFindObject(io::stream::TextReader *in); /* 0x40C2F0 (cdecl; plain ret) */

/* 0x40C560 (thiscall, two stack arguments: pointers to the alloc byte and the compare byte; ret 8; returns the tree): the
   constructor of the tree at 0x682A08 (CLoadedObjectMap_Construct.cpp) */
msvc6::Tree<game::persistence::CLoadedObjectMap::Node> *CC_THISCALL S4R_CLoadedObjectMap_ConstructTree(
    msvc6::Tree<game::persistence::CLoadedObjectMap::Node> *tree, const uint8_t *firstByte, const uint8_t *secondByte);

#endif
