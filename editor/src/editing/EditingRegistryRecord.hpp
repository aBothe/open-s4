/* EditingRegistryRecord.hpp - the editor's registry settings record: the strings it reads from HKEY_LOCAL_MACHINE.
 * The fields are MAX_PATH sized (0x104 bytes). Each read takes a subkey and a value name from the record and writes the
 * value into the record's start (text) or returns it (dword). Only the offsets read by the ported functions are named;
 * the rest of the record is not known here (0x71C to 0x924 is unused by these readers). The record is the editor's
 * object, allocated by its original code; this class adds no vtable and no constructor. */
#ifndef S4E_EDITING_EDITINGREGISTRYRECORD_HPP
#define S4E_EDITING_EDITINGREGISTRYRECORD_HPP

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

class RegistryRecord {
public:
    /* the five string reads (thiscall, no arguments; ret; return this in eax, or 0 when a key or the value is missing).
     * 0x42A0A0 reads value 0x514, 0x42A110 value 0x618, 0x42A180 value 0x71C, 0x42A270 value 0x208, 0x42A2E0 value 0x30C;
     * all from subkey 0xA28. */
    RegistryRecord *ReadTextValue(const char *valueName);

    /* 0x42A1F0 (thiscall, no arguments; ret; returns the DWORD in eax, or 0 when a key or the value is missing).
     * Reads value 0x410 from subkey 0x924. */
    uint32_t ReadDwordValue();

    /* the string is read into the record's start with a buffer of 0x207 bytes (the size the original passes) */
    char text[0x208];                 /* 0x000 */
    char textValueName208[0x104];     /* 0x208: value name of 0x42A270 */
    char textValueName30C[0x104];     /* 0x30C: value name of 0x42A2E0 */
    char dwordValueName410[0x104];    /* 0x410: value name of ReadDwordValue */
    char textValueName514[0x104];     /* 0x514: value name of 0x42A0A0 */
    char textValueName618[0x104];     /* 0x618: value name of 0x42A110 */
    char textValueName71C[0x104];     /* 0x71C: value name of 0x42A180 */
    char unusedField820[0x104];       /* 0x820: not read by the ported functions */
    char dwordSubkey924[0x104];       /* 0x924: subkey of ReadDwordValue */
    char textSubkeyA28[0x104];        /* 0xA28: subkey of the string reads */
};

static_assert(offsetof(RegistryRecord, textValueName208) == 0x208, "layout of the registry record");
static_assert(offsetof(RegistryRecord, textValueName30C) == 0x30C, "layout of the registry record");
static_assert(offsetof(RegistryRecord, dwordValueName410) == 0x410, "layout of the registry record");
static_assert(offsetof(RegistryRecord, textValueName514) == 0x514, "layout of the registry record");
static_assert(offsetof(RegistryRecord, textValueName618) == 0x618, "layout of the registry record");
static_assert(offsetof(RegistryRecord, textValueName71C) == 0x71C, "layout of the registry record");
static_assert(offsetof(RegistryRecord, dwordSubkey924) == 0x924, "layout of the registry record");
static_assert(offsetof(RegistryRecord, textSubkeyA28) == 0xA28, "layout of the registry record");

RegistryRecord *CC_THISCALL S4R_RegistryRecord_ReadTextValue514(RegistryRecord *self); /* 0x42A0A0 hook entry */
RegistryRecord *CC_THISCALL S4R_RegistryRecord_ReadTextValue618(RegistryRecord *self); /* 0x42A110 hook entry */
RegistryRecord *CC_THISCALL S4R_RegistryRecord_ReadTextValue71C(RegistryRecord *self); /* 0x42A180 hook entry */
RegistryRecord *CC_THISCALL S4R_RegistryRecord_ReadTextValue208(RegistryRecord *self); /* 0x42A270 hook entry */
RegistryRecord *CC_THISCALL S4R_RegistryRecord_ReadTextValue30C(RegistryRecord *self); /* 0x42A2E0 hook entry */
uint32_t CC_THISCALL S4R_RegistryRecord_ReadDwordValue(RegistryRecord *self);          /* 0x42A1F0 hook entry */

} // namespace editing
} // namespace editor

#endif
