/*
 * CBBException.cpp - bodies of the rebuilt CBBException members (BB_Support.dll). See CBBException.hpp for the addresses.
 */
#include "msvc6.h"
#include "engine/bbsupport/CBBException.hpp"

namespace engine {
namespace bbsupport {

/* 0x18001000: mov eax, ecx; mov dword [eax], 0x180051D0; ret */
CBBException *CBBException::Construct()
{
    vtable = reinterpret_cast<void *>(0x180051D0u);
    return this;
}

/* 0x18001009: mov eax, ecx; mov dword [eax], 0x180051D0; ret 4 */
CBBException *CBBException::CopyConstruct(const CBBException *src)
{
    (void)src;
    vtable = reinterpret_cast<void *>(0x180051D0u);
    return this;
}

/* 0x18001014: mov eax, ecx; ret 4 */
CBBException *CBBException::Assign(const CBBException *src)
{
    (void)src;
    return this;
}

/* 0x18001698: mov dword [ecx], 0x180051D0; ret */
void CBBException::Destruct()
{
    vtable = reinterpret_cast<void *>(0x180051D0u);
}

/* 0x1800169F: xor al, al; ret 8 */
bool CBBException::GetErrorMessage(char *buffer, unsigned size)
{
    (void)buffer;
    (void)size;
    return false;
}

} /* namespace bbsupport */
} /* namespace engine */
