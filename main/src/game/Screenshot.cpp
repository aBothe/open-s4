/**
 * @file Screenshot.cpp
 * @brief -
 * @details
 *   the screenshot (0x4E0660) and the grab of the window into a 16 bit buffer (0x4E0A90)
 */

/*
 * Screenshot.cpp - the screenshot key: the client area of the main window is copied (GDI) into a 16 bit
 * buffer and written as Grab\frameNNNNNN.bmp, the first number that does not exist yet.
 */
#include "s4.h"
#include "util/SAppGlobals.hpp"
#include "game/ScreenshotCounter.hpp"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"
#include "UnwindGuard.hpp"

/* 0x4e0a90 - copies the client area of the main window into a buffer of bpp bits per pixel (allocated when
 * buffer is NULL), fills the BITMAPINFO header in info (44 bytes) and returns the buffer, or NULL on a failure.
 * The width and height are returned through width and height; flipped gives a top-down bitmap. */
void *CC_CDECL S4R_GrabScreen(void *buffer, BITMAPINFO *info, int *width, UINT *height, int bpp, char flipped)
{
    HDC hdc = GetDC(util::SAppGlobals::MainWindow());
    if (hdc == NULL)
        return NULL;

    RECT rc;
    GetClientRect(util::SAppGlobals::MainWindow(), &rc);
    int  w = rc.right - rc.left;
    UINT h = rc.bottom - rc.top;
    if (width != NULL)
        *width = w;
    if (height != NULL)
        *height = h;

    /* the original gives up without releasing the DC when these fail (BUGS.md) */
    HDC memDC = CreateCompatibleDC(hdc);
    if (memDC == NULL)
        return NULL;
    HBITMAP bitmap = CreateCompatibleBitmap(hdc, w, (int)h);
    if (bitmap == NULL) {
        DeleteDC(memDC);
        return NULL;
    }
    HGDIOBJ oldBitmap = SelectObject(memDC, bitmap);
    if (!BitBlt(memDC, 0, 0, w, (int)h, hdc, 0, 0, SRCCOPY)) {
        SelectObject(memDC, oldBitmap);
        ReleaseDC(util::SAppGlobals::MainWindow(), hdc);
        DeleteDC(memDC);
        DeleteObject(bitmap);
        return NULL;
    }

    /* bytes per pixel times the pixels; the rows are not padded to 4 bytes (the sizes used are for these widths) */
    UINT size = (UINT)((bpp + ((bpp >> 31) & 7)) >> 3) * h * (UINT)w;
    if (buffer == NULL)
        buffer = game_new(size);

    BITMAPINFO localInfo;
    if (info == NULL)
        info = &localInfo;
    memset(info, 0, 11 * sizeof(DWORD));   /* 44 bytes, as the original */
    info->bmiHeader.biSize          = 0x28;
    info->bmiHeader.biWidth         = w;
    info->bmiHeader.biHeight        = flipped ? -(LONG)h : (LONG)h;
    info->bmiHeader.biBitCount      = (WORD)bpp;
    info->bmiHeader.biSizeImage     = size;
    info->bmiHeader.biPlanes        = 1;
    info->bmiHeader.biCompression   = BI_RGB;
    info->bmiHeader.biXPelsPerMeter = 0x60;
    info->bmiHeader.biYPelsPerMeter = 0x60;
    info->bmiHeader.biClrUsed       = 0;
    info->bmiHeader.biClrImportant  = 0;

    bool ok = (buffer == NULL) || GetDIBits(hdc, bitmap, 0, h, buffer, info, DIB_RGB_COLORS) != 0;

    SelectObject(memDC, oldBitmap);
    ReleaseDC(util::SAppGlobals::MainWindow(), hdc);
    DeleteDC(memDC);
    DeleteObject(bitmap);
    return ok ? buffer : NULL;
}

/* 0x4e0660 - writes the screenshot (16 bit BMP) to Grab\frameNNNNNN.bmp, with the first free number */
void CC_CDECL S4R_SaveScreenshot()
{
    if (!S4R_IsDirectory("Grab"))
        CreateDirectoryA("Grab", NULL);
    MessageBeep(0xFFFFFFFF);

    /* BITMAPFILEHEADER (14 bytes): 'BM', file size, 0, 0, offset of the pixels (0x36) */
    unsigned char fileHeader[14];
    memset(fileHeader, 0, sizeof fileHeader);

    BITMAPINFO info;
    memset(&info, 0, sizeof info);
    int  width  = 0;
    UINT height = 0;
    void *pixels = S4R_GrabScreen(NULL, &info, &width, &height, 16, 0);

    /* the file size counts the headers, but the write below takes this many bytes from the pixel buffer,
       which holds only width * height * 2 (BUGS.md) */
    DWORD bmpSize = (DWORD)(width * (int)height * 2 + 0x36);
    fileHeader[0] = 0x42;                 /* 'B' */
    fileHeader[1] = 0x4D;                 /* 'M' */
    fileHeader[2] = (unsigned char)(bmpSize);
    fileHeader[3] = (unsigned char)(bmpSize >> 8);
    fileHeader[4] = (unsigned char)(bmpSize >> 16);
    fileHeader[5] = (unsigned char)(bmpSize >> 24);
    fileHeader[10] = 0x36;                /* bfOffBits */

    for (;;) {
        int number = ::game::ScreenshotCounter::Next()++;
        char name[128];
        crt_sprintf(name, "Grab\\frame%6d.bmp", number);
        for (size_t i = 0; name[i] != '\0'; i++) {
            if (name[i] == ' ')
                name[i] = '0';
        }

        /* CREATE_NEW: a name that exists is skipped. Without any file that can be created this loops for
           ever, as in the original (BUGS.md). */
        HANDLE file = CreateFileA(name, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
        if (file != INVALID_HANDLE_VALUE) {
            DWORD written;
            WriteFile(file, fileHeader, sizeof fileHeader, &written, NULL);
            WriteFile(file, &info, 0x28, &written, NULL);
            WriteFile(file, pixels, bmpSize, &written, NULL);
            if (pixels != NULL)
                game_delete(pixels);
            CloseHandle(file);
            return;
        }
    }
}

/* 0x4e0800 - a JPEG screenshot through Utility.DLL (cdecl; the std::string is passed by value and destroyed here). A name
 * that is not empty is the sprintf format of the file name (with the number as its argument), else Grab\snapNNNNNN.jpg.
 * The number is a local that starts at 0 on each call; the first name that can be created (CREATE_NEW) is taken. Without
 * one this loops for ever, as the original. The pixels are not freed when the DLL or a function is missing. */
void CC_CDECL S4R_SaveJpegScreenshot(msvc6::MsvcString name)
{
    using BgrToRgbFn = void(CC_CDECL *)(void *pixels, int width, UINT height);
    using SaveJpegFn = void(CC_CDECL *)(const char *path, void *pixels, int *width, UINT *height, int mode, int quality);

    msvc6::UnwindGuard freeName([&] { name.Free(); });
    if (!S4R_IsDirectory("Grab"))
        CreateDirectoryA("Grab", NULL);

    int  width  = 0;
    UINT height = 0;
    void *pixels = S4R_GrabScreen(NULL, NULL, &width, &height, 24, 1);

    int  number = 0;
    char path[128];
    for (;;) {
        bool named;
        {
            msvc6::MsvcString empty;
            empty.Init("");
            named = msvcp_string_differs(&name, &empty);
            empty.Free();
        }
        if (named)
            crt_sprintf(path, name.CStr(), number++);
        else
            crt_sprintf(path, "Grab\\snap%06i.jpg", number++);

        HANDLE file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
        if (file != INVALID_HANDLE_VALUE) {
            CloseHandle(file);
            break;
        }
    }
    DeleteFileA(path);

    HMODULE utility = LoadLibraryA("Utility.DLL");
    crt_controlfp(0x000A031F, 0x030F031F);
    if (utility == NULL) {
        S4R_Trace("StateGame.cpp: Unable to load Utility DLL!");
        return;
    }
    BgrToRgbFn bgrToRgb = reinterpret_cast<BgrToRgbFn>(reinterpret_cast<void *>(GetProcAddress(utility, "BGRToRGB")));
    if (bgrToRgb == nullptr) {
        S4R_Trace("StateGame.cpp: Unable to get address of  fpBGRConv()!");
        FreeLibrary(utility);
        return;
    }
    bgrToRgb(pixels, width, height);
    SaveJpegFn saveJpeg = reinterpret_cast<SaveJpegFn>(reinterpret_cast<void *>(GetProcAddress(utility, "SaveJpeg")));
    if (saveJpeg == nullptr) {
        S4R_Trace("StateGame.cpp: Unable to get address of  SaveJpeg()!");
        FreeLibrary(utility);
        return;
    }
    saveJpeg(path, pixels, &width, &height, 1, ::game::ScreenshotCounter::JpegQuality());
    game_delete(pixels);
    FreeLibrary(utility);
}
