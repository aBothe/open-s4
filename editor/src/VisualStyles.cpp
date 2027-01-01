/* VisualStyles.cpp - S4Editor.exe has no manifest; the rebuild activates its own
 * (resources\common_controls.manifest) as an activation context. It stays active: windows that are created later,
 * dialogs included, take their control classes from it.
 *
 * Not with dxwrapper's DDrawCompat: it calls the old procedure of a window directly, but GetWindowLongA gives only a handle
 * for the Unicode procedures of the version 6 controls, so the editor crashes while it creates them. */
#include "VisualStyles.hpp"

#include <string.h>
#include <windows.h>

#include "util/Log.hpp"
#include "util/BoundedText.hpp"

namespace editor {

namespace {

/* true when dxwrapper.dll is loaded and dxwrapper.ini, next to the exe, has DDrawCompat on */
bool DDrawCompatActive()
{
    if (GetModuleHandleA("dxwrapper.dll") == nullptr)
        return false;
    char path[MAX_PATH + sizeof "dxwrapper.ini"] = {};
    const DWORD length = GetModuleFileNameA(nullptr, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH)
        return false;
    char *name = strrchr(path, '\\');
    char *const leaf = name != nullptr ? name + 1 : path;
    util::CopyText(leaf, "dxwrapper.ini", static_cast<size_t>(path + sizeof path - leaf));
    return GetPrivateProfileIntA("Compatibility", "DDrawCompat", 0, path) != 0;
}

} // namespace

void EnableVisualStyles()
{
    if (DDrawCompatActive()) {
        S4R_Log("visual styles: off, dxwrapper.ini has DDrawCompat on");
        return;
    }
    HMODULE module = nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCSTR>(&EnableVisualStyles), &module))
        return;

    ACTCTXA request = {};
    request.cbSize = sizeof request;
    request.dwFlags = ACTCTX_FLAG_HMODULE_VALID | ACTCTX_FLAG_RESOURCE_NAME_VALID;
    request.hModule = module;
    request.lpResourceName = MAKEINTRESOURCEA(2);
    const HANDLE context = CreateActCtxA(&request);
    ULONG_PTR cookie = 0;
    if (context == INVALID_HANDLE_VALUE || !ActivateActCtx(context, &cookie))
        S4R_Log("visual styles: not enabled, error %lu", GetLastError());
}

} // namespace editor
