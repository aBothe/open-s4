/**
 * @file CMapFile.cpp
 * @brief CFile, CMapFile
 * @details
 *   S4::CMapFile (io/CMapFile.hpp): the constructor (0x403810), the destructor (0x403CE0),
 */

/*
 * CMapFile.cpp - S4::CMapFile (io/CMapFile.hpp): the constructor (0x403810), the destructor (0x403CE0),
 * Open (0x403F90), Close (0x404220), the CRC of a file range (0x404E10) and the sub-object with its
 * wrappers around the CFile (0x406C50, 0x407500, 0x407520, 0x407560, 0x407580).
 *
 * Written from the assembly; the Ghidra output was used for the order of the calls. The VC6 tree code
 * the members use is rebuilt where it is verified in full: the iterator increments (0x4054A0, 0x4069A0),
 * the minimums (0x405F00, 0x4068A0), the subtree clears (0x405C50, 0x406360), the node factory (0x406920) and the
 * range erases (0x4053D0, 0x405740), the single-node erases (0x405850, 0x405F20) and the open of the
 * sub-object's file (0x406DE0). The EH frame of 0x406DE0 (unwinding only, no catch block) is not
 * reproduced. Errors are thrown as the original does (CBBException, ThrowInfo 0x60C650).
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "util/GameHeap.hpp"
#include "io/CFile.hpp"
#include "engine/bbsupport/CBBException.hpp"
#include "io/CFileEx.hpp"
#include "io/CMapFile.hpp"
#include "util/Crc32.hpp"
#include "Win32Imports.h"

using io::CFile;
using io::MapNode;
using io::MapFileSub;
using io::CMapFile;
using msvc6::MsvcString;



#define CFile_GetPosition(cf) (((long (CC_THISCALL *)(void *))VFUNC(cf, 4))(cf))
#define VTBL_CMapFile     ((const void *)EXE_ADDRESS(0x005C1B40))
#define VTBL_IFile_base   ((const void *)EXE_ADDRESS(0x005C1B48))
#define VTBL_CBBException ((const void *)EXE_ADDRESS(0x005C1B88))

/* KERNEL32 IsBadReadPtr, called through its import slot as the original does */
#define CSAVEFILE_CPP "D:\\Src\\SOURCESAFE\\SETTLERS4PROJECT\\S4_MAIN\\LoadSave\\CSaveFile.cpp"
/* 0x582500 (cdecl, two arguments: the image, the section name; ret 0): the section's name, read as the 8-byte field of the header and
 * compared with the string up to the string's terminator (a mismatch or a zero in the name ends the compare, as in the original). */
static bool PeSectionNameIs(const uint8_t *section, const char *name)
{
    for (uint32_t i = 0;; ++i) {
        if (section[i] != static_cast<uint8_t>(name[i]))
            return false;
        if (section[i] == 0)
            return true;
    }
}

/*
 * Original code (0x582500, cdecl; ret 0):
 *   image == 0: return 0; IsBadReadPtr(image, 0x40) or a non-"MZ" word: return 0
 *   nt = image + dword[image + 0x3C]; IsBadReadPtr(nt, 0xF8) or a non-"PE\0\0" dword: return 0
 *   count = word[nt + 6]; section = nt + 0xF8; for each of count sections of 0x28 bytes: when the name matches, return the
 *   dword at section + 0x14 (PointerToRawData). Else return 0.
 */
uint32_t CMapFile::PeSectionRawOffset(const void *image, const char *name)
{
    if (image == nullptr)
        return 0;
    const uint8_t *base = static_cast<const uint8_t *>(image);
    if (winapi::kernel32::IsBadReadPtr(base, 0x40) != 0)
        return 0;
    if (*reinterpret_cast<const uint16_t *>(base) != 0x5A4D)
        return 0;
    const uint8_t *nt = base + *reinterpret_cast<const uint32_t *>(base + 0x3C);
    if (winapi::kernel32::IsBadReadPtr(nt, 0xF8) != 0)
        return 0;
    if (*reinterpret_cast<const uint32_t *>(nt) != 0x4550)
        return 0;
    const uint32_t count = *reinterpret_cast<const uint16_t *>(nt + 6);
    const uint8_t *section = nt + 0xF8;
    for (uint32_t i = 0; i < count; ++i, section += 0x28) {
        if (PeSectionNameIs(section, name))
            return *reinterpret_cast<const uint32_t *>(section + 0x14);
    }
    return 0;
}

uint32_t CC_CDECL S4R_CMapFile_PeSectionRawOffset(const void *image, const char *name)
{
    const uint32_t result = CMapFile::PeSectionRawOffset(image, name);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the exception of Open and Close: the object is its vtable only (0x404200 writes it) */
void __attribute__((noinline)) S4R_ThrowCBBException()
{
    struct {
        const void *vptr;
    } exc = {VTBL_CBBException};
    msvc6::CxxThrowException(&exc, engine::bbsupport::CBBException::ThrowInfo());
    for (;;) {
    } /* not reached: _CxxThrowException does not return */
}

/* the buffer of a std::string shared with other copies: its count is the byte before it */
static void ReleaseShared(char *p)
{
    if (!p)
        return;
    char c = p[-1];
    if (c == 0 || c == -1)
        util::Free(p - 1);
    else
        p[-1] = (char)(c - 1);
}

/* ------------------------------------------------------------------------ */
/* the sub-object at CMapFile+0x08 and its CFile wrappers                     */
/* ------------------------------------------------------------------------ */

/* 0x406c50: the flag byte, the CFile with the name "test" and the delimiters " /\n\r\t" */
void MapFileSub::Init(uint8_t f)
{
    flag            = f;
    file.vptr       = VTBL_IFile_base;
    file.name.allocator = (char)f;
    file.name.ptr   = NULL;
    file.name.len   = 0;
    file.name.res   = 0;
    file.name.Assign("test");
    file.isTextMode = 1;
    file.delimiters.allocator = 0; /* the allocator byte is unused by the string */
    file.delimiters.ptr = NULL;
    file.delimiters.len = 0;
    file.delimiters.res = 0;
    file.delimiters.Assign(" /\n\r\t", 5);
    /* bug of the original kept: CFile::field28 is not initialised here */
    file.msvcFile = 0;
    error        = 0;
    file.vptr    = VTBL_CFile;
}

/* 0x407500: CFile::Close("File.h", 0); returns true */
bool MapFileSub::Close()
{
    S4R_CFile_Close(&file, FILE_H, 0);
    return true;
}

/* 0x407520: one item of `size` bytes; the count read times the size, or -1 after an error */
int MapFileSub::Read(void *buf, unsigned size)
{
    int n = (int)S4R_CFile_Read(&file, buf, size, 1, FILE_H, 0);
    if (error != 0)
        return -1;
    return n * (int)size;
}

/* 0x407560: write `size` bytes */
void MapFileSub::Write(const void *buf, unsigned size)
{
    S4R_CFile_Write(&file, buf, size, 1, FILE_H, 0);
}

/* 0x407580: seek */
void MapFileSub::Seek(long offset, int origin)
{
    S4R_CFile_Seek(&file, offset, origin, FILE_H, 0);
}

void CC_THISCALL S4R_MapFileSub_Init(MapFileSub *self, int flag) { self->Init((uint8_t)flag); }
bool CC_THISCALL S4R_MapFileSub_Close(MapFileSub *self) { return self->Close(); }
int  CC_THISCALL S4R_MapFileSub_Read(MapFileSub *self, void *buf, unsigned size) { return self->Read(buf, size); }
void CC_THISCALL S4R_MapFileSub_Write(MapFileSub *self, const void *buf, unsigned size) { self->Write(buf, size); }
void CC_THISCALL S4R_MapFileSub_Seek(MapFileSub *self, long offset, int origin) { self->Seek(offset, origin); }

/* ------------------------------------------------------------------------ */
/* CMapFile                                                                  */
/* ------------------------------------------------------------------------ */

/* the shared nil node of one tree: created by its first user, counted by all */
static MapNode *AcquireNil(MapNode **nil, int *count)
{
    MapNode *fresh = util::Alloc<MapNode>();
    fresh->parent  = NULL;
    fresh->color   = 1;
    int lock;
    MSVCP60_Lockit_ctor(&lock);
    if (*nil == NULL) {
        *nil          = fresh;
        fresh->left   = NULL;
        fresh         = NULL;
        (*nil)->right = NULL;
    }
    *count = *count + 1;
    MSVCP60_Lockit_dtor(&lock);
    if (fresh)
        util::Free(fresh);
    return *nil;
}

/* the matching release (the destructor): the nil node is freed with its last user */
static void ReleaseNil(MapNode **nil, int *count)
{
    int lock;
    MSVCP60_Lockit_ctor(&lock);
    MapNode *dead = NULL;
    *count        = *count - 1;
    if (*count == 0) {
        dead = *nil;
        *nil = NULL;
    }
    MSVCP60_Lockit_dtor(&lock);
    if (dead)
        util::Free(dead);
}

/* 0x4054a0 (tree 1, nil CMapFile::Nil1()) and 0x4069a0 (tree 2): VC6 _Tree_iterator::operator++ on *it. The successor of the
   node: the leftmost node of its right subtree, else the first ancestor whose left child is on the path. */
static void IterIncNode(MapNode **it, MapNode *nil)
{
    MapNode *node = *it;
    if (node->right != nil) {
        MapNode *x = node->right;
        while (x->left != nil)
            x = x->left;
        *it = x;
        return;
    }
    MapNode *y = node->parent;
    if (node == y->right) {
        do {
            *it = y;
            y   = y->parent;
        } while (*it == y->right);
    }
    if ((*it)->right != y)
        *it = y;
}

/* 0x406770 (tree 1, nil CMapFile::Nil1()) and 0x406940 (tree 2): VC6 _Tree_iterator::operator-- on *it. A red header-like node whose
   parent's parent is itself moves to its right child; else the predecessor is the rightmost node of the left subtree, or
   the first ancestor that is not a left child (the node itself when it has no left child). */
static void DecNode(MapNode **it, MapNode *nil)
{
    MapNode *x = *it;
    if (x->color == 0 && x->parent->parent == x) {
        *it = x->right;
        return;
    }
    if (x->left != nil) {
        MapNode *y = x->left;
        while (y->right != nil)
            y = y->right;
        *it = y;
        return;
    }
    MapNode *child = x;
    MapNode *y     = x->parent;
    while (child == y->left) {
        child = y;
        y     = y->parent;
    }
    *it = y;
}

/* 0x405f00 (tree 1, nil CMapFile::Nil1(); cdecl, ret 0) and 0x4068a0 (tree 2): the leftmost node below node */
static MapNode *MinNode(MapNode *node, MapNode *nil)
{
    while (node->left != nil)
        node = node->left;
    return node;
}

/* 0x405c50 (tree 1) and 0x406360 (tree 2): frees the nodes of the subtree at node, the right subtree first, then the
   node itself; the left child is read after the right subtree is freed, as the original does. */
static void ClearSubtree(MapNode *node, MapNode *nil)
{
    while (node != nil) {
        ClearSubtree(node->right, nil);
        MapNode *next = node->left;
        util::Free(node);
        node = next;
    }
}

/* 0x403810 */
CMapFile *CC_THISCALL S4R_CMapFile_ctor(CMapFile *self, int flag)
{
    self->Construct((uint8_t)flag);
    return self; /* the original returns this in eax (mov eax, esi), the callers use it */
}

/* 0x4043D0 (thiscall, no arguments; ret 0): sets the byte at +4 (closed) to 1; CRandomMaps flags the map file this way. */
void CMapFile::SetClosedFlag()
{
    closed = 1;
}

void CC_THISCALL S4R_CMapFile_SetClosedFlag(CMapFile *self)
{
    self->SetClosedFlag();
}

void CMapFile::Construct(uint8_t a)
{
    closed = 0;
    isOpen = 0;
    sub.Init(a); /* 0x406c50 */
    name.allocator = (char)a; /* the flag goes into the string's allocator byte, as the original does */
    name.ptr       = NULL;
    name.len       = 0;
    name.res       = 0;
    position       = 0;
    header         = 0;
    trees1.flagA   = a;
    trees1.flagB   = a;
    trees1.extra   = 0;
    trees1.size    = 0;
    trees2.flagA   = a;
    trees2.flagB   = a;
    trees2.extra   = 0;
    trees2.size    = 0;
    inited         = 1;

    /* the trees: a header node whose parent is the shared nil node, as VC6's _Tree builds it */
    MapNode *nil1 = AcquireNil(&CMapFile::Nil1(), &CMapFile::NilCount1());
    MapNode *h1   = util::Alloc<MapNode>();
    h1->parent    = nil1;
    h1->color     = 0;
    h1->left      = h1;
    h1->right     = h1;
    trees1.head   = h1;

    MapNode *nil2 = AcquireNil(&CMapFile::Nil2(), &CMapFile::NilCount2());
    MapNode *h2   = NewNode(nil2, 0);
    h2->left      = h2;
    h2->right     = h2;
    trees2.head   = h2;

    vptr = VTBL_CMapFile;
    for (unsigned i = 0; i < 256; i++)
        table[i] = 0;
}

/* 0x403ce0 (the deleting destructor 0x4039d0, ScalarDtor, calls it) */
void CC_FASTCALL S4R_CMapFile_dtor(CMapFile *self) { self->Destruct(); }

/* 0x4039d0 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor, virtual slot 0 of the
   vtable 0x5C1B40: Destruct (0x403CE0), then game_delete when bit 0 of the flags is set */
CMapFile *CMapFile::ScalarDtor(uint8_t flags)
{
    Destruct();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

CMapFile *CC_THISCALL S4R_CMapFile_ScalarDtor(CMapFile *self, uint8_t flags)
{
    CMapFile *result = self->ScalarDtor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

void CMapFile::Destruct()
{
    vptr = VTBL_CMapFile;
    if (isOpen)
        Close();

    MapNode *out = NULL;
    /* tree 2 */
    trees2.EraseRange2(&out, trees2.head->left, trees2.head);
    util::Free(trees2.head);
    trees2.head = NULL;
    trees2.size = 0;
    ReleaseNil(&CMapFile::Nil2(), &CMapFile::NilCount2());

    /* tree 1 */
    trees1.EraseRange1(&out, trees1.head->left, trees1.head);
    util::Free(trees1.head);
    trees1.head = NULL;
    trees1.size = 0;
    ReleaseNil(&CMapFile::Nil1(), &CMapFile::NilCount1());

    /* the name, released inline as the original does */
    ReleaseShared(name.ptr);
    name.ptr = NULL;
    name.len = 0;
    name.res = 0;

    /* the CFile: closed, its delimiters and its name ("test") released */
    sub.file.vptr = VTBL_CFile;
    S4R_CFile_Close(&sub.file, FILE_H, 0);
    sub.file.delimiters.Free();
    ReleaseShared(sub.file.name.ptr);
    sub.file.name.ptr = NULL;
    sub.file.name.len = 0;
    sub.file.name.res = 0;
    sub.file.vptr     = VTBL_IFile_base;
}

/* 0x403f90 */
void CC_THISCALL S4R_CMapFile_Open(CMapFile *self, const MsvcString *name, unsigned mode, int check)
{
    self->Open(name, mode, (check & 0xFF) != 0);
}

void CMapFile::Open(const MsvcString *n, unsigned m, bool check)
{
    /* name = *n; a name that is this object's own name changes nothing (the original erases nothing) */
    if (n != &name)
        name.Assign(*n);

    isOpen = 1;
    mode   = m;

    if (m & 1) {
        /* read: the self-test of the file system, the position, the header word and the magic */
        sub.OpenWithSivMap(n, m);
        position = (int)S4R_CFile_Tell(&sub.file, FILE_H, 0);
        sub.Read(&header, 4);
        unsigned magic = 0;
        sub.Read(&magic, 4);
        if (magic != 0x1F && magic != 0x28) {
            sub.Close();
            S4R_ThrowCBBException();
        }
        long end = CFile_GetPosition(&sub.file);
        sub.Seek((long)position + 8, 0);
        if (check) {
            if (Crc((unsigned)position + 8, (unsigned)end) != header) {
                sub.Close();
                S4R_ThrowCBBException();
            }
        }
    } else if (m & 2) {
        /* write: the self-test for writing, the position, the header word and the magic of a save */
        sub.OpenWithSivMap(n, 3);
        unsigned magic = 0x1F;
        position       = (int)CFile_GetPosition(&sub.file);
        sub.Write(&header, 4);
        sub.Write(&magic, 4);
    }
}

/* 0x404220 */
void CC_FASTCALL S4R_CMapFile_Close(CMapFile *self) { self->Close(); }

void CMapFile::Close()
{
    /* the values (the chunks' data) of tree 1 are freed; the nodes stay until the tree is cleared */
    MapNode *hdr = trees1.head;
    MapNode *n   = hdr->left;
    while (n != hdr) {
        util::Free(n->value);
        MapNode *r = n->right;
        if (r != CMapFile::Nil1()) {
            n = TreeMin1(r);
        } else {
            MapNode *y = n->parent;
            if (n == y->right) {
                do {
                    n = y;
                    y = y->parent;
                } while (n == y->right);
            }
            if (n->right != y)
                n = y;
        }
    }

    /* tree 1 is cleared: erased node by node when its count is 0, otherwise its root is freed at once */
    MapNode *out = NULL;
    if (trees1.size == 0) {
        MapNode *cur = trees1.head->left;
        while (cur != trees1.head) {
            MapNode *node = cur;
            IterInc1(&cur);
            trees1.EraseNode1(&out, node);
        }
    } else {
        ClearRoot1(trees1.head->parent);
        MapNode *h  = trees1.head;
        h->parent   = CMapFile::Nil1();
        trees1.size = 0;
        h->left     = h;
        h->right    = h;
        MapNode *first = NULL;
        trees1.First(&first);
    }

    /* tree 2: the same, without the value pass */
    MapNode *h2 = trees2.head;
    if (trees2.size == 0) {
        MapNode *cur = h2->left;
        while (cur != h2) {
            MapNode *node = cur;
            IterInc2(&cur);
            trees2.EraseNode2(&out, node);
        }
    } else {
        ClearRoot2(h2->parent);
        MapNode *h  = trees2.head;
        h->parent   = CMapFile::Nil2();
        trees2.size = 0;
        h->left     = h;
        h->right    = h;
    }

    /* mode 2 (a written save): the CRC of the data is written at the end */
    if (mode == 2) {
        long end     = CFile_GetPosition(&sub.file);
        sub.Seek((long)position + 8, 0);
        unsigned crc = Crc((unsigned)position + 8, (unsigned)end);
        sub.Seek((long)position, 0);
        sub.Write(&crc, 4);
    }

    sub.Close();
    closed = 0;
    header = 0;
    isOpen = 0;
    for (unsigned i = 0; i < 256; i++)
        table[i] = 0;
}

/* 0x404e10 */
unsigned CC_THISCALL S4R_CMapFile_Crc(CMapFile *self, unsigned from, unsigned to) { return self->Crc(from, to); }

/* 0x405180 (thiscall, one argument: the out pointer; ret 4): MapTree::First. The out pointer gets head->left. */
void io::MapTree::First(io::MapNode **out)
{
    *out = head->left;
}

void CC_THISCALL S4R_MapTree_First(io::MapTree *self, io::MapNode **out)
{
    self->First(out);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x4054a0: the iterator of tree 1 moves to its successor */
void CMapFile::IterInc1(MapNode **it) { IterIncNode(it, CMapFile::Nil1()); }

/* 0x4069a0: the same for tree 2 */
void CMapFile::IterInc2(MapNode **it) { IterIncNode(it, CMapFile::Nil2()); }

/* 0x406770: the iterator of tree 1 moves to its predecessor */
void CMapFile::IterDec1(MapNode **it) { DecNode(it, CMapFile::Nil1()); }

/* 0x406940: the same for tree 2 */
void CMapFile::IterDec2(MapNode **it) { DecNode(it, CMapFile::Nil2()); }

/* 0x406810 (tree 2, nil CMapFile::Nil2(); thiscall, one argument: the key pointer; ret 4): VC6 lower_bound. The search starts at the
   root (head->parent); a node whose key is >= the key becomes the result and the search goes left, else right. The result
   starts as the head (eax = head when nothing qualifies). */
MapNode *io::MapTree::LowerBound2(const uint32_t *key)
{
    MapNode *result = head;
    MapNode *node   = head->parent;
    while (node != CMapFile::Nil2()) {
        if (node->key >= *key) {
            result = node;
            node   = node->left;
        } else {
            node = node->right;
        }
    }
    return result;
}

/* 0x405f00 (cdecl): the leftmost node below node, tree 1 */
MapNode *CMapFile::TreeMin1(MapNode *node) { return MinNode(node, CMapFile::Nil1()); }

/* 0x4068a0 (cdecl, one argument, ret 0): the same for tree 2. eax = the leftmost node (the caller at 0x4057cd reads it). */
MapNode *CMapFile::TreeMin2(MapNode *node) { return MinNode(node, CMapFile::Nil2()); }

/* 0x405c50: frees the subtree of tree 1 at node (the tree in ecx is not read by the original) */
void CMapFile::ClearRoot1(MapNode *node) { ClearSubtree(node, CMapFile::Nil1()); }

/* 0x406360: the same for tree 2 */
void CMapFile::ClearRoot2(MapNode *node) { ClearSubtree(node, CMapFile::Nil2()); }

/* 0x406920: a block of 0x18 bytes (util::Alloc, the game's operator new): the parent and the color are set, the
   links are left as they are (the callers set them). The ecx of the original is not read. */
MapNode *CMapFile::NewNode(MapNode *parent, unsigned color)
{
    MapNode *n = util::Alloc<MapNode>();
    n->parent  = parent;
    n->color   = (int)color;
    return n;
}

/* VC6 _Tree::_Lrotate / _Rrotate, inlined in the erase */
static void RotateLeft(io::MapTree *tree, MapNode *x, MapNode *nil)
{
    MapNode *y = x->right;
    x->right   = y->left;
    if (y->left != nil)
        y->left->parent = x;
    y->parent = x->parent;
    if (x == tree->head->parent)
        tree->head->parent = y;
    else if (x == x->parent->left)
        x->parent->left = y;
    else
        x->parent->right = y;
    y->left   = x;
    x->parent = y;
}

static void RotateRight(io::MapTree *tree, MapNode *x, MapNode *nil)
{
    MapNode *y = x->left;
    x->left    = y->right;
    if (y->right != nil)
        y->right->parent = x;
    y->parent = x->parent;
    if (x == tree->head->parent)
        tree->head->parent = y;
    else if (x == x->parent->right)
        x->parent->right = y;
    else
        x->parent->left = y;
    y->right  = x;
    x->parent = y;
}

/* 0x405850 (tree 1) and 0x405f20 (tree 2): VC6 _Tree::erase(iterator). The two differ only in the nil node and the
   iterator increment. The colors are 1 black, 0 red. x->parent is written even when x is the nil node. */
static MapNode **EraseNode(io::MapTree *tree, MapNode *nil, MapNode **out, MapNode *z)
{
    MapNode *next = z;
    IterIncNode(&next, nil);

    MapNode *x;
    MapNode *y = z; /* the node that leaves its place */
    if (z->left == nil) {
        x = z->right;
    } else if (z->right == nil) {
        x = z->left;
    } else {
        y = MinNode(z->right, nil);
        x = y->right;
    }

    int lock;
    MSVCP60_Lockit_ctor(&lock);
    if (y != z) {
        z->left->parent = y;
        y->left         = z->left;
        if (y == z->right) {
            x->parent = y;
        } else {
            x->parent          = y->parent;
            y->parent->left    = x;
            y->right           = z->right;
            z->right->parent   = y;
        }
        if (tree->head->parent == z)
            tree->head->parent = y;
        else if (z->parent->left == z)
            z->parent->left = y;
        else
            z->parent->right = y;
        y->parent = z->parent;
        int color = y->color;
        y->color  = z->color;
        z->color  = color;
        y         = z;
    } else {
        x->parent = y->parent;
        if (tree->head->parent == z)
            tree->head->parent = x;
        else if (z->parent->left == z)
            z->parent->left = x;
        else
            z->parent->right = x;
        if (tree->head->left == z) {
            if (z->right == nil)
                tree->head->left = z->parent;
            else
                tree->head->left = MinNode(x, nil);
        }
        if (tree->head->right == z) {
            if (z->left == nil) {
                tree->head->right = z->parent;
            } else {
                MapNode *m = x;
                while (m->right != nil)
                    m = m->right;
                tree->head->right = m;
            }
        }
    }

    if (y->color == 1) {
        while (x != tree->head->parent && x->color == 1) {
            if (x == x->parent->left) {
                MapNode *w = x->parent->right;
                if (w->color == 0) {
                    w->color         = 1;
                    x->parent->color = 0;
                    RotateLeft(tree, x->parent, nil);
                    w = x->parent->right;
                }
                if (w->left->color == 1 && w->right->color == 1) {
                    w->color = 0;
                    x        = x->parent;
                } else {
                    if (w->right->color == 1) {
                        w->left->color = 1;
                        w->color       = 0;
                        RotateRight(tree, w, nil);
                        w = x->parent->right;
                    }
                    w->color         = x->parent->color;
                    x->parent->color = 1;
                    w->right->color  = 1;
                    RotateLeft(tree, x->parent, nil);
                    break;
                }
            } else {
                MapNode *w = x->parent->left;
                if (w->color == 0) {
                    w->color         = 1;
                    x->parent->color = 0;
                    RotateRight(tree, x->parent, nil);
                    w = x->parent->left;
                }
                if (w->right->color == 1 && w->left->color == 1) {
                    w->color = 0;
                    x        = x->parent;
                } else {
                    if (w->left->color == 1) {
                        w->right->color = 1;
                        w->color        = 0;
                        RotateLeft(tree, w, nil);
                        w = x->parent->left;
                    }
                    w->color         = x->parent->color;
                    x->parent->color = 1;
                    w->left->color   = 1;
                    RotateRight(tree, x->parent, nil);
                    break;
                }
            }
        }
        x->color = 1;
    }
    MSVCP60_Lockit_dtor(&lock);

    util::Free(y);
    tree->size--;
    *out = next;
    return out;
}

/* 0x406690 (tree 1, nil CMapFile::Nil1(); thiscall, one argument: x; ret 4; eax = y): the left rotation of x, returns the right child */
io::MapNode *io::MapTree::RotateLeftNode1(MapNode *x)
{
    MapNode *y = x->right;
    RotateLeft(this, x, CMapFile::Nil1());
    return y;
}

/* 0x406840 (tree 2, nil CMapFile::Nil2()): the same for tree 2 */
io::MapNode *io::MapTree::RotateLeftNode2(MapNode *x)
{
    MapNode *y = x->right;
    RotateLeft(this, x, CMapFile::Nil2());
    return y;
}

io::MapNode **io::MapTree::EraseNode1(MapNode **out, MapNode *node) { return EraseNode(this, CMapFile::Nil1(), out, node); }

io::MapNode **io::MapTree::EraseNode2(MapNode **out, MapNode *node) { return EraseNode(this, CMapFile::Nil2(), out, node); }

/* 0x4053d0 (tree 1) and 0x405740 (tree 2): VC6 erase(first, last). Each node of [first, last) is erased by the
   tree's single-node erase after its successor is taken. A range that is the
   whole non-empty tree frees every node instead and resets the header. *out = the iterator after the range. eax = out. */
static MapNode **EraseRange(io::MapTree *tree, MapNode *nil, MapNode **(io::MapTree::*eraseNode)(MapNode **, MapNode *),
                            MapNode **out, MapNode *first, MapNode *last)
{
    MapNode *head = tree->head;
    if (tree->size != 0 && first == head->left && last == head) {
        ClearSubtree(head->parent, nil);
        head->parent = nil;
        tree->size   = 0;
        head->left   = head;
        head->right  = head;
        *out         = head->left;
        return out;
    }
    MapNode *cur = first;
    while (cur != last) {
        MapNode *node = cur;
        IterIncNode(&cur, nil);
        MapNode *erased = NULL;
        (tree->*eraseNode)(&erased, node);
    }
    *out = cur;
    return out;
}

io::MapNode **io::MapTree::EraseRange1(MapNode **out, MapNode *first, MapNode *last)
{
    return EraseRange(this, CMapFile::Nil1(), &io::MapTree::EraseNode1, out, first, last);
}

io::MapNode **io::MapTree::EraseRange2(MapNode **out, MapNode *first, MapNode *last)
{
    return EraseRange(this, CMapFile::Nil2(), &io::MapTree::EraseNode2, out, first, last);
}

MapNode **CC_THISCALL S4R_MapTree_EraseNode1(io::MapTree *self, MapNode **out, MapNode *node)
{
    MapNode **r = self->EraseNode1(out, node);
    S4R_NO_TAIL_JUMP();
    return r;
}
MapNode **CC_THISCALL S4R_MapTree_EraseNode2(io::MapTree *self, MapNode **out, MapNode *node)
{
    MapNode **r = self->EraseNode2(out, node);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x406de0: the file of the sub-object is opened. The save files hold their data behind a prefix whose size is the
 * dword at the raw offset of the "sivmap" section of the image; gamedata\map.dat is that image. The EH frame
 * (unwinding of the local CFileEx) is not reproduced. */
bool io::MapFileSub::OpenWithSivMap(const MsvcString *name, unsigned mode)
{
    if (mode & 2) {
        S4R_CFile_Open(&file, name, 0x1A, CSAVEFILE_CPP, 0x47);

        io::CFileEx image;
        FileEx_Construct(&image);
        S4R_CFileEx_OpenC(FileEx_Base(&image), "gamedata\\map.dat", 6, false, FILEEX_H, 0x5C);
        uint8_t *data = util::NewBytes<uint8_t>((size_t)S4R_CFileEx_GetSize(&image));
        S4R_CFileEx_Read(FileEx_Base(&image), data, (int)S4R_CFileEx_GetSize(&image), 1, FILEEX_H, 0x6E);
        S4R_CFileEx_Seek(FileEx_Base(&image), 0, 0, FILEEX_H, 0x81);
        uint32_t offset = CMapFile::PeSectionRawOffset(data, "sivmap");
        if (offset > 0 && offset < (uint32_t)S4R_CFileEx_GetSize(&image))
            *reinterpret_cast<uint32_t *>(data + offset) = (uint32_t)S4R_CFileEx_GetSize(&image);
        S4R_CFile_Write(&file, data, (size_t)S4R_CFileEx_GetSize(&image), 1, FILE_H, 0);
        util::Free(data);
        S4R_CFileEx_Close(FileEx_Base(&image), FILEEX_H, 0x92);
        FileEx_Destruct(&image);
    } else if (mode & 1) {
        uint32_t offset = 0;
        io::CFileEx image;
        FileEx_Construct(&image);
        S4R_CFileEx_Open(FileEx_Base(&image), name, 6, true, CSAVEFILE_CPP, 0x68);
        offset = CMapFile::PeSectionRawOffset(S4R_CFileEx_GetData(FileEx_Base(&image)), "sivmap");
        S4R_CFileEx_Close(FileEx_Base(&image), FILEEX_H, 0x92);

        S4R_CFile_Open(&file, name, 6, CSAVEFILE_CPP, 0x72);
        S4R_CFile_Seek(&file, (long)offset, 0, FILE_H, 0);
        if (offset > 0) {
            /* the dword there is read over the offset itself, and is the position of the data */
            S4R_CFile_Read(&file, &offset, 4, 1, FILE_H, 0);
            S4R_CFile_Seek(&file, (long)offset, 0, FILE_H, 0);
        }
        FileEx_Destruct(&image);
    }
    return true;
}

bool CC_THISCALL S4R_MapFileSub_OpenWithSivMap(io::MapFileSub *self, const MsvcString *name, unsigned mode)
{
    bool r = self->OpenWithSivMap(name, mode);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* hook entry points of the tree helpers (the thiscall ones take the object or the iterator in ecx) */
void CC_THISCALL S4R_CMapFile_IterInc1(MapNode **it) { CMapFile::IterInc1(it); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CMapFile_IterInc2(MapNode **it) { CMapFile::IterInc2(it); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CMapFile_IterDec1(MapNode **it) { CMapFile::IterDec1(it); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CMapFile_IterDec2(MapNode **it) { CMapFile::IterDec2(it); S4R_NO_TAIL_JUMP(); }
MapNode *CC_THISCALL S4R_MapTree_LowerBound2(io::MapTree *self, const uint32_t *key)
{
    MapNode *r = self->LowerBound2(key);
    S4R_NO_TAIL_JUMP();
    return r;
}
MapNode *CC_THISCALL S4R_MapTree_RotateLeftNode1(io::MapTree *self, MapNode *x)
{
    MapNode *r = self->RotateLeftNode1(x);
    S4R_NO_TAIL_JUMP();
    return r;
}
MapNode *CC_THISCALL S4R_MapTree_RotateLeftNode2(io::MapTree *self, MapNode *x)
{
    MapNode *r = self->RotateLeftNode2(x);
    S4R_NO_TAIL_JUMP();
    return r;
}
MapNode *CC_CDECL S4R_CMapFile_TreeMin1(MapNode *node)
{
    MapNode *r = CMapFile::TreeMin1(node);
    S4R_NO_TAIL_JUMP();
    return r;
}
MapNode *CC_CDECL S4R_CMapFile_TreeMin2(MapNode *node)
{
    MapNode *r = CMapFile::TreeMin2(node);
    S4R_NO_TAIL_JUMP();
    return r;
}
void CC_THISCALL S4R_CMapFile_ClearRoot1(void *, MapNode *node) { CMapFile::ClearRoot1(node); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CMapFile_ClearRoot2(void *, MapNode *node) { CMapFile::ClearRoot2(node); S4R_NO_TAIL_JUMP(); }
MapNode *CC_THISCALL S4R_CMapFile_NewNode(void *, MapNode *parent, unsigned color)
{
    MapNode *r = CMapFile::NewNode(parent, color);
    S4R_NO_TAIL_JUMP();
    return r;
}
MapNode **CC_THISCALL S4R_MapTree_EraseRange1(io::MapTree *self, MapNode **out, MapNode *first, MapNode *last)
{
    MapNode **r = self->EraseRange1(out, first, last);
    S4R_NO_TAIL_JUMP();
    return r;
}
MapNode **CC_THISCALL S4R_MapTree_EraseRange2(io::MapTree *self, MapNode **out, MapNode *first, MapNode *last)
{
    MapNode **r = self->EraseRange2(out, first, last);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* The CRC-32 (table at 0xA34120) of the bytes from `from` to `to`, read through the file; the result
   is the low 16 bits with their bytes swapped. The file is put back at the tell position afterwards. */
unsigned CMapFile::Crc(unsigned from, unsigned to)
{
    uint32_t crc = 0;
    if (from < to) {
        unsigned count = to - from;
        do {
            uint32_t b = 0;
            sub.Read(&b, 1);
            crc = util::Crc32::Update(crc, static_cast<uint8_t>(b));
        } while (--count != 0);
    }
    sub.Seek((long)position, 0);
    return util::Crc32::Swapped16(crc);
}
