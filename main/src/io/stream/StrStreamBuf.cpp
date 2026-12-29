#include "io/stream/StrStreamBuf.hpp"
#include "msvc6_heap.h"
#include "msvc6_imports.h"
#include "msvc6_msvcp.h"

namespace io::stream {

namespace {

constexpr int LOCALE_OFFSET = 0x34;

/* VC6 std::locale::_Locimp: the facet reference count */
struct LocaleImplementation {
    void    *vftable;
    uint32_t references; /* +0x04: stays at -1 */
};

/* 0x455160 (vtable slot 0; thiscall, the flags; ret 4): the scalar deleting destructor */
void *CC_THISCALL DeletingDestructor(void *self, uint32_t flags)
{
    reinterpret_cast<void(CC_THISCALL *)(void *)>(s4r_slot_cp_strstreambuf_dtor)(self);
    if ((flags & 1u) != 0)
        msvc6::OperatorDelete(self);
    return self;
}

void **Vtable()
{
    static void *vtable[13];
    if (vtable[0] == nullptr) {
        void *const slots[13] = {
            reinterpret_cast<void *>(&DeletingDestructor), s4r_slot_cp_strstreambuf_overflow,
            s4r_slot_cp_strstreambuf_pbackfail,            s4r_slot_cp_strstreambuf_showmanyc,
            s4r_slot_cp_strstreambuf_underflow,            s4r_slot_cp_strstreambuf_uflow,
            s4r_slot_cp_strstreambuf_xsgetn,               s4r_slot_cp_strstreambuf_xsputn,
            s4r_slot_cp_strstreambuf_seekoff,              s4r_slot_cp_strstreambuf_seekpos,
            s4r_slot_cp_strstreambuf_setbuf,               s4r_slot_cp_strstreambuf_sync,
            s4r_slot_cp_strstreambuf_imbue};
        for (int i = 0; i < 13; ++i)
            vtable[i] = slots[i];
    }
    return vtable;
}

} // namespace

void StrStreamBuf::Construct(void *self, const char *text, int count)
{
    uint8_t *const object = static_cast<uint8_t *>(self);
    /* basic_streambuf(): its locale is a copy of the global one */
    void *const locale = reinterpret_cast<void *(CC_CDECL *)()>(s4r_slot_cp_locale_init)();
    *reinterpret_cast<void **>(object + LOCALE_OFFSET) = locale;
    {
        uint8_t outer[4];
        uint8_t inner[4];
        msvcp_lockit_ctor(outer);
        LocaleImplementation *const global = *static_cast<LocaleImplementation **>(s4r_slot_cp_locale_global);
        msvcp_lockit_ctor(inner);
        if (global->references < 0xFFFFFFFFu)
            ++global->references;
        msvcp_lockit_dtor(inner);
        msvcp_lockit_dtor(outer);
    }
    /* basic_streambuf::_Init(): the get and put pointers point at their own fields, all null */
    auto pointer = [object](int offset) -> void *& { return *reinterpret_cast<void **>(object + offset); };
    pointer(0x0C) = object + 0x04; /* _IGfirst */
    pointer(0x1C) = object + 0x14; /* _IGnext */
    pointer(0x20) = object + 0x18; /* _IPnext */
    pointer(0x10) = object + 0x08; /* _IPfirst */
    pointer(0x2C) = object + 0x24; /* _IGcount */
    pointer(0x30) = object + 0x28; /* _IPcount */
    pointer(0x08) = nullptr;
    pointer(0x18) = nullptr;
    pointer(0x28) = nullptr;
    pointer(0x04) = nullptr;
    pointer(0x14) = nullptr;
    pointer(0x24) = nullptr;

    *reinterpret_cast<void ***>(object) = Vtable();
    constexpr int CONSTANT_BUFFER = 2; /* the strstreambuf mode */
    reinterpret_cast<void(CC_THISCALL *)(void *, int, const char *, char *, int)>(s4r_slot_cp_strstreambuf_init)(
        self, count, text, nullptr, CONSTANT_BUFFER);
}

} // namespace io::stream
