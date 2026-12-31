/* ObjectKinds.cpp - 0x415560, 0x416860 and 0x416890 (stdcall, ret 4). */
#include "objects/ObjectKinds.hpp"

namespace editor {
namespace objects {

bool ObjectKinds::IsKindFrom14To18(int32_t kind) { return kind >= 14 && kind <= 18; }

int32_t ObjectKinds::KindAmount(int32_t kind) {
    switch (kind) {
    case 46:
        return 0xDAC;
    case 47:
        return 0xFA0;
    case 48:
        return 0x1388;
    default:
        return 0;
    }
}

bool ObjectKinds::IsKindFrom46To48(int32_t kind) { return kind >= 46 && kind <= 48; }

int32_t CC_STDCALL S4R_ObjectKinds_IsKindFrom14To18(int32_t kind) { return ObjectKinds::IsKindFrom14To18(kind) ? 1 : 0; }

int32_t CC_STDCALL S4R_ObjectKinds_KindAmount(int32_t kind) { return ObjectKinds::KindAmount(kind); }

int32_t CC_STDCALL S4R_ObjectKinds_IsKindFrom46To48(int32_t kind) { return ObjectKinds::IsKindFrom46To48(kind) ? 1 : 0; }

} // namespace objects
} // namespace editor
