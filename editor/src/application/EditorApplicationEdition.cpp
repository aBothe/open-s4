/* EditorApplicationEdition.cpp - SetEditionLetter (0x405540) */
#include "application/EditorApplicationFunctions.hpp"

#include "application/EditorApplicationGlobals.hpp"

namespace editor::application {

/* 0x405540 (cdecl, one argument: the edition; ret; returns al)
 * Guess: the edition letter for the title and the edition mode. The return is true when exactly one of the old and the
 * new mode is above 1; the original leaves the high bytes of eax as they were, callers read al only. */
bool SetEditionLetter(int32_t edition)
{
    int32_t letter = 'D';
    switch (edition) {
    case 1:
        letter = 'E';
        break;
    case 2:
        letter = 'G';
        break;
    case 3:
        letter = 'O';
        break;
    default:
        break;
    }
    EditionLetter() = letter;

    const int32_t previousMode = EditionMode();
    EditionMode() = edition;
    return (previousMode > 1) != (edition > 1);
}

} // namespace editor::application
