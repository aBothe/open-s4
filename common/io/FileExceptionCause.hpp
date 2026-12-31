/* FileExceptionCause.hpp - the cause of a CBBFileException (BB_Support.dll), stored at +4; it selects the message. */
#ifndef S4R_IO_FILEEXCEPTIONCAUSE_HPP
#define S4R_IO_FILEEXCEPTIONCAUSE_HPP

#include <stdint.h>

namespace io {

enum class FileExceptionCause : int32_t {
    None             = 0, /* the default constructor */
    TooManyOpenFiles = 1, /* the list of open files is full; the message is the generic one */
    NotFound         = 2, /* "File "%s" not found!" */
    ReadError        = 3, /* "Error reading file "%s"!"; also thrown when an XML file does not parse */
};

} // namespace io

#endif
