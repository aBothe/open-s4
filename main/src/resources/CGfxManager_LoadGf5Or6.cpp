/*
 * CGfxManager_LoadGf5Or6.cpp - CGfxManager::LoadGf5Or6File (0x584640), the loader of the graphics files Gfx\<n>.gf5 and
 * Gfx\<n>.gf6 (the 5xx and 6xx variants of the image files of the .gfx loader LoadGfx, 0x5840F0).
 *
 * The steps are the ones of LoadGfx with the other file name: the name is "%s\%d.gf6" when m_highColor is set, else
 * "%s\%d.gf5" (m_path and the file number); a mapped load (mapped == 1) maps the file and takes the data of its
 * virtual base (slot 3), an unmapped load reads the whole file into a heap block; a loaded data pointer is kept in
 * gfx[file] with the mapped flag (the raw byte of the argument), the file object and its size (slot 4 of the file
 * object itself).
 *
 * Bug of the original kept: unmapped (mapped != 1), a successful load still reads the size through the NULL file
 * object, so the call crashes. No caller in S4_Main.exe (the hook is assumed unused).
 * Not rebuilt: the unwinding frame of the original (its FuncInfo 0x61C468 has no try block, only the cleanup of the
 * temporary name strings, which the rebuilt code frees on the normal path only).
 */
#include "s4.h"
#include "resources/CGfxManager.hpp"
#include "io/CFileEx.hpp"
#include "msvc6.h"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"

using io::CFileEx;
using resources::CGfxManager;
using msvc6::MsvcString;

/* the base of the IFileEx subobject, slot 3 of it: the data of a mapped file (the same as FileEx_VData in CGfxManager.cpp) */
static uint8_t *FileExMappedData(CFileEx *f)
{
    void *base = FileEx_Base(f);
    return ((uint8_t * (CC_THISCALL *)(void *))VFUNC(base, 3))(base);
}

/* slot 4 of the file object itself: its size (the call of 0x584640 on esi) */
static unsigned FileExSize(CFileEx *f)
{
    return ((unsigned (CC_THISCALL *)(CFileEx *))VFUNC(f, 4))(f);
}

/* std::string(s, 0, npos), the copy passed by value (the same as CopyString in CGfxManager.cpp) */
static MsvcString CopyNameString(const MsvcString &s)
{
    MsvcString copy;
    char       alloc = 0;
    msvcp_string_substr_ctor(&copy, &s, 0, (unsigned)-1, &alloc);
    return copy;
}

/* s.erase(0, npos); ~s (the same as EraseAndFree in CGfxManager.cpp) */
static void EraseNameAndFree(MsvcString *s)
{
    msvcp_string_erase(s, 0, MSVCP60_npos);
    s->Free();
}

/* 0x584640 (thiscall, three stack arguments: file, mapped (a byte, 1 = mapped), version; ret 0xC; returns al: 1 when
 * the data pointer of gfx[file] is set afterwards) */
bool CGfxManager::LoadGf5Or6File(int file, uint8_t mapped, int version)
{
    char path[260];
    crt_sprintf(path, m_highColor ? "%s\\%d.gf6" : "%s\\%d.gf5", m_path.CStr(), file);
    MsvcString name;
    name.Init(path);

    CFileEx *f = NULL;
    if (mapped == 1) {
        f = MapFile(CopyNameString(name), version);
        if (f)
            gfx[file].data = FileExMappedData(f);
        /* the store is skipped when the file did not map: a data pointer from before stays in gfx[file] */
    } else {
        gfx[file].data = LoadFile(CopyNameString(name), NULL, version);
    }
    if (!gfx[file].data) {
        EraseNameAndFree(&name);
        return false;
    }
    gfx[file].mapped = mapped;
    gfx[file].file   = f;
    /* bug of the original kept: unmapped, f is NULL here and the size is read through it */
    gfx[file].size = FileExSize(f);
    EraseNameAndFree(&name);
    return true;
}

/* hook entry point: the member with `this` in ECX (see CGfxManager.hpp) */
bool CC_THISCALL S4R_CGfxManager_LoadGf5Or6File(CGfxManager *self, int file, uint8_t mapped, int version)
{
    return self->LoadGf5Or6File(file, mapped, version);
}
