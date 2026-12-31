/* EditingTwoByteRecordFirstKind.cpp - the slots of the first kind (vtable 0x448558). The pixel loops are in views/ScaledBlit. */
#include "editing/EditingTwoByteRecordFirstKind.hpp"

#include "views/ScaledBlit.hpp"

namespace editor {
namespace editing {

/* 0x4273F0 (thiscall, the request by value, ret 0x38): 4444 to 555 or 565 by the second byte */
void EditingTwoByteRecordFirstKind::BlitPicture(views::BlitRequest request) {
    views::Blit4444(secondByte != 0, request);
}

/* 0x427A00 (thiscall, the request by value, ret 0x38): 4444 to grey 555 or 565 by the second byte */
void EditingTwoByteRecordFirstKind::BlitGreyPicture(views::BlitRequest request) {
    views::Blit4444Grey(secondByte != 0, request);
}

/* 0x426AF0 (thiscall, the request by value, ret 0x38): copies the pixels */
void EditingTwoByteRecordFirstKind::BlitCopyPictureFirst(views::BlitRequest request) { views::BlitCopy(request); }

/* 0x426DD0 (thiscall, the request by value, ret 0x38): greys a 555 picture */
void EditingTwoByteRecordFirstKind::BlitGrey555Picture(views::BlitRequest request) { views::BlitGrey555(request); }

/* 0x426810 (thiscall, the request by value, ret 0x38): copies the pixels */
void EditingTwoByteRecordFirstKind::BlitCopyPictureSecond(views::BlitRequest request) { views::BlitCopy(request); }

/* 0x4270E0 (thiscall, the request by value, ret 0x38): greys a 565 picture */
void EditingTwoByteRecordFirstKind::BlitGrey565Picture(views::BlitRequest request) { views::BlitGrey565(request); }

} // namespace editing
} // namespace editor
