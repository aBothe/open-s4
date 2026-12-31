/* EditingTwoByteRecordSecondKind.cpp - the slots of the second kind (vtable 0x448560). */
#include "editing/EditingTwoByteRecordSecondKind.hpp"

#include "views/ScaledBlit.hpp"

namespace editor {
namespace editing {

/* 0x426AF0 (thiscall, the request by value, ret 0x38): copies the pixels */
void EditingTwoByteRecordSecondKind::BlitPicture(views::BlitRequest request) { views::BlitCopy(request); }

/* 0x426DD0 (thiscall, the request by value, ret 0x38): greys a 555 picture */
void EditingTwoByteRecordSecondKind::BlitGreyPicture(views::BlitRequest request) { views::BlitGrey555(request); }

/* 0x426810 (thiscall, the request by value, ret 0x38): copies the pixels */
void EditingTwoByteRecordSecondKind::BlitCopyPictureSecond(views::BlitRequest request) { views::BlitCopy(request); }

/* 0x4270E0 (thiscall, the request by value, ret 0x38): greys a 565 picture */
void EditingTwoByteRecordSecondKind::BlitGrey565Picture(views::BlitRequest request) { views::BlitGrey565(request); }

} // namespace editing
} // namespace editor
