/* MainWindowTextBuffers.cpp - LoadTextBuffers (0x408660), see MainWindowFunctions.hpp. */
#include "mainwindow/MainWindowFunctions.hpp"

#include "mainwindow/MainWindowGlobals.hpp"

namespace editor::mainwindow {

namespace {

constexpr int kTextBufferSize = 0x800;

} // namespace

/* 0x408660 (cdecl, three arguments; ret; no result). The original reads LanguageModule() before each LoadStringA, which
 * cannot change it, so it is read once here. */
void LoadTextBuffers(uint32_t messageTextId, uint32_t captionId, uint32_t thirdTextId)
{
    const HINSTANCE module = LanguageModule();
    if (messageTextId != 0)
        LoadStringA(module, messageTextId, MessageTextBuffer(), kTextBufferSize);
    if (captionId != 0)
        LoadStringA(module, captionId, MessageCaptionBuffer(), kTextBufferSize);
    if (thirdTextId != 0)
        LoadStringA(module, thirdTextId, ThirdTextBuffer(), kTextBufferSize);
}

} // namespace editor::mainwindow
