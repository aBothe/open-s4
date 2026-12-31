/* io/IFileEx.hpp - the file interface of BaseLib (FileEx.h, RTTI of the base part; vtable 0x5C1CB4): the virtual base of
 * io::CFileEx. All ten slots are pure here; io::CFileEx overrides them. */
#ifndef S4R_IFILEEX_HPP
#define S4R_IFILEEX_HPP

#include "msvc6.h"

namespace io {

class IFileEx {
public:
    /* slot 0 (the original's Open(char)): opens the file by name, from disk or the archive, or maps it when map is set */
    virtual void OpenByName(const char *name, int mode, bool map, const char *file, int line) = 0;
    /* slot 1 (the original's Open(std::string)): the same through OpenByName */
    virtual void OpenByString(const msvc6::MsvcString *name, int mode, bool map, const char *file, int line) = 0;
    /* slot 2: maps a file read-only (from disk, or else from the archive) */
    virtual bool MapFile(const char *name, const char *file, int line) = 0;
    /* slot 3: the mapped data */
    virtual uint8_t *GetData() = 0;
    /* slot 4: reads count elements of size bytes; returns the number of elements read */
    virtual int Read(void *buf, int size, int count, const char *file, int line) = 0;
    /* slot 5: writes count elements of size bytes; returns the number of elements written */
    virtual size_t Write(const void *buf, size_t size, size_t count, const char *file, int line) = 0;
    /* slot 6: seeks (origin as in fseek) */
    virtual int Seek(long offset, int origin, const char *file, int line) = 0;
    /* slot 7: the size of the file */
    virtual long GetSize() = 0;
    /* slot 8: closes the file */
    virtual int Close(const char *file, int line) = 0;
    /* slot 9: deletes the object (the scalar deleting destructor, flags 1) */
    virtual void Delete() = 0;
};

} /* namespace io */

#endif
