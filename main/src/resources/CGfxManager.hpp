/* resources/CGfxManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGFXMANAGER_HPP
#define S4R_CGFXMANAGER_HPP

#include "msvc6.h"
#include "io/CFileEx.hpp"

/* CGfxManager (CGfxManager.cpp, GfxManager.cpp of the original; the object at g_pGfxManager): the graphics
 * files Gfx\<n>.* of the game and the GUI. File n consists of the images (.gfx, memory-mapped), four index
 * lists read into memory - .gil (image offsets), .dil (direction -> first image), .jil (job -> first
 * direction), .sil (settler/sequence -> first job) - a palette (.p2x/.pax, mapped) and the palette offset
 * of each image (.pil/.pi2). An index list is a 0x14-byte header and one dword per entry; on loading the
 * entries are turned from file offsets into pointers into the next level. */
#define GFX_FILES 42
namespace resources {
struct GfxMapped {              /* a memory-mapped file */
    uint8_t  *data;             /* +0 */
    uint8_t   mapped;           /* +4: data is the CFileEx's mapping (else a heap block) */
    uint8_t   pad[3];
    CFileEx  *file;             /* +8 */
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
    GfxMapped    palette[GFX_FILES];        /* +0x004 */
    uintptr_t   *paletteIndex[GFX_FILES];   /* +0x2A4: .pil / .pi2, entries relative to the palette */
    GfxIndexList gil[GFX_FILES];            /* +0x34C: -> pointers into gfx[n].data */
    GfxIndexList dil[GFX_FILES];            /* +0x49C: -> pointers into gil[n].data */
    GfxIndexList jil[GFX_FILES];            /* +0x5EC: -> pointers into dil[n].data */
    GfxIndexList sil[GFX_FILES];            /* +0x73C: offsets into jil[n].data */
    GfxMapped    gfx[GFX_FILES];            /* +0x88C */
    uint32_t     unusedB2C[GFX_FILES];      /* +0xB2C: cleared by the constructor, not used */
    uint32_t     unusedBD4[GFX_FILES];      /* +0xBD4: not used */
    MsvcString   m_path;                    /* +0xC7C: "Gfx" */
    uint8_t      m_highColor;               /* +0xC8C: 6xx files (else 5xx) */
    uint8_t      m_landscapeHigh;           /* +0xC8D: .gh5/.gh6 landscape textures (else .gl5/.gl6) */
    uint8_t      pad8e[2];
    int          m_guiFile;                 /* +0xC90: the file loaded as GUI images (type 9), -1: none */
    MsvcString   m_error;                   /* +0xC94: text of the last error message box */
    uint8_t      m_addOn;                   /* +0xCA4 */
    uint8_t      m_missionCD;               /* +0xCA5 */
    uint8_t      m_altLandscape;            /* +0xCA6: landscape file 0x29 instead of 2 */
    uint8_t      padca7;

    CGfxManager(bool highColor, bool addOn, bool missionCD);
    ~CGfxManager();
    bool     Init();
    bool     EnableGfxFile(int file, int type, bool mapped, int version);
    bool     DisableGfxFile(int file);
    void     SetAltLandscape(bool on) { m_altLandscape = on; }
    unsigned GetJobFrameCount(unsigned file, unsigned job, int dir);
    bool     PutAccessoryIcons();
    bool     PutLandscapeObjects();
    bool     LoadGfx(int file, bool mapped, int version);
    bool     LoadGil(int file, int version);
    bool     LoadDil(int file, int version);
    bool     LoadJil(int file, int version);
    bool     LoadSil(int file, int version);
    bool     LoadPalette(int file, int version, bool gui);
    bool     LoadPaletteIndex(int file, int version, bool gui);
    uint8_t *LoadFile(MsvcString name, unsigned *size, int version);
    CFileEx *MapFile(MsvcString name, int version);
    void     ShowError(MsvcString text);
};
}
static_assert(sizeof(CGfxManager) == 0xCA8, "CGfxManager");

/* hook targets */
namespace resources {
struct GfxImage;
}
extern "C" {
CGfxManager *CC_THISCALL S4R_CGfxManager_ctor(CGfxManager *self, bool highColor, bool addOn, bool missionCD);
void     CC_THISCALL S4R_CGfxManager_dtor(CGfxManager *self);
bool     CC_THISCALL S4R_CGfxManager_Init(CGfxManager *self);
void     CC_THISCALL S4R_CGfxManager_SetAltLandscape(CGfxManager *self, bool on);
bool     CC_THISCALL S4R_CGfxManager_EnableGfxFile(CGfxManager *self, int file, int type, bool mapped, int version);
bool     CC_THISCALL S4R_CGfxManager_DisableGfxFile(CGfxManager *self, int file);
bool     CC_THISCALL S4R_CGfxManager_LoadGfx(CGfxManager *self, int file, bool mapped, int version);
bool     CC_THISCALL S4R_CGfxManager_LoadGil(CGfxManager *self, int file, int version);
bool     CC_THISCALL S4R_CGfxManager_LoadDil(CGfxManager *self, int file, int version);
bool     CC_THISCALL S4R_CGfxManager_LoadJil(CGfxManager *self, int file, int version);
bool     CC_THISCALL S4R_CGfxManager_LoadSil(CGfxManager *self, int file, int version);
bool     CC_THISCALL S4R_CGfxManager_LoadPalette(CGfxManager *self, int file, int version, bool gui);
bool     CC_THISCALL S4R_CGfxManager_LoadPaletteIndex(CGfxManager *self, int file, int version, bool gui);
uint8_t *CC_THISCALL S4R_CGfxManager_LoadFile(CGfxManager *self, MsvcString name, unsigned *size, int version);
CFileEx *CC_THISCALL S4R_CGfxManager_MapFile(CGfxManager *self, MsvcString name, int version);
void     CC_THISCALL S4R_CGfxManager_ShowError(CGfxManager *self, MsvcString text);
bool     CC_THISCALL S4R_CGfxManager_PutAccessoryIcons(CGfxManager *self);
bool     CC_THISCALL S4R_CGfxManager_PutLandscapeObjects(CGfxManager *self);
unsigned CC_THISCALL S4R_CGfxManager_GetJobFrameCount(CGfxManager *self, unsigned file, unsigned job, int dir);
bool     CC_THISCALL S4R_CGfxManager_GetJobRange(CGfxManager *self, unsigned file, int job, int *first, int *last);
MsvcString *CC_CDECL S4R_GfxConcat(MsvcString *out, const MsvcString *a, const char *b);
void     CC_THISCALL S4R_GfxGetGuiImage(CGfxManager *self, uintptr_t *out, unsigned idx);
void     CC_THISCALL S4R_GfxGetGuiImage2(CGfxManager *self, uintptr_t *out, int idx, int unused);
unsigned CC_THISCALL S4R_GfxSettlerFrames(CGfxManager *self, int race, unsigned job, int dir);
void     CC_THISCALL S4R_GfxGetSettlerImage(CGfxManager *self, uintptr_t *out, int race, unsigned job, unsigned frame, int dir);
void     CC_THISCALL S4R_GfxGetSettlerImage2(CGfxManager *self, uintptr_t *out, int race, unsigned job, int frame, int dir);
unsigned CC_THISCALL S4R_GfxSettlerFirstJob(CGfxManager *self, int race, int seq);
unsigned CC_THISCALL S4R_GfxSeqJob5(CGfxManager *self, int n);
unsigned CC_THISCALL S4R_GfxSeqJob8(CGfxManager *self, int n);
unsigned CC_THISCALL S4R_GfxSeqJob30(CGfxManager *self, int a, int n);
int      CC_THISCALL S4R_GfxBuildingJobFirst(CGfxManager *self, int a, int n);
unsigned CC_THISCALL S4R_GfxObjectFrames(CGfxManager *self, unsigned job);
unsigned CC_THISCALL S4R_GfxFrames3(CGfxManager *self, unsigned job);
unsigned CC_THISCALL S4R_GfxFrames30(CGfxManager *self, int a, unsigned job);
unsigned CC_THISCALL S4R_GfxAnimalFrames(CGfxManager *self, unsigned job);
unsigned CC_THISCALL S4R_GfxBuildingFrames(CGfxManager *self, int a, unsigned job);
void     CC_THISCALL S4R_GfxGetBuildingImage(CGfxManager *self, uintptr_t *out, int b, unsigned job, unsigned flags, unsigned *pairs);
void     CC_THISCALL S4R_GfxGetObjectImage(CGfxManager *self, GfxImage *out, unsigned job, unsigned frame, int dir);
void     CC_THISCALL S4R_GfxGetObjectImage3(CGfxManager *self, uintptr_t *out, unsigned job, int dir, unsigned frame);
void     CC_THISCALL S4R_GfxGetObjectImage3b(CGfxManager *self, uintptr_t *out, unsigned job, int dir, unsigned frame);
void     CC_THISCALL S4R_GfxGetImage30(CGfxManager *self, uintptr_t *out, int a, unsigned job, int dir, unsigned frame, unsigned job2, int frame2);
void     CC_THISCALL S4R_GfxGetAnimalImage(CGfxManager *self, uintptr_t *out, unsigned job, int dir, unsigned frame);
void     CC_THISCALL S4R_GfxGetIconImage(CGfxManager *self, uintptr_t *out, unsigned n);
unsigned CC_THISCALL S4R_GfxResourceFrames(CGfxManager *self, unsigned id);
void     CC_THISCALL S4R_GfxGetResourceImage(CGfxManager *self, uintptr_t *out, unsigned id, int dir, unsigned frame);
void     CC_THISCALL S4R_GfxGetImageRect(CGfxManager *self, int *out, int kind, int a, unsigned b);
}

#endif
