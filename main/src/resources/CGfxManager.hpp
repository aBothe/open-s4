/* resources/CGfxManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGFXMANAGER_HPP
#define S4R_CGFXMANAGER_HPP

#include "msvc6.h"
#include "io/CFileEx.hpp"

/* CGfxManager (CGfxManager.cpp, GfxManager.cpp of the original; the object at resources::CGfxManager::Current()): the graphics
 * files Gfx\<n>.* of the game and the GUI. File n consists of the images (.gfx, memory-mapped), four index
 * lists read into memory - .gil (image offsets), .dil (direction -> first image), .jil (job -> first
 * direction), .sil (settler/sequence -> first job) - a palette (.p2x/.pax, mapped) and the palette offset
 * of each image (.pil/.pi2). An index list is a 0x14-byte header and one dword per entry; on loading the
 * entries are turned from file offsets into pointers into the next level. */
#define GFX_FILES 42
namespace resources {
class CGfxManager;
}
extern "C" void CC_THISCALL S4R_GfxGetGuiImage2(resources::CGfxManager *self, uintptr_t *out, int idx, int unused);
namespace resources {
struct GfxMapped {              /* a memory-mapped file */
    uint8_t  *data;             /* +0 */
    uint8_t   mapped;           /* +4: data is the io::CFileEx's mapping (else a heap block) */
    uint8_t   pad[3];
    io::CFileEx  *file;             /* +8 */
    unsigned  size;             /* +0xC */
};
}
namespace resources {
struct GfxIndexList {           /* an index list read into memory */
    uintptr_t *data;            /* data[5 + i]: entry i */
    unsigned   count;
};
}
namespace resources {
class CGfxManager {             /* 0xCA8 bytes, vtable 0x604B0C (two GUI image getters) */
public:
    const void  *vptr;                      /* +0x000 */
    resources::GfxMapped    palette[GFX_FILES];        /* +0x004 */
    uintptr_t   *paletteIndex[GFX_FILES];   /* +0x2A4: .pil / .pi2, entries relative to the palette */
    resources::GfxIndexList gil[GFX_FILES];            /* +0x34C: -> pointers into gfx[n].data */
    resources::GfxIndexList dil[GFX_FILES];            /* +0x49C: -> pointers into gil[n].data */
    resources::GfxIndexList jil[GFX_FILES];            /* +0x5EC: -> pointers into dil[n].data */
    resources::GfxIndexList sil[GFX_FILES];            /* +0x73C: offsets into jil[n].data */
    resources::GfxMapped    gfx[GFX_FILES];            /* +0x88C */
    uint32_t     unusedB2C[GFX_FILES];      /* +0xB2C: cleared by the constructor, not used */
    uint32_t     unusedBD4[GFX_FILES];      /* +0xBD4: not used */
    msvc6::MsvcString   m_path;                    /* +0xC7C: "Gfx" */
    uint8_t      m_highColor;               /* +0xC8C: 6xx files (else 5xx) */
    uint8_t      m_landscapeHigh;           /* +0xC8D: .gh5/.gh6 landscape textures (else .gl5/.gl6) */
    uint8_t      pad8e[2];
    int          m_guiFile;                 /* +0xC90: the file loaded as GUI images (type 9), -1: none */
    msvc6::MsvcString   m_error;                   /* +0xC94: text of the last error message box */
    uint8_t      m_addOn;                   /* +0xCA4 */
    uint8_t      m_missionCD;               /* +0xCA5 */
    uint8_t      m_altLandscape;            /* +0xCA6: landscape file 0x29 instead of 2 */
    uint8_t      padca7;

    /* g_pGfxManager (0xA32A1C): the pointer variable of the object (reference: the game assigns it) */
    static CGfxManager *&Current() { return GAME_VAR(CGfxManager *, EXE_ADDRESS(0x00A32A1C)); }

    /* vtable slot 1 (GfxGetGuiImage2, S4R_GfxGetGuiImage2 0x585E80; thiscall, three stack arguments (out, idx, unused); ret 0xC; no
       result). Named Call<Name> because the class has a rebuilt body of that name. */
    void CallGetGuiImage2(void *out, uint32_t idx, int unused)
    {
        S4R_GfxGetGuiImage2(this, reinterpret_cast<uintptr_t *>(out), static_cast<int>(idx), unused);
    }

    /* the globals of the class (its functions read and write them, see CGfxManager.cpp) */
    static uint8_t *WarnedFiles() { return reinterpret_cast<uint8_t *>(EXE_ADDRESS(0x00A326E0)); }   /* "unloaded gfx file" warnings, once per file (42 bytes; 0x14 on: the settler files) */
    static uint8_t &VersionWarned() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A329F4)); }           /* the wrong-version message box is shown once */
    static uint8_t &LoadFile25() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A329F5)); }              /* Init also loads file 25 */
    /* the last pointers the getters went through (written only, kept as the original does) */
    static uintptr_t &LastGetterA() { return GAME_VAR(uintptr_t, EXE_ADDRESS(0x00A326DC)); }
    static uintptr_t &LastGetterB() { return GAME_VAR(uintptr_t, EXE_ADDRESS(0x00A329E4)); }
    static uintptr_t &LastGetterC() { return GAME_VAR(uintptr_t, EXE_ADDRESS(0x00A329E0)); }
    static uintptr_t &LastGetterD() { return GAME_VAR(uintptr_t, EXE_ADDRESS(0x00A326CC)); }
    static uintptr_t &LastGetterE() { return GAME_VAR(uintptr_t, EXE_ADDRESS(0x00A329E8)); }
    static uintptr_t &LastGetterF() { return GAME_VAR(uintptr_t, EXE_ADDRESS(0x00A329EC)); }
    /* written by GetJobFrameImage only: the table pointer of the job (other files), or of the direction (building files) */
    static uintptr_t &LastGetterG() { return GAME_VAR(uintptr_t, EXE_ADDRESS(0x00A326C8)); }
    /* written by GetJobFrameImage only: the direction list (other files), or the image (building files) */
    static uintptr_t &LastGetterH() { return GAME_VAR(uintptr_t, EXE_ADDRESS(0x00A3270C)); }
    static uintptr_t *&LastJob() { return GAME_VAR(uintptr_t *, EXE_ADDRESS(0x00A329F0)); }
    /* number of directions of a job, by file */
    static const int *DirectionCounts() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x00604A30)); }
    /* per file (bytes): 1 for the files whose sil list is walked by FindImageEntry (guess: the files that have a sequence index) */
    static const uint8_t *SequenceIndexFlags() { return reinterpret_cast<const uint8_t *>(EXE_ADDRESS(0x00604AD8)); }
    /* the files of the landscape objects (5), of two kinds of objects (3, 3) and of the accessory icons (7) */
    static int &FileObjects() { return GAME_VAR(int, EXE_ADDRESS(0x0066629C)); }
    static int &FileObjects2() { return GAME_VAR(int, EXE_ADDRESS(0x006662A0)); }
    static int &FileObjects3() { return GAME_VAR(int, EXE_ADDRESS(0x006662A4)); }
    static int &FileIcons() { return GAME_VAR(int, EXE_ADDRESS(0x006662A8)); }

    CGfxManager(bool highColor, bool addOn, bool missionCD);
    ~CGfxManager() noexcept(false);
    bool     Init();
    bool     EnableGfxFile(int file, int type, bool mapped, int version);
    bool     DisableGfxFile(int file);
    void     SetAltLandscape(bool on) { m_altLandscape = on; }
    unsigned GetJobFrameCount(unsigned file, unsigned job, int dir);
    /* 0x5880B0 (thiscall, six arguments; ret 0x18; returns true on every path): the outputs are described in CGfxManager.cpp */
    bool     FindImageEntry(unsigned file, unsigned value, int *indexOut, int *entryOut, int *subEntryOut, int *frameOut);
    /* 0x587EB0 (thiscall, five arguments: out, file, job, dir, frame; ret 0x14; returns eax: the image index of
       FindImageEntry in the building files, else the palette of the job). A job of 0x16E or more is job 0. Building files
       are 10..18 here (the original's bound 0x13), where FindImageEntry takes 10..19. */
    uintptr_t GetJobFrameImage(uintptr_t *out, unsigned file, unsigned job, int dir, unsigned frame);
    /* 0x587F90 (thiscall, three arguments: out, file, imageNumber; ret 0xC; returns eax: the index of FindImageEntry, -1 when none) */
    int       GetImageByNumber(uintptr_t *out, unsigned file, unsigned imageNumber);
    /* 0x587FF0 (thiscall, three arguments: file, job, direction; ret 0xC; returns al). Guessed meaning: whether the
       direction of the job holds an image. The GUI file has one direction (0); building files take the job as a .dil entry
       and need direction 0. */
    bool      HasDirectionImage(unsigned file, unsigned job, unsigned direction);
    /* 0x588080 (thiscall, five arguments: file, value, entryOut, subEntryOut, frameOut; ret 0x14; returns al) */
    bool      FindImageEntryWithoutIndex(unsigned file, unsigned value, int *entryOut, int *subEntryOut, int *frameOut);
    bool     PutAccessoryIcons();
    bool     PutLandscapeObjects();
    bool     LoadGfx(int file, bool mapped, int version);
    /* 0x584640 (thiscall, three stack arguments: file, mapped (raw byte; 1 = map), version; ret 0xC; returns al). Loader of
       Gfx\<n>.gf6 (m_highColor) or .gf5, the 5xx/6xx variant of LoadGfx; unreferenced in S4_Main.exe */
    bool     LoadGf5Or6File(int file, uint8_t mapped, int version);
    bool     LoadGil(int file, int version);
    bool     LoadDil(int file, int version);
    bool     LoadJil(int file, int version);
    bool     LoadSil(int file, int version);
    bool     LoadPalette(int file, int version, bool gui);
    bool     LoadPaletteIndex(int file, int version, bool gui);
    uint8_t *LoadFile(msvc6::MsvcString name, unsigned *size, int version);
    io::CFileEx *MapFile(msvc6::MsvcString name, int version);
    void     ShowError(msvc6::MsvcString text);
};
}
static_assert(sizeof(resources::CGfxManager) == 0xCA8, "resources::CGfxManager");

/* hook targets */
namespace resources {
struct GfxImage;
}
extern "C" {
resources::CGfxManager *CC_THISCALL S4R_CGfxManager_ctor(resources::CGfxManager *self, bool highColor, bool addOn, bool missionCD);
void     CC_THISCALL S4R_CGfxManager_dtor(resources::CGfxManager *self);
bool     CC_THISCALL S4R_CGfxManager_Init(resources::CGfxManager *self);
void     CC_THISCALL S4R_CGfxManager_SetAltLandscape(resources::CGfxManager *self, bool on);
bool     CC_THISCALL S4R_CGfxManager_EnableGfxFile(resources::CGfxManager *self, int file, int type, bool mapped, int version);
bool     CC_THISCALL S4R_CGfxManager_DisableGfxFile(resources::CGfxManager *self, int file);
bool     CC_THISCALL S4R_CGfxManager_LoadGfx(resources::CGfxManager *self, int file, bool mapped, int version);
bool     CC_THISCALL S4R_CGfxManager_LoadGf5Or6File(resources::CGfxManager *self, int file, uint8_t mapped, int version); /* 0x584640 */
bool     CC_THISCALL S4R_CGfxManager_LoadGil(resources::CGfxManager *self, int file, int version);
bool     CC_THISCALL S4R_CGfxManager_LoadDil(resources::CGfxManager *self, int file, int version);
bool     CC_THISCALL S4R_CGfxManager_LoadJil(resources::CGfxManager *self, int file, int version);
bool     CC_THISCALL S4R_CGfxManager_LoadSil(resources::CGfxManager *self, int file, int version);
bool     CC_THISCALL S4R_CGfxManager_LoadPalette(resources::CGfxManager *self, int file, int version, bool gui);
bool     CC_THISCALL S4R_CGfxManager_LoadPaletteIndex(resources::CGfxManager *self, int file, int version, bool gui);
uint8_t *CC_THISCALL S4R_CGfxManager_LoadFile(resources::CGfxManager *self, msvc6::MsvcString name, unsigned *size, int version);
io::CFileEx *CC_THISCALL S4R_CGfxManager_MapFile(resources::CGfxManager *self, msvc6::MsvcString name, int version);
void     CC_THISCALL S4R_CGfxManager_ShowError(resources::CGfxManager *self, msvc6::MsvcString text);
bool     CC_THISCALL S4R_CGfxManager_PutAccessoryIcons(resources::CGfxManager *self);
bool     CC_THISCALL S4R_CGfxManager_PutLandscapeObjects(resources::CGfxManager *self);
unsigned CC_THISCALL S4R_CGfxManager_GetJobFrameCount(resources::CGfxManager *self, unsigned file, unsigned job, int dir);
bool     CC_THISCALL S4R_CGfxManager_GetJobRange(resources::CGfxManager *self, unsigned file, int job, int *first, int *last);
bool     CC_THISCALL S4R_CGfxManager_FindImageEntry(resources::CGfxManager *self, unsigned file, unsigned value, int *indexOut, int *entryOut, int *subEntryOut, int *frameOut); /* 0x5880B0 */
uintptr_t CC_THISCALL S4R_CGfxManager_GetJobFrameImage(resources::CGfxManager *self, uintptr_t *out, unsigned file, unsigned job, int dir, unsigned frame); /* 0x587EB0 */
int      CC_THISCALL S4R_CGfxManager_GetImageByNumber(resources::CGfxManager *self, uintptr_t *out, unsigned file, unsigned imageNumber); /* 0x587F90 */
bool     CC_THISCALL S4R_CGfxManager_HasDirectionImage(resources::CGfxManager *self, unsigned file, unsigned job, unsigned direction); /* 0x587FF0 */
bool     CC_THISCALL S4R_CGfxManager_FindImageEntryWithoutIndex(resources::CGfxManager *self, unsigned file, unsigned value, int *entryOut, int *subEntryOut, int *frameOut); /* 0x588080 */
msvc6::MsvcString *CC_CDECL S4R_GfxConcat(msvc6::MsvcString *out, const msvc6::MsvcString *a, const char *b);
void     CC_THISCALL S4R_GfxGetGuiImage(resources::CGfxManager *self, uintptr_t *out, unsigned idx);
void     CC_THISCALL S4R_GfxGetGuiImage2(resources::CGfxManager *self, uintptr_t *out, int idx, int unused);
unsigned CC_THISCALL S4R_GfxSettlerFrames(resources::CGfxManager *self, int race, unsigned job, int dir);
void     CC_THISCALL S4R_GfxGetSettlerImage(resources::CGfxManager *self, uintptr_t *out, int race, unsigned job, unsigned frame, int dir);
void     CC_THISCALL S4R_GfxGetSettlerImage2(resources::CGfxManager *self, uintptr_t *out, int race, unsigned job, int frame, int dir);
unsigned CC_THISCALL S4R_GfxSettlerFirstJob(resources::CGfxManager *self, int race, int seq);
unsigned CC_THISCALL S4R_GfxObjectFirstJob(resources::CGfxManager *self, int n);
unsigned CC_THISCALL S4R_GfxVehicleFirstJob(resources::CGfxManager *self, int a, int n);
int      CC_THISCALL S4R_GfxBuildingJobFirst(resources::CGfxManager *self, int a, int n);
unsigned CC_THISCALL S4R_GfxObjectFrames(resources::CGfxManager *self, unsigned job);
unsigned CC_THISCALL S4R_GfxFrames3(resources::CGfxManager *self, unsigned job);
unsigned CC_THISCALL S4R_GfxFrames30(resources::CGfxManager *self, int a, unsigned job);
unsigned CC_THISCALL S4R_GfxAnimalFrames(resources::CGfxManager *self, unsigned job);
unsigned CC_THISCALL S4R_GfxBuildingFrames(resources::CGfxManager *self, int a, unsigned job);
void     CC_THISCALL S4R_GfxGetBuildingImage(resources::CGfxManager *self, uintptr_t *out, int b, unsigned job, unsigned flags, unsigned *pairs);
void     CC_THISCALL S4R_GfxGetObjectImage(resources::CGfxManager *self, resources::GfxImage *out, unsigned job, unsigned frame, int dir);
void     CC_THISCALL S4R_GfxGetObjectImage3(resources::CGfxManager *self, uintptr_t *out, unsigned job, int dir, unsigned frame);
void     CC_THISCALL S4R_GfxGetObjectImage3b(resources::CGfxManager *self, uintptr_t *out, unsigned job, int dir, unsigned frame);
void     CC_THISCALL S4R_GfxGetImage30(resources::CGfxManager *self, uintptr_t *out, int a, unsigned job, int dir, unsigned frame, unsigned job2, int frame2);
void     CC_THISCALL S4R_GfxGetAnimalImage(resources::CGfxManager *self, uintptr_t *out, unsigned job, int dir, unsigned frame);
void     CC_THISCALL S4R_GfxGetIconImage(resources::CGfxManager *self, uintptr_t *out, unsigned n);
unsigned CC_THISCALL S4R_GfxResourceFrames(resources::CGfxManager *self, unsigned id);
void     CC_THISCALL S4R_GfxGetResourceImage(resources::CGfxManager *self, uintptr_t *out, unsigned id, int dir, unsigned frame);
void     CC_THISCALL S4R_GfxGetImageRect(resources::CGfxManager *self, int *out, int kind, int a, unsigned b);
}

#endif
