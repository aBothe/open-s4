#include "thrown/CBBException.hpp"

/* 0x1800169F (BB_Support.dll): xor al, al; ret 8 */
bool CBBException::GetErrorMessage(char *buffer, uint32_t size)
{
    return false;
}

CBBException::~CBBException() = default;
