/*
 * SoftClipper.hpp - SoftClipper: the IDirectDrawClipper of the software DirectDraw. It only holds its window; a surface
 * with a clipper clips blits to its bounds. No original counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_DDRAW_SOFTCLIPPER_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_DDRAW_SOFTCLIPPER_HPP

#include <windows.h>
#include <ddraw.h>
#include "engine/gfxengine/opengl/SoftDisplay.hpp"

namespace engine::gfxengine::opengl {

class SoftClipper final : public IDirectDrawClipper {
public:
    HRESULT WINAPI QueryInterface(REFIID, LPVOID *out) override
    {
        *out = NULL;
        return E_NOINTERFACE;
    }
    ULONG WINAPI AddRef() override { return ++references; }
    ULONG WINAPI Release() override
    {
        const ULONG left = --references;
        if (left == 0)
            delete this;
        return left;
    }
    HRESULT WINAPI GetClipList(LPRECT, LPRGNDATA, LPDWORD) override { return DDERR_UNSUPPORTED; }
    HRESULT WINAPI GetHWnd(HWND *out) override
    {
        *out = window;
        return DD_OK;
    }
    HRESULT WINAPI Initialize(LPDIRECTDRAW, DWORD) override { return DDERR_UNSUPPORTED; }
    HRESULT WINAPI IsClipListChanged(BOOL *changed) override
    {
        *changed = FALSE;
        return DD_OK;
    }
    HRESULT WINAPI SetClipList(LPRGNDATA, DWORD) override { return DDERR_UNSUPPORTED; }
    HRESULT WINAPI SetHWnd(DWORD, HWND hwnd) override
    {
        window = hwnd;
        SoftDisplay::Instance().SetClipperWindow(hwnd);
        return DD_OK;
    }

private:
    ULONG references = 1;
    HWND window = NULL;
};

} // namespace engine::gfxengine::opengl

#endif
