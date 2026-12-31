/* EditorApplicationFunctions.hpp - the rebuilt functions of the application range (0x405000 - 0x406FFF) of S4Editor.exe.
 * Each is a cdecl function (arguments on the stack, the caller pops them) and returns what the original leaves in eax. */
#ifndef S4E_APPLICATION_FUNCTIONS_HPP
#define S4E_APPLICATION_FUNCTIONS_HPP

#include <stdint.h>

#include <windows.h>

namespace editor::application {

/* 0x405540 (one argument: the edition; letters 1 = E, 2 = G, 3 = O, otherwise D; ret; returns al) */
bool SetEditionLetter(int32_t edition);

/* 0x4050C0 (no arguments; ret; returns eax, the stored value) */
int32_t StoreScaledValueFirst();

/* 0x4054A0 (no arguments; ret; returns eax, the stored value) */
int32_t StoreScaledValueSecond();

/* 0x405870 (two arguments; ret; returns nothing the callers read) */
void CenterViewOnMapIndices(int32_t firstArgument, int32_t secondArgument);

/* 0x4050E0 (no arguments; ret; returns eax = 0) */
int32_t LoadEditorStringTable();

/* 0x406450 (one argument: the instance; ret; returns ax, the atom of the second class, 0 on failure) */
uint32_t RegisterEditorWindowClasses(HINSTANCE instance);

/* 0x406950 (one argument: the window; ret; returns nothing the callers read) */
void InvalidateClientArea(HWND window);

} // namespace editor::application

#endif
