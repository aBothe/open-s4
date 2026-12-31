/* EditingRegistryRecord.cpp - 0x42A0A0, 0x42A110, 0x42A270, 0x42A2E0 (thiscall, ret) and 0x42A1F0 (thiscall, ret).
 * The imports (ADVAPI32: RegOpenKeyA, RegQueryValueExA, RegCloseKey) are called by name. */
#include "editing/EditingRegistryRecord.hpp"

#include <windows.h>

namespace editor {
namespace editing {

namespace {

/* the size the original passes for a string: the record's text buffer minus one byte (0x207) */
constexpr DWORD kTextBufferSize = 0x207;

} // namespace

RegistryRecord *RegistryRecord::ReadTextValue(const char *valueName) {
    HKEY key = nullptr;
    if (RegOpenKeyA(HKEY_LOCAL_MACHINE, textSubkeyA28, &key) != ERROR_SUCCESS)
        return nullptr;
    DWORD size = kTextBufferSize;
    if (RegQueryValueExA(key, valueName, nullptr, nullptr, reinterpret_cast<LPBYTE>(text), &size) != ERROR_SUCCESS) {
        RegCloseKey(key);
        return nullptr;
    }
    RegCloseKey(key);
    return this;
}

uint32_t RegistryRecord::ReadDwordValue() {
    HKEY key = nullptr;
    if (RegOpenKeyA(HKEY_LOCAL_MACHINE, dwordSubkey924, &key) != ERROR_SUCCESS)
        return 0;
    DWORD value = 0;
    DWORD size = sizeof(value);
    if (RegQueryValueExA(key, dwordValueName410, nullptr, nullptr, reinterpret_cast<LPBYTE>(&value), &size) != ERROR_SUCCESS) {
        RegCloseKey(key);
        return 0;
    }
    RegCloseKey(key);
    return value;
}

RegistryRecord *CC_THISCALL S4R_RegistryRecord_ReadTextValue514(RegistryRecord *self) {
    return self->ReadTextValue(self->textValueName514);
}

RegistryRecord *CC_THISCALL S4R_RegistryRecord_ReadTextValue618(RegistryRecord *self) {
    return self->ReadTextValue(self->textValueName618);
}

RegistryRecord *CC_THISCALL S4R_RegistryRecord_ReadTextValue71C(RegistryRecord *self) {
    return self->ReadTextValue(self->textValueName71C);
}

RegistryRecord *CC_THISCALL S4R_RegistryRecord_ReadTextValue208(RegistryRecord *self) {
    return self->ReadTextValue(self->textValueName208);
}

RegistryRecord *CC_THISCALL S4R_RegistryRecord_ReadTextValue30C(RegistryRecord *self) {
    return self->ReadTextValue(self->textValueName30C);
}

uint32_t CC_THISCALL S4R_RegistryRecord_ReadDwordValue(RegistryRecord *self) { return self->ReadDwordValue(); }

} // namespace editing
} // namespace editor
