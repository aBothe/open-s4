/* config/CConfigVar.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CCONFIGVAR_HPP
#define S4R_CCONFIGVAR_HPP

#include "msvc6.h"

/* Configuration variables (BaseLib). Static objects of the game; they keep the original vtables
 * because the configuration manager (original code) calls their virtual functions, so these
 * classes declare no virtual functions of their own. CConfigManager.cpp */
namespace config {
class CConfigVar {               /* 8 bytes; RTTI ".?AVCConfigVar@@" (vtable 0x5C5A40) */
public:
    CConfigVar(const char *section, const char *key, int a, int b); /* 0x599320: registers itself */
    const void *m_vptr;
    uint8_t     m_valid;         /* +4: set to 1 by the constructor */
    uint8_t     m_flag5, m_flag6; /* +5, +6: constructor arguments, both 1 for every variable of the game */
    uint8_t     m_flag7;         /* +7: 0 */
};
}
namespace config {
class CStaticConfigVarInt : public CConfigVar { /* 0xC bytes; vtable 0x5C6E78 */
public:
    CStaticConfigVarInt(const char *section, const char *key, int def); /* 0x4498c0 */
    ~CStaticConfigVarInt();                                             /* 0x449910 */
    int m_value;                 /* +8: what the game reads, e.g. g_cfgPlayIntro is ShowVideos.m_value */
};
}
config::CConfigVar *CC_THISCALL S4R_ConfigVarBase_ctor(config::CConfigVar *self, const char *section, const char *key, int a, int b);
config::CStaticConfigVarInt *CC_THISCALL S4R_ConfigVar_ctor(config::CStaticConfigVarInt *self, const char *section, const char *key, int def);
config::CStaticConfigVarInt *CC_THISCALL S4R_ConfigVar_DeletingDtor(config::CStaticConfigVarInt *self, int flags);
void CC_THISCALL S4R_ConfigVar_dtor(config::CStaticConfigVarInt *self);
#define VTBL_StaticConfigVarInt ((const void *)0x005C6E78) /* CStaticConfigVarInt (CConfigVar<int>) */
#define VTBL_ConfigVarBase      ((const void *)0x00604F5C) /* base class during construction */
#define VTBL_ConfigVar          ((const void *)0x005C5A40) /* CConfigVar: set by the destructor */

#endif
