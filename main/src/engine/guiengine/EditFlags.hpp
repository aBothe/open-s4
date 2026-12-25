/* EditFlags.hpp - the flag byte of an edit field (GuiControl::editFlags, the second argument of SetEditProperties): the
 * characters the field accepts and the password display. The bits come from the character filter 0x18807060 of
 * GuiEngine2.dll (a character is accepted when one of the bits that lists it is set) and from the 0x80 tests of the text
 * measuring and drawing code. */
#ifndef S4R_GUI_EDITFLAGS_HPP
#define S4R_GUI_EDITFLAGS_HPP

#include <stdint.h>

namespace engine::guiengine {

enum class EditFlags : uint8_t {
    None        = 0x00,
    Digits      = 0x01,   /* 0-9 */
    Letters     = 0x02,   /* A-Z, a-z */
    Name        = 0x04,   /* digits, letters, '+', '_', '-' and space */
    Punctuation = 0x08,   /* !"#()*+,-./:;=?_ */
    Space       = 0x10,
    Umlauts     = 0x20,   /* the German umlauts and sharp s */
    Bit40       = 0x40,   /* no test found in the filter */
    AllChars    = 0x7F,   /* every character bit: chat and free text */
    Password    = 0x80,   /* drawn and measured as stars */
};

/* the bits as an integer, for calls into the original */
constexpr uint8_t Bits(EditFlags f) { return static_cast<uint8_t>(f); }

constexpr EditFlags operator|(EditFlags a, EditFlags b) { return static_cast<EditFlags>(Bits(a) | Bits(b)); }
constexpr EditFlags operator&(EditFlags a, EditFlags b) { return static_cast<EditFlags>(Bits(a) & Bits(b)); }

} /* namespace engine::guiengine */

#endif
