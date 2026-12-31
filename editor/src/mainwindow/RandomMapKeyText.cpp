/* RandomMapKeyText.cpp - 0x4070A0, see MainWindowLargeFunctions.hpp. */
#include "mainwindow/MainWindowLargeFunctions.hpp"

#include "mapsupport/MapSupportGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"

namespace editor::mainwindow {

void ShowRandomMapKey(RandomMapKeyParameters *parameters, HWND dialog, int32_t controlId)
{
    if (parameters->mirroring >= 1 && parameters->mirroring <= 4)
        parameters->mirrorCode = parameters->mirroring - 1;
    parameters->mapWidth = mapsupport::MapWidth(); /* the original calls the getter 0x41DF40 */
    const int32_t slotCount = mapsupport::RandomMapSetup::Instance().SlotCount();
    parameters->slotCount = slotCount;

    /* each term is computed in 32 bits, then sign extended and added in 64 bits */
    const int32_t landMassTerm = static_cast<int32_t>((static_cast<uint32_t>(parameters->landMassPercent / 10) << 11) - 0x800u);
    const int32_t resourceTerm = static_cast<int32_t>(static_cast<uint32_t>(parameters->resources / 5) * 8u - 8u);
    const int32_t widthTerm = static_cast<int32_t>(static_cast<uint32_t>(parameters->mapWidth / 64 - 4) << 5);
    const int32_t mirrorTerm = static_cast<int32_t>(static_cast<uint32_t>(parameters->mirrorCode & 3) << 9);

    int64_t key = static_cast<int64_t>(landMassTerm) + resourceTerm;
    key += widthTerm;
    key += mirrorTerm;
    key += static_cast<int64_t>(parameters->seed) * 0x8000;
    key += static_cast<int32_t>(slotCount - 1);

    /* 8 digits of 5 bits, the lowest first: 0 - 9, then A - V */
    char text[9];
    for (int index = 0; index < 8; ++index) {
        const uint8_t digit = static_cast<uint8_t>((key >> (5 * index)) & 0x1F);
        text[index] = static_cast<char>(digit < 10 ? digit + '0' : digit + 'A' - 10);
    }
    text[8] = '\0';
    SetDlgItemTextA(dialog, controlId, text);
}

} // namespace editor::mainwindow
