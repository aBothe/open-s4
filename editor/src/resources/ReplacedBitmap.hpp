#pragma once

#include <stdint.h>

namespace editor::resources {

/* The bitmaps of LngSat00.dll (English) that the standalone exe does not load: it has no language DLL any more. Each value is
 * the resource id the bitmap had in the DLL (the hybrid still loads it from there). The standalone exe has the text that
 * replaces the picture in editor\resources\LngSat00.rc; the text is listed next to the id. */
enum class ReplacedBitmap : uint32_t {
    /* 105: the toolbar bitmap of LngSat00.dll, 21 cells of 16x16 in one row (the picture of each cell was not looked at; only the
     * iBitmap order of the toolbar is known from ToolbarButtonsInitial.inc). The standalone toolbar uses the comctl32 standard
     * images for New (iBitmap 0), Open (1), Save (2), Undo (3) and Redo (4), and text buttons for the others (WindowProcedure.cpp).
     * Brush sizes (commands 6 to 13) are iBitmap 5 to 12; categories (commands 14 to 17) are iBitmap 13 to 16. */
    ToolbarCells = 105,

    /* 120: the Blue Byte logo in the about box (dialog 119, a static with SS_BITMAP). The text is "Settlers IV". */
    BlueByteLogo = 120,

    /* 204 to 230 (dialogs 144, 237 and 238, six per dialog) and 249 to 257 (dialog 268, six): SS_BITMAP statics of the garrison
     * dialogs (GarrisonDialog.cpp; the dialog is chosen in WindowMouse.cpp by the record's dialog kind). The text is "Soldier".
     * The soldier types are named by the dialogs' own string labels ("Swordsman", "Bowman") and not by the picture. The ids 205,
     * 208, 211, 214, 217, 220, 223, 226, 229, 250, 253 and 256 are in no dialog template and no code loads them (not replaced). */
    Portrait204 = 204,
    Portrait206 = 206,
    Portrait207 = 207,
    Portrait209 = 209,
    Portrait210 = 210,
    Portrait212 = 212,
    Portrait213 = 213,
    Portrait215 = 215,
    Portrait216 = 216,
    Portrait218 = 218,
    Portrait219 = 219,
    Portrait221 = 221,
    Portrait222 = 222,
    Portrait224 = 224,
    Portrait225 = 225,
    Portrait227 = 227,
    Portrait228 = 228,
    Portrait230 = 230,
    Portrait249 = 249,
    Portrait251 = 251,
    Portrait252 = 252,
    Portrait254 = 254,
    Portrait255 = 255,
    Portrait257 = 257,
};

}  // namespace editor::resources
