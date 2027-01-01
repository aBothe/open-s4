/* game/GuiRefreshRandomMapParameters.cpp - GUI refresh of the random map parameters dialog (see GuiRefreshRandomMapParameters.hpp).
   Free function. The add-on objects are CAddOn (0x7B8B50), CMissionCD2 (0x7B8B54) and CMissionCD3 (0x7B8B58); their IsAvailable is
   virtual slot 2. The original calls IsAvailable without a null test for the CAddOn and CMissionCD2 objects after the first block;
   this port does the same. The 64-bit remainder of the seed (helper 0x5B04B0) is computed in 32 bits: rand() <= 32767, so the sum fits. */
#include "msvc6.h"
#include "game/GuiRefreshRandomMapParameters.hpp"
#include "game/GuiRefreshRandomMapValues.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "addons/CAddOn.hpp"
#include "addons/CMissionCD2.hpp"
#include "addons/CMissionCD3.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "msvc6_crt.h"
#include "game/AddOnFlags.hpp"
#include "engine/GuiDialog.hpp"

using game::states::menus::CStateMainMenu;
using game::states::addons::CStateMDRandomMapParameters;

namespace {

/* the add-on flags (0xA15880): bit 0 is set when an add-on is available; it is also the first button flag of the screen */
/* 0xA15881 (not named): cleared by this refresh */
/* 0xA17290 (not named): cleared by this refresh before and inside the body */
/* 0xA171D0 (not named): set to 1 by the body */
/* 0x7B76EC (not named): when set, the edit controls 0x7CC/0x7D3 are set up */

/* the add-on objects: CAddOn, CMissionCD2 and CMissionCD3 (their IsAvailable is virtual slot 2 of IExtraCD) */
bool AddOnAvailable() { return addons::CAddOn::CallIsAvailable() || addons::CMissionCD2::CallIsAvailable(); }

} /* namespace */

/* 0x5472F0 (cdecl, no arguments; ret 0): see GuiRefreshRandomMapParameters.hpp. The order of the calls is the original's. */
void CC_CDECL S4R_RefreshRandomMapParameters(void)
{
    /* the add-on flag: CAddOn or CMissionCD2 (both objects must exist), then CMissionCD3 while the flag is still clear */
    if (addons::CAddOn::Current() != nullptr && addons::CMissionCD2::Current() != nullptr) {
        if (AddOnAvailable())
            ::AddOnFlags::Bits() = static_cast<uint8_t>(::AddOnFlags::Bits() | 1u);
        else
            ::AddOnFlags::Bits() = static_cast<uint8_t>(::AddOnFlags::Bits() & 0xFEu);
    }
    if ((::AddOnFlags::Bits() & 1u) == 0 && addons::CMissionCD3::Current() != nullptr && addons::CMissionCD3::Current()->IsAvailable())
        ::AddOnFlags::Bits() = static_cast<uint8_t>(::AddOnFlags::Bits() | 1u);

    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    const engine::GuiDialog dialog = CStateMainMenu::CurrentDialog();
    const uint8_t flags = ::AddOnFlags::Bits();
    CStateMDRandomMapParameters::ButtonFlags() = flags;
    ::GuiRefreshRandomMapParameters::Byte15881() = 0;
    CStateMDRandomMapParameters::ButtonFlagB() = 0;
    gui->SetImages(dialog, 0x7D6, 0x1F, 0x1F);

    ::GuiRefreshRandomMapParameters::Byte17290() = 0;
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;

    /* the state block: cleared (0xB8 bytes), then the constants and the seed (rand() * 32767 + rand()) % 1000000 */
    CStateMDRandomMapParameters::State &block = CStateMDRandomMapParameters::Block();
    uint32_t *const words = reinterpret_cast<uint32_t *>(&block);
    for (unsigned i = 0; i < sizeof(block) / sizeof(uint32_t); ++i)
        words[i] = 0;
    const int32_t players = CStateMDRandomMapParameters::Players();
    block.size = 0xB8;
    block.landMass = 0x46;
    block.unk20 = static_cast<uint32_t>(players); /* the players, as the original stores them (the header calls it unk20) */

    /* the seed: two rand() calls in this order (the first one is scaled by 32767) */
    const uint32_t first = static_cast<uint32_t>(crt_rand()) * 32767u;
    const uint32_t second = static_cast<uint32_t>(crt_rand());
    block.seed = (first + second) % 1000000u;

    block.mineralResources = ::game::MineralResourceLevel::Medium;
    block.mapSize = 0x200;
    ::GuiRefreshRandomMapParameters::Byte171D0() = 1;
    ::GuiRefreshRandomMapParameters::Byte17290() = 0;

    /* the nine entries: size 0x10, value -1, the rest 0 */
    for (int i = 0; i < 9; ++i) {
        block.entries[i].size = 0x10;
        block.entries[i].value = -1;
        block.entries[i].unk8 = 0;
        block.entries[i].unkC = 0;
    }

    /* the texts of the dialog */
    gui->SetText(dialog, 0x7AA, texts->GetText(0xBAF));
    gui->SetText(dialog, 0x7C0, texts->GetText(0x7E1));
    gui->SetText(dialog, 0x7C6, texts->GetText(0x80E));
    gui->SetText(dialog, 0x7CA, texts->GetText(0x819));
    gui->SetText(dialog, 0x7CB, texts->GetText(0x805));
    gui->SetText(dialog, 0x7C2, texts->GetText(0x802));

    if (::GuiRefreshRandomMapParameters::Byte76EC() != 0) {
        gui->SetText(dialog, 0x7CC, texts->GetText(0x80C));
        gui->SetEditProperties(dialog, 0x7D3, 8, engine::guiengine::EditFlags::AllChars);
    }
    gui->SetEditProperties(dialog, 0x7C1, 0x20, engine::guiengine::EditFlags::Name);
    gui->SetEditProperties(dialog, 0x7B4, 6, engine::guiengine::EditFlags::Digits);
    gui->SetEditProperties(dialog, 0x7BF, 8, engine::guiengine::EditFlags::Digits | engine::guiengine::EditFlags::Letters);

    gui->SetText(dialog, 0x7BE, texts->GetText(0xBB2));
    gui->SetText(dialog, 0x7B3, texts->GetText(0xBB4));
    gui->SetText(dialog, 0x7B6, texts->GetText(0xBAE));
    gui->SetText(dialog, 0x7AF, texts->GetText(0xBB5));
    gui->SetText(dialog, 0x7BA, texts->GetText(0xBB0));
    gui->SetText(dialog, 0x7AB, texts->GetText(0xBB1));
    gui->SetText(dialog, 0x7E8, texts->GetText(0x129));

    /* the add-on controls: 0x7E8 and 0x7E7 are shown from AddOnAvailable, 0x7E7 is enabled, the "Neue Welt" check box from CMissionCD2 */
    gui->SetControlVisibility(dialog, 0x7E8, AddOnAvailable());
    gui->SetControlVisibility(dialog, 0x7E7, AddOnAvailable());
    gui->EnableControl(dialog, 0x7E7, true);
    gui->SetControlVisibility(dialog, CStateMDRandomMapParameters::kNewWorldCheckbox, addons::CMissionCD2::CallIsAvailable());
    if (addons::CMissionCD2::CallIsAvailable())
        gui->SetText(dialog, CStateMDRandomMapParameters::kNewWorldCheckboxLabel, texts->GetText(0xA1A));

    /* the last call of the original: 0x5478F0 (GuiRefreshRandomMapValues.cpp; no arguments) */
    S4R_RefreshRandomMapParameterValues();
}
