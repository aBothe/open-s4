/* io/CFileEx.hpp - BaseLib's io::CFileEx (FileEx.h): an io::CFile with the virtual base io::IFileEx (see CFile.hpp). The
 * original's layout, checked with the compiler's record layout: the CFile part at +0x00, the vbptr at +0x30, mapPosition +0x34,
 * isFromArchive +0x38, isMapped +0x39, archiveHandle +0x3C, fileSize +0x40, mappingHandle +0x44, mappedView +0x48, the vtordisp
 * at +0x4C, the IFileEx subobject at +0x50; 0x54 bytes. */
#ifndef S4R_CFILEEX_HPP
#define S4R_CFILEEX_HPP

#include "msvc6.h"
#include "io/CFile.hpp"
#include "io/IFileEx.hpp"

namespace io {

class CFileEx final : public CFile, public virtual IFileEx {
public:
    /* the constructor without a name (the original's inlined constructor): the CFile part "test" and " /\n\r\t". The mapping
     * fields, the flags, the size and the position are zeroed (a garbage isMapped sends a Read into the mapped branch) */
    CFileEx();
    /* 0x589B20 (thiscall, four arguments: name, mode, map, most-derived flag; ret 0x10; returns this). Builds the CFile part and the
     * virtual base; a nonzero mode opens the file (with map, the file is mapped). The most-derived flag is not read: every caller
     * passes a nonzero value, which is the only case rebuilt. When the open throws, the CFile part is destroyed by the compiler. */
    CFileEx(const char *name, int32_t mode, bool map);
    /* 0x4073F0 (the destructor body): closes the file (FILEEX_H, line 0x92); the CFile part is destroyed after it */
    ~CFileEx() override;

    /* IFileEx slots 0 to 9 (see IFileEx.hpp); the bodies are those of the original's members (io/CFileEx.cpp) */
    void OpenByName(const char *name, int mode, bool map, const char *file, int line) override;
    void OpenByString(const msvc6::MsvcString *name, int mode, bool map, const char *file, int line) override;
    bool MapFile(const char *name, const char *file, int line) override;
    uint8_t *GetData() override;
    int Read(void *buf, int size, int count, const char *file, int line) override;
    size_t Write(const void *buf, size_t size, size_t count, const char *file, int line) override;
    int Seek(long offset, int origin, const char *file, int line) override;
    long GetSize() override;
    int Close(const char *file, int line) override;
    void Delete() override;

    int     mapPosition;   /* +0x34: read position in a mapped file (FX_POS) */
    uint8_t isFromArchive; /* +0x38: opened from the game archive (FX_ARCHIVE) */
    uint8_t isMapped;      /* +0x39: memory-mapped (FX_MAPPED) */
    uint8_t pad3a[2];
    int     archiveHandle; /* +0x3c: archive handle (FX_HANDLE) */
    int     fileSize;      /* +0x40: size of an archive or mapped file (FX_SIZE) */
    int     mappingHandle; /* +0x44: file mapping handle (FX_MAPPING) */
    int     mappedView;    /* +0x48: mapped data (FX_VIEW) */
};

static_assert(sizeof(CFileEx) == 0x54, "io::CFileEx is 0x54 bytes");
static_assert(offsetof(CFileEx, mapPosition) == 0x34, "mapPosition");
static_assert(offsetof(CFileEx, isFromArchive) == 0x38, "isFromArchive");
static_assert(offsetof(CFileEx, isMapped) == 0x39, "isMapped");
static_assert(offsetof(CFileEx, archiveHandle) == 0x3C, "archiveHandle");
static_assert(offsetof(CFileEx, fileSize) == 0x40, "fileSize");
static_assert(offsetof(CFileEx, mappingHandle) == 0x44, "mappingHandle");
static_assert(offsetof(CFileEx, mappedView) == 0x48, "mappedView");

} /* namespace io */

#define VTBL_IFileEx        ((const void *)0x005C1CB4u)
#define FILEEX_H            "..\\BaseLib\\Include\\FileEx.h"

/* the IFileEx subobject of a CFileEx (at +0x50): the `void *` base the thunks below take */
inline void *FileEx_Base(io::CFileEx *f) { return reinterpret_cast<char *>(f) + 0x50; }

/* CFileEx.cpp: the hook thunks; the `base` argument is the IFileEx subobject (FileEx_Base) */
void     CC_THISCALL S4R_CFileEx_Open(void *base, const msvc6::MsvcString *name, int mode, bool map, const char *file, int line);
void     CC_THISCALL S4R_CFileEx_OpenC(void *base, const char *name, int mode, bool map, const char *file, int line);
int      CC_THISCALL S4R_CFileEx_Read(void *base, void *buf, int size, int count, const char *file, int line);
size_t   CC_THISCALL S4R_CFileEx_Write(void *base, const void *buf, size_t size, size_t count, const char *file, int line);
long     CC_THISCALL S4R_CFileEx_GetSize(io::CFileEx *f);
int      CC_THISCALL S4R_CFileEx_Close(void *base, const char *file, int line);
int      CC_THISCALL S4R_CFileEx_Seek(void *base, long offset, int origin, const char *file, int line);
bool     CC_THISCALL S4R_CFileEx_MapFile(void *base, const char *name, const char *file, int line);
uint8_t *CC_THISCALL S4R_CFileEx_GetData(void *base);
void     CC_THISCALL S4R_CFileEx_Delete(void *base);
void     CC_THISCALL S4R_CFileEx_dtor(io::CFileEx *f);
/* 0x4074E0 (virtual slot 6 of the CFileEx vtable; thiscall, one stack argument: the flags; ret 4; returns f): the scalar deleting
   destructor: the destructor body (0x4073F0), then game_delete when bit 0 of the flags is set */
io::CFileEx *CC_THISCALL S4R_CFileEx_ScalarDeleting(io::CFileEx *f, uint8_t flags);
/* 0x589B20: the constructor with a name (the most-derived flag is the fourth argument; see io::CFileEx) */
io::CFileEx *CC_THISCALL S4R_CFileEx_Construct(io::CFileEx *self, const char *name, int mode, bool map, int32_t mostDerived);

/* Hook thunks of the ten vtable slots of the IFileEx subobject (0x5C1C68; slot n at 0x4075C0 + 0x10 * n). Each one takes the
 * IFileEx subobject as this, runs the same displacement as the original ("sub ecx, [ecx-4]", and slot 7 also "sub ecx, 0x50") and
 * calls the member with the same arguments. The thunk returns what the member returns. */
void     CC_THISCALL S4R_CFileEx_Slot0(void *self, const char *name, int mode, bool map, const char *file, int line); /* 0x4075C0 */
void     CC_THISCALL S4R_CFileEx_Slot1(void *self, const msvc6::MsvcString *name, int mode, bool map, const char *file, int line); /* 0x4075D0 */
bool     CC_THISCALL S4R_CFileEx_Slot2(void *self, const char *name, const char *file, int line); /* 0x4075E0 */
uint8_t *CC_THISCALL S4R_CFileEx_Slot3(void *self); /* 0x4075F0 */
int      CC_THISCALL S4R_CFileEx_Slot4(void *self, void *buf, int size, int count, const char *file, int line); /* 0x407600 */
size_t   CC_THISCALL S4R_CFileEx_Slot5(void *self, const void *buf, size_t size, size_t count, const char *file, int line); /* 0x407610 */
int      CC_THISCALL S4R_CFileEx_Slot6(void *self, long offset, int origin, const char *file, int line); /* 0x407620 */
long     CC_THISCALL S4R_CFileEx_Slot7(void *self); /* 0x407630 */
int      CC_THISCALL S4R_CFileEx_Slot8(void *self, const char *file, int line); /* 0x407640 */
void     CC_THISCALL S4R_CFileEx_Slot9(void *self); /* 0x407650 */

#endif
