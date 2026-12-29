/**
 * @file CGfxManager.cpp
 * @brief CGfxManager: the graphics files of the game (the object at `g_pGfxManager`)
 * @details
 *   CGfxManager (`GfxManager.cpp` of the original). The graphics files `Gfx\<n>.*`: memory-mapped images and palettes,
 *   the index lists `.gil` / `.dil` / `.jil` / `.sil`, and the palette offsets read into memory and turned into
 *   pointers (0x583AA0-0x585C80, 0x586B10, 0x586FA0). GfxEngine's reload callback with the landscape textures,
 *   accessory icons and landscape objects (0x587BE0, 0x5873B0, 0x587400). The getters of the image of a settler,
 *   building, object, animal or icon in a direction and frame, with their frame counts (0x585E30-0x586860, 0x587D60).
 */

/*
 * CGfxManager.cpp - CGfxManager (GfxManager.cpp of the original): the graphics files Gfx\<n>.* of the
 * game and the GUI, and the getters through which the rest of the game finds an image
 *
 *   0x583AA0  constructor, 0x583C30 destructor, 0x583D80 Init (the files every game needs),
 *   0x583F30  SetAltLandscape
 *   0x583F40  EnableGfxFile: load the parts of file n that its type needs:
 *             0x5840F0 images (.gfx / landscape .gl5 .gl6 .gh5 .gh6, mapped),
 *             0x584990 .gil, 0x584C90 .dil, 0x584F80 .jil, 0x585270 .sil (read into memory),
 *             0x585530 palette (.p24 with 4444 palettes, else .p25 .p26 .pa5 .pa6, mapped),
 *             0x585980 palette offsets (.pil .pi2)
 *   0x585C80  DisableGfxFile (0x587EA0 calls it), n = -1: all
 *   0x586B10  LoadFile (read a whole file), 0x586FA0 MapFile, 0x5869E0 error message box,
 *             0x586EB0 string + text
 *   0x587BE0  GfxEngine's reload callback (landscape textures after a change of the render mode),
 *             0x5873B0 accessory icons and 0x587400 landscape objects and water indices for GfxEngine
 *   getters of the images of a job / direction / frame: 0x585E30 and 0x585E80 (the vtable, used by
 *   GuiEngine), 0x585EB0 / 0x585F20 settlers, 0x585FA0 / 0x586160 frame counts, 0x585FC0, 0x586030,
 *   0x586050, 0x586070, 0x586090 / 0x587D60, 0x5860C0, 0x5860E0, 0x586100, 0x586120, 0x586140,
 *   0x586370 buildings, 0x5864E0 / 0x586540 / 0x5865A0 landscape objects, 0x586600, 0x5866B0 animals,
 *   0x586730, 0x586770 / 0x586810, 0x586860 the screen rectangle of an image
 *
 * The C++ try/catch blocks of the original (catch (CBBFileException&) around the BaseLib file functions)
 * are emulated with CATCH_TYPE_TRY. 0x584640 (a loader of .gf5/.gf6 files, no caller anywhere) is in
 * CGfxManager_LoadGf5Or6.cpp. 0x587EB0, 0x587F90, 0x587FF0 and 0x588080 (image lookups, no caller either) are in CGfxManager_Image.cpp.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "util/MessageBox.hpp"

#include "io/CFileEx.hpp"
#include "io/FileLookup.hpp"
#include "WrapperTrace.hpp"
#include "resources/CGfxManager.hpp"
#include "msvc6.h"
#include "engine/IGfxEngine.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"

using io::CFileEx;
using resources::CGfxManager;
using msvc6::CatchTypeFrame;
using resources::GfxIndexList;
using resources::GfxImage;
using engine::IGfxEngine;
using msvc6::MsvcString;

#define GFXMANAGER_CPP "GfxManager.cpp"
/* the message of a failed open of the gfx files (the exe text at 0x6666EC) */
static const char *const kOpenFilesFailedMessage = "Could not open all necessary files!\nEs konnten nicht alle notwendigen Dateien ge\366ffnet werden!";
/* per file (GFX_FILES = 42 entries, the exe's table at 0x604A30; the next table starts right after it): number of directions of a job */
static const int kDirectionCounts[GFX_FILES] = {
    1,
    1,
    1,
    8,
    16,
    16,
    16,
    1,
    6,
    1,
    1,
    1,
    1,
    1,
    1,
    0,
    0,
    0,
    1,
    1,
    6,
    6,
    6,
    6,
    6,
    0,
    0,
    0,
    1,
    1,
    6,
    6,
    6,
    6,
    6,
    0,
    16,
    16,
    0,
    1,
    0,
    0,
};
/* per file (42 bytes at 0x604AD8): 1 for the files whose sil list is walked by FindImageEntry */
static const uint8_t kSequenceIndexFlags[GFX_FILES] = {
    0,
    0,
    0,
    1,
    0,
    1,
    0,
    1,
    1,
    0,
    1,
    1,
    1,
    1,
    1,
    0,
    0,
    0,
    0,
    0,
    1,
    1,
    1,
    1,
    1,
    0,
    0,
    0,
    0,
    0,
    1,
    1,
    1,
    1,
    1,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
};


/* MSVCP60 std::string members not in msvc6.h */


static inline uintptr_t *P(uintptr_t v) { return (uintptr_t *)v; }

/* ------------------------------------------------------------------------ */
/* BaseLib file objects                                                     */
/* ------------------------------------------------------------------------ */

/* CFileEx constructor as inlined here (the CFile part out of line) */
static void FileEx_ConstructOutOfLine(CFileEx *f)
{
    f->vbptr     = VBTBL_CFileEx;
    f->vbaseVptr = VTBL_IFileEx;
    S4R_CFile_ctor(&f->file);
    f->file.vptr = VTBL_CFileEx;
    int vb       = f->vbptr[1];
    *(const void **)((char *)&f->vbptr + vb) = VTBL_CFileEx_IFileEx;
    *(int *)((char *)&f->vbptr + vb - 4)     = vb - 0x20;
    f->file.isTextMode = 1;
    f->mappingHandle = 0;
    f->mappedView    = 0;
    f->isFromArchive = 0;
    f->isMapped      = 0;
    f->file.msvcFile = 0;
    f->fileSize      = 0;
    f->mapPosition   = 0;
}

/* virtual members of the IFileEx base */
static void FileEx_VOpen(CFileEx *f, const char *path, int mode, int a, const char *src, int line)
{
    void *base = FileEx_Base(f);
    ((void (CC_THISCALL *)(void *, const char *, int, int, const char *, int))VFUNC(base, 0))(base, path, mode, a, src, line);
}
static uint8_t *FileEx_VData(CFileEx *f)
{
    void *base = FileEx_Base(f);
    return ((uint8_t * (CC_THISCALL *)(void *))VFUNC(base, 3))(base);
}
static void FileEx_VClose(CFileEx *f)
{
    void *base = FileEx_Base(f);
    ((void (CC_THISCALL *)(void *, const char *, int))VFUNC(base, 8))(base, FILEEX_H, 0x92);
}
/* CFileEx slot 4 (GetSize, 0x58A2B0; the only body of the slot, rebuilt): called directly */
static unsigned FileEx_VSize(CFileEx *f)
{
    return static_cast<unsigned>(f->CallGetSize());
}

/* std::string(s, 0, npos), the copy passed by value */
static MsvcString CopyString(const MsvcString &s)
{
    MsvcString copy;
    char       alloc = 0;
    msvcp_string_substr_ctor(&copy, &s, 0, (unsigned)-1, &alloc);
    return copy;
}

/* s.erase(0, npos); ~s (as the original ends the life of its strings) */
static void EraseAndFree(MsvcString *s)
{
    msvcp_string_erase(s, 0, MSVCP60_npos);
    s->Free();
}

/* 0x586EB0: a + b (a copy of a when b is NULL), returned in *out */
extern "C" MsvcString *CC_CDECL S4R_GfxConcat(MsvcString *out, const MsvcString *a, const char *b)
{
    if (!b) {
        out->allocator = 0;
        out->ptr       = NULL;
        out->len       = 0;
        out->res       = 0;
        MSVCP60_AssignStr(out, a, 0, (unsigned)-1);
        return out;
    }
    MsvcString tmp;
    MSVCP60_Concat(&tmp, a, b);
    out->allocator = tmp.allocator;
    out->ptr       = NULL;
    out->len       = 0;
    out->res       = 0;
    MSVCP60_AssignStr(out, &tmp, 0, MSVCP60_npos);
    tmp.Free();
    return out;
}

/* m_error = intro + name + "\"!" and show it */
static void ShowFileError(CGfxManager *self, const char *intro, const MsvcString &name)
{
    self->m_error.Assign(intro);
    MsvcString tail;
    S4R_GfxConcat(&tail, &name, "\"!");
    msvcp_string_append_substr(&self->m_error, &tail, 0, MSVCP60_npos);
    EraseAndFree(&tail);
    self->ShowError(CopyString(self->m_error));
}

/* ------------------------------------------------------------------------ */
/* construction                                                             */
/* ------------------------------------------------------------------------ */

/* 0x583AA0 */
CGfxManager::CGfxManager(bool highColor, bool addOn, bool missionCD)
{
    m_path.InitEmpty();
    m_error.InitEmpty();
    m_highColor = highColor;
    memset(gfx, 0, sizeof(gfx));
    memset(palette, 0, sizeof(palette));
    memset(paletteIndex, 0, sizeof(paletteIndex));
    memset(gil, 0, sizeof(gil));
    memset(dil, 0, sizeof(dil));
    memset(jil, 0, sizeof(jil));
    memset(sil, 0, sizeof(sil));
    memset(unusedB2C, 0, sizeof(unusedB2C));
    m_path.Assign("Gfx");
    m_guiFile = -1;
    memset(CGfxManager::WarnedFiles(), 0, GFX_FILES);
    m_addOn        = addOn;
    m_missionCD    = missionCD;
    m_altLandscape = 0;
}

/* 0x583C30 */
CGfxManager::~CGfxManager() noexcept(false)
{
    DisableGfxFile(-1);
    EraseAndFree(&m_error);
    m_path.Free();
}

/* 0x583D80: the files every game needs, then the landscape textures through the reload callback */
bool CGfxManager::Init()
{
    EnableGfxFile(0x14, 0, true, 0x3A); /* settlers of the races */
    EnableGfxFile(0x16, 0, true, 0x3A);
    EnableGfxFile(0x15, 0, true, 0x3A);
    EnableGfxFile(0x17, 0, true, 0x3A);
    EnableGfxFile(0x18, 0, true, 0x3A);
    if (CGfxManager::LoadFile25())
        EnableGfxFile(0x19, 0, true, 0x3A);
    EnableGfxFile(10, 1, true, 0x3F); /* buildings */
    EnableGfxFile(12, 1, true, 0x3F);
    EnableGfxFile(11, 1, true, 0x3F);
    EnableGfxFile(13, 1, true, 0x3F);
    EnableGfxFile(14, 1, true, 0x3F);
    EnableGfxFile(3, 2, true, 10);
    EnableGfxFile(5, 3, true, 0x55); /* landscape objects */
    EnableGfxFile(7, 6, true, 0x1A); /* accessory icons */
    EnableGfxFile(8, 5, true, 0xD);  /* animals */
    if (engine::IGfxEngine::Current()->Use4444Palettes()) {
        EnableGfxFile(4, 7, true, 0x21);
        if (m_addOn || m_missionCD)
            EnableGfxFile(0x24, 7, true, 0xC);
    } else {
        EnableGfxFile(6, 7, true, 0x21);
        if (m_addOn || m_missionCD)
            EnableGfxFile(0x25, 7, true, 0xC);
    }
    EnableGfxFile(0x1E, 4, true, 9);
    EnableGfxFile(0x20, 4, true, 9);
    EnableGfxFile(0x1F, 4, true, 9);
    EnableGfxFile(0x22, 4, true, 9);
    /* quirk of the original kept: the results are not checked, Init always succeeds */
    S4R_GfxReload(1, true, !m_highColor);
    return true;
}

/* 0x583F40: type 0/1/3..7 everything, 2 without .sil, 8 images and .gil, 9 GUI images (palette for the
   GUI, remembered as m_guiFile), 10 only the images */
bool CGfxManager::EnableGfxFile(int file, int type, bool mapped, int version)
{
    BBSupportTracePrintF(2, "GfxManager.cpp: Enabling GfxFile %d", file);
    bool ok;
    switch (type) {
    case 0: case 1: case 3: case 4: case 5: case 6: case 7:
        ok = LoadGfx(file, mapped, version) && LoadGil(file, version) && LoadDil(file, version) &&
             LoadJil(file, version) && LoadSil(file, version);
        break;
    case 2:
        ok = LoadGfx(file, mapped, version) && LoadGil(file, version) && LoadDil(file, version) &&
             LoadJil(file, version);
        break;
    case 8:
        ok = LoadGfx(file, mapped, version) && LoadGil(file, version);
        break;
    case 9:
        if (LoadGfx(file, mapped, version) && LoadGil(file, version) && LoadPalette(file, version, true) &&
            LoadPaletteIndex(file, version, true)) {
            m_guiFile = file;
            return true;
        }
        return false;
    case 10:
        return LoadGfx(file, mapped, version);
    default:
        return false;
    }
    return ok && LoadPalette(file, version, false) && LoadPaletteIndex(file, version, false);
}

/* ------------------------------------------------------------------------ */
/* loading the parts of a file                                              */
/* ------------------------------------------------------------------------ */

/* 0x5840F0 */
bool CGfxManager::LoadGfx(int file, bool mapped, int version)
{
    char        path[260];
    const char *fmt;
    if (file == 2 || file == 0x29) /* the landscape textures */
        fmt = m_landscapeHigh ? (m_highColor ? "%s\\%d.gh6" : "%s\\%d.gh5") : (m_highColor ? "%s\\%d.gl6" : "%s\\%d.gl5");
    else
        fmt = "%s\\%d.gfx";
    crt_sprintf(path, fmt, m_path.CStr(), file);
    MsvcString name;
    name.Init(path);

    CFileEx *f = NULL;
    if (mapped == 1) {
        f = MapFile(CopyString(name), version);
        if (f)
            gfx[file].data = FileEx_VData(f);
        /* bug of the original kept: when the file cannot be opened, a still loaded file n is taken as success */
    } else {
        gfx[file].data = LoadFile(CopyString(name), NULL, version);
    }
    if (!gfx[file].data) {
        EraseAndFree(&name);
        return false;
    }
    gfx[file].mapped = mapped;
    gfx[file].file   = f;
    /* bug of the original kept (never reached: every caller maps the images): unmapped, the size is
       read through a NULL file object */
    gfx[file].size = FileEx_VSize(f);
    EraseAndFree(&name);
    return true;
}

/* the common part of the index list loaders: read <path>\<n>.<ext> */
static bool LoadIndexList(CGfxManager *self, GfxIndexList *list, const char *fmt, int file, int version, unsigned *size)
{
    char path[260];
    crt_sprintf(path, fmt, self->m_path.CStr(), file);
    MsvcString name;
    name.Init(path);
    list->data = (uintptr_t *)self->LoadFile(CopyString(name), size, version);
    EraseAndFree(&name);
    return list->data != NULL;
}

/* turn the file offsets of a list into pointers into `base` (an offset 0 means the first entry) */
static void RelocateIndexList(GfxIndexList *list, unsigned count, uintptr_t base)
{
    for (unsigned i = 0; i < count; i++) {
        uintptr_t off     = list->data[5 + i];
        list->data[5 + i] = (off ? off : 0x14) + base;
    }
}

/* 0x584990 */
bool CGfxManager::LoadGil(int file, int version)
{
    unsigned size;
    if (!LoadIndexList(this, &gil[file], "%s\\%d.gil", file, version, &size))
        return false;
    gil[file].count = (size - 0x14) >> 2;
    RelocateIndexList(&gil[file], gil[file].count, (uintptr_t)gfx[file].data);
    return true;
}

/* 0x584C90 */
bool CGfxManager::LoadDil(int file, int version)
{
    unsigned size;
    if (!LoadIndexList(this, &dil[file], "%s\\%d.dil", file, version, &size))
        return false;
    dil[file].count = (size - 0x14) >> 2;
    RelocateIndexList(&dil[file], dil[file].count, (uintptr_t)gil[file].data);
    return true;
}

/* 0x584F80 */
bool CGfxManager::LoadJil(int file, int version)
{
    unsigned size;
    if (!LoadIndexList(this, &jil[file], "%s\\%d.jil", file, version, &size))
        return false;
    jil[file].count = (size - 0x14) >> 2;
    RelocateIndexList(&jil[file], jil[file].count, (uintptr_t)dil[file].data);
    return true;
}

/* 0x585270: the entries stay file offsets */
bool CGfxManager::LoadSil(int file, int version)
{
    unsigned size;
    if (!LoadIndexList(this, &sil[file], "%s\\%d.sil", file, version, &size))
        return false;
    sil[file].count = (size - 0x14) >> 2;
    return true;
}

/* map a palette file into palette[file]; in catch (CBBFileException&) emulation */
static void __attribute__((noinline)) MapPalette(CGfxManager *self, const MsvcString &name, int file, int version,
                                                  bool guarded)
{
    volatile CatchTypeFrame frame;
    if (!guarded || CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        CFileEx *f = self->MapFile(CopyString(name), version);
        if (f) {
            self->palette[file].data = FileEx_VData(f);
            self->palette[file].file = f;
            self->palette[file].size = FileEx_VSize(f);
        }
        if (guarded)
            CatchType_End(frame);
    }
}

/* 0x585530: the 4444 RGBA palette when GfxEngine uses those (not for the GUI file 1 in GUI mode), else (or
   when it is missing) the 565 / 555 one */
bool CGfxManager::LoadPalette(int file, int version, bool gui)
{
    char       path[260];
    MsvcString name;
    name.InitEmpty();
    if ((!engine::IGfxEngine::Current()->IsGuiMode() || file != 1) && engine::IGfxEngine::Current()->Use4444Palettes()) {
        crt_sprintf(path, "%s\\%d.p24", m_path.CStr(), file);
        MsvcString tmp;
        tmp.Init(path);
        name.Assign(tmp);
        tmp.Free();
        MapPalette(this, name, file, version, true);
        if (palette[file].data) {
            EraseAndFree(&name);
            return true;
        }
        BBSupportTracePrintF(2, "WARNING: 4444 RGBA file %s not found!*****************", path);
    }
    const char *fmt = m_highColor ? (gui ? "%s\\%d.pa6" : "%s\\%d.p26") : (gui ? "%s\\%d.pa5" : "%s\\%d.p25");
    crt_sprintf(path, fmt, m_path.CStr(), file);
    MsvcString tmp;
    tmp.Init(path);
    name.Assign(tmp);
    tmp.Free();
    MapPalette(this, name, file, version, false);
    EraseAndFree(&name);
    /* quirk of the original kept: a missing palette is not an error */
    return true;
}

/* 0x585980: the palette offset of each image, made pointers into the palette */
bool CGfxManager::LoadPaletteIndex(int file, int version, bool gui)
{
    char path[260];
    crt_sprintf(path, gui ? "%s\\%d.pil" : "%s\\%d.pi2", m_path.CStr(), file);
    MsvcString name;
    name.Init(path);
    unsigned size;
    paletteIndex[file] = (uintptr_t *)LoadFile(CopyString(name), &size, version);
    EraseAndFree(&name);
    if (!paletteIndex[file])
        return false;
    GfxIndexList list = {paletteIndex[file], 0};
    RelocateIndexList(&list, (size - 0x14) >> 2, (uintptr_t)palette[file].data);
    return true;
}

/* 0x585C80: unload file n (-1: all) */
bool CGfxManager::DisableGfxFile(int file)
{
    if (file != -1)
        BBSupportTracePrintF(2, "GfxManager.cpp: Disabling GfxFile %d", file);
    int first = file != -1 ? file : 0;
    int end   = file != -1 ? file + 1 : GFX_FILES;
    for (int n = first; n < end; n++) {
        if (gfx[n].data) {
            if (gfx[n].mapped == 1) {
                FileEx_VClose(gfx[n].file);
                if (gfx[n].file)
                    CppDeleteObject(gfx[n].file, 6);
            } else {
                util::Free(gfx[n].data);
            }
            gfx[n].mapped = 0;
            gfx[n].file   = NULL;
            gfx[n].data   = NULL;
        }
        if (palette[n].data) {
            FileEx_VClose(palette[n].file);
            if (palette[n].file)
                CppDeleteObject(palette[n].file, 6);
            palette[n].mapped = 0;
            palette[n].file   = NULL;
            palette[n].data   = NULL;
        }
        if (paletteIndex[n]) {
            util::Free(paletteIndex[n]);
            paletteIndex[n] = NULL;
        }
        GfxIndexList *lists[4] = {&gil[n], &dil[n], &jil[n], &sil[n]};
        for (GfxIndexList *l : lists) {
            if (l->data) {
                util::Free(l->data);
                l->data = NULL; /* the count stays */
            }
        }
    }
    if (file != -1 && file == m_guiFile)
        m_guiFile = -1;
    return true;
}

/* ------------------------------------------------------------------------ */
/* files                                                                    */
/* ------------------------------------------------------------------------ */

/* 0x5869E0 */
void CGfxManager::ShowError(MsvcString text)
{
    util::ShowMessage(GetActiveWindow(), text.CStr(), "Error!", MB_ICONWARNING);
    EraseAndFree(&text);
}

/* the try block of LoadFile: open, size, read and close `f`; `stage` tells the catch block what is left to
   destroy (0 all of f, 1 its CFile part, 2 nothing) */
static bool __attribute__((noinline)) LoadFileTry(CFileEx *f, const char *path, unsigned *sizeOut, uint8_t **bufOut,
                                                   volatile int *stage)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        *stage = 0;
        FileEx_ConstructOutOfLine(f);
        S4R_CFileEx_OpenC(FileEx_Base(f), path, 6, 0, GFXMANAGER_CPP, 0x721);
        int size = (int)S4R_CFileEx_GetSize(f);
        if (size <= 0) {
            BBSupportTracePrintF(2, "CGfxManager::LoadFile : Couldn't get size of : %s", path);
            *bufOut = NULL;
        } else {
            uint8_t *buf = util::NewBytes<uint8_t>(size);
            *bufOut      = buf;
            S4R_CFileEx_Read(FileEx_Base(f), buf, 1, size, GFXMANAGER_CPP, 0x736);
            S4R_CFileEx_Close(FileEx_Base(f), FILEEX_H, 0x92);
            *sizeOut = size;
        }
        /* ~CFileEx */
        f->file.vptr = VTBL_CFileEx;
        int vb       = f->vbptr[1];
        *(const void **)((char *)&f->vbptr + vb) = VTBL_CFileEx_IFileEx;
        *(int *)((char *)&f->vbptr + vb - 4)     = vb - 0x20;
        S4R_CFileEx_Close(FileEx_Base(f), FILEEX_H, 0x92);
        *stage = 1;
        S4R_CFile_dtor(&f->file);
        *stage = 2;
        CatchType_End(frame);
        return true;
    }
    return false;
}

/* 0x586B10: read a whole file into a new block; NULL when it cannot be read */
uint8_t *CGfxManager::LoadFile(MsvcString name, unsigned *size, int version)
{
    CFileEx      f;
    uint8_t     *buf = NULL;
    unsigned     n   = 0;
    volatile int stage = -1;
    if (!io::CanOpenFile(name.CStr())) {
        BBSupportTracePrintF(2, "File %s could not be opened!", name.CStr());
        EraseAndFree(&name);
        return NULL;
    }
    if (!LoadFileTry(&f, name.CStr(), &n, &buf, &stage)) {
        if (stage == 0)
            FileEx_Destruct(&f);
        else if (stage == 1)
            S4R_CFile_dtor(&f.file);
        /* bug of the original kept: a block already allocated (the read failed) is not freed */
        BBSupportTracePrintF(2, "File %s could not be opened!", name.CStr());
        EraseAndFree(&name);
        return NULL;
    }
    if (!buf) {
        EraseAndFree(&name);
        return NULL;
    }
    if (size)
        *size = n;
    int got = *(int *)(buf + 0x10);
    if (version != -1 && got != version) {
        BBSupportTracePrintF(2, "Version incorrect for file \"%s\"!\nNeeded: %d, Got: %d !", name.CStr(), version, got);
        if (!CGfxManager::VersionWarned()) {
            ShowFileError(this, "Wrong version of file \"", name);
            CGfxManager::VersionWarned() = 1;
        }
    }
    EraseAndFree(&name);
    return buf;
}

/* IFileEx::Open in catch (CBBFileException&) emulation: false when it threw */
static bool __attribute__((noinline)) TryVOpen(CFileEx *f, const char *path, int line)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        FileEx_VOpen(f, path, 6, 1, GFXMANAGER_CPP, line);
        CatchType_End(frame);
        return true;
    }
    return false;
}

/* 0x586FA0: open a file memory-mapped; the CFileEx, or NULL */
CFileEx *CGfxManager::MapFile(MsvcString name, int version)
{
    if (!io::CanOpenFile(name.CStr())) {
        EraseAndFree(&name);
        return NULL;
    }
    CFileEx *f = util::Alloc<CFileEx>();
    if (f)
        FileEx_ConstructOutOfLine(f);
    /* bug of the original kept: f is used without a NULL test */
    if (!TryVOpen(f, name.CStr(), 0x772)) {
        /* bug of the original kept: the file object is not freed */
        EraseAndFree(&name);
        return NULL;
    }
    uint8_t *data = FileEx_VData(f);
    if (!data) {
        DWORD err = GetLastError();
        BBSupportTracePrintF(2, "Unable map view of file %s. LastError was: %d", name.CStr(), err);
        FileEx_VClose(f);
        if (f)
            CppDeleteObject(f, 6);
        ShowFileError(this, "Unable to open file \"", name);
        EraseAndFree(&name);
        return NULL;
    }
    int got = *(int *)(data + 0x10);
    if (version != -1 && got != version) {
        BBSupportTracePrintF(2, "Version incorrect for file \"%s\"!\nNeeded: %d, Got: %d !", name.CStr(), version, got);
        if (!CGfxManager::VersionWarned()) {
            ShowFileError(this, "Wrong version of file \"", name);
            CGfxManager::VersionWarned() = 1;
        }
    }
    EraseAndFree(&name);
    return f;
}

/* ------------------------------------------------------------------------ */
/* GfxEngine                                                                */
/* ------------------------------------------------------------------------ */

/* 0x5873B0: the 96 accessory icons (file 7) */
bool CGfxManager::PutAccessoryIcons()
{
    for (int i = 0; i < 96; i++)
        engine::IGfxEngine::Current()->PutAccessoryIcon(i, (void *)gil[7].data[5 + i], (void *)paletteIndex[7][5 + i]);
    return true;
}

/* image and palette of a landscape object (0x5864E0) */
namespace resources {
struct GfxImage {
    uintptr_t image, palette;
};
}

/* 0x587400: the image index ranges of the animated water and the landscape objects from index 0x1000 */
bool CGfxManager::PutLandscapeObjects()
{
    static const unsigned kWaves[16] = {0x20D, 0x20C, 0x211, 0x210, 0x20F, 0x20E, 0x212, 0x213,
                                        0x214, 0x205, 0x206, 0x207, 0x208,
                                        0x208, /* bug of the original kept: 0x209 meant */
                                        0x20A, 0x20B};
    int index = 0x1000;
    for (int w = 0; w < 16; w++) {
        engine::IGfxEngine::Current()->SetIndexWave(w + 1, index, S4R_GfxObjectFrames(this, kWaves[w]));
        index += S4R_GfxObjectFrames(this, kWaves[w]);
    }
    engine::IGfxEngine::Current()->SetIndexBorderstone(index, S4R_GfxObjectFrames(this, 0x215));
    S4R_GfxObjectFrames(this, 0x215);

    static const unsigned kObjects[17] = {0x20D, 0x20C, 0x211, 0x210, 0x20F, 0x20E, 0x212, 0x213, 0x214,
                                          0x205, 0x206, 0x207, 0x208, 0x209, 0x20A, 0x20B};
    GfxImage img;
    int      id = 0x1000;
    for (int k = 0; k < 16; k++) {
        unsigned n = S4R_GfxObjectFrames(this, kObjects[k]);
        for (unsigned i = 0; i < n; i++) {
            S4R_GfxGetObjectImage(this, &img, kObjects[k], i, 1);
            engine::IGfxEngine::Current()->PutLandscapeObject(id++, (void *)img.image, (void *)img.palette);
        }
    }
    unsigned stones = S4R_GfxObjectFrames(this, 0x215);
    if (stones != 8)
        BBSupportTracePrintF(2, "GfxManager.cpp: Number of boundary stones != 8 !!!!");
    for (int i = id; (unsigned)i < stones + id; i++) {
        S4R_GfxGetObjectImage(this, &img, 0x215, i - id, 1);
        engine::IGfxEngine::Current()->PutLandscapeObject(i, (void *)img.image, (void *)img.palette);
    }
    return true;
}

/* 0x587BE0: GfxEngine's reload callback. what = 1: load the landscape textures in the variant asked for
   and return their image table, 0: unload them */
void *CC_STDCALL S4R_GfxReload(int what, bool high, bool software)
{
    CGfxManager *m = resources::CGfxManager::Current();
    if (!m)
        return NULL;
    m->m_highColor     = !software;
    m->m_landscapeHigh = high;
    if (resources::CGfxManager::Current()->gfx[7].data)
        resources::CGfxManager::Current()->PutAccessoryIcons();
    if (resources::CGfxManager::Current()->gfx[5].data)
        resources::CGfxManager::Current()->PutLandscapeObjects();
    m = resources::CGfxManager::Current();
    if (what == 1) {
        int file = m->m_altLandscape ? 0x29 : 2;
        int line = m->m_altLandscape ? 0x8AF : 0x8B7;
        if (!m->EnableGfxFile(file, 10, true, -1)) {
            if (BBSupportDbgReport(1, GFXMANAGER_CPP, line, kOpenFilesFailedMessage) == 1)
                __builtin_debugtrap();
        }
        uint8_t *data = resources::CGfxManager::Current()->gfx[file].data;
        if (data)
            return data + 0x14;
        if (BBSupportDbgReport(1, GFXMANAGER_CPP, line + 3, kOpenFilesFailedMessage) == 1)
            __builtin_debugtrap();
        return NULL;
    }
    if (what == 0)
        m->DisableGfxFile(m->m_altLandscape ? 0x29 : 2);
    return NULL;
}

/* ------------------------------------------------------------------------ */
/* frame counts                                                             */
/* ------------------------------------------------------------------------ */

/* 0x586160: number of frames of a job in a direction. In the building files 10..19 the "jobs" are the
   .dil entries; elsewhere the frames run on into the next directions and jobs until a different frame */
unsigned CGfxManager::GetJobFrameCount(unsigned file, unsigned job, int dir)
{
    if (file == (unsigned)m_guiFile)
        return 1;
    if (!jil[file].data) {
        if (!CGfxManager::WarnedFiles()[file]) {
            CGfxManager::WarnedFiles()[file] = 1;
            BBSupportTracePrintF(2, "GfxManager.cpp: !!! GetJobFrameCount() for unloaded gfx %d file called !!", file);
        }
        return 1;
    }
    if (file >= 10 && file < 20) {
        if (job >= dil[file].count) {
            BBSupportTracePrintF(2, "GfxManager: Invalid Job#%d for GfxFile#%d and Direction#%d", job, file, dir);
            job = 0;
        }
        uintptr_t *d     = dil[file].data;
        uintptr_t  gil0  = (uintptr_t)gil[file].data;
        uintptr_t  start = d[5 + job];
        uintptr_t  end   = 0;
        unsigned   i;
        for (i = job + 1; i < dil[file].count; i++) {
            if (d[5 + i] != gil0 + 0x14) {
                end = d[5 + i];
                break;
            }
        }
        if (!end) /* bug of the original kept: count + 5 bytes instead of (count + 5) * 4 */
            end = gil[file].count + gil0 + 5;
        return (end - start) >> 2;
    }

    if (job >= jil[file].count) {
        BBSupportTracePrintF(2, "GfxManager: Invalid Job#%d for GfxFile#%d and Direction#%d", job, file, dir);
        job = 0;
    }
    uintptr_t *j      = jil[file].data;
    uintptr_t  noJob  = j[5];                 /* the empty job */
    uintptr_t  noDir  = dil[file].data[5];    /* the empty direction */
    uintptr_t *p      = &j[5 + job];
    if (*p == noJob)
        return 1;
    uintptr_t *q     = P(*p) + dir;
    uintptr_t  first = *q;
    if (first == noDir)
        return 1;
    int d = dir;
    for (;;) {
        d++;
        if (d == kDirectionCounts[file]) {
            job++;
            p++;
            if (job >= jil[file].count)
                break;
            d = 0;
        }
        if (*p == noJob) {
            d = -1;
            job++;
            p++;
            if (job >= jil[file].count)
                break;
        } else {
            q = P(*p) + d;
        }
        uintptr_t v = *q;
        if (v == noDir || v == first)
            continue;
        unsigned n = (v - first) >> 2;
        return n ? n : 1;
    }
    return gil[file].count - ((first - (uintptr_t)gil[file].data - 0x14) >> 2);
}

/* 0x587D60: the first and last image entry of a job; whether one of them is not the empty one */
static bool GetJobRange(CGfxManager *m, unsigned file, int job, int *first, int *last)
{
    if (file < 10 || file >= 20) {
        uintptr_t *s = m->sil[file].data;
        *first       = (int)((s[5 + job] - 0x14) >> 2);
        if (job == (int)m->sil[file].count - 1) /* bug of the original kept: one past the last entry */
            *last = (int)m->jil[file].count;
        else
            *last = (int)((s[6 + job] - 0x14) >> 2) - 1;
        uintptr_t *j = m->jil[file].data;
        for (int i = *first; i <= *last; i++)
            if (j[5] != j[5 + i])
                return true;
        return false;
    }
    uintptr_t *j    = m->jil[file].data;
    intptr_t   dil0 = (intptr_t)m->dil[file].data;
    *first          = (int)((intptr_t)j[5 + job] - dil0 - 0x14) / 4;
    if (job == (int)m->jil[file].count - 1) /* bug of the original kept: one past the last entry */
        *last = (int)m->dil[file].count;
    else
        *last = (int)((intptr_t)j[6 + job] - dil0 - 0x14) / 4 - 1;
    uintptr_t *d = m->dil[file].data;
    for (int i = *first; i <= *last; i++)
        if (d[5] != d[5 + i])
            return true;
    return false;
}

/* ------------------------------------------------------------------------ */
/* the two GUI image getters: vtable slots 0 and 1 (outside the hooks below) */
/* ------------------------------------------------------------------------ */

/* 0x585E30 (vtable slot 0): image idx of the GUI file; zeroes the 0x2D0-byte result when idx is too big */
void CGfxManager::GetGuiImage(uintptr_t *out, unsigned idx)
{
    int f = m_guiFile;
    if (idx > gil[f].count) { /* bug of the original kept: idx == count passes */
        memset(out, 0, 0xB4 * 4);
        return;
    }
    out[0] = gil[f].data[5 + idx];
    out[1] = paletteIndex[f][5 + idx];
}

/* 0x585E80 (vtable slot 1): image 2 * (idx - 1) of file 1 */
void CGfxManager::GetGuiImage2(uintptr_t *out, int idx, int unused)
{
    out[0] = gil[1].data[5 + 2 * (idx - 1)];
    out[1] = paletteIndex[1][5 + 2 * (idx - 1)];
}

/* ------------------------------------------------------------------------ */
/* hooks: the members, and the getters still called by the original code   */
/* ------------------------------------------------------------------------ */

extern "C" {

CGfxManager *CC_THISCALL S4R_CGfxManager_ctor(CGfxManager *self, bool highColor, bool addOn, bool missionCD)
{
    return new (self) CGfxManager(highColor, addOn, missionCD);
}
void CC_THISCALL S4R_CGfxManager_dtor(CGfxManager *self) { self->CGfxManager::~CGfxManager(); }
bool CC_THISCALL S4R_CGfxManager_Init(CGfxManager *self) { return self->Init(); }
void CC_THISCALL S4R_CGfxManager_SetAltLandscape(CGfxManager *self, bool on) { self->SetAltLandscape(on); }
bool CC_THISCALL S4R_CGfxManager_EnableGfxFile(CGfxManager *self, int file, int type, bool mapped, int version)
{
    return self->EnableGfxFile(file, type, mapped, version);
}
bool CC_THISCALL S4R_CGfxManager_DisableGfxFile(CGfxManager *self, int file) { return self->DisableGfxFile(file); }
bool CC_THISCALL S4R_CGfxManager_LoadGfx(CGfxManager *self, int file, bool mapped, int version)
{
    return self->LoadGfx(file, mapped, version);
}
bool CC_THISCALL S4R_CGfxManager_LoadGil(CGfxManager *self, int file, int version) { return self->LoadGil(file, version); }
bool CC_THISCALL S4R_CGfxManager_LoadDil(CGfxManager *self, int file, int version) { return self->LoadDil(file, version); }
bool CC_THISCALL S4R_CGfxManager_LoadJil(CGfxManager *self, int file, int version) { return self->LoadJil(file, version); }
bool CC_THISCALL S4R_CGfxManager_LoadSil(CGfxManager *self, int file, int version) { return self->LoadSil(file, version); }
bool CC_THISCALL S4R_CGfxManager_LoadPalette(CGfxManager *self, int file, int version, bool gui)
{
    return self->LoadPalette(file, version, gui);
}
bool CC_THISCALL S4R_CGfxManager_LoadPaletteIndex(CGfxManager *self, int file, int version, bool gui)
{
    return self->LoadPaletteIndex(file, version, gui);
}
uint8_t *CC_THISCALL S4R_CGfxManager_LoadFile(CGfxManager *self, MsvcString name, unsigned *size, int version)
{
    return self->LoadFile(name, size, version);
}
CFileEx *CC_THISCALL S4R_CGfxManager_MapFile(CGfxManager *self, MsvcString name, int version)
{
    return self->MapFile(name, version);
}
void CC_THISCALL S4R_CGfxManager_ShowError(CGfxManager *self, MsvcString text) { self->ShowError(text); }
bool CC_THISCALL S4R_CGfxManager_PutAccessoryIcons(CGfxManager *self) { return self->PutAccessoryIcons(); }
bool CC_THISCALL S4R_CGfxManager_PutLandscapeObjects(CGfxManager *self) { return self->PutLandscapeObjects(); }
/* An index list entry: data[5 + index] (the header is 0x14 bytes, i.e. five dwords). */
static uintptr_t IndexEntry(const GfxIndexList &list, int32_t index)
{
    return list.data[5 + index];
}

/* (entry - listBase - 0x14) / 4, signed: the index of an entry (a pointer into the list at listBase) */
static int32_t IndexListPosition(uintptr_t entry, uintptr_t listBase)
{
    return (static_cast<int32_t>(entry - listBase) - 0x14) / 4;
}

/* 0x5880B0 (thiscall, six arguments: file, value, and four int out pointers; ret 0x18; returns true on every path).
 * Finds the image number `value` of `file` in its index lists: a dil entry (a direction), and in the next level an entry of
 * the jil list (the other files) or of the sil list (flagged files). The names are guesses from the listing:
 *   indexOut    (out3): -1, or for flagged files the job (building files: jil) or sequence (other files: sil) of the direction
 *   entryOut    (out4): the dil index (direction) of the image; the last one when no entry holds it
 *   subEntryOut (out5): the index of the image's entry inside that direction
 *   frameOut    (out6): the image's offset from the first image of its entry, or the frame count minus one
 * The GUI file (m_guiFile) returns `value` in indexOut and leaves out5 and out6 untouched.
 * Kept as the original does: the walk back over dil entries is not bounded. */
bool CGfxManager::FindImageEntry(unsigned file, unsigned value, int *indexOut, int *entryOut, int *subEntryOut, int *frameOut)
{
    *entryOut = -1;
    if (static_cast<int>(file) == m_guiFile) {
        *indexOut = static_cast<int>(value);
        return true;
    }
    *indexOut = -1;

    if (file >= 10 && file < 20) {
        /* building files: the dil entries are the directions, each entry a pointer into gil[file] */
        const int32_t directionCount = static_cast<int32_t>(dil[file].count);
        const uintptr_t gilBase = reinterpret_cast<uintptr_t>(gil[file].data);
        int32_t directionIndex = 0;
        int32_t imageIndex = 0;
        bool found = false;
        for (; directionIndex < directionCount; ++directionIndex) {
            imageIndex = IndexListPosition(IndexEntry(dil[file], directionIndex), gilBase);
            if (static_cast<uint32_t>(imageIndex) >= value) {
                found = true;
                break;
            }
        }
        if (found) {
            *entryOut = directionIndex;
            if (static_cast<uint32_t>(imageIndex) != value) {
                /* the entry before holds the image: walk back over the entries that start at the gil list's first image */
                *entryOut = directionIndex - 1;
                if (IndexEntry(dil[file], *entryOut) == gilBase + 0x14) {
                    do {
                        --*entryOut;
                    } while (IndexEntry(dil[file], *entryOut) == gilBase + 0x14);
                }
            }
            if (kSequenceIndexFlags[file] != 0) {
                /* the job of the direction: the one before the first jil entry (a pointer into dil[file]) past it */
                const uintptr_t dilBase = reinterpret_cast<uintptr_t>(dil[file].data);
                const uint32_t jobs = jil[file].count;
                uint32_t job = 0;
                while (job < jobs && IndexListPosition(IndexEntry(jil[file], static_cast<int32_t>(job)), dilBase) <= *entryOut)
                    ++job;
                *indexOut = static_cast<int32_t>(job) - 1;
            }
            /* the offset of the direction's first image from the image number */
            const int32_t directionStart = IndexListPosition(IndexEntry(dil[file], *entryOut), gilBase);
            *frameOut = directionStart - static_cast<int32_t>(value);
            *subEntryOut = 0;
            return true;
        }

        /* no entry reaches the image: the last direction, its frame count minus one */
        *entryOut = directionCount - 1;
        *subEntryOut = 0;
        *frameOut = static_cast<int32_t>(GetJobFrameCount(file, static_cast<unsigned>(*entryOut), 0)) - 1;
        if (kSequenceIndexFlags[file] != 0)
            *indexOut = static_cast<int32_t>(jil[file].count) - 1;
        return true;
    }

    /* other files: the jil entries are the jobs, each a pointer into the dil list of its job; the dil entries index gil */
    const uint32_t jobCount = jil[file].count;
    if (jobCount != 0) {
        const uint32_t lastDirectionIndex = static_cast<uint32_t>(kDirectionCounts[file]) - 1;
        const uintptr_t gilBase = reinterpret_cast<uintptr_t>(gil[file].data);
        for (uint32_t job = 0; job < jobCount; ++job) {
            const uintptr_t *directions = reinterpret_cast<const uintptr_t *>(IndexEntry(jil[file], static_cast<int32_t>(job)));
            uint32_t direction = 0;
            bool found = false;
            int32_t imagePosition = 0;
            if (lastDirectionIndex != 0) {
                do {
                    imagePosition = IndexListPosition(directions[direction], gilBase);
                    if (static_cast<uint32_t>(imagePosition) >= value) {
                        found = true;
                        break;
                    }
                    ++direction;
                } while (direction < lastDirectionIndex);
            }
            if (!found)
                continue;

            *entryOut = static_cast<int32_t>(job);
            *subEntryOut = static_cast<int32_t>(direction);
            if (static_cast<uint32_t>(imagePosition) != value) {
                /* the image is in the entry before: the previous direction, or the last one of the previous job */
                if (*subEntryOut != 0)
                    --*subEntryOut;
                else
                    --*entryOut;
            }
            const uintptr_t *holder = reinterpret_cast<const uintptr_t *>(IndexEntry(jil[file], *entryOut));
            const int32_t holderPosition = IndexListPosition(holder[*subEntryOut], gilBase);
            *frameOut = static_cast<int32_t>(value) - holderPosition;
            if (kSequenceIndexFlags[file] != 0) {
                const uint32_t sequenceCount = sil[file].count;
                bool sequenceFound = false;
                for (uint32_t sequence = 0; sequence < sequenceCount; ++sequence) {
                    const uint32_t sequencePosition = (static_cast<uint32_t>(IndexEntry(sil[file], static_cast<int32_t>(sequence))) - 0x14) >> 2;
                    if (sequencePosition > static_cast<uint32_t>(*entryOut)) {
                        *indexOut = static_cast<int32_t>(sequence) - 1;
                        sequenceFound = true;
                        break;
                    }
                }
                if (!sequenceFound)
                    *indexOut = static_cast<int32_t>(sequenceCount) - 1;
            }
            return true;
        }
    }

    /* no job reaches the image: the last job and the last direction of the file */
    *entryOut = static_cast<int32_t>(jobCount) - 1;
    *subEntryOut = static_cast<int32_t>(dil[file].count) - 1;
    *frameOut = static_cast<int32_t>(GetJobFrameCount(file, static_cast<unsigned>(*entryOut), static_cast<int>(dil[file].count) - 1)) - 1;
    if (kSequenceIndexFlags[file] != 0)
        *indexOut = static_cast<int32_t>(sil[file].count) - 1;
    return true;
}

unsigned CC_THISCALL S4R_CGfxManager_GetJobFrameCount(CGfxManager *self, unsigned file, unsigned job, int dir)
{
    return self->GetJobFrameCount(file, job, dir);
}
bool CC_THISCALL S4R_CGfxManager_FindImageEntry(CGfxManager *self, unsigned file, unsigned value, int *indexOut, int *entryOut, int *subEntryOut, int *frameOut)
{
    const bool result = self->FindImageEntry(file, value, indexOut, entryOut, subEntryOut, frameOut);
    S4R_NO_TAIL_JUMP();
    return result;
}
bool CC_THISCALL S4R_CGfxManager_GetJobRange(CGfxManager *self, unsigned file, int job, int *first, int *last)
{
    return GetJobRange(self, file, job, first, last);
}

/* the hooks of the two slots: the members are called qualified, so the thunks are not jumps (no virtual dispatch here) */
void CC_THISCALL S4R_GfxGetGuiImage(CGfxManager *self, uintptr_t *out, unsigned idx)
{
    self->CGfxManager::GetGuiImage(out, idx);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_GfxGetGuiImage2(CGfxManager *self, uintptr_t *out, int idx, int unused)
{
    self->CGfxManager::GetGuiImage2(out, idx, unused);
    S4R_NO_TAIL_JUMP();
}

/* 0x585FA0: frames of a settler job (files 20..) */
unsigned CC_THISCALL S4R_GfxSettlerFrames(CGfxManager *self, int race, unsigned job, int dir)
{
    return self->GetJobFrameCount(race + 20, job, dir);
}

/* 0x585EB0: a settler's image; the frame is wrapped to 0 */
void CC_THISCALL S4R_GfxGetSettlerImage(CGfxManager *self, uintptr_t *out, int race, unsigned job, unsigned frame, int dir)
{
    if (job >= 0x16F)
        job = 0;
    unsigned n = S4R_GfxSettlerFrames(self, race, job, 2);
    uintptr_t *dirs = P(self->jil[race + 20].data[5 + job]);
    CGfxManager::LastGetterA()      = (uintptr_t)dirs;
    uintptr_t *fr   = P(dirs[dir]);
    CGfxManager::LastGetterB()      = (uintptr_t)fr;
    uintptr_t img   = fr[frame < n ? frame : 0];
    CGfxManager::LastGetterA()      = img;
    out[0]          = img;
    out[1]          = self->paletteIndex[race + 20][5 + job];
}

/* 0x585F20: the same without the frame check */
void CC_THISCALL S4R_GfxGetSettlerImage2(CGfxManager *self, uintptr_t *out, int race, unsigned job, int frame, int dir)
{
    if (job >= 0x16F) {
        BBSupportTracePrintF(2, "GfxManager: Invalid Settler Job#%d for Race#%d, Direction#%d, Frame#%d", job, race, dir,
                             frame);
        job = 0;
    }
    uintptr_t *dirs = P(self->jil[race + 20].data[5 + job]);
    CGfxManager::LastGetterC()      = (uintptr_t)dirs;
    uintptr_t *fr   = P(dirs[dir]);
    CGfxManager::LastGetterD()      = (uintptr_t)fr;
    uintptr_t img   = fr[frame];
    CGfxManager::LastGetterC()      = img;
    out[0]          = img;
    out[1]          = self->paletteIndex[race + 20][5 + job];
}

/* 0x585FC0: the job a settler sequence starts with (0 when it is the empty one) */
unsigned CC_THISCALL S4R_GfxSettlerFirstJob(CGfxManager *self, int race, int seq)
{
    int f = race + 20;
    if (!self->sil[f].data) {
        if (!CGfxManager::WarnedFiles()[f]) {
            BBSupportTracePrintF(2, "GfxManager.cpp: !!! GetSettlerFirstJob() for unloaded gfx %d file called !!", f);
            CGfxManager::WarnedFiles()[f] = 1;
        }
        return 1;
    }
    unsigned job = (self->sil[f].data[5 + seq] - 0x14) >> 2;
    return self->jil[f].data[5 + job] != (uintptr_t)self->dil[f].data + 0x14 ? job : 0;
}

/* 0x586030, 0x586050, 0x586070: first job index of sequence n of file 5 (map objects), 8 and 30 + a (settlers).
 * The .sil entry is the byte offset of that job in the .jil file, whose header is 0x14 bytes. */
unsigned CC_THISCALL S4R_GfxObjectFirstJob(CGfxManager *self, int n) { return (self->sil[5].data[5 + n] - 0x14) >> 2; }
unsigned CC_THISCALL S4R_GfxVehicleFirstJob(CGfxManager *self, int a, int n) { return (self->sil[a + 30].data[5 + n] - 0x14) >> 2; }

/* 0x586090: first image entry of job n of building file 10 + a */
int CC_THISCALL S4R_GfxBuildingJobFirst(CGfxManager *self, int a, int n)
{
    int first, last;
    GetJobRange(self, a + 10, n, &first, &last);
    return first;
}

/* 0x5860C0, 0x5860E0, 0x586100, 0x586120, 0x586140: frame counts of some files */
unsigned CC_THISCALL S4R_GfxObjectFrames(CGfxManager *self, unsigned job) { return self->GetJobFrameCount(5, job, 0); }
unsigned CC_THISCALL S4R_GfxFrames3(CGfxManager *self, unsigned job) { return self->GetJobFrameCount(3, job, 0); }
unsigned CC_THISCALL S4R_GfxFrames30(CGfxManager *self, int a, unsigned job) { return self->GetJobFrameCount(a + 30, job, 2); }
unsigned CC_THISCALL S4R_GfxAnimalFrames(CGfxManager *self, unsigned job) { return self->GetJobFrameCount(8, job, 2); }
unsigned CC_THISCALL S4R_GfxBuildingFrames(CGfxManager *self, int a, unsigned job) { return self->GetJobFrameCount(a + 10, job, 0); }

/* 0x586370: images of a building (file 10 + b): flags 1 the building, 2 its construction (both: the
   second at out[0x16]), 8 out[0xD]; pairs: ten {job, frame} of the .dil level for out[8..17] */
void CC_THISCALL S4R_GfxGetBuildingImage(CGfxManager *self, uintptr_t *out, int b, unsigned job, unsigned flags,
                                         unsigned *pairs)
{
    int f = b + 10;
    if (job >= self->jil[f].count)
        job = 0;
    uintptr_t *t = P(self->jil[f].data[5 + job]);
    CGfxManager::LastJob() = t;
    if ((flags & 1) && (flags & 2)) {
        CGfxManager::LastGetterE() = t[1];
        CGfxManager::LastGetterF() = *P(t[1]);
        out[0]     = CGfxManager::LastGetterF();
        CGfxManager::LastGetterE() = CGfxManager::LastJob()[0];
        CGfxManager::LastGetterF() = *P(CGfxManager::LastGetterE());
        out[0x16]  = CGfxManager::LastGetterF();
    } else {
        if (flags & 1) {
            CGfxManager::LastGetterE() = t[1];
            CGfxManager::LastGetterF() = *P(t[1]);
            out[0]     = CGfxManager::LastGetterF();
        }
        if (flags & 2) {
            CGfxManager::LastGetterE() = CGfxManager::LastJob()[0];
            CGfxManager::LastGetterF() = *P(CGfxManager::LastGetterE());
            out[0]     = CGfxManager::LastGetterF();
        }
    }
    if (pairs) {
        for (int i = 0; i < 10; i++) {
            unsigned *p = pairs + 2 * i;
            if (!p[0])
                continue;
            p[0]        = p[0] < self->dil[f].count ? p[0] : 0;
            unsigned fr = p[1];
            unsigned n  = S4R_GfxBuildingFrames(self, b, p[0]);
            p[1]        = fr < n ? fr : 0;
            CGfxManager::LastGetterF()  = self->dil[f].data[5 + p[0]];
            CGfxManager::LastGetterE()  = P(CGfxManager::LastGetterF())[p[1]];
            out[8 + i]  = CGfxManager::LastGetterE();
        }
    }
    if (flags & 8) {
        CGfxManager::LastGetterE() = CGfxManager::LastJob()[2];
        CGfxManager::LastGetterF() = *P(CGfxManager::LastGetterE());
        out[0xD]   = CGfxManager::LastGetterF();
    }
    out[1] = self->paletteIndex[f][5 + job];
}

/* 0x5864E0: landscape object `job` (file 5), frame wrapped to 0, direction 1-based */
void CC_THISCALL S4R_GfxGetObjectImage(CGfxManager *self, GfxImage *out, unsigned job, unsigned frame, int dir)
{
    if (job >= 0x228)
        job = 0;
    unsigned n   = S4R_GfxObjectFrames(self, job);
    int      f   = CGfxManager::FileObjects();
    out->image   = P(P(self->jil[f].data[5 + job])[dir - 1])[frame < n ? frame : 0];
    out->palette = self->paletteIndex[f][5 + job];
}

/* 0x586540: object of file 3 (CGfxManager::FileObjects2()), direction 1-based modulo 16 */
void CC_THISCALL S4R_GfxGetObjectImage3(CGfxManager *self, uintptr_t *out, unsigned job, int dir, unsigned frame)
{
    unsigned n = S4R_GfxFrames3(self, job);
    int      f = CGfxManager::FileObjects2();
    out[0]     = P(P(self->jil[f].data[5 + job])[(dir - 1) & 0xF])[frame < n ? frame : 0];
    out[1]     = self->paletteIndex[f][5 + job];
}

/* 0x5865A0: the same with CGfxManager::FileObjects3() and no wrapping of the direction */
void CC_THISCALL S4R_GfxGetObjectImage3b(CGfxManager *self, uintptr_t *out, unsigned job, int dir, unsigned frame)
{
    unsigned n = S4R_GfxFrames3(self, job);
    int      f = CGfxManager::FileObjects3();
    out[0]     = P(P(self->jil[f].data[5 + job])[dir - 1])[frame < n ? frame : 0];
    out[1]     = self->paletteIndex[f][5 + job];
}

/* 0x586600: image of file 30 + a, and a second one (job2 != 0) at out[3], out[4] */
void CC_THISCALL S4R_GfxGetImage30(CGfxManager *self, uintptr_t *out, int a, unsigned job, int dir, unsigned frame,
                                   unsigned job2, int frame2)
{
    int f = a + 30;
    if (job >= self->jil[f].count)
        job = 0;
    unsigned n = S4R_GfxFrames30(self, a, job);
    out[0]     = P(P(self->jil[f].data[5 + job])[dir])[frame < n ? frame : 0];
    out[1]     = self->paletteIndex[f][5 + job];
    if (job2) {
        if (job2 >= self->jil[f].count)
            job2 = 0;
        S4R_GfxFrames30(self, a, job2);
        out[3] = P(P(self->jil[f].data[5 + job2])[dir])[frame2];
        out[4] = self->paletteIndex[f][5 + job2];
    }
}

/* 0x5866B0: an animal (file 8) */
void CC_THISCALL S4R_GfxGetAnimalImage(CGfxManager *self, uintptr_t *out, unsigned job, int dir, unsigned frame)
{
    if (job >= self->jil[8].count)
        job = 0;
    unsigned n = S4R_GfxAnimalFrames(self, job);
    if (frame >= n)
        frame = 0;
    if (job > self->jil[8].count) { /* quirk of the original kept: never true after the check above */
        BBSupportTracePrintF(2, "GfxManager: Invalid Animal Job#%d for Direction#%d, Frame#%d", job, dir, frame);
        job = 0;
    }
    out[0] = P(P(self->jil[8].data[5 + job])[dir])[frame];
    out[1] = self->paletteIndex[8][5 + job];
}

/* 0x586730: accessory icon n (CGfxManager::FileIcons()) */
void CC_THISCALL S4R_GfxGetIconImage(CGfxManager *self, uintptr_t *out, unsigned n)
{
    if (n >= 0x60)
        n = 0;
    int f  = CGfxManager::FileIcons();
    out[0] = *P(*P(self->jil[f].data[5 + n]));
    out[1] = self->paletteIndex[f][5 + n];
}

/* the file of the 4444 / other palette variants: ids < 100 in file 4 / 6, the others in 0x24 / 0x25 */
static int ResourceFile(unsigned id)
{
    if (id < 100)
        return engine::IGfxEngine::Current()->Use4444Palettes() ? 4 : 6;
    return engine::IGfxEngine::Current()->Use4444Palettes() ? 0x24 : 0x25;
}

/* 0x586810 */
unsigned CC_THISCALL S4R_GfxResourceFrames(CGfxManager *self, unsigned id)
{
    int f = ResourceFile(id);
    return self->GetJobFrameCount(f, id >= 100 ? id - 100 : id, 0);
}

/* 0x586770 */
void CC_THISCALL S4R_GfxGetResourceImage(CGfxManager *self, uintptr_t *out, unsigned id, int dir, unsigned frame)
{
    int      f     = ResourceFile(id);
    unsigned limit = id < 100 ? 0x56 : 0x74;
    unsigned idx   = id >= 100 ? id - 100 : id;
    /* quirk of the original kept: the count of an id out of range is that of id 0 */
    unsigned n = S4R_GfxResourceFrames(self, id < limit ? id : 0);
    out[0]     = P(P(self->jil[f].data[5 + idx])[dir])[frame < n ? frame : 0];
    out[1]     = self->paletteIndex[f][5 + idx];
}

/* 0x586860: the screen rectangle {x, y, w, h} of an image at the current zoom; kind 1 settler, 2 / 4 file 30 + a,
   8 building */
void CC_THISCALL S4R_GfxGetImageRect(CGfxManager *self, int *out, int kind, int a, unsigned b)
{
    uintptr_t buf[0xB4];
    /* bug of the original kept: for the other kinds the rectangle is uninitialised stack memory */
    volatile float f[4];
    switch (kind) {
    case 1: {
        S4R_GfxGetSettlerImage(self, buf, a, b, 1, 0);
        const uint8_t *h = (const uint8_t *)buf[0];
        f[3]             = (float)h[1];
        f[1]             = 12.5f;
        f[2]             = 25.0f;
        f[0]             = (float)h[3];
        break;
    }
    case 2: case 4: case 8: {
        if (kind == 8)
            S4R_GfxGetBuildingImage(self, buf, a, b, 1, NULL);
        else
            S4R_GfxGetImage30(self, buf, a, b, 0, 0, 0, 0);
        const uint16_t *h = (const uint16_t *)buf[0];
        f[2]              = (float)h[0];
        f[3]              = (float)h[1];
        f[1]              = (float)(int16_t)h[2];
        f[0]              = (float)(int16_t)h[3];
        break;
    }
    default:
        break;
    }
    /* x87 multiplies in extended precision; a float * float product is exact as a double */
    double z = engine::IGfxEngine::Current()->GetCurrentZoomFactor();
    out[1]   = (int)(z * f[3]);
    out[0]   = (int)(z * f[2]);
    out[2]   = (int)(z * f[1]);
    out[3]   = (int)(z * f[0]);
}

} /* extern "C" */
