#include "thrown/CBBMemoryException.hpp"
#include "engine/BBSupport.hpp"

/* 0x180016B8 (BB_Support.dll) */
bool CBBMemoryException::GetErrorMessage(char *buffer, uint32_t size)
{
    engine::BBSupport::CopyBoundedString(buffer, "Out of memory!", size);
    return true;
}
