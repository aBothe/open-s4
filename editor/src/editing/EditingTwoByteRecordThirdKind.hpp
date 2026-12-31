/* EditingTwoByteRecordThirdKind.hpp - the third kind of EditingTwoByteRecord (the vtable 0x448568, two slots, made by
 * 0x428CF0). Slot 0 copies (0x426810) and slot 1 greys a 565 picture (0x4270E0). */
#pragma once

#include <stdint.h>

#include "editing/EditingTwoByteRecord.hpp"

namespace editor {
namespace editing {

class EditingTwoByteRecordThirdKind final : public EditingTwoByteRecord {
public:
    EditingTwoByteRecordThirdKind(uint8_t first, uint8_t second) : EditingTwoByteRecord(first, second) {}

    /* slot 0 (0x426810) */
    void BlitPicture(views::BlitRequest request) override;
    /* slot 1 (0x4270E0) */
    void BlitGreyPicture(views::BlitRequest request) override;
};

} // namespace editing
} // namespace editor
