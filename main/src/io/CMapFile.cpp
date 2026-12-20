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
 * the members use (the std::map of chunks, its node factory and its erase / successor helpers) stays
 * original and is called through its addresses below, so the nodes and the shared nil nodes keep their
 * layout exactly. Errors are thrown as the original does (CBBException, ThrowInfo 0x60C650); the
 * self-test of a file (0x406DE0) and the chunk reader / writer of the save file are still original.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "io/CFile.hpp"
#include "io/CMapFile.hpp"

using io::CFile;
using io::MapNode;
using io::MapFileSub;
using io::CMapFile;
using msvc6::MsvcString;


/* the shared nil nodes of the two trees and their reference counts (VC6 _Tree) */
#define g_nil1      GAME_VAR(MapNode *, 0x006829C0)
#define g_nilCount1 GAME_VAR(int, 0x006829BC)
#define g_nil2      GAME_VAR(MapNode *, 0x006829B8)
#define g_nilCount2 GAME_VAR(int, 0x006829B4)
#define CRC_TABLE   ((const uint32_t *)0x00A34120)

#define VTBL_CMapFile     ((const void *)0x005C1B40)
#define VTBL_IFile_base   ((const void *)0x005C1B48)
#define VTBL_CBBException ((const void *)0x005C1B88)
#define TI_CBBException   ((const void *)0x0060C650)

/* the original functions, with the conventions of their disassembly */
#define Map_SelfTest(self, name, mode) \
    ((bool (CC_THISCALL *)(void *, const MsvcString *, unsigned))0x00406DE0)(self, name, mode)
#define Map_TreeClearRange1(self, out, first, last) \
    ((void (CC_THISCALL *)(void *, void *, MapNode *, MapNode *))0x004053D0)(self, out, first, last)
#define Map_TreeClearRange2(self, out, first, last) \
    ((void (CC_THISCALL *)(void *, void *, MapNode *, MapNode *))0x00405740)(self, out, first, last)
#define Map_TreeErase1(self, out, node) ((void (CC_THISCALL *)(void *, void *, MapNode *))0x00405850)(self, out, node)
#define Map_TreeErase2(self, out, node) ((void (CC_THISCALL *)(void *, void *, MapNode *))0x00405F20)(self, out, node)
#define Map_TreeInc1(iter) ((void (CC_THISCALL *)(MapNode **))0x004054A0)(iter)
#define Map_TreeInc2(iter) ((void (CC_THISCALL *)(MapNode **))0x004069A0)(iter)
#define Map_TreeMin(node)  ((MapNode * (CC_CDECL *)(MapNode *))0x00405F00)(node)
#define Map_TreeClearRoot1(self, root) ((void (CC_THISCALL *)(void *, MapNode *))0x00405C50)(self, root)
#define Map_TreeClearRoot2(self, root) ((void (CC_THISCALL *)(void *, MapNode *))0x00406360)(self, root)
#define Map_NodeFactory(nil, flag) \
    ((MapNode * (CC_THISCALL *)(void *, MapNode *, unsigned))0x00406920)(NULL, nil, flag)
#define CFile_GetPosition(cf) (((long (CC_THISCALL *)(void *))VFUNC(cf, 4))(cf))

/* the exception of Open and Close: the object is its vtable only (0x404200 writes it) */
void __attribute__((noinline)) S4R_ThrowCBBException()
{
    struct {
        const void *vptr;
    } exc = {VTBL_CBBException};
    ((void (CC_STDCALL *)(void *, const void *))0x005B0280)(&exc, TI_CBBException);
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
    file.field14    = 1;
    file.delimiters.allocator = 0; /* the allocator byte is unused by the string */
    file.delimiters.ptr = NULL;
    file.delimiters.len = 0;
    file.delimiters.res = 0;
    file.delimiters.Assign(" /\n\r\t", 5);
    /* bug of the original kept: CFile::field28 is not initialised here */
    file.field2c = 0;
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

/* 0x403810 */
CMapFile *CC_THISCALL S4R_CMapFile_ctor(CMapFile *self, int flag)
{
    self->Construct((uint8_t)flag);
    return self; /* the original returns this in eax (mov eax, esi), the callers use it */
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
    MapNode *nil1 = AcquireNil(&g_nil1, &g_nilCount1);
    MapNode *h1   = util::Alloc<MapNode>();
    h1->parent    = nil1;
    h1->color     = 0;
    h1->left      = h1;
    h1->right     = h1;
    trees1.head   = h1;

    MapNode *nil2 = AcquireNil(&g_nil2, &g_nilCount2);
    MapNode *h2   = Map_NodeFactory(nil2, 0);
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
    Map_TreeClearRange2(&trees2, &out, trees2.head->left, trees2.head);
    util::Free(trees2.head);
    trees2.head = NULL;
    trees2.size = 0;
    ReleaseNil(&g_nil2, &g_nilCount2);

    /* tree 1 */
    Map_TreeClearRange1(&trees1, &out, trees1.head->left, trees1.head);
    util::Free(trees1.head);
    trees1.head = NULL;
    trees1.size = 0;
    ReleaseNil(&g_nil1, &g_nilCount1);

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
        Map_SelfTest(&sub, n, m);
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
        Map_SelfTest(&sub, n, 3);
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
        if (r != g_nil1) {
            n = Map_TreeMin(r);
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
            Map_TreeInc1(&cur);
            Map_TreeErase1(&trees1, &out, node);
        }
    } else {
        Map_TreeClearRoot1(&trees1, trees1.head->parent);
        MapNode *h  = trees1.head;
        h->parent   = g_nil1;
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
            Map_TreeInc2(&cur);
            Map_TreeErase2(&trees2, &out, node);
        }
    } else {
        Map_TreeClearRoot2(&trees2, h2->parent);
        MapNode *h  = trees2.head;
        h->parent   = g_nil2;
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
            crc = (crc >> 8) ^ CRC_TABLE[(crc & 0xFF) ^ (b & 0xFF)];
        } while (--count != 0);
    }
    sub.Seek((long)position, 0);
    uint32_t r     = 0;
    unsigned shift = 8;
    crc &= 0xFFFF;
    do {
        r |= (crc & 0xFF) << (32 - shift);
        crc >>= 8;
        shift += 8;
    } while (shift <= 0x20);
    return r >> 16;
}
