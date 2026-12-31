/* EditingTwoByteRecordFirstKind.hpp - the first kind of EditingTwoByteRecord (the vtable 0x448558, six slots, made by
 * 0x428CB0). Slots 0 and 1 convert 4444 pixels (0x4273F0 and 0x427A00); slots 2 to 5 are 0x426AF0, 0x426DD0, 0x426810 and
 * 0x4270E0 in the original's order. The two copies (slots 2 and 4) differ only in their scratch globals. */
#pragma once

#include <stdint.h>

#include "editing/EditingTwoByteRecord.hpp"

namespace editor {
namespace editing {

class EditingTwoByteRecordFirstKind final : public EditingTwoByteRecord {
public:
    EditingTwoByteRecordFirstKind(uint8_t first, uint8_t second) : EditingTwoByteRecord(first, second) {}

    /* slot 0 (0x4273F0) */
    void BlitPicture(views::BlitRequest request) override;
    /* slot 1 (0x427A00) */
    void BlitGreyPicture(views::BlitRequest request) override;
    /* slot 2 (0x426AF0) */
    virtual void BlitCopyPictureFirst(views::BlitRequest request);
    /* slot 3 (0x426DD0) */
    virtual void BlitGrey555Picture(views::BlitRequest request);
    /* slot 4 (0x426810) */
    virtual void BlitCopyPictureSecond(views::BlitRequest request);
    /* slot 5 (0x4270E0) */
    virtual void BlitGrey565Picture(views::BlitRequest request);
};

} // namespace editing
} // namespace editor
