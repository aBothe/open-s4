/*
 * CBBMemoryException.cpp - bodies of the rebuilt CBBMemoryException members (BB_Support.dll). See CBBMemoryException.hpp.
 */
#include "msvc6.h"
#include "engine/bbsupport/CBBMemoryException.hpp"
#include "engine/bbsupport/RebuiltBBSupport.hpp"

namespace engine {
namespace bbsupport {

/* 0x180016A4: mov eax, ecx; mov dword [eax], 0x180051DC; ret */
CBBMemoryException *CBBMemoryException::Construct()
{
    vtable = reinterpret_cast<void *>(0x180051DCu);
    return this;
}

/* 0x18001080: mov eax, ecx; mov dword [eax], 0x180051DC; ret 4 */
CBBMemoryException *CBBMemoryException::CopyConstruct(const CBBMemoryException *src)
{
    (void)src;
    vtable = reinterpret_cast<void *>(0x180051DCu);
    return this;
}

/* 0x1800108B: mov eax, ecx; ret 4 */
CBBMemoryException *CBBMemoryException::Assign(const CBBMemoryException *src)
{
    (void)src;
    return this;
}

/* 0x180016AD: mov dword [ecx], 0x180051DC; jmp 0x18001698 (CBBException::Destruct, which sets 0x180051D0 last) */
void CBBMemoryException::Destruct()
{
    vtable = reinterpret_cast<void *>(0x180051DCu);
    CBBException::Destruct();
}

/* 0x180016B8: CopyBoundedString(buffer, "Out of memory!", size); returns true */
bool CBBMemoryException::GetErrorMessage(char *buffer, unsigned size)
{
    RebuiltBBSupport::CopyBoundedString(buffer, reinterpret_cast<const char *>(0x180071FCu), size);
    return true;
}

} /* namespace bbsupport */
} /* namespace engine */
