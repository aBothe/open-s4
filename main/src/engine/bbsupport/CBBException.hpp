/*
 * CBBException.hpp - engine::bbsupport::CBBException (BB_Support.dll, image base 0x18000000). Vtable 0x180051D0.
 * The object holds only the vtable pointer (size 4). The constructors, the destructor and the operator= set or keep the vtable only.
 */
#ifndef S4R_ENGINE_BBSUPPORT_CBBEXCEPTION_HPP
#define S4R_ENGINE_BBSUPPORT_CBBEXCEPTION_HPP

#include "msvc6.h"

namespace engine {
namespace bbsupport {

class CBBException {
public:
    void *vtable; /* +0x00: 0x180051D0 */

    /* 0x18001000 (thiscall, plain ret): default constructor, sets the vtable; returns this in eax as the original does */
    CBBException *Construct();
    /* 0x18001009 (thiscall, ret 4): copy constructor, sets the vtable only (the source is not read); returns this in eax */
    CBBException *CopyConstruct(const CBBException *src);
    /* 0x18001014 (thiscall, ret 4): operator=, changes nothing and returns this */
    CBBException *Assign(const CBBException *src);
    /* 0x18001698 (thiscall, plain ret): destructor, sets the vtable */
    void Destruct();
    /* 0x1800169F (thiscall, ret 8; virtual GetErrorMessage(char *, unsigned)): returns false and writes nothing */
    bool GetErrorMessage(char *buffer, unsigned size);

    /* 0x60C650: the throw info of CBBException in S4_Main.exe (the throws of the map, entity and stream loaders) */
    static const void *ThrowInfo() { return reinterpret_cast<const void *>(0x0060C650u); }
};

static_assert(offsetof(CBBException, vtable) == 0x00, "CBBException::vtable");
static_assert(sizeof(CBBException) == 4, "CBBException size: the vtable pointer only");

} /* namespace bbsupport */
} /* namespace engine */

#endif
