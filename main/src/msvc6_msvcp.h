/* MSVCP60.DLL functions and data, through the game's import slots. */
#ifndef S4R_MSVC6_MSVCP_H
#define S4R_MSVC6_MSVCP_H

#include "msvc6.h"

#define msvcp_ostream_put_float                  ((void*(CC_THISCALL*)(void*, uint32_t))s4r_slot_cp_ostream_put_float)
#define msvcp_xran                               ((void(CC_CDECL*)(void))s4r_slot_cp_xran)
#define msvcp_ostream_put_char                   ((void*(CC_CDECL*)(void*, char))s4r_slot_cp_ostream_put_char)
#define msvcp_ostream_put_ulong                  ((void*(CC_THISCALL*)(void*, uint32_t))s4r_slot_cp_ostream_put_ulong) /* operator<<(unsigned long) */
#define msvcp_setw                               ((void*(CC_CDECL*)(void*, int))s4r_slot_cp_setw) /* setw(out, width): the _Smanip is written to out, out is returned */
#define msvcp_ostream_put_text                   ((void*(CC_CDECL*)(void*, const char*))s4r_slot_cp_ostream_put_text) /* std::operator<<(ostream &, const char *) */
#define msvcrt_threadid                          ((uint32_t(CC_CDECL*)(void))s4r_slot_crt_threadid)
#define msvcp_fpz                                ((const int64_t *)s4r_slot_cp_fpz) /* std::_Fpz, the zero fpos_t */
#define msvcp_streambuf_pubseekoff               ((void(CC_THISCALL*)(void*, void*, long, int, int))s4r_slot_cp_streambuf_pubseekoff) /* (streambuf, fpos result, off, seekdir, openmode) */
#define msvcp_istream_seekg                      ((void*(CC_THISCALL*)(void*, io::stream::StreamPosition))s4r_slot_cp_istream_seekg)
#define msvcp_istream_get_short                  ((void*(CC_THISCALL*)(void*, short*))s4r_slot_cp_istream_get_short)
#define msvcp_lockit_dtor                        ((void(CC_THISCALL*)(void*))s4r_slot_cp_lockit_dtor)
#define msvcp_lockit_ctor                        ((void*(CC_THISCALL*)(void*))s4r_slot_cp_lockit_ctor)
#define msvcp_istream_get_bool                   ((void*(CC_THISCALL*)(void*, bool*))s4r_slot_cp_istream_get_bool)
#define msvcp_xlen                               ((void(CC_CDECL*)(void))s4r_slot_cp_xlen)
#define msvcp_ostream_put_bool                   ((void*(CC_THISCALL*)(void*, uint32_t))s4r_slot_cp_ostream_put_bool)
#define msvcp_istream_get_ulong                  ((void*(CC_THISCALL*)(void*, uint32_t*))s4r_slot_cp_istream_get_ulong)
#define msvcp_ostream_put_uint                   ((void*(CC_THISCALL*)(void*, unsigned))s4r_slot_cp_ostream_put_uint)
#define msvcp_istream_get_ushort                 ((void*(CC_THISCALL*)(void*, uint16_t*))s4r_slot_cp_istream_get_ushort)
#define msvcp_istream_get_uint                   ((void*(CC_THISCALL*)(void*, unsigned*))s4r_slot_cp_istream_get_uint)
#define msvcp_istream_get_int                    ((void*(CC_THISCALL*)(void*, int*))s4r_slot_cp_istream_get_int)
#define msvcp_ostream_put_int                    ((void*(CC_THISCALL*)(void*, int))s4r_slot_cp_ostream_put_int)
#define msvcp_istream_read                       ((void*(CC_THISCALL*)(void*, char*, int))s4r_slot_cp_istream_read)
#define msvcp_ios_base_dtor                      ((void(CC_THISCALL*)(void*))s4r_slot_cp_ios_base_dtor)
#define msvcp_ostream_put_short                  ((void*(CC_THISCALL*)(void*, short))s4r_slot_cp_ostream_put_short)
#define msvcp_ios_base_clear                     ((void(CC_THISCALL*)(void*, int, bool))s4r_slot_cp_ios_base_clear)
#define msvcp_ostrstream_dtor                    ((void(CC_THISCALL*)(void*))s4r_slot_cp_ostrstream_dtor)
#define msvcp_strstreambuf_freeze                ((void(CC_THISCALL*)(void*, bool))s4r_slot_cp_strstreambuf_freeze)
#define msvcp_strstreambuf_dtor                  ((void(CC_THISCALL*)(void*))s4r_slot_cp_strstreambuf_dtor)
#define msvcp_basic_ios_dtor                    ((void(CC_THISCALL*)(void*))s4r_slot_cp_basic_ios_dtor)
#define msvcp_ostream_put_ushort                 ((void*(CC_THISCALL*)(void*, unsigned))s4r_slot_cp_ostream_put_ushort)
#define msvcp_ostream_put                        ((void*(CC_THISCALL*)(void*, char))s4r_slot_cp_ostream_put)
#define msvcp_basic_ios_vftable                  ((void*)s4r_slot_cp_basic_ios_vftable)
#define msvcp_ostrstream_ctor                    ((void(CC_THISCALL*)(void*, void*, int, int, int))s4r_slot_cp_ostrstream_ctor)
/* std::istringstream and std::istrstream as the savegame loaders build them (io/stream/CIStringStream, CIStrStream) */
#define msvcp_ios_base_ctor                      ((void(CC_THISCALL*)(void*))s4r_slot_cp_ios_base_ctor)
#define msvcp_istream_ctor                       ((void(CC_THISCALL*)(void*, void*, bool, int))s4r_slot_cp_istream_ctor)
#define msvcp_stringbuf_ctor                     ((void(CC_THISCALL*)(void*, const msvc6::MsvcString*, int))s4r_slot_cp_stringbuf_ctor)
#define msvcp_stringbuf_tidy                     ((void(CC_THISCALL*)(void*))s4r_slot_cp_stringbuf_tidy)
#define msvcp_streambuf_dtor                     ((void(CC_THISCALL*)(void*))s4r_slot_cp_streambuf_dtor)
#define msvcp_istrstream_dtor                    ((void(CC_THISCALL*)(void*))s4r_slot_cp_istrstream_dtor)
#define msvcp_istringstream_vbtable              ((const void*)s4r_slot_cp_istringstream_vbtable)
#define msvcp_istringstream_vftable              ((const void*)s4r_slot_cp_istringstream_vftable)
#define msvcp_stringbuf_vftable                  ((const void*)s4r_slot_cp_stringbuf_vftable)
#define msvcp_istream_vftable                    ((const void*)s4r_slot_cp_istream_vftable)

#endif /* S4R_MSVC6_MSVCP_H */
