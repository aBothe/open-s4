/*
 * CBBFileException.hpp - the exception of a failed file operation (BB_Support.dll in the original, vtable 0x180051E8). A catch
 * clause matches a thrown object by its decorated name, ".?AVCBBFileException@@", so this declaration stays in the global
 * namespace. The game throws it with its own throw info (0x60D930), which reaches the constructor, the copy constructor and the
 * destructor through import slots.
 */
#ifndef S4R_THROWN_CBBFILEEXCEPTION_HPP
#define S4R_THROWN_CBBFILEEXCEPTION_HPP

#include "io/FileExceptionCause.hpp"
#include "thrown/CBBException.hpp"

class CBBFileException : public CBBException {
public:
    /* 0x180016CF: the name is copied, cut to 0x10F characters; NULL gives an empty name */
    CBBFileException(io::FileExceptionCause cause, const char *name);
    /* slot 1. 0x1800171D: the message of the cause with the file name; returns true */
    bool GetErrorMessage(char *buffer, uint32_t size) override;

    io::FileExceptionCause cause; /* +0x04 */
    char fileName[0x110];         /* +0x08 */
};

static_assert(sizeof(CBBFileException) == 0x118, "CBBFileException size");

#endif
