/* MainWindowGlobals.hpp - globals of S4Editor.exe used by the functions of the mainwindow range (mainwindow.txt). Names come
 * from their use; a guess is marked. */
#pragma once

#include <stdint.h>
#include <windows.h>

#include "Original.hpp"
#include "gfx/GfxManager.hpp"

namespace editor::mainwindow {

/* 0x46CE6C: the module that holds the editor's strings, menus, dialogs, accelerators and bitmaps (LoadStringA, DialogBoxParamA,
 * CreateToolbarEx, ...). In the hybrid DLL it is the language DLL "%sLngSat%02d.dll" loaded by the start-up function at 0x405900
 * (EditorStartup.cpp). In the standalone exe it is the exe's own module (editor\resources\LngSat00.rc, English). */
inline HINSTANCE &LanguageModule() { return OriginalGlobal<HINSTANCE>(0x46CE6C); }

/* 0x46B014: text of the message boxes (2048 bytes). */
inline char *MessageTextBuffer() { return &OriginalGlobal<char>(0x46B014); }

/* 0x46B840: caption of the message boxes (2048 bytes). */
inline char *MessageCaptionBuffer() { return &OriginalGlobal<char>(0x46B840); }

/* 0x46C040: a third text buffer (2048 bytes); its use is not known yet (guess: a second caption). */
inline char *ThirdTextBuffer() { return &OriginalGlobal<char>(0x46C040); }

/* 0x463788: the text of the name edit box when its dialog opens (guess: the current name). */
inline char *CurrentNameText() { return &OriginalGlobal<char>(0x463788); }

/* 0x46CEB8: the buffer of the name dialog, given as the dialog's LPARAM at WM_INITDIALOG (set there, read at OK). */
inline char *&NameBuffer() { return OriginalGlobal<char *>(0x46CEB8); }

/* 0x48DB10: the editor's GfxManager (the object RecreateGfxManager at 0x4055A0 replaces; null until one exists). */
inline editor::GfxManager *&GfxManagerInstance() { return OriginalGlobal<editor::GfxManager *>(0x48DB10); }

/* 0x46CE60: the IGfxEngine interface pointer, passed as `this` to the GfxEngine.dll exports. */
inline void *&GfxEngineObject() { return OriginalGlobal<void *>(0x46CE60); }

} // namespace editor::mainwindow
