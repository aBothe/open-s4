/* EditingTwoByteRecordSecondKind.hpp - the second kind of EditingTwoByteRecord (the vtable 0x448560, four slots, made by
 * 0x428CD0). Slot 0 copies (0x426AF0), slot 1 greys a 555 picture (0x426DD0), slot 2 copies (0x426810) and slot 3 greys a
 * 565 picture (0x4270E0). */
#pragma once

#include <stdint.h>

#include "editing/EditingTwoByteRecord.hpp"

namespace editor {
namespace editing {

class EditingTwoByteRecordSecondKind final : public EditingTwoByteRecord {
public:
    EditingTwoByteRecordSecondKind(uint8_t first, uint8_t second) : EditingTwoByteRecord(first, second) {}

    /* slot 0 (0x426AF0) */
    void BlitPicture(views::BlitRequest request) override;
    /* slot 1 (0x426DD0) */
    void BlitGreyPicture(views::BlitRequest request) override;
    /* slot 2 (0x426810) */
    virtual void BlitCopyPictureSecond(views::BlitRequest request);
    /* slot 3 (0x4270E0) */
    virtual void BlitGrey565Picture(views::BlitRequest request);
};

} // namespace editing
} // namespace editor
