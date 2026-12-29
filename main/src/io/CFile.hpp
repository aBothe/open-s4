/* io/CFile.hpp - BaseLib's io::CFile (File.h, RTTI ".?AVCFile@@"): a C stdio FILE* with a name and delimiters. It is an
 * IFSNode (vtable 0x5C1B68 in the original); its out-of-line members are rebuilt in CFile.cpp. */
#ifndef S4R_CFILE_HPP
#define S4R_CFILE_HPP

#include "msvc6.h"
#include "io/IFSNode.hpp"

namespace io {

class CFile : public IFSNode {
public:
    /* the two constructors that build the object in its own storage (the original's constructors 0x588C30 and 0x588DF0) */
    struct DiscardingTemporary {};

    /* 0x407280 (thiscall, no arguments; ret 0; returns this): the name "test", the delimiters " /\n\r\t", isTextMode 1 and
     * msvcFile 0. field28 is not written, as in the original. */
    CFile();
    /* 0x588C30 (thiscall, two arguments: the name (const char *), the mode (int); ret 8; returns this). Mode 0 builds a temporary
     * CFile named "test", closes it and takes over its FILE* (always null); any other mode sets the delimiters and opens the file.
     * Bug of the original kept: mode 0 calls fclose on this->msvcFile, which this constructor never initialises. No caller in the
     * image (BUGS.md 51). */
    CFile(const char *name, int32_t mode);
    /* 0x588DF0 (thiscall, two arguments: the name (const msvc6::MsvcString *), the mode (int); ret 8; returns this). It builds this
     * with a name and a mode in a temporary, closes it, and releases the temporary's buffers. Bugs of the original kept: the stored
     * allocator bytes are the low byte of the name pointer (no value), and the temporary is not destroyed by its destructor. No
     * caller in the image (BUGS.md 51). */
    CFile(DiscardingTemporary, const msvc6::MsvcString *name, int32_t mode);
    /* 0x403B40 (the destructor body; the scalar deleting destructor 0x403B20 is the compiler's, see CFile.cpp): closes the file,
     * releases the delimiters and the name */
    ~CFile() override;

    /* 0x403B00 (virtual slot 3): the address of the name member */
    msvc6::MsvcString *ReturnNameAddress() override;
    /* 0x589090 (virtual slot 4): the file size, by seeking to the end and back */
    long GetSize() override;
    /* 0x403B10 (virtual slot 5; thiscall, one argument: obj; ret 4): calls the virtual slot 2 of obj with this as its one argument,
     * and returns what that call leaves in eax */
    int32_t CallSlot2OfArgument(void *obj) override;

    /* 0x588970 (thiscall, two arguments: the mode bits (low byte), the std::string to append to; ret 8): appends the fopen
     * mode letters of the bits (a 0x20, r 0x04, w 0x08, + 0x10, t 0x01, b 0x02); t and b set isTextMode to 1 and 0 */
    void AppendModeText(uint8_t mode, msvc6::MsvcString *text);

    msvc6::MsvcString name;        /* +0x04 */
    int               isTextMode;  /* +0x14: 1 after a 't' mode letter, 0 after 'b' (the text flag) */
    msvc6::MsvcString delimiters;  /* +0x18 */
    int               field28;     /* +0x28: meaning not known; the map file constructor leaves it unset (bug of the original kept) */
    int               msvcFile;    /* +0x2c: the MsvcFile pointer of the fopen handle (see FileFp) */

private:
    void UnwindConstruction(CFile &temporary, int32_t unwindState);
};

static_assert(sizeof(CFile) == 0x30, "io::CFile is 0x30 bytes");
static_assert(offsetof(CFile, name) == 0x04, "name");
static_assert(offsetof(CFile, isTextMode) == 0x14, "isTextMode");
static_assert(offsetof(CFile, delimiters) == 0x18, "delimiters");
static_assert(offsetof(CFile, field28) == 0x28, "field28");
static_assert(offsetof(CFile, msvcFile) == 0x2C, "msvcFile");

} /* namespace io */

#define VTBL_IFile_base     ((const void *)0x005C1B48u)
#define VTBL_CFile          ((const void *)0x005C1B68u)
#define FILE_H              "..\\BaseLib\\Include\\File.h"
/* CFile.cpp: io::CFile (this = the io::CFile) */
void   CC_THISCALL S4R_CFile_Open(io::CFile *self, const msvc6::MsvcString *name, int mode, const char *file, int line);
void   CC_THISCALL S4R_CFile_OpenC(io::CFile *self, const char *name, int mode, const char *file, int line);
size_t CC_THISCALL S4R_CFile_Read(io::CFile *self, void *buf, size_t size, size_t count, const char *file, int line);
size_t CC_THISCALL S4R_CFile_Write(io::CFile *self, const void *buf, size_t size, size_t count, const char *file, int line);
int    CC_THISCALL S4R_CFile_Seek(io::CFile *self, long offset, int origin, const char *file, int line);
long   CC_THISCALL S4R_CFile_Tell(io::CFile *self, const char *file, int line);
long   CC_THISCALL S4R_CFile_GetSize(io::CFile *self);
int    CC_THISCALL S4R_CFile_IsEof(io::CFile *self);
int    CC_THISCALL S4R_CFile_Close(io::CFile *self, const char *file, int line);
io::CFile *CC_THISCALL S4R_CFile_ctor(io::CFile *self); /* 0x407280: the io::CFile part of a io::CFileEx built with new */
void   CC_THISCALL S4R_CFile_dtor(io::CFile *self);
/* 0x4039F0 (thiscall, no arguments; ret 0): the destructor body of the io::CFile at +4 of the owner (ecx, class unknown) */
void   CC_THISCALL S4R_CFile_DestroyMemberAt4(void *owner);
io::CFile *CC_THISCALL S4R_CFile_ScalarDeleting(io::CFile *self, uint8_t flags); /* 0x403B20 */
int32_t CC_THISCALL S4R_CFile_ReturnZeroSlot0(io::CFile *self, int32_t unused);
int32_t CC_THISCALL S4R_CFile_ReturnZeroSlot1(io::CFile *self, int32_t unused);
void CC_THISCALL S4R_CFile_NoOpSlot2(io::CFile *self, int32_t unused); /* 0x403AC0 */
void CC_THISCALL S4R_CFile_SetVtableOnly(io::CFile *self);             /* 0x403AD0 */
void CC_THISCALL S4R_CFile_AppendModeText(io::CFile *self, uint8_t mode, msvc6::MsvcString *text); /* 0x588970 */
msvc6::MsvcString *CC_THISCALL S4R_CFile_ReturnNameAddress(io::CFile *self);
int32_t CC_THISCALL S4R_CFile_Slot5(io::CFile *self, void *obj); /* 0x403B10 */
io::CFile *CC_THISCALL S4R_CFile_ConstructNamedMode(io::CFile *self, const char *name, int32_t mode); /* 0x588C30 */
io::CFile *CC_THISCALL S4R_CFile_ConstructDiscardingTemporary(io::CFile *self, const msvc6::MsvcString *name, int32_t mode); /* 0x588DF0 */
extern "C" void CC_CDECL S4R_FileTrace(const char *format, const char *file, int line, ...);
#include "msvc6_exception.h"
#define CBBFILEEXCEPTION_TYPE MSVC_TYPE_CBBFILEEXCEPTION /* what BaseLib's file functions throw */

#endif
