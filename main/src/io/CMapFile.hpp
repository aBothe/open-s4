/* io/CMapFile.hpp - part of the rebuilt S4_Main.exe
 *
 * S4::CMapFile (RTTI ".?AVCMapFile@S4@@", vtable 0x5C1B40): the chunk file of the save games and the
 * maps (BaseLib's chunk file, called "ChunkFile" in the older notes). 0x480 bytes, built on the stack
 * of the callers. It holds the file (a io::CFile at +0x0C, inside io::MapFileSub), the name and mode of the
 * open file, the header word, and two VC6 trees of chunks (io::MapTree) with their nodes' values.
 *
 * The members that are rebuilt (io/CMapFile.cpp): the constructor (0x403810), the destructor (0x403CE0,
 * the deleting one 0x4039D0 (ScalarDtor) calls it), Open (0x403F90), Close (0x404220), the CRC of a
 * file range (0x404E10), the sub-object's constructor (0x406C50) and its wrappers around the io::CFile
 * (0x407500, 0x407520, 0x407560, 0x407580) and the chunk record writer (0x404AF0, WriteChunk), and the tree
 * helpers of the chunk trees: the iterator increments (0x4054A0, 0x4069A0), the minimums (0x405F00, 0x4068A0), the
 * subtree clears (0x405C50, 0x406360), the node factory (0x406920) and the range erases (0x4053D0, 0x405740).
 * Also rebuilt: the single-node erases (0x405850, 0x405F20, red-black rebalancing) and the open of the
 * sub-object's file (0x406DE0, with the "sivmap" offset).
 * Still original: GetPosition (0x4075A0, a virtual call).
 */
#pragma once

#include "io/RecordChecksum.hpp"
#include "msvc6.h"
#include "io/CFile.hpp"

/* a node of the chunk trees (VC6 std::map<key, value>): 0x18 bytes */
namespace io {
struct MapNode {
    io::MapNode  *left;   /* +0x00 */
    io::MapNode  *parent; /* +0x04 */
    io::MapNode  *right;  /* +0x08 */
    uint32_t  key;    /* +0x0C */
    void     *value;  /* +0x10: the chunk's data, freed when the file is closed */
    int       color;  /* +0x14: 1 black, 0 red */
};
}

namespace io {
struct ChunkEntry;
struct ChunkInsertResult;
}

/* a tree object inside io::CMapFile (0x10 bytes): its header node and count */
namespace io {
struct MapTree {
    uint8_t   flagA;  /* +0x00 (the file's flag from the constructor argument) */
    uint8_t   flagB;  /* +0x01 */
    uint8_t   pad[2];
    io::MapNode  *head;   /* +0x04: the header node (left = first, right = last, parent = root) */
    uint32_t  extra;  /* +0x08 */
    int       size;   /* +0x0C */

    /* 0x405180 (thiscall, one argument: the out pointer; ret 4): *out = the first node of the tree, head->left */
    void First(io::MapNode **out);

    /* 0x4053D0 (tree 1, nil g_nil1) and 0x405740 (tree 2, nil g_nil2): VC6 erase(first, last) (thiscall, three stack
       arguments, ret 0xC). *out = the iterator after the range; the return value is out (eax at every exit: a caller
       that returns straight away passes it on). */
    io::MapNode **EraseRange1(io::MapNode **out, io::MapNode *first, io::MapNode *last);
    io::MapNode **EraseRange2(io::MapNode **out, io::MapNode *first, io::MapNode *last);

    /* 0x405850 (tree 1, nil g_nil1) and 0x405F20 (tree 2, nil g_nil2): VC6 erase(iterator) (thiscall, two stack
       arguments, ret 8). *out = the successor of node; the return value is out. The node's value is not freed. */
    io::MapNode **EraseNode1(io::MapNode **out, io::MapNode *node);
    io::MapNode **EraseNode2(io::MapNode **out, io::MapNode *node);

    /* 0x406810 (tree 2, nil g_nil2; thiscall, one argument: the pointer to the key; ret 4; eax = the node): VC6 lower_bound.
       The result is the head when no key is >= the key. */
    io::MapNode *LowerBound2(const uint32_t *key);

    /* VC6 insert, lower_bound, upper_bound and std::distance (io/CMapFile_Tree.cpp) */
    ChunkInsertResult *Insert1(ChunkInsertResult *result, const ChunkEntry *entry); /* 0x405190, 0x405090 (ret 8) */
    ChunkInsertResult *Insert2(ChunkInsertResult *result, const ChunkEntry *entry); /* 0x405500 (ret 8) */
    MapNode **LowerBoundInto1(MapNode **out, const uint32_t *key);                  /* 0x406610 (ret 8) */
    MapNode **LowerBoundInto2(MapNode **out, const uint32_t *key);                  /* 0x406320 (ret 8) */
    MapNode **UpperBoundInto1(MapNode **out, const uint32_t *key);                  /* 0x406650 (ret 8) */
    MapNode **UpperBoundInto2(MapNode **out, const uint32_t *key);                  /* 0x4067D0 (ret 8) */
    static void Distance1(MapNode *first, MapNode *last, int *count);               /* 0x406B10 (cdecl, ret 0) */
    static void Distance2(MapNode *first, MapNode *last, int *count);               /* 0x406B70 (cdecl, ret 0) */

    /* 0x406690 (tree 1, nil g_nil1) and 0x406840 (tree 2, nil g_nil2): VC6 _Lrotate of the node x (thiscall, one argument;
       ret 4; eax = the right child y, which takes x's place). The same body as the rotation inside the erase. */
    io::MapNode *RotateLeftNode1(io::MapNode *x);
    io::MapNode *RotateLeftNode2(io::MapNode *x);
};
}

/* the sub-object at io::CMapFile+0x08 (0x38 bytes): a flag byte, then the io::CFile (its name is "test",
 * its delimiters " /\n\r\t"), then an error word that the io::CFile wrappers test */
namespace io {
struct MapFileSub {
    uint8_t flag;   /* +0x00 */
    io::CFile   file;   /* +0x04: the file, at io::CMapFile+0x0C */
    int     error;  /* +0x34 */

    void Init(uint8_t f);                       /* 0x406c50 */
    bool Close();                               /* 0x407500 */
    int  Read(void *buf, unsigned size);        /* 0x407520 */
    void Write(const void *buf, unsigned size); /* 0x407560 */
    void Seek(long offset, int origin);         /* 0x407580 */
    /* 0x406DE0 (thiscall, two stack arguments: the name and the mode bits; ret 8; al = 1): opens `file` for reading
       (mode bit 0: at the offset stored for the "sivmap" section) or for writing (bit 1: the offset block of
       gamedata\map.dat is written first) */
    bool OpenWithSivMap(const msvc6::MsvcString *name, unsigned mode);
};
}

namespace io {
class CMapFile {
public:
    /* the shared nil nodes of the two trees and their reference counts (VC6 _Tree): 0x6829C0 / 0x6829B8 and 0x6829BC / 0x6829B4 */
    static io::MapNode *&Nil1() { static io::MapNode *value; return value; }
    static int &NilCount1() { static int value; return value; }
    static io::MapNode *&Nil2() { static io::MapNode *value; return value; }
    static int &NilCount2() { static int value; return value; }
    /* +0x00: the vtable pointer (the compiler's; slot 0 is the deleting destructor, the only virtual member) */
    uint8_t     closed;        /* +0x04: cleared by Close */
    uint8_t     isOpen;        /* +0x05: set by Open, cleared by Close */
    uint8_t     inited;        /* +0x06: set by the constructor */
    uint8_t     pad07;
    io::MapFileSub  sub;           /* +0x08 */
    msvc6::MsvcString  name;          /* +0x40: the name of the open file */
    int         position;      /* +0x50: the tell position of the file (after the header word) */
    unsigned    mode;          /* +0x54: the open mode */
    unsigned    header;        /* +0x58: the header word read or written */
    io::MapTree     trees1;        /* +0x5C: chunk tree 1 (its head at +0x60, count at +0x68) */
    io::MapTree     trees2;        /* +0x6C: chunk tree 2 (its head at +0x70, count at +0x78) */
    unsigned    table[256];    /* +0x7C: the chunk table, cleared by Close */
    unsigned    pad47c;        /* +0x47C */

    /* 0x403810 (thiscall, one stack argument: the flag; the hook runs it in place): the constructor */
    CMapFile(uint8_t flag);
    /* 0x403CE0 (the body of the destructor; slot 0 of the vtable is the deleting destructor the compiler generates, which
       0x4039D0 maps to the same body and game_delete): the destructor */
    virtual ~CMapFile() noexcept(false);
    /* 0x582500 (cdecl, two arguments: the image, the section name; ret 0; eax = the PointerToRawData of the section, else 0): the
       file offset of the raw data of the named PE section in a loaded image. MZ, PE and the section table are checked with
       IsBadReadPtr (KERNEL32, import slot 0x5C135C); the name is compared up to its terminator. */
    static uint32_t PeSectionRawOffset(const void *image, const char *name);
    void     Open(const msvc6::MsvcString *name, unsigned mode, bool check); /* 0x403F90 */
    void     Close();                                             /* 0x404220 */
    void     SetClosedFlag();                                     /* 0x4043D0 (thiscall, no arguments; ret 0): sets the byte at +4 (closed) to 1 */
    unsigned Crc(unsigned from, unsigned to);                     /* 0x404E10 */

    /* the tree helpers of the chunk trees (the nil node is the global of the tree, see io/CMapFile.cpp) */
    static void      IterInc1(io::MapNode **it);                  /* 0x4054A0 (thiscall, the iterator in ecx, ret 0) */
    static void      IterInc2(io::MapNode **it);                  /* 0x4069A0 (thiscall, ret 0) */
    static void      IterDec1(io::MapNode **it);                  /* 0x406770 (thiscall, the iterator in ecx, ret 0): VC6 _Tree_iterator::operator-- (tree 1) */
    static void      IterDec2(io::MapNode **it);                  /* 0x406940 (thiscall, ret 0): the same for tree 2 */
    static io::MapNode *TreeMin1(io::MapNode *node);              /* 0x405F00 (cdecl, one argument, ret 0) */
    static io::MapNode *TreeMin2(io::MapNode *node);              /* 0x4068A0 (cdecl, one argument, ret 0; eax = the node) */
    static void      ClearRoot1(io::MapNode *node);               /* 0x405C50 (thiscall, the tree in ecx is not read, ret 4) */
    static void      ClearRoot2(io::MapNode *node);               /* 0x406360 (thiscall, ret 4) */
    static io::MapNode *NewNode(io::MapNode *parent, unsigned color); /* 0x406920 (thiscall, ecx not read, ret 8; eax = node) */

    /* the chunk reader (io/CMapFile_Read.cpp): the chunk (id, a) is handed to dst's vfunc 0 as a memory stream;
       without the chunk, optional == 0 throws CBBException, else false (0x404ea0) */
    bool     ReadChunk(unsigned id, unsigned a, void *dst, unsigned optional);
    /* 0x4043E0 (thiscall, four stack arguments: the id, a, the extra out pointer and the size out pointer, or NULL; ret 0x10):
       the chunk finder. The key is (a << 16) + id (low words). The trees hold the chunks in memory: trees2 counts the uses of
       a key, trees1 holds the decoded data. On a miss the chunk is read from the file (its header, the packed data, the CRC
       check and the decoder) and both trees get it. Returns the data, or NULL when the file is closed or the key is missing. */
    uint8_t *FindChunk(uint32_t id, uint32_t a, uint32_t *extra, uint32_t *size);
    /* 0x404750 (thiscall, two stack arguments: the chunk id and a; ret 8): the chunk of a save header, found by the chunk finder
       0x4043E0 with a zeroed extra word and no size pointer. */
    uint8_t *FindSaveChunk(unsigned id, unsigned a);
    /* 0x404780 (thiscall, two stack arguments: the chunk id and a; ret 8): releases one use of a chunk that the chunk finder
       0x4043E0 gave out (CMapFile_Release.cpp). trees2 counts the uses of the key (a << 16) + id; at 0 the data in trees1 is
       freed and the key leaves both trees. The eax at every exit is the address of a local (no use to any caller). */
    uint32_t ReleaseChunk(uint32_t id, uint32_t a);

    /* the chunk level of a save file (the game's save parts go through game::savegame::SaveGameWriter) */
    void WriteChunk(unsigned id, unsigned a, unsigned size, const void *data, unsigned zero); /* 0x404AF0 */
    void WriteBlock(unsigned kind, unsigned sub, const void *data, unsigned size, unsigned zero); /* 0x404950 (thiscall, five stack arguments; ret 0x14) */
    void WriteHeader(const char *name);                           /* 0x405020: the section header record (chunk 0xFA) */
    void WriteObjectChunk(unsigned id, unsigned a, void *obj, unsigned zero);                /* 0x404F80 */
};
}

static_assert(sizeof(io::MapNode) == 0x18, "io::MapNode");
static_assert(sizeof(io::MapTree) == 0x10, "io::MapTree");
static_assert(sizeof(io::MapFileSub) == 0x38, "io::MapFileSub");
static_assert(sizeof(io::CMapFile) == 0x480, "io::CMapFile");
static_assert(__builtin_offsetof(io::CMapFile, sub) == 0x08, "sub");
static_assert(__builtin_offsetof(io::CMapFile, name) == 0x40, "name");
static_assert(__builtin_offsetof(io::CMapFile, position) == 0x50, "position");
static_assert(__builtin_offsetof(io::CMapFile, trees1) == 0x5C, "trees1");
static_assert(__builtin_offsetof(io::CMapFile, trees2) == 0x6C, "trees2");
static_assert(__builtin_offsetof(io::CMapFile, table) == 0x7C, "table");

/* hook entry points (original addresses in the comments) */
io::CMapFile *CC_THISCALL S4R_CMapFile_ctor(io::CMapFile *self, int flag);                  /* 0x403810 */
void CC_FASTCALL S4R_CMapFile_dtor(io::CMapFile *self);                            /* 0x403ce0 */
io::CMapFile *CC_THISCALL S4R_CMapFile_ScalarDtor(io::CMapFile *self, uint8_t flags); /* 0x4039d0 (ret 4) */
void CC_THISCALL S4R_CMapFile_Open(io::CMapFile *self, const msvc6::MsvcString *name, unsigned mode, int check); /* 0x403f90 */
void CC_THISCALL S4R_CMapFile_SetClosedFlag(io::CMapFile *self);                                                 /* 0x4043d0 (thiscall, ret 0) */
void CC_FASTCALL S4R_CMapFile_Close(io::CMapFile *self);                           /* 0x404220 */
unsigned CC_THISCALL S4R_CMapFile_Crc(io::CMapFile *self, unsigned from, unsigned to); /* 0x404e10 */
void CC_THISCALL S4R_MapTree_First(io::MapTree *self, io::MapNode **out);                 /* 0x405180 */
void CC_THISCALL S4R_MapFileSub_Init(io::MapFileSub *self, int flag);              /* 0x406c50 */
bool CC_THISCALL S4R_MapFileSub_Close(io::MapFileSub *self);                       /* 0x407500 */
int  CC_THISCALL S4R_MapFileSub_Read(io::MapFileSub *self, void *buf, unsigned size); /* 0x407520 */
void CC_THISCALL S4R_MapFileSub_Write(io::MapFileSub *self, const void *buf, unsigned size); /* 0x407560 */
void CC_THISCALL S4R_MapFileSub_Seek(io::MapFileSub *self, long offset, int origin); /* 0x407580 */
bool CC_THISCALL S4R_MapFileSub_OpenWithSivMap(io::MapFileSub *self, const msvc6::MsvcString *name, unsigned mode); /* 0x406de0 */
io::MapNode **CC_THISCALL S4R_MapTree_EraseNode1(io::MapTree *self, io::MapNode **out, io::MapNode *node); /* 0x405850 (ret 8) */
io::MapNode **CC_THISCALL S4R_MapTree_EraseNode2(io::MapTree *self, io::MapNode **out, io::MapNode *node); /* 0x405f20 (ret 8) */

io::ChunkInsertResult *CC_THISCALL S4R_MapTree_Insert1(io::MapTree *self, io::ChunkInsertResult *result, const io::ChunkEntry *entry);
io::ChunkInsertResult *CC_THISCALL S4R_MapTree_Insert2(io::MapTree *self, io::ChunkInsertResult *result, const io::ChunkEntry *entry);
io::MapNode **CC_THISCALL S4R_MapTree_LowerBoundInto1(io::MapTree *self, io::MapNode **out, const uint32_t *key);
io::MapNode **CC_THISCALL S4R_MapTree_LowerBoundInto2(io::MapTree *self, io::MapNode **out, const uint32_t *key);
io::MapNode **CC_THISCALL S4R_MapTree_UpperBoundInto1(io::MapTree *self, io::MapNode **out, const uint32_t *key);
io::MapNode **CC_THISCALL S4R_MapTree_UpperBoundInto2(io::MapTree *self, io::MapNode **out, const uint32_t *key);
void CC_CDECL S4R_MapTree_Distance1(io::MapNode *first, io::MapNode *last, int *count);
void CC_CDECL S4R_MapTree_Distance2(io::MapNode *first, io::MapNode *last, int *count);

/* the chunk finder (io/CMapFile_Read.cpp); the hook entry point (thiscall, the file in ECX; ret 0x10) */
uint8_t *CC_THISCALL S4R_CMapFile_FindChunk(io::CMapFile *self, uint32_t id, uint32_t a, uint32_t *extra, uint32_t *size); /* 0x4043e0 */

/* the chunk reader (io/CMapFile_Read.cpp); the hook entry point (thiscall, the file in ECX) */
bool CC_THISCALL S4R_CMapFile_ReadChunk(io::CMapFile *self, unsigned id, unsigned a, void *dst, unsigned optional); /* 0x404ea0 */
uint8_t *CC_THISCALL S4R_CMapFile_FindSaveChunk(io::CMapFile *self, unsigned id, unsigned a);                  /* 0x404750 */
/* the CBBException of the chunk errors (io/CMapFile.cpp): the object is its vtable only, thrown as the original does */
void S4R_ThrowCBBException();

/* the chunk record and its helpers (io/CMapFile_Chunks.cpp and io/ChunkRecord.cpp) */
void CC_THISCALL S4R_CMapFile_WriteChunk(io::CMapFile *self, unsigned id, unsigned a, unsigned size, const void *data, unsigned zero); /* 0x404af0 */
unsigned CC_CDECL S4R_PackedCompress(uint8_t *out, const uint8_t *in, unsigned n); /* 0x404be0 */
void CC_STDCALL S4R_RecordEncrypt(void *data, unsigned len);                      /* 0x404c90 */

/* the save writers (io/CMapFile_Chunks.cpp): the section header record and an object's chunk */
void CC_THISCALL S4R_CMapFile_WriteSection(io::CMapFile *self, const char *name);     /* 0x405020 */
void CC_THISCALL S4R_CMapFile_WriteBlock(io::CMapFile *self, unsigned kind, unsigned sub, const void *data, unsigned size, unsigned zero); /* 0x404950 (ret 0x14) */
void CC_THISCALL S4R_CMapFile_WriteObject(io::CMapFile *self, unsigned id, unsigned a, void *obj, unsigned zero); /* 0x404F80 */

/* the tree helpers (io/CMapFile.cpp): the thiscall ones get the object (or the iterator) in ecx, unused where noted */
void CC_THISCALL S4R_CMapFile_IterInc1(io::MapNode **it);                                  /* 0x4054a0 (ret 0) */
void CC_THISCALL S4R_CMapFile_IterInc2(io::MapNode **it);                                  /* 0x4069a0 (ret 0) */
void CC_THISCALL S4R_CMapFile_IterDec1(io::MapNode **it);                                  /* 0x406770 (ret 0) */
void CC_THISCALL S4R_CMapFile_IterDec2(io::MapNode **it);                                  /* 0x406940 (ret 0) */
io::MapNode *CC_THISCALL S4R_MapTree_LowerBound2(io::MapTree *self, const uint32_t *key); /* 0x406810 (ret 4) */
io::MapNode *CC_THISCALL S4R_MapTree_RotateLeftNode1(io::MapTree *self, io::MapNode *x); /* 0x406690 (ret 4) */
io::MapNode *CC_THISCALL S4R_MapTree_RotateLeftNode2(io::MapTree *self, io::MapNode *x); /* 0x406840 (ret 4) */
io::MapNode *CC_CDECL S4R_CMapFile_TreeMin1(io::MapNode *node);                            /* 0x405f00 (cdecl, ret 0) */
io::MapNode *CC_CDECL S4R_CMapFile_TreeMin2(io::MapNode *node);                            /* 0x4068a0 (cdecl, ret 0) */
void CC_THISCALL S4R_CMapFile_ClearRoot1(void *ecx, io::MapNode *node);                    /* 0x405c50 (ret 4) */
void CC_THISCALL S4R_CMapFile_ClearRoot2(void *ecx, io::MapNode *node);                    /* 0x406360 (ret 4) */
io::MapNode *CC_THISCALL S4R_CMapFile_NewNode(void *ecx, io::MapNode *parent, unsigned color); /* 0x406920 (ret 8) */
io::MapNode **CC_THISCALL S4R_MapTree_EraseRange1(io::MapTree *self, io::MapNode **out, io::MapNode *first, io::MapNode *last); /* 0x4053d0 (ret 0xc) */
io::MapNode **CC_THISCALL S4R_MapTree_EraseRange2(io::MapTree *self, io::MapNode **out, io::MapNode *first, io::MapNode *last); /* 0x405740 (ret 0xc) */

/* the hook entry (thiscall; ret 8) */
uint32_t CC_THISCALL S4R_CMapFile_ReleaseChunk(io::CMapFile *self, uint32_t id, uint32_t a); /* 0x404780 */
uint32_t CC_CDECL S4R_CMapFile_PeSectionRawOffset(const void *image, const char *name); /* 0x582500 (cdecl, ret 0) */

namespace io { class CMapFile; }

/* the save and map chunk file is 0x480 bytes and used on the stack of the callers */
#define CHUNKFILE_SIZE                      sizeof(io::CMapFile)
#define CHUNKFILE(p)                        ((io::CMapFile *)(p))
