/**
 * @file CInputProcessor_Slots.cpp
 * @brief game::CInputProcessor, the handler slots of the table at +4 (kBlockStores in CInputProcessor.cpp): small handlers
 * @details
 *   EmptySelectionReturnFalse (0x4AF330, slot 8): EmptySelection (0x4AF560), returns false.
 *   SetSelectionModeTen (0x4B0760, slot 332): the mode at +0x50 becomes 10, returns true.
 *   StoreArgumentDword (0x4ACB10, slot 168): this+0x14 = the dword at the argument's +8, returns true.
 *   All are thiscall with one stack argument (ret 4).
 */
#include "s4.h"
#include "CInputProcessor.hpp"
#include "game/CLogic.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/net/CNetGame.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CObjectList.hpp"
#include "util/GameHeap.hpp"
#include "util/TSparseMapU8.hpp"
#include "util/BlockPool.hpp"
#include "game/map/HexDistance.hpp"

namespace game {

/* 0x4AF330 (slot 8; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::EmptySelectionReturnFalse(int)
{
    EmptySelection();
    return false;
}

/* 0x4B0760 (slot 332; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::SetSelectionModeTen(int)
{
    selectionMode = 10;
    return true;
}

/* 0x4ACB10 (slot 168; thiscall, one stack argument; ret 4) */
bool CInputProcessor::StoreArgumentDword(const uint8_t *source)
{
    *reinterpret_cast<int *>(reinterpret_cast<uint8_t *>(this) + 0x14) = *reinterpret_cast<const int *>(source + 8);
    return true;
}

/* 0x4AAA70 (slot 12; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::ReturnTrue(int)
{
    return true;
}

/* 0x4AE1C0 (slot 140) and 0x4AE250 (slot 124) (thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::ReturnFalse(int)
{
    return false;
}

/* 0x4AD050 (slot 268; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::ClearLogicWords(int)
{
    uint8_t *logic = reinterpret_cast<uint8_t *>(simulation::CLogic::Current());
    *reinterpret_cast<int *>(logic + 0x10) = 0;
    *reinterpret_cast<int *>(logic + 0x14) = 0;
    *reinterpret_cast<int *>(logic + 0x18) = 0;
    return false;
}

/* 0x4AF2E0 (slot 296; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::ToggleFlag69(int)
{
    const uint8_t value = static_cast<uint8_t>(*(reinterpret_cast<uint8_t *>(this) + 0x69) == 0);
    *(reinterpret_cast<uint8_t *>(this) + 0x69) = value;
    *(reinterpret_cast<uint8_t *>(simulation::CLogic::Current()) + 0xC) = value;
    return false;
}

/* 0x4AE1D0 (slot 148; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::SetSelectionModeNine(int)
{
    selectionMode = 9;
    engine::IGfxEngine::Current()->EnableIconLayer(true);
    return true;
}

/* the send-event family: a CEvn_Logic with the local player and the given words goes to the session. The original reads the
   first selected id from the vector; with an empty vector the original faults on the null begin, and so does this code. */
void CInputProcessor::SendLogicToSession(unsigned type, unsigned wParam, unsigned lParam)
{
    engine::CEvn_Logic ev(type, wParam, static_cast<uint8_t>(game::CPlayerManager::LocalPlayer()));
    ev.lParam = lParam;
    if (game::net::CNetGame::Current() != nullptr) {
        game::net::CNetGame::Current()->Send(&ev);
    }
}

/* 0x4AC030 (slot 72; thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendOrder13A7(const uint8_t *source)
{
    SendLogicToSession(0x13A7, static_cast<unsigned>(*selectedIds.first), *reinterpret_cast<const uint32_t *>(source + 0xC));
    return true;
}

/* the words of the family (shared by 0x4AC0E0, 0x4AB670 and 0x4AB730): wParam = the first selected id in the high word and
   the argument's word at +8 in the low word; lParam = the argument's dword at +0xC */
void CInputProcessor::SendFirstAndArgumentWords(unsigned type, const uint8_t *source)
{
    const unsigned wParam = (static_cast<unsigned>(*selectedIds.first) << 16) | *reinterpret_cast<const uint16_t *>(source + 8);
    SendLogicToSession(type, wParam, *reinterpret_cast<const uint32_t *>(source + 0xC));
}

/* 0x4AC0E0 (slot 76; thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendOrder13A8(const uint8_t *source)
{
    SendFirstAndArgumentWords(0x13A8, source);
    return true;
}

/* 0x4AB670 (thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendOrder13B0(const uint8_t *source)
{
    SendFirstAndArgumentWords(0x13B0, source);
    return false;
}

/* 0x4AB730 (thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendOrder13B4(const uint8_t *source)
{
    SendFirstAndArgumentWords(0x13B4, source);
    return false;
}

/* 0x4AC1A0 (slot 84; thiscall, one stack argument; ret 4) */
bool CInputProcessor::BeginModeSeven(const uint8_t *source)
{
    selectionMode = 7;
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x10) = *reinterpret_cast<const uint32_t *>(source + 0xC);
    engine::IGfxEngine::Current()->EnableIconLayer(true);
    engine::IGfxEngine::Current()->SetCursorShape(true, 6);
    return true;
}

/* 0x4ABDA0 (slot 40; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::SendOrder138B(int)
{
    SendLogicToSession(0x138B, static_cast<unsigned>(*selectedIds.first), 0);
    return true;
}

/* 0x4AAC70 (table offset 80; thiscall, one stack argument; ret 4) */
bool CInputProcessor::SetLogicFlagFromArgument(const uint8_t *source)
{
    uint8_t *logic = reinterpret_cast<uint8_t *>(simulation::CLogic::Current());
    *(logic + 0x1C) = *reinterpret_cast<const int *>(source + 8) == 1 ? 1 : 0;
    /* 0x4BA360 (thiscall, no arguments) on the statistic object at 0x795938: FUN_004ba360_Statistic in CLogic.cpp */
    ((void (CC_THISCALL *)(void *))0x004BA360)(reinterpret_cast<void *>(0x00795938));
    return false;
}

/* 0x4ABCA0 (table offset 32; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::CallFirstSelectedObject(int)
{
    simulation::ObjectBase *obj = simulation::CObjectList::Instance()[*selectedIds.first];
    /* 0x41F960 (thiscall, no arguments, original): the boundary, called by its address */
    ((void (CC_THISCALL *)(void *))0x0041F960)(obj);
    return true;
}

/* 0x4AB2F0 (table offset 64; thiscall, one stack argument; ret 4) */
bool CInputProcessor::SetLogicCallback(const uint8_t *source)
{
    const uint8_t *esi = *reinterpret_cast<const uint8_t *const *>(source + 0xC);
    if (esi != nullptr && *reinterpret_cast<const int *>(esi + 4) == 0x1C) {
        /* 0x426710 (cdecl, three arguments: esi, 0, the byte +0x69; original): the boundary */
        const uint8_t flag = *(reinterpret_cast<const uint8_t *>(this) + 0x69);
        ((void (CC_CDECL *)(const void *, int, int))0x00426710)(esi, 0, flag);
        SetLogicCommand(reinterpret_cast<const void *>(0x00426710u), esi, flag);
    }
    return false;
}

/* CLogic's command record: the function at +4, the info object at +8 and the byte at +0xC */
void CInputProcessor::SetLogicCommand(const void *fn, const void *info, uint8_t flag)
{
    uint8_t *logic = reinterpret_cast<uint8_t *>(simulation::CLogic::Current());
    *reinterpret_cast<const void **>(logic + 4) = fn;
    *reinterpret_cast<const void **>(logic + 8) = info;
    *(logic + 0xC) = flag;
}

/* the register handlers (table offsets 176, 180 and 184): the register function runs as cdecl (info, 0, the byte +0x69) */
static bool RunRegister(uint8_t flag69, const void *fn, const void *info)
{
    ((void (CC_CDECL *)(const void *, int, int))fn)(info, 0, flag69);
    return false;
}

bool CInputProcessor::RegisterSettlerStatisticInfo(int)
{
    const uint8_t flag = *(reinterpret_cast<const uint8_t *>(this) + 0x69);
    RunRegister(flag, reinterpret_cast<const void *>(0x004572E0u), reinterpret_cast<const void *>(0x00794868u));
    SetLogicCommand(reinterpret_cast<const void *>(0x004572E0u), reinterpret_cast<const void *>(0x00794868u), flag);
    return false;
}

bool CInputProcessor::RegisterFreeCarrierInfo(int)
{
    const uint8_t flag = *(reinterpret_cast<const uint8_t *>(this) + 0x69);
    RunRegister(flag, reinterpret_cast<const void *>(0x00457800u), reinterpret_cast<const void *>(0x00793F70u));
    SetLogicCommand(reinterpret_cast<const void *>(0x00457800u), reinterpret_cast<const void *>(0x00793F70u), flag);
    return false;
}

bool CInputProcessor::RegisterSettlerProductionInfo(int)
{
    const uint8_t flag = *(reinterpret_cast<const uint8_t *>(this) + 0x69);
    RunRegister(flag, reinterpret_cast<const void *>(0x00457620u), reinterpret_cast<const void *>(0x00794108u));
    SetLogicCommand(reinterpret_cast<const void *>(0x00457620u), reinterpret_cast<const void *>(0x00794108u), flag);
    return false;
}

/* 0x4AB520 (table offset 116; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::SendEvent278(int)
{
    engine::IEventEngine *events = engine::IEventEngine::Current();
    if (events != nullptr) {
        engine::CEvn_Event ev(0x278, 0, 0);
        events->SendAMessage(ev);
    }
    return false;
}

/* 0x4AB5A0 (table offset 188; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::RegisterInfo4A1760(int unused)
{
    const uint8_t flag = *(reinterpret_cast<const uint8_t *>(this) + 0x69);
    RunRegister(flag, reinterpret_cast<const void *>(0x004A1760u), reinterpret_cast<const void *>(0x007946C0u));
    SetLogicCommand(reinterpret_cast<const void *>(0x004A1760u), reinterpret_cast<const void *>(0x007946C0u), flag);
    return false;
}

/* 0x4AB5E0 (table offset 192; thiscall, one stack argument; ret 4) */
bool CInputProcessor::SetGlobal7943D4AndRegister(const uint8_t *source)
{
    *reinterpret_cast<uint32_t *>(0x007943D4u) = *reinterpret_cast<const uint32_t *>(source + 8);
    const uint8_t flag = *(reinterpret_cast<const uint8_t *>(this) + 0x69);
    RunRegister(flag, reinterpret_cast<const void *>(0x004A18C0u), reinterpret_cast<const void *>(0x00794398u));
    SetLogicCommand(reinterpret_cast<const void *>(0x004A18C0u), reinterpret_cast<const void *>(0x00794398u), flag);
    return false;
}

/* CLogic's second command record: the function at +0x10, the info at +0x14, a word at +0x18 */
static void SetLogicRecordAt10(const void *fn, const void *info, unsigned word)
{
    uint8_t *logic = reinterpret_cast<uint8_t *>(simulation::CLogic::Current());
    *reinterpret_cast<const void **>(logic + 0x10) = fn;
    *reinterpret_cast<const void **>(logic + 0x14) = info;
    *reinterpret_cast<unsigned *>(logic + 0x18) = word;
}

/* 0x4ACCB0 (thiscall, unused; ret 4) */
bool CInputProcessor::RegisterInfo794B58(int)
{
    ((void (CC_CDECL *)(const void *, int, int))0x00475090)(reinterpret_cast<const void *>(0x00794B58u), 0, 0);
    SetLogicRecordAt10(reinterpret_cast<const void *>(0x00475090u), reinterpret_cast<const void *>(0x00794B58u), 0);
    return false;
}

/* 0x4ACCE0 (thiscall, unused; ret 4) */
bool CInputProcessor::ResetAndRegister7941A8(int)
{
    *reinterpret_cast<int *>(reinterpret_cast<uint8_t *>(this) + 0x14) = -1;
    ((void (CC_CDECL *)(const void *, int, int))0x004750B0)(reinterpret_cast<const void *>(0x007941A8u), 0, 0);
    SetLogicRecordAt10(reinterpret_cast<const void *>(0x004750B0u), reinterpret_cast<const void *>(0x007941A8u), 0);
    return false;
}

/* the shared body of the first-selected registers: fn(info, 0, the first selected id) as cdecl, then the CLogic record */
void CInputProcessor::RegisterFirstSelected(const void *fn, const void *info)
{
    const unsigned first = static_cast<unsigned>(*selectedIds.first);
    ((void (CC_CDECL *)(const void *, int, int))fn)(info, 0, static_cast<int>(first));
    SetLogicRecordAt10(fn, info, first);
}

/* 0x4ACD20 (thiscall, unused; ret 4) */
bool CInputProcessor::RegisterFirstSelectedInfo7940F0(int)
{
    RegisterFirstSelected(reinterpret_cast<const void *>(0x004268D0u), reinterpret_cast<const void *>(0x007940F0u));
    return false;
}

/* 0x4ACD70 (thiscall, unused; ret 4) */
bool CInputProcessor::RegisterFirstSelectedInfo794A10(int)
{
    RegisterFirstSelected(reinterpret_cast<const void *>(0x004268F0u), reinterpret_cast<const void *>(0x00794A10u));
    return false;
}

/* 0x4ACDC0 (thiscall, unused; ret 4) */
bool CInputProcessor::RegisterFirstSelectedInfo794828(int)
{
    RegisterFirstSelected(reinterpret_cast<const void *>(0x00426910u), reinterpret_cast<const void *>(0x00794828u));
    return false;
}

/* 0x4ACE10 (thiscall, unused; ret 4) */
bool CInputProcessor::RegisterFirstSelectedInfo793F38(int)
{
    RegisterFirstSelected(reinterpret_cast<const void *>(0x00426930u), reinterpret_cast<const void *>(0x00793F38u));
    return false;
}

/* 0x4ACE60 (thiscall, unused; ret 4) */
bool CInputProcessor::RegisterFirstSelectedInfo794B18(int)
{
    RegisterFirstSelected(reinterpret_cast<const void *>(0x00426950u), reinterpret_cast<const void *>(0x00794B18u));
    return false;
}

/* 0x4ACEB0 (thiscall, unused; ret 4) */
bool CInputProcessor::RegisterFirstSelectedInfo794078(int)
{
    RegisterFirstSelected(reinterpret_cast<const void *>(0x00426970u), reinterpret_cast<const void *>(0x00794078u));
    return false;
}

/* 0x4ACF00 (thiscall, unused; ret 4): the icon map reset (the chains, then the counters), then the register with the record word 0 */
bool CInputProcessor::ResetIconMapAndRegister7943E0(int)
{
    util::TSparseMapU8 *icons = *reinterpret_cast<util::TSparseMapU8 *const *>(0x00681CECu);
    icons->FreeChainsButLast();
    icons->field20 = 0;
    icons->field24 = 0;
    ((void (CC_CDECL *)(const void *, int, int))0x00426990)(reinterpret_cast<const void *>(0x007943E0u), 0, 0);
    SetLogicRecordAt10(reinterpret_cast<const void *>(0x00426990u), reinterpret_cast<const void *>(0x007943E0u), 0);
    return false;
}

/* 0x4AD000 (thiscall, unused; ret 4) */
bool CInputProcessor::RegisterFirstSelectedInfo7945C0(int)
{
    RegisterFirstSelected(reinterpret_cast<const void *>(0x00426AB0u), reinterpret_cast<const void *>(0x007945C0u));
    return false;
}

/* 0x4AB7F0 (thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendOrder13AA(const uint8_t *source)
{
    SendLogicToSession(0x13AA, static_cast<unsigned>(*selectedIds.first), *reinterpret_cast<const uint32_t *>(source + 8));
    return false;
}

/* 0x4AB8A0 (thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendOrder13AB(const uint8_t *source)
{
    SendLogicToSession(0x13AB, static_cast<unsigned>(*selectedIds.first), *reinterpret_cast<const uint32_t *>(source + 0xC));
    return false;
}

/* 0x4AB950 (thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendOrder13A9(const uint8_t *source)
{
    SendFirstAndArgumentWords(0x13A9, source);
    return false;
}

/* 0x4ABA10 (thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendOrder13B7(const uint8_t *source)
{
    SendFirstAndArgumentWords(0x13B7, source);
    return false;
}

/* 0x4AC3D0 (thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendOrder138E(const uint8_t *source)
{
    SendFirstAndArgumentWords(0x138E, source);
    return true;
}

/* 0x4AACA0 (thiscall, unused; ret 4) */
bool CInputProcessor::RegisterInfo7949B0(int)
{
    RunRegister(1, reinterpret_cast<const void *>(0x004BA690u), reinterpret_cast<const void *>(0x007949B0u));
    SetLogicCommand(reinterpret_cast<const void *>(0x004BA690u), reinterpret_cast<const void *>(0x007949B0u), 1);
    return true;
}

/* 0x4AC490 (thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendOrder138F(const uint8_t *source)
{
    SendFirstAndArgumentWords(0x138F, source);
    return true;
}

/* 0x4AC550 (thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendOrder1390(const uint8_t *source)
{
    SendLogicToSession(0x1390, static_cast<unsigned>(*selectedIds.first), *reinterpret_cast<const uint32_t *>(source + 8));
    return true;
}

/* 0x4AAC60 (thiscall, one stack argument, unused; ret 4): the error text 0x650DB4 goes to OutputDebugStringA (KERNEL32,
   stdcall, IAT 0x5C138C) */
bool CInputProcessor::InternalErrorReturnFalse(const void *)
{
    ((void (CC_STDCALL *)(const char *))IAT_PTR(0x005C138C))(reinterpret_cast<const char *>(0x00650DB4u));
    return false;
}

/* 0x4AB240 (table entry; thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendLookupEvent13(const uint8_t *source)
{
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    const uint32_t value = *reinterpret_cast<const uint32_t *>(source + 0xC);
    /* 0x426090 (thiscall on 0x6E4F80, two stack arguments; ret 8; original, boundary) */
    const uint8_t *node = ((const uint8_t *(CC_THISCALL *)(void *, uint32_t, uint32_t))0x00426090)(
        reinterpret_cast<void *>(0x006E4F80u), player, value);
    if (node != nullptr) {
        engine::IEventEngine *events = engine::IEventEngine::Current();
        if (events != nullptr) {
            const uint32_t word = *reinterpret_cast<const uint32_t *>(node + 0x18);
            engine::CEvn_Event ev(0x13, static_cast<unsigned>(static_cast<int>(word) >> 16), word & 0xFFFFu);
            events->SendAMessage(ev);
        }
    }
    return false;
}

/* 0x4AB630 (table entry; thiscall, unused; ret 4) */
bool CInputProcessor::RegisterInfo7944C8(int)
{
    const uint8_t flag = *(reinterpret_cast<const uint8_t *>(this) + 0x69);
    RunRegister(flag, reinterpret_cast<const void *>(0x004A19B0u), reinterpret_cast<const void *>(0x007944C8u));
    SetLogicCommand(reinterpret_cast<const void *>(0x004A19B0u), reinterpret_cast<const void *>(0x007944C8u), flag);
    return false;
}

/* 0x4B0670 (table entry; thiscall, unused; ret 4) */
bool CInputProcessor::SendOrder13A6AndEmpty(int)
{
    SendLogicToSession(0x13A6, static_cast<unsigned>(*selectedIds.first), 0);
    EmptySelection();
    return true;
}

/* 0x4AC600 (table entry; thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendOrder13BA(const uint8_t *source)
{
    SendFirstAndArgumentWords(0x13BA, source);
    return true;
}

/* 0x4AE430 (table entry; thiscall, one stack argument; ret 4). The walk: for each selected id (read) the object at 0x738A4C[id];
   a settler (kind byte +0x0A == 1) whose test (the byte +0x21 below the table byte at 0x72E14A + 4*idx, halved) matches the flag is
   removed from the vector (the later ids shift down one element; last moves back) and its flags 0x600 are cleared. The index is
   11 * (word +0x0C + 70 * (byte +0x20 & 0xF)). The flag is (dword +8 != 0). The argument's byte +0x1E must equal the local player
   (the dword at 0x7D2080). */
bool CInputProcessor::RemoveSelectedOfKind(const uint8_t *source)
{
    const bool wanted = *reinterpret_cast<const uint32_t *>(source + 8) != 0;
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    if (static_cast<uint32_t>(source[0x1E]) != player) {
        return false;
    }
    uint16_t *first = selectedIds.first;
    if (first == nullptr || selectedIds.last == nullptr) {
        return false;
    }
    if (selectedIds.last - first == 0) {
        return false;
    }
    uint16_t *read = first;
    uint16_t *write = first + 1;
    while (read != selectedIds.last) {
        const uint16_t id = *read;
        uint8_t *obj = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[id];
        bool removed = false;
        if (obj != nullptr && obj[0x0A] == 1) {
            const uint32_t d = obj[0x20] & 0xFu;
            const uint32_t w = *reinterpret_cast<const uint16_t *>(obj + 0x0C);
            const uint32_t idx = 11u * (w + 70u * d);
            const uint8_t table = *reinterpret_cast<const uint8_t *>(0x0072E14Au + idx * 4u);
            const bool below = obj[0x21] < static_cast<uint8_t>(table >> 1);
            if (below == wanted) {
                *reinterpret_cast<uint32_t *>(obj + 0x14) &= ~0x600u;
                /* the later ids move down one element (write-1 gets *write, and so on up to last) */
                uint16_t *last = selectedIds.last;
                for (uint16_t *p = write; p != last; p++) {
                    *(p - 1) = *p;
                }
                selectedIds.last = last - 1;
                removed = true;
            }
        }
        if (!removed) {
            read++;
            write++;
        }
    }
    return false;
}

/* 0x59BB90: a stdcall forwarder with two arguments (ret 8; it passes them to 0x59B920 and does not read ecx). The original
   calls it with 0x191 and 0; called here by its address with the same order of arguments. */
static void CallForwarder59BB90(game::CInputProcessor *self, unsigned first, unsigned second)
{
    /* 0x59BB90 (stdcall, two arguments, ret 8) runs with ecx = the list at this+8: the original sets ecx = [this+8] before each call
       (0x4AE6EB, 0x4AC899); a call with a stale ecx appends into another object's list */
    void *list = *reinterpret_cast<void *const *>(reinterpret_cast<uint8_t *>(self) + 8);
    ((void (CC_THISCALL *)(void *, unsigned, unsigned))0x0059BB90u)(list, first, second);
}

/* 0x4AE540 (type 0x1394; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::SendOrder1394OrEmpty(int)
{
    uint16_t *first = selectedIds.first;
    if (first == nullptr || selectedIds.last == nullptr || selectedIds.last - first == 0) {
        return false;
    }
    if (game::net::CNetGame::Current() != nullptr) {
        SendLogicToSession(0x1394, static_cast<unsigned>(*first), 0);
        return true;
    }
    EmptySelection();
    return false;
}

/* 0x4AE620 (type 0x1395; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::SendOrder1395OrClear(int)
{
    uint16_t *first = selectedIds.first;
    if (first == nullptr || selectedIds.last == nullptr || selectedIds.last - first == 0) {
        return false;
    }
    if (game::net::CNetGame::Current() != nullptr) {
        SendLogicToSession(0x1395, static_cast<unsigned>(*first), 0);
        return true;
    }
    ClearIds();
    CallForwarder59BB90(this, 0x191, 0);
    return false;
}

/* 0x4AE710 (type 0x1393; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::SendOrder1393AndEmpty(int)
{
    uint16_t *first = selectedIds.first;
    if (first != nullptr && selectedIds.last != nullptr && selectedIds.last - first != 0) {
        if (game::net::CNetGame::Current() != nullptr) {
            SendLogicToSession(0x1393, static_cast<unsigned>(*first), 0);
        }
        EmptySelection();
    }
    return true;
}

/* the per-id send: each selected id goes in wParam of a CEvn_Logic of the type, lParam 0 (SendLogicToSession sends it only when the
   net game exists) */
void CInputProcessor::SendLogicForEachSelected(unsigned type)
{
    uint16_t *first = selectedIds.first;
    if (first == nullptr) {
        return;
    }
    for (uint16_t *p = first; p != selectedIds.last; p++) {
        SendLogicToSession(type, static_cast<unsigned>(*p), 0);
    }
}

/* 0x4AE7E0 (type 0x1391; thiscall, unused; ret 4) */
bool CInputProcessor::SendOrder1391ForEach(int)
{
    SendLogicForEachSelected(0x1391);
    return true;
}

/* 0x4AE900 (type 0x1392; thiscall, unused; ret 4) */
bool CInputProcessor::SendOrder1392ForEach(int)
{
    SendLogicForEachSelected(0x1392);
    return true;
}

/* 0x4B0560 (type 0x13B9; thiscall, unused; ret 4) */
bool CInputProcessor::SendOrder13B9ForEachAndEmpty(int)
{
    SendLogicForEachSelected(0x13B9);
    EmptySelection();
    return true;
}

/* 0x4ADC30 (table entry; thiscall, unused; ret 4) */
bool CInputProcessor::SendSelectionCentroid(int)
{
    uint16_t *first = selectedIds.first;
    if (first == nullptr || selectedIds.last == nullptr) {
        return false;
    }
    const int32_t count = static_cast<int32_t>(selectedIds.last - first);
    if (count == 0) {
        return false;
    }
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    int32_t sumX = 0;
    int32_t sumY = 0;
    int32_t n = 0;
    for (int32_t i = 0; i < count; i++) {
        uint8_t *obj = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[first[i]];
        if (obj[0x0A] != 8 && static_cast<uint32_t>(obj[0x20] >> 4) == player) {
            const uint32_t pos = *reinterpret_cast<const uint32_t *>(obj + 0x18);
            sumX += static_cast<int32_t>(pos & 0xFFFFu);
            sumY += static_cast<int32_t>(static_cast<int16_t>(pos >> 16));
            n++;
        }
    }
    if (n != 0) {
        const int32_t avgX = sumX / n;
        const int32_t avgY = sumY / n;
        engine::IEventEngine *events = engine::IEventEngine::Current();
        if (events != nullptr) {
            engine::CEvn_Event ev(0x13, static_cast<unsigned>(avgY), static_cast<unsigned>(avgX));
            events->SendAMessage(ev);
        }
    }
    return false;
}

/* 0x4ABE50 (table entry; thiscall, unused; ret 4) */
bool CInputProcessor::SendOrder138C(int)
{
    SendLogicToSession(0x138C, static_cast<unsigned>(*selectedIds.first), 0);
    return true;
}

/* 0x4AE370 (table entry; thiscall, unused; ret 4) */
bool CInputProcessor::SendEvent260AndRegister(int)
{
    engine::IEventEngine *events = engine::IEventEngine::Current();
    if (events != nullptr) {
        engine::CEvn_Event ev(0x260, 0, 0);
        events->SendAMessage(ev);
    }
    const uint8_t flag = *(reinterpret_cast<const uint8_t *>(this) + 0x69);
    RunRegister(flag, reinterpret_cast<const void *>(0x0046C500u), reinterpret_cast<const void *>(0x00794058u));
    SetLogicCommand(reinterpret_cast<const void *>(0x0046C500u), reinterpret_cast<const void *>(0x00794058u), flag);
    return false;
}

/* 0x4ABBA0 (table entry; thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendPositionLogic(const uint8_t *source)
{
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x1C) = 0;
    const uint32_t position = *reinterpret_cast<const uint32_t *>(source + 0xC);
    const uint32_t low = position & 0xFFFFu;
    const uint32_t high = position >> 16;
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    /* 0x427610 (thiscall on 0x6E4F80, five stack arguments; ret 0x14; original, boundary; the decision is positive when > 0) */
    const int decision = ((int (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t))0x00427610)(
        reinterpret_cast<void *>(0x006E4F80u), low, high, player, *reinterpret_cast<const uint32_t *>(
            reinterpret_cast<const uint8_t *>(this) + 0x10), 0u);
    if (decision > 0) {
        SendLogicToSession(0x13A1, *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + 0x10), position);
        NotifySelectionReset(static_cast<int>(reinterpret_cast<intptr_t>(source)));
        CallForwarder59BB90(this, 0x191, 0);
    }
    return true;
}

/* 0x4AD3C0 (free function; see the header) */
uint32_t CInputProcessor::FindOwnedNearCursor()
{
    int32_t x = 0;
    int32_t y = 0;
    void *stateGame = *reinterpret_cast<void *const *>(0x00A32A04u);
    /* 0x4CA970 (thiscall on the CStateGame object, two out pointers; ret 8; original, boundary) */
    ((void (CC_THISCALL *)(void *, int32_t *, int32_t *))0x004CA970)(stateGame, &x, &y);
    const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8u);
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    const uintptr_t end = 0x0066E87Du;
    uint32_t found = 0;
    for (const int8_t *p = reinterpret_cast<const int8_t *>(0x0066E6EDu); reinterpret_cast<uintptr_t>(p) < end; p += 4) {
        const uint32_t px = static_cast<uint32_t>(x + p[-1]);
        const uint32_t py = static_cast<uint32_t>(y + p[0]);
        if (px < width && py < width) {
            const uint32_t index = width * py + px;
            const uint16_t tile = reinterpret_cast<const uint16_t *>(*reinterpret_cast<uint8_t *const *>(0x00681DFCu))[index];
            const uint32_t record = *reinterpret_cast<const uint32_t *>(0x009040FCu + 20u * tile);
            found = record >> 16;
            if (found != 0) {
                const uint8_t *object = reinterpret_cast<uint8_t *const *>(0x007798A4u)[found];
                if (static_cast<uint32_t>(object[0x12]) == player) {
                    break;
                }
            }
        }
    }
    return found;
}

/* 0x4AD070 (table entry; thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendOrder13A5AtCursor(const uint8_t *source)
{
    if (source == nullptr) {
        return false;
    }
    const uint32_t found = FindOwnedNearCursor();
    if (found == 0) {
        return false;
    }
    const uint32_t wParam = (static_cast<uint32_t>(*reinterpret_cast<const uint16_t *>(source + 8)) << 16)
                          | static_cast<uint32_t>(*reinterpret_cast<const uint16_t *>(source + 0xC));
    SendLogicToSession(0x13A5, wParam, found);
    return false;
}

/* 0x4AD470 (table entry; thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendOrder13A3AtCursor(const uint8_t *source)
{
    const uint32_t found = FindOwnedNearCursor();
    if (found != 0) {
        const uint32_t wParam = (found << 16) | static_cast<uint32_t>(*reinterpret_cast<const uint16_t *>(source + 8));
        SendLogicToSession(0x13A3, wParam, *reinterpret_cast<const uint32_t *>(source + 0xC));
    }
    return false;
}

/* a register with the flag of this (RunRegister, then the CLogic command) */
static void RegisterWithFlag(uint8_t flag69, const void *fn, const void *info)
{
    RunRegister(flag69, fn, info);
    CInputProcessor::SetLogicCommand(fn, info, flag69);
}

/* 0x4B0320 (thiscall, no arguments; ret 0) */
void CInputProcessor::DispatchSelectedKind()
{
    uint16_t *first = selectedIds.first;
    if (first == nullptr || selectedIds.last == nullptr || selectedIds.last - first == 0) {
        return;
    }
    if (engine::IEventEngine::Current() != nullptr) {
        engine::CEvn_Event ev(0x260, 0, 0);
        engine::IEventEngine::Current()->SendAMessage(ev);
    }
    const uint8_t flag = *(reinterpret_cast<const uint8_t *>(this) + 0x69);
    uint8_t *obj = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[*selectedIds.first];
    const uint32_t kindIndex = static_cast<uint32_t>(obj[0x0A]) - 1u;
    const uint16_t word = *reinterpret_cast<const uint16_t *>(obj + 0x0C);
    /* the slot 37 of the object (0x94) with the argument 0 */
    auto slot37 = [&]() {
        void *o = obj;
        ((void (CC_THISCALL *)(void *, unsigned))VFUNC(o, 37))(o, 0u);
    };
    if (kindIndex > 7u) {
        return;
    }
    switch (kindIndex) {
    case 0: /* settler */
        if ((*reinterpret_cast<const uint32_t *>(obj + 0x14) & 0xFu) == 7u) {
            RegisterWithFlag(flag, reinterpret_cast<const void *>(0x00457BC0u), reinterpret_cast<const void *>(0x00794550u));
        } else if (word == 0x3Cu) {
            void *role = *reinterpret_cast<void *const *>(obj + 0x64);
            ((void (CC_THISCALL *)(void *, unsigned))VFUNC(role, 33))(role, 0u);
        } else {
            RegisterWithFlag(flag, reinterpret_cast<const void *>(0x00457970u), reinterpret_cast<const void *>(0x00794A20u));
        }
        break;
    case 1: /* kind 2 */
        if (word == 1) {
            RegisterWithFlag(flag, reinterpret_cast<const void *>(0x0046C500u), reinterpret_cast<const void *>(0x00794058u));
        } else if (word == 2) {
            if (first != nullptr && selectedIds.last - first > 1) {
                RegisterWithFlag(flag, reinterpret_cast<const void *>(0x0046C500u), reinterpret_cast<const void *>(0x00794058u));
            } else {
                slot37();
            }
        } else if (word == 3) {
            slot37();
        }
        break;
    case 2: /* kind 3: nothing */
        break;
    case 3: /* kind 4 */
        if (word == 4) {
            RegisterWithFlag(flag, reinterpret_cast<const void *>(0x0046C500u), reinterpret_cast<const void *>(0x00794058u));
        } else if (word == 5) {
            slot37();
        }
        break;
    case 4:
    case 5:
    case 6:
        break;
    case 7: /* kind 8, a building */
        if (engine::IEventEngine::Current() != nullptr) {
            void *role = *reinterpret_cast<void *const *>(obj + 0x58);
            ((void (CC_THISCALL *)(void *, void *, unsigned))VFUNC(role, 22))(role, obj, 0u);
        }
        break;
    default:
        break;
    }
}

/* 0x4ABCC0 (table entry; thiscall, one stack argument; ret 4). The selection is not tested before the send (as the original). */
bool CInputProcessor::SendOrder138AOrDispatch(const uint8_t *source)
{
    if (*reinterpret_cast<const uint32_t *>(source + 8) == 0) {
        DispatchSelectedKind();
        return true;
    }
    SendLogicToSession(0x138A, static_cast<unsigned>(*selectedIds.first), 0);
    EmptySelection();
    CallForwarder59BB90(this, 0x191, 0);
    return true;
}

/* 0x4AB330 (table entry; thiscall, one stack argument; ret 4) */
bool CInputProcessor::EnterModeFour(const uint8_t *source)
{
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    if (*(reinterpret_cast<const uint8_t *>(0x007D19DCu) + 48u * player) == 0) {
        return false;
    }
    ClearIds();
    util::TSparseMapU8 *icons = *reinterpret_cast<util::TSparseMapU8 *const *>(0x00681CECu);
    icons->FreeChainsButLast();
    icons->field20 = 0;
    icons->field24 = 0;
    selectionMode = 4;
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x10) = *reinterpret_cast<const uint32_t *>(source + 0xC);
    engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
    gfx->EnableIconLayer(true);
    gfx->SetCursorShape(true, 3);
    return true;
}

/* 0x4AE260 (table entry; thiscall, one stack argument, unused; ret 4) */
bool CInputProcessor::SendSelectionCopy139D(int)
{
    uint16_t *first = selectedIds.first;
    if (first == nullptr || selectedIds.last == nullptr) {
        return false;
    }
    const int32_t count = static_cast<int32_t>(selectedIds.last - first);
    if (count <= 0) {
        return false;
    }
    const uint32_t bytes = static_cast<uint32_t>(count) * 2u;
    uint16_t *copy = util::NewBytes<uint16_t>(bytes);
    for (int32_t i = 0; i < count; i++) {
        copy[i] = first[i];
    }
    engine::CEvn_Logic ev(0x139D, 0, static_cast<uint8_t>(game::CPlayerManager::LocalPlayer()));
    ev.logic18 = reinterpret_cast<uintptr_t>(copy);
    ev.logic1c = static_cast<uint16_t>(bytes & 0xFFu);
    if (game::net::CNetGame::Current() != nullptr) {
        game::net::CNetGame::Current()->Send(&ev);
    }
    return true;
}

/* 0x4ABAD0 (table entry; thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendOrder13AFAtCursor(const uint8_t *source)
{
    const uint32_t found = FindOwnedNearCursor();
    if (found != 0) {
        const uint32_t wParam = (found << 16) | static_cast<uint32_t>(*reinterpret_cast<const uint16_t *>(source + 8));
        SendLogicToSession(0x13AF, wParam, *reinterpret_cast<const uint32_t *>(source + 0xC));
    }
    return false;
}

/* 0x455720 (the settler table at 0x72C450; thiscall, two arguments: row a = player, column b = key; ret 8): one dword */
static uint32_t SettlerTableLookup(uint32_t player, uint32_t key)
{
    return ((uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t))0x00455720u)(reinterpret_cast<void *>(0x0072C450u), player, key);
}

/* 0x4A9710 (cdecl, three arguments; boundary): the area value of the selection state */
static uint32_t AreaValue4A9710(uint32_t one, uint32_t action, uint32_t table)
{
    return ((uint32_t (CC_CDECL *)(uint32_t, uint32_t, uint32_t))0x004A9710u)(one, action, table);
}

/* The keys that step the settler lookup of 0x4AD640 */
static bool IsSettlerLookupKey(uint32_t key)
{
    switch (key) {
    case 0x1D: case 0x1E: case 0x20: case 0x21: case 0x23: case 0x24: case 0x26: case 0x27: case 0x29: case 0x2A:
        return true;
    default:
        return false;
    }
}

/* The actions that start a group of three SelectKindInSector calls in 0x4AD640 (the groups are base, base+1, base+2) */
static bool IsSelectionGroupBase(uint32_t action)
{
    return action == 0x1D || action == 0x20 || action == 0x23 || action == 0x26 || action == 0x29 || action == 0x3D;
}

/* Event 0x13 at a packed position (low word x, high word y): wParam = y, lParam = x, as 0x4AD640 sends it */
static void SendPosition13(uint32_t packedPos)
{
    const unsigned x = packedPos & 0xFFFFu;
    const unsigned y = static_cast<unsigned>(static_cast<int32_t>(packedPos) >> 16);
    engine::IEventEngine *events = engine::IEventEngine::Current();
    engine::CEvn_Event ev(0x13u, y, x);
    if (events != nullptr) {
        events->SendAMessage(ev);
    }
}

/* 0x4AD640 (table entry; thiscall, one stack argument (source); ret 4; always false) */
bool CInputProcessor::ApplySelectionAction(const uint8_t *source)
{
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    if (*(reinterpret_cast<const uint8_t *>(0x007D19DCu) + 48u * player) == 0) {
        return false;
    }
    const uint32_t action = *reinterpret_cast<const uint32_t *>(source + 8);
    const uint32_t count = *reinterpret_cast<const uint32_t *>(source + 0xC);
    const int notifyArg = static_cast<int>(reinterpret_cast<intptr_t>(source));
    uint8_t *self = reinterpret_cast<uint8_t *>(this);

    if (count == 0) {
        int32_t settler = 0;
        const uint16_t *first = selectedIds.first;
        if (first != nullptr && selectedIds.last != nullptr) {
            const uint32_t span = static_cast<uint32_t>(reinterpret_cast<const uint8_t *>(selectedIds.last) - reinterpret_cast<const uint8_t *>(first));
            if ((span & 0xFFFFFFFEu) == 2u) {
                const uint8_t *object = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[*first];
                if (object != nullptr && object[0x0A] == 1 && *reinterpret_cast<const uint16_t *>(object + 0x0C) == action) {
                    settler = *reinterpret_cast<const uint16_t *>(object + 0x2A);
                }
            }
        }
        if (settler == 0) {
            uint32_t key = action;
            uint32_t found = SettlerTableLookup(player, key);
            while (found == 0 && IsSettlerLookupKey(key)) {
                key++;
                found = SettlerTableLookup(player, key);
            }
            settler = static_cast<int32_t>(found);
        }
        if (settler <= 0) {
            NotifySelectionReset(notifyArg);
            CallForwarder59BB90(this, 0x191, 0);
            return false;
        }
        ClearIds();
        uint8_t *object = reinterpret_cast<uint8_t *>(reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[settler]);
        if (object == nullptr || object[0x0A] != 1) {
            NotifySelectionReset(notifyArg);
            CallForwarder59BB90(this, 0x191, 0);
            return false;
        }
        *reinterpret_cast<uint32_t *>(object + 0x14) |= 0x200u;
        selectedIds.PushBack(static_cast<uint16_t>(settler));
        SendPosition13(*reinterpret_cast<const uint32_t *>(object + 0x18));
        return false;
    }

    if (count == 1) {
        ClearIds();
        self[0x34] = 1;
        self[0x6A] = 1;
        const uint32_t table = *(reinterpret_cast<const uint8_t *>(0x0072E0B4u) + action);
        const uint32_t area = AreaValue4A9710(1u, action, table);
        *reinterpret_cast<uint32_t *>(self + 0x4C) = area;
        *reinterpret_cast<uint32_t *>(self + 0x64) = 2;
        *reinterpret_cast<uint32_t *>(self + 0x38) = *reinterpret_cast<const uint32_t *>(0x007D2080u);
        *reinterpret_cast<uint32_t *>(self + 0x3C) = 1;
        engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
        *reinterpret_cast<int32_t *>(self + 0x44) = gfx->GetOutputWidth();
        *reinterpret_cast<uint32_t *>(self + 0x40) = 1;
        *reinterpret_cast<int32_t *>(self + 0x48) = gfx->GetOutputHeight();
        return false;
    }

    if (count == 2) {
        ClearIds();
        void *stateGame = *reinterpret_cast<void *const *>(0x00A32A04u);
        int32_t col = 0;
        int32_t row = 0;
        /* 0x4CA970 (thiscall on the CStateGame object; two out pointers; ret 8; original, boundary) */
        ((void (CC_THISCALL *)(void *, int32_t *, int32_t *))0x004CA970u)(stateGame, &col, &row);
        const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8u);
        bool changed = false;
        uint32_t sector = 0;
        if (static_cast<uint32_t>(col) < width && static_cast<uint32_t>(row) < width) {
            const uint32_t index = width * static_cast<uint32_t>(row) + static_cast<uint32_t>(col);
            const uint16_t tile = reinterpret_cast<const uint16_t *>(*reinterpret_cast<uint8_t *const *>(0x00681DFCu))[index];
            sector = *reinterpret_cast<const uint32_t *>(0x009040FCu + 20u * tile) & 0xFFFFu;
        }
        if (sector != 0) {
            if (IsSelectionGroupBase(action)) {
                const bool a = SelectKindInSector(static_cast<int>(action), sector);
                const bool b = SelectKindInSector(static_cast<int>(action + 1), sector);
                const bool c = SelectKindInSector(static_cast<int>(action + 2), sector);
                changed = a || b || c;
            } else {
                changed = SelectKindInSector(static_cast<int>(action), sector);
            }
        }
        if (changed) {
            const uint16_t firstId = *selectedIds.first;
            const uint8_t *object = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[firstId];
            if (object != nullptr) {
                SendPosition13(*reinterpret_cast<const uint32_t *>(object + 0x18));
            }
            return false;
        }
        NotifySelectionReset(notifyArg);
        CallForwarder59BB90(this, 0x191, 0);
        return false;
    }
    return false;
}

/* 0x4AE010 (table helper; thiscall, one stack argument; ret 4; returns bool) */
bool CInputProcessor::SendSelectionBuffer1396(uint8_t *source)
{
    const uint32_t flagsIn = *reinterpret_cast<const uint32_t *>(source + 8);
    uint32_t bits = ((flagsIn & 0x8u) >> 3) | ((flagsIn & 0x10u) >> 2) | ((flagsIn & 0x4u) >> 1);
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(source + 0xC);
    if (static_cast<int32_t>(pos) < 0) {
        bits = 8u;
    } else {
        if (pos == 0) {
            return true;
        }
        const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8u);
        const uint32_t x = pos & 0xFFFFu;
        const uint32_t y = pos >> 16;
        if (!(y < width && x < width)) {
            return true;
        }
    }
    const uint16_t *first = selectedIds.first;
    if (first == nullptr) {
        return true;
    }
    const int32_t n = static_cast<int32_t>(reinterpret_cast<const uint8_t *>(selectedIds.last) - reinterpret_cast<const uint8_t *>(first)) >> 1;
    if (n <= 0) {
        return true;
    }
    const uint8_t *object = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[*first];
    if (object[0x0A] == 8 || (*reinterpret_cast<const uint32_t *>(object + 0x14) & 0x4000u) != 0) {
        EmptySelection();
        return false;
    }
    const int32_t count = n > 0x64 ? 0x64 : n;
    const uint32_t bytes = static_cast<uint32_t>(count) * 2u;
    uint16_t *buffer = util::NewBytes<uint16_t>(bytes);
    for (int32_t i = 0; i < count; i++) {
        buffer[i] = first[i];
    }
    game::net::CNetGame *net = game::net::CNetGame::Current();
    if (net != nullptr) {
        const uint8_t player = static_cast<uint8_t>(*reinterpret_cast<const uint32_t *>(0x007D2080u));
        engine::CEvn_Logic ev(0x1396u, pos, player);
        ev.lParam = bits;
        ev.logic18 = static_cast<unsigned>(reinterpret_cast<uintptr_t>(buffer));
        ev.logic1c = static_cast<uint16_t>(bytes);
        net->Send(&ev);
    }
    /* 0x4F3640 (thiscall on the object at 0xA32A20, one argument 0xA; ret 4; original, boundary) */
    ((void (CC_THISCALL *)(void *, uint32_t))0x004F3640u)(*reinterpret_cast<void *const *>(0x00A32A20u), 0xAu);
    return true;
}

/* 0x4AE1F0 (table entry; thiscall, one stack argument; ret 4; true) */
bool CInputProcessor::SendSelectionBufferAll(uint8_t *source)
{
    *reinterpret_cast<uint32_t *>(source + 8) = 8u;
    SendSelectionBuffer1396(source);
    NotifySelectionReset(static_cast<int>(reinterpret_cast<intptr_t>(source)));
    CallForwarder59BB90(this, 0x191, 0);
    return true;
}

/* 0x4AE230 (table entry; thiscall, one stack argument; ret 4) */
bool CInputProcessor::SendSelectionBufferNegative(uint8_t *source)
{
    *reinterpret_cast<int32_t *>(source + 0xC) = -1;
    return SendSelectionBuffer1396(source);
}

/* 0x4ACB20 (table entry; thiscall, one stack argument; ret 4; true) */
bool CInputProcessor::SendNearestSettlerOrder(uint8_t *source)
{
    const uint32_t argPos = *reinterpret_cast<const uint32_t *>(source + 0xC);
    const int32_t thisWord14 = *reinterpret_cast<const int32_t *>(reinterpret_cast<const uint8_t *>(this) + 0x14);
    if ((*(source + 8) & 0x10u) != 0 || thisWord14 == -1) {
        SendSelectionBuffer1396(source);
        return true;
    }
    const int32_t x = static_cast<int32_t>(argPos & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(argPos >> 16);
    uint32_t best = 0xFFFFFFFFu;
    uint32_t bestWord = 0;
    const uint16_t *first = selectedIds.first;
    if (first != nullptr) {
        const int32_t n = static_cast<int32_t>(reinterpret_cast<const uint8_t *>(selectedIds.last) - reinterpret_cast<const uint8_t *>(first)) >> 1;
        for (int32_t i = 0; i < n; i++) {
            const uint8_t *object = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[first[i]];
            if (object[0x0A] == 1 && *reinterpret_cast<const uint16_t *>(object + 0x0C) == 0x2Du) {
                const uint32_t pos = *reinterpret_cast<const uint32_t *>(object + 0x18);
                const int32_t objX = static_cast<int32_t>(pos & 0xFFFFu);
                const int32_t objY = static_cast<int32_t>(pos) >> 16;
                const uint32_t d = static_cast<uint32_t>(game::map::HexDistance(x - objX, y - objY));
                if (d < best) {
                    best = d;
                    bestWord = *reinterpret_cast<const uint16_t *>(object + 8);
                }
            }
        }
    }
    if (bestWord == 0) {
        return true;
    }
    const uint32_t wParam = ((bestWord & 0xFFFFu) << 16) | static_cast<uint32_t>(static_cast<uint16_t>(thisWord14));
    const uint32_t lParam = (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
    const uint8_t player = static_cast<uint8_t>(*reinterpret_cast<const uint32_t *>(0x007D2080u));
    engine::CEvn_Logic ev(0x13B8u, wParam, player);
    ev.lParam = lParam;
    game::net::CNetGame *net = game::net::CNetGame::Current();
    if (net != nullptr) {
        net->Send(&ev);
    }
    return true;
}

/* 0x4AAD50 (table entry; thiscall, one stack argument; ret 4; false) */
bool CInputProcessor::SelectNextSettlerOrder(uint8_t *source)
{
    if (source == nullptr) {
        return false;
    }
    const int32_t notifyArg = static_cast<int32_t>(reinterpret_cast<intptr_t>(source));
    const uint32_t arg = *reinterpret_cast<const uint32_t *>(source + 0xC);
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    uint8_t *obj = nullptr;
    uint32_t word = 0;
    uint32_t firstId = 0;
    if (arg == 0) {
        const uint16_t *first = selectedIds.first;
        const uint32_t span = (first != nullptr)
            ? static_cast<uint32_t>(reinterpret_cast<const uint8_t *>(selectedIds.last) - reinterpret_cast<const uint8_t *>(first))
            : 0u;
        if (first == nullptr || (span & 0xFFFFFFFEu) == 0) {
            NotifySelectionReset(notifyArg);
            CallForwarder59BB90(this, 0x191, 0);
            return false;
        }
        firstId = *first;
        obj = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[firstId];
        if (obj != nullptr && obj[0x0A] != 2 && obj[0x0A] != 4) {
            obj = nullptr;
        }
        if (obj == nullptr) {
            return false;
        }
        word = *reinterpret_cast<const uint16_t *>(obj + 0x0C);
    }
    ClearIds();
    NotifySelectionReset(notifyArg);
    if (obj == nullptr) {
        return false;
    }
    /* the table row: word +0x2A of the object, or the 0x732058 table at (word + 6 * player) when that is zero */
    uint32_t key = *reinterpret_cast<const uint16_t *>(obj + 0x2A);
    if (key == 0) {
        key = *reinterpret_cast<const uint16_t *>(0x00732058u + 2u * (word + 6u * player));
    }
    for (;;) {
        uint8_t *candidate = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[key];
        if (candidate != nullptr && candidate[0x0A] != 2 && candidate[0x0A] != 4) {
            candidate = nullptr;
        }
        obj = candidate;
        if (key == firstId || obj == nullptr || (*reinterpret_cast<const uint32_t *>(obj + 0x14) & 0x8000u) == 0) {
            break;
        }
        key = *reinterpret_cast<const uint16_t *>(obj + 0x2A);
        if (key == 0) {
            key = *reinterpret_cast<const uint16_t *>(0x00732058u + 2u * (word + 6u * player));
        }
    }
    if (key == 0 || obj == nullptr) {
        CallForwarder59BB90(this, 0x191, 0);
        return false;
    }
    selectedIds.PushBack(static_cast<uint16_t>(key));
    DispatchSelectedKind();
    uint32_t flags = *reinterpret_cast<const uint32_t *>(obj + 0x14);
    flags |= ((flags & 0x4000u) != 0) ? 0x400u : 0x200u;
    *reinterpret_cast<uint32_t *>(obj + 0x14) = flags;
    SendPosition13(*reinterpret_cast<const uint32_t *>(obj + 0x18));
    return false;
}

/* 0x4AAF40 (table entry; thiscall, one stack argument; ret 4; false) */
bool CInputProcessor::SelectNextBuildingOrder(uint8_t *source, uint32_t lookupAddress)
{
    const int32_t notifyArg = static_cast<int32_t>(reinterpret_cast<intptr_t>(source));
    uint32_t key = *reinterpret_cast<const uint32_t *>(source + 0xC);
    if (key == 0) {
        const uint16_t *first = selectedIds.first;
        const uint32_t span = (first != nullptr)
            ? static_cast<uint32_t>(reinterpret_cast<const uint8_t *>(selectedIds.last) - reinterpret_cast<const uint8_t *>(first))
            : 0u;
        if (first == nullptr || (span & 0xFFFFFFFEu) == 0) {
            NotifySelectionReset(notifyArg);
            CallForwarder59BB90(this, 0x191, 0);
            return false;
        }
        const uint8_t *firstObject = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[*first];
        key = *reinterpret_cast<const uint16_t *>(firstObject + 0x0C);
    }
    ClearIds();
    NotifySelectionReset(notifyArg);
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    /* the lookup: 0x426090 (CBuildingLists::NextObject) or 0x426040 (its wrapper); thiscall on 0x6E4F80, two stack arguments: player, key; ret 8 */
    const uint8_t *node = ((const uint8_t *(CC_THISCALL *)(void *, uint32_t, uint32_t))lookupAddress)(
        reinterpret_cast<void *>(0x006E4F80u), player, key);
    if (node == nullptr) {
        CallForwarder59BB90(this, 0x191, 0);
        return false;
    }
    const uint32_t id = *reinterpret_cast<const uint16_t *>(node + 8);
    if (id == 0) {
        return false;
    }
    selectedIds.PushBack(static_cast<uint16_t>(id));
    DispatchSelectedKind();
    uint8_t *building = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[id];
    if (building != nullptr) {
        *reinterpret_cast<uint32_t *>(building + 0x14) |= 0x200u;
    }
    if (building != nullptr && building[0x0A] == 8) {
        /* the building's role (+0x58), its virtual slot 12 (+0x30) with no arguments (original: call [edx + 0x30]) */
        void *role = *reinterpret_cast<void *const *>(building + 0x58);
        void *const *vtable = *reinterpret_cast<void *const *const *>(role);
        ((void (CC_THISCALL *)(void *))vtable[12])(role);
        SendPosition13(*reinterpret_cast<const uint32_t *>(building + 0x18));
    }
    return false;
}

/* 0x420290 (thiscall on the object; ret 0): the tile index of the packed position at +0x4C (y * width + x) */
static uint32_t ObjectTileIndex(const uint8_t *object)
{
    const uint32_t packed = *reinterpret_cast<const uint32_t *>(object + 0x4C);
    const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8u);
    return (static_cast<uint32_t>(static_cast<int32_t>(packed) >> 16) * width) + (packed & 0xFFFFu);
}

/* 0x426370 (stdcall, one argument; ret 4; static): the tile scan of an object's icon area (see the header) */
void CInputProcessor::MarkObjectIconTiles(uint32_t objectId)
{
    const uint8_t *object = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[objectId];
    const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8u);
    const uint8_t *tiles = *reinterpret_cast<uint8_t *const *>(0x00681DFCu);
    const uint16_t centre = reinterpret_cast<const uint16_t *>(tiles)[ObjectTileIndex(object)];
    const uint32_t owner = *reinterpret_cast<const uint32_t *>(0x009040FCu + 20u * centre) >> 16;
    const uint32_t nibble = object[0x20] & 0xFu;
    const uint32_t row = 83u * nibble + *reinterpret_cast<const uint16_t *>(object + 0x0C);
    const int32_t count = *reinterpret_cast<const int32_t *>(0x0068D19Cu + 848u * row);
    if (count <= 0) {
        return;
    }
    const uint32_t packed = *reinterpret_cast<const uint32_t *>(object + 0x50);
    const int32_t x0 = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y0 = static_cast<int32_t>(packed) >> 16;
    const int32_t steps = count > 5 ? 4 : 3;
    const uint8_t *ring = reinterpret_cast<const uint8_t *>(count > 5 ? 0x005C4880u : 0x005C4874u);
    int32_t prevHi = -1;
    int32_t running = count;
    for (int32_t j = 0; j < steps; j++) {
        const int32_t hi = running / steps;
        running += count;
        if (hi > prevHi) {
            const uint16_t first = *reinterpret_cast<const uint16_t *>(0x0066E5BCu + 4u * static_cast<uint32_t>(hi));
            const uint16_t last = *reinterpret_cast<const uint16_t *>(0x0066E5BEu + 4u * static_cast<uint32_t>(hi));
            const uint8_t value = ring[4 * j];
            for (uint32_t m = first; first <= last && m <= last; m++) {
                const int8_t *offset = reinterpret_cast<const int8_t *>(0x0066E6EDu + 4u * m);
                const uint32_t px = static_cast<uint32_t>(x0 + offset[-1]);
                const uint32_t py = static_cast<uint32_t>(y0 + offset[0]);
                if (!(py < width && px < width)) {
                    continue;
                }
                const uint16_t tile = reinterpret_cast<const uint16_t *>(tiles)[width * py + px];
                if ((*reinterpret_cast<const uint32_t *>(0x009040FCu + 20u * tile) >> 16) != owner) {
                    continue;
                }
                util::TSparseMapU8 *map = *reinterpret_cast<util::TSparseMapU8 *const *>(0x00681CECu);
                util::TSparseMapU8::Node *previous = map->bucketsBegin[py];
                util::TSparseMapU8::Node *current = previous->next;
                while (current->key < px) {
                    previous = current;
                    current = current->next;
                }
                util::TSparseMapU8::Node *node = static_cast<util::TSparseMapU8::Node *>(GAME_VAR(util::BlockPool, 0x00A34540).AllocBlock(12));
                if (node != nullptr) {
                    node->value = value;
                    node->key = px;
                    node->next = previous->next;
                    previous->next = node;
                    map->field20++;
                }
            }
        }
        prevHi = hi;
    }
}

/* 0x4AACD0 (table entry; thiscall, one stack argument; ret 4) */
bool CInputProcessor::EnterIconModeForBuilding(uint8_t *source)
{
    const uint16_t *first = selectedIds.first;
    const uint32_t span = (first != nullptr)
        ? static_cast<uint32_t>(reinterpret_cast<const uint8_t *>(selectedIds.last) - reinterpret_cast<const uint8_t *>(first))
        : 0u;
    if (first == nullptr || (span & 0xFFFFFFFEu) == 0 ||
        reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[*first][0x0A] != 8) {
        NotifySelectionReset(static_cast<int32_t>(reinterpret_cast<intptr_t>(source)));
        CallForwarder59BB90(this, 0x191, 0);
        return false;
    }
    selectionMode = 3;
    CInputProcessor::MarkObjectIconTiles(*first);
    engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
    gfx->EnableIconLayer(true);
    return true;
}

/* 0x4265F0 (stdcall, three stack arguments; ret 0xC; static; see the header) */
bool CInputProcessor::FindTileNearObject(uint32_t objectId, int32_t *x, int32_t *y)
{
    const uint8_t *object = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[objectId];
    const int32_t x0 = *x;
    const int32_t y0 = *y;
    const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8u);
    const uint8_t *tiles = *reinterpret_cast<uint8_t *const *>(0x00681DFCu);
    int32_t px = static_cast<int32_t>(reinterpret_cast<uintptr_t>(x));
    int32_t py = px;
    uint8_t control = *reinterpret_cast<const uint8_t *>(0x0066E6EEu);
    if (control < 5) {
        const int8_t *entry = reinterpret_cast<const int8_t *>(0x0066E6EDu);
        for (;;) {
            px = x0 + entry[-1];
            py = y0 + entry[0];
            if (static_cast<uint32_t>(py) < width && static_cast<uint32_t>(px) < width) {
                const uint16_t tile = reinterpret_cast<const uint16_t *>(tiles)[width * static_cast<uint32_t>(py) + static_cast<uint32_t>(px)];
                if ((*reinterpret_cast<const uint32_t *>(0x009040FCu + 20u * tile) & 0xFFFF0000u) != 0) {
                    break;
                }
            }
            control = static_cast<uint8_t>(entry[5]);
            entry += 4;
            if (!(control < 5)) {
                break;
            }
        }
    }
    const uint32_t packed = *reinterpret_cast<const uint32_t *>(object + 0x18);
    const int32_t ox = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t oy = static_cast<int32_t>(packed) >> 16;
    if (game::map::HexDistance(px - ox, py - oy) >= 0x3C) {
        return false;
    }
    const uint32_t centre = ObjectTileIndex(object);
    const uint16_t centreTile = reinterpret_cast<const uint16_t *>(tiles)[centre];
    const uint16_t candidateTile = reinterpret_cast<const uint16_t *>(tiles)[width * static_cast<uint32_t>(py) + static_cast<uint32_t>(px)];
    const uint32_t centreOwner = *reinterpret_cast<const uint32_t *>(0x009040FCu + 20u * centreTile) >> 16;
    const uint32_t candidateOwner = *reinterpret_cast<const uint32_t *>(0x009040FCu + 20u * candidateTile) >> 16;
    if (centreOwner != candidateOwner) {
        return false;
    }
    *x = px;
    *y = py;
    return true;
}

/* 0x4ABF00 (table entry; thiscall, one stack argument; ret 4; true) */
bool CInputProcessor::SelectNearestTileOrder(uint8_t *source)
{
    const uint32_t arg = *reinterpret_cast<const uint32_t *>(source + 0xC);
    int32_t x = static_cast<int32_t>(arg & 0xFFFFu);
    int32_t y = static_cast<int32_t>(arg) >> 16;
    const uint16_t *first = selectedIds.first;
    const uint32_t firstId = (first != nullptr) ? *first : 0u;
    if (first == nullptr || !FindTileNearObject(firstId, &x, &y)) {
        return true;
    }
    const uint8_t player = static_cast<uint8_t>(*reinterpret_cast<const uint32_t *>(0x007D2080u));
    engine::CEvn_Logic ev(0x1389u, firstId, player);
    ev.lParam = (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
    game::net::CNetGame *net = game::net::CNetGame::Current();
    if (net != nullptr) {
        net->Send(&ev);
    }
    NotifySelectionReset(static_cast<int32_t>(reinterpret_cast<intptr_t>(source)));
    CallForwarder59BB90(this, 0x191, 0);
    return true;
}

/* 0x4AC1E0 (table entry; thiscall, one stack argument; ret 4; true) */
bool CInputProcessor::SendBuildingPairOrder(uint8_t *source)
{
    const uint32_t arg = *reinterpret_cast<const uint32_t *>(source + 0xC);
    const int32_t x0 = static_cast<int32_t>(arg & 0xFFFFu);
    const int32_t y0 = static_cast<int32_t>(arg) >> 16;
    const uint32_t count = *reinterpret_cast<const uint16_t *>(0x0066E5D2u);
    const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8u);
    const int8_t *entry = reinterpret_cast<const int8_t *>(0x0066E6EDu);
    const uint16_t *first = selectedIds.first;
    for (uint32_t it = 0; it <= count; it++, entry += 4) {
        const int32_t px = x0 + entry[-1];
        const int32_t py = y0 + entry[0];
        if (!(static_cast<uint32_t>(py) < width && static_cast<uint32_t>(px) < width)) {
            continue;
        }
        const uint16_t tile = reinterpret_cast<const uint16_t *>(*reinterpret_cast<uint8_t *const *>(0x00681E08u))[width * static_cast<uint32_t>(py) + static_cast<uint32_t>(px)];
        if (tile == 0) {
            continue;
        }
        const uint8_t *building = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[tile];
        if (building == nullptr || building[0x0A] != 8) {
            continue;
        }
        const uint32_t firstId = (first != nullptr) ? *first : 0u;
        const uint8_t *firstBuilding = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[firstId];
        if (firstBuilding == nullptr || firstBuilding[0x0A] != 8) {
            continue;
        }
        void *role = *reinterpret_cast<void *const *>(firstBuilding + 0x58);
        const uint32_t buildingWord8 = *reinterpret_cast<const uint16_t *>(building + 0x08);
        /* 0x43CB10 (boundary, not a CInputProcessor member; thiscall on the role, one argument: the word; ret 4) */
        const bool paired = ((bool (CC_THISCALL *)(void *, uint32_t))0x0043CB10u)(role, buildingWord8);
        if (!paired) {
            continue;
        }
        const uint8_t player = static_cast<uint8_t>(*reinterpret_cast<const uint32_t *>(0x007D2080u));
        engine::CEvn_Logic ev(0x138Du, firstId, player);
        ev.lParam = buildingWord8;
        game::net::CNetGame *net = game::net::CNetGame::Current();
        if (net != nullptr) {
            net->Send(&ev);
        }
        /* the first building's role, virtual slot 12 (+0x30), no arguments */
        void *const *vtable = *reinterpret_cast<void *const *const *>(role);
        ((void (CC_THISCALL *)(void *))vtable[12])(role);
        NotifySelectionReset(static_cast<int32_t>(reinterpret_cast<intptr_t>(source)));
        CallForwarder59BB90(this, 0x191, 0);
    }
    return true;
}

/* 0x4AC9C0 (table entry; thiscall, one stack argument; ret 4; true) */
bool CInputProcessor::SetBoxFromPositions(uint8_t *source)
{
    ResetSelectionDisplay();
    const uint32_t a = *reinterpret_cast<const uint32_t *>(source + 8);
    const uint32_t b = *reinterpret_cast<const uint32_t *>(source + 0xC);
    const bool drag = ((a >> 31) & 1u) != 0;
    const int32_t x1 = static_cast<int32_t>(a & 0xFFFFu);
    const int32_t y1 = static_cast<int32_t>(a & 0x7FFFFFFFu) >> 16;
    const int32_t x2 = static_cast<int32_t>(b & 0xFFFFu);
    const int32_t y2 = static_cast<int32_t>(b) >> 16;
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<int32_t *>(self + 0x3C) = (x2 < x1) ? x2 : x1;
    *reinterpret_cast<int32_t *>(self + 0x40) = (y2 < y1) ? y2 : y1;
    *reinterpret_cast<int32_t *>(self + 0x44) = (x2 < x1) ? x1 : x2;
    *reinterpret_cast<int32_t *>(self + 0x48) = (y2 < y1) ? y1 : y2;
    self[0x6A] = 1;
    *reinterpret_cast<uint32_t *>(self + 0x38) = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    /* 0x4B0730 (boundary; cdecl, no arguments; ret 0): the count of the first selected object's helper */
    const uint32_t count = ((uint32_t (CC_CDECL *)())0x004B0730u)();
    if (drag && count != 0) {
        *reinterpret_cast<uint32_t *>(self + 0x4C) = count;
        *reinterpret_cast<uint32_t *>(self + 0x64) = 1;
    } else {
        ClearIds();
        *reinterpret_cast<uint32_t *>(self + 0x4C) = 0;
        *reinterpret_cast<uint32_t *>(self + 0x64) = 0;
    }
    engine::IEventEngine *events = engine::IEventEngine::Current();
    if (events != nullptr) {
        engine::CEvn_Event ev(0x259u, 0u, 0u);
        events->SendAMessage(ev);
    }
    return true;
}

/* 0x4B0770 (table entry; thiscall, one stack argument; ret 4; true; see the header) */
bool CInputProcessor::PickTileObjects(uint8_t *source)
{
    const uint32_t packed = *reinterpret_cast<const uint32_t *>(source + 0xC);
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8u);
    const uint16_t *tileTable = reinterpret_cast<const uint16_t *>(*reinterpret_cast<uint8_t *const *>(0x00681E08u));
    msvc6::Vector<uint16_t> picked;
    picked.alloc = 0;
    picked.first = nullptr;
    picked.last = nullptr;
    picked.end = nullptr;
    uint8_t *cur = nullptr;
    uint8_t *lastObject = nullptr;
    const uint32_t count = *reinterpret_cast<const uint16_t *>(0x0066E5C6u);
    const int8_t *ring = reinterpret_cast<const int8_t *>(0x0066E6EDu);
    for (uint32_t it = 0; it <= count; it++, ring += 4) {
        const int32_t px = x + ring[-1];
        const int32_t py = y + ring[0];
        if (!(static_cast<uint32_t>(py) < width && static_cast<uint32_t>(px) < width)) {
            continue;
        }
        const uint16_t tile = tileTable[width * static_cast<uint32_t>(py) + static_cast<uint32_t>(px)];
        if (tile == 0) {
            cur = lastObject;
            *reinterpret_cast<int32_t *>(0x00A1826Cu) = px;
            *reinterpret_cast<int32_t *>(0x00A18270u) = py;
            continue;
        }
        uint8_t *object = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[tile];
        lastObject = object;
        const uint8_t kind = object[0x0A];
        const bool accept = (kind == 0x80) ||
            (((static_cast<uint32_t>(object[0x20]) >> 4) == player) && (kind == 1 || kind == 2 || kind == 4));
        if (accept) {
            picked.PushBack(tile);
            cur = object;
        } else {
            cur = nullptr;
            lastObject = nullptr;
        }
    }
    /* the original compares the vector's first pointer with itself here: the size is always zero, so 0x4AEBE0 is not called */
    if (cur != nullptr) {
        *reinterpret_cast<uint16_t *>(0x00A18262u) = *reinterpret_cast<const uint16_t *>(cur + 8);
        *reinterpret_cast<uint32_t *>(0x00A18264u) = *reinterpret_cast<const uint32_t *>(cur + 4);
    } else {
        *reinterpret_cast<uint16_t *>(0x00A18262u) = 0;
        *reinterpret_cast<uint32_t *>(0x00A18264u) = 0;
        *reinterpret_cast<int32_t *>(0x00A1826Cu) = x;
        *reinterpret_cast<int32_t *>(0x00A18270u) = y;
    }
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x50) = 1;
    /* deviation: the original never frees the picked buffer (its block leaks); it is freed here */
    util::Free(picked.first);
    return true;
}

/* 0x4AC900 (table entry; thiscall, one stack argument; ret 4; true) */
bool CInputProcessor::SelectAtPosition(uint8_t *source)
{
    const uint32_t packed = *reinterpret_cast<const uint32_t *>(source + 0xC);
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    ClearIds();
    if (*reinterpret_cast<const uint32_t *>(self + 0x0C) == 0) {
        /* 0x4AED70 (boundary; thiscall, the x and y arguments; ret 8): a settler id at the position, 0 for none */
        const uint32_t id = ((uint32_t (CC_THISCALL *)(void *, int32_t, int32_t))0x004AED70u)(self, x, y);
        if (id != 0) {
            /* 0x4A97C0 (boundary; cdecl, one argument; ret 0) */
            const uint32_t value = ((uint32_t (CC_CDECL *)(uint32_t))0x004A97C0u)(id);
            *reinterpret_cast<uint32_t *>(self + 0x4C) = value;
            *reinterpret_cast<uint32_t *>(self + 0x64) = 2;
            const uint8_t *object = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[id];
            const uint32_t pos = *reinterpret_cast<const uint32_t *>(object + 0x18);
            const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8u);
            const uint8_t *tiles = *reinterpret_cast<uint8_t *const *>(0x00681DFCu);
            const uint16_t tile = reinterpret_cast<const uint16_t *>(tiles)[width * (static_cast<uint32_t>(static_cast<int32_t>(pos) >> 16)) + (pos & 0xFFFFu)];
            *reinterpret_cast<uint32_t *>(0x00794F08u) = *reinterpret_cast<const uint32_t *>(0x009040FCu + 20u * tile) & 0xFFFFu;
            *reinterpret_cast<uint32_t *>(0x00794F04u) = *reinterpret_cast<const uint32_t *>(source + 8) & 0x10u;
            /* 0x4AEFD0 (boundary; thiscall, the x and y arguments; ret 8) */
            ((void (CC_THISCALL *)(void *, int32_t, int32_t))0x004AEFD0u)(self, x, y);
        }
    }
    /* the CLogic command words: the record at +4 and +8, the byte at +0xC */
    uint8_t *logic = *reinterpret_cast<uint8_t *const *>(0x00A32A28u);
    *reinterpret_cast<uint32_t *>(logic + 4) = 0;
    *reinterpret_cast<uint32_t *>(logic + 8) = 0;
    logic[0x0C] = 0;
    DispatchSelectedKind();
    return true;
}

/* 0x4AC6D0 (table entry; thiscall, one stack argument; ret 4; true; see the header) */
bool CInputProcessor::SelectPickedObject(uint8_t *source)
{
    const uint32_t packed = *reinterpret_cast<const uint32_t *>(source + 0xC);
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const bool drag = ((*reinterpret_cast<const uint32_t *>(source + 8) >> 3) & 1u) != 0;
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    /* 0x4AED70 (boundary; thiscall, the x and y arguments; ret 8): the object id at the position, 0 for none */
    const int32_t id = static_cast<int32_t>(((uint32_t (CC_THISCALL *)(void *, int32_t, int32_t))0x004AED70u)(self, x, y));
    uint8_t *object = (id > 0) ? reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[id] : nullptr;
    if (object == nullptr) {
        if (drag) {
            return true;
        }
        uint8_t *logic = *reinterpret_cast<uint8_t *const *>(0x00A32A28u);
        *reinterpret_cast<uint32_t *>(logic + 4) = 0;
        *reinterpret_cast<uint32_t *>(logic + 8) = 0;
        logic[0x0C] = 0;
        ClearIds();
        CallForwarder59BB90(this, 0x191, 0);
        engine::IEventEngine *events = engine::IEventEngine::Current();
        if (events != nullptr) {
            engine::CEvn_Event ev(0x25Bu, 0u, 0u);
            events->SendAMessage(ev);
        }
        return true;
    }
    uint8_t *logic = *reinterpret_cast<uint8_t *const *>(0x00A32A28u);
    *reinterpret_cast<uint32_t *>(logic + 4) = 0;
    *reinterpret_cast<uint32_t *>(logic + 8) = 0;
    logic[0x0C] = 0;
    const bool bit14 = ((*reinterpret_cast<const uint32_t *>(object + 0x14) >> 14) & 1u) != 0;
    if (!(drag && !bit14)) {
        /* 0x4AC7C8: not a drag step, or the 0x4000 flag is set: the selection is cleared before the placement */
        ClearIds();
    } else {
        const uint16_t *first = selectedIds.first;
        uint32_t firstValue = 0;
        if (selectedIds.Size() != 0) {
            /* 0x4A9790 (boundary; cdecl, one object argument; ret 0) */
            firstValue = ((uint32_t (CC_CDECL *)(const uint8_t *))0x004A9790u)(reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[*first]);
        }
        const uint32_t objectValue = ((uint32_t (CC_CDECL *)(const uint8_t *))0x004A9790u)(object);
        const bool same = firstValue != 0 && firstValue != 0x10000u && firstValue == objectValue;
        if (!same) {
            ClearIds();
        } else if ((*reinterpret_cast<const uint32_t *>(object + 0x14) & 0x200u) != 0) {
            RemoveId(id);
            DispatchSelectedKind();
            return true;
        }
    }
    /* placement: the object is added while the selection is below 100 ids */
    const bool full = selectedIds.Size() >= 0x64;
    if (full) {
        DispatchSelectedKind();
        return true;
    }
    selectedIds.PushBack(static_cast<uint16_t>(id));
    if (bit14) {
        *reinterpret_cast<uint32_t *>(object + 0x14) |= 0x400u;
        DispatchSelectedKind();
        return true;
    }
    *reinterpret_cast<uint32_t *>(object + 0x14) |= 0x200u;
    if (object[0x0A] == 8) {
        /* the last selected id; when it is a building, its role's slot 12 (no arguments) */
        const uint16_t *now = selectedIds.first;
        const uint32_t lastId = (now != nullptr) ? *(now + (selectedIds.last - now) - 1) : 0u;
        const uint8_t *last = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[lastId];
        if (last != nullptr && last[0x0A] == 8) {
            void *role = *reinterpret_cast<void *const *>(last + 0x58);
            void *const *vtable = *reinterpret_cast<void *const *const *>(role);
            ((void (CC_THISCALL *)(void *))vtable[12])(role);
        }
    }
    DispatchSelectedKind();
    return true;
}

/* 0x4AD3C0 (static; cdecl, no arguments; returns the object index, see the header) */
int32_t CInputProcessor::FindOwnedObjectRing()
{
    int32_t x = 0;
    int32_t y = 0;
    void *stateGame = *reinterpret_cast<void *const *>(0x00A32A04u);
    /* 0x4CA970 (boundary; thiscall, two out pointers; ret 8) */
    ((void (CC_THISCALL *)(void *, int32_t *, int32_t *))0x004CA970u)(stateGame, &x, &y);
    const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8u);
    const uint16_t *tiles = *reinterpret_cast<uint16_t *const *>(0x00681DFCu);
    const int8_t *ring = reinterpret_cast<const int8_t *>(0x0066E6EDu);
    const int8_t *ringEnd = reinterpret_cast<const int8_t *>(0x0066E87Du);
    int32_t index = 0;
    for (; ring < ringEnd; ring += 4) {
        const int32_t px = x + ring[-1];
        const int32_t py = y + ring[0];
        if (static_cast<uint32_t>(py) < width && static_cast<uint32_t>(px) < width) {
            const uint16_t tile = tiles[width * static_cast<uint32_t>(py) + static_cast<uint32_t>(px)];
            index = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(0x009040FCu + 20u * tile) >> 16);
            if (index != 0) {
                const uint8_t *owner = reinterpret_cast<uint8_t *const *>(0x007798A4u)[index];
                if (owner[0x12] == *reinterpret_cast<const uint32_t *>(0x007D2080u)) {
                    return index;
                }
            }
        }
    }
    return index;
}

/* 0x4ADD40 (table entry; thiscall, one stack argument; ret 4; returns false). The kind n = [source+8] must be 1..10. The
   object at 0x62C8DC: slot 3 (vtable +0xC, thiscall, player and n) gives the count, slot 4 (+0x10) the id list. n is stored at
   this+0x18. The selection is cleared: ClearIds when the flag [source+0xC] is 0, else ClearIds only when 0x4B0730 and 0x4A97C0 of
   the first id differ. Then each id whose object has flag 0x2000 gets 0x200 and is appended, until 100 ids are selected. The
   selection is dispatched when the count is positive. */
bool CInputProcessor::AppendFlaggedGroup(uint8_t *source)
{
    const int32_t n = *reinterpret_cast<const int32_t *>(source + 8);
    const uint32_t flag = *reinterpret_cast<const uint32_t *>(source + 0xC);
    if (n < 1 || n > 10) {
        return false;
    }
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    void *obj = *reinterpret_cast<void *const *>(0x0062C8DCu);
    void *const *vt = *reinterpret_cast<void *const *const *>(obj);
    /* slot 3 (vtable +0xC): the count, thiscall with (player, n) */
    const int32_t count = ((int32_t (CC_THISCALL *)(void *, uint32_t, int32_t))vt[3])(obj, player, n);
    if (count <= 0) {
        return false;
    }
    *reinterpret_cast<int32_t *>(self + 0x18) = n;
    /* slot 4 (vtable +0x10): the id list, thiscall with (player, n) */
    const uint16_t *ids = reinterpret_cast<const uint16_t *(CC_THISCALL *)(void *, uint32_t, int32_t)>(vt[4])(obj, player, n);
    if (flag == 0) {
        ClearIds();
    } else {
        const uint32_t a = ((uint32_t (CC_CDECL *)())0x004B0730u)();
        const uint32_t b = ((uint32_t (CC_CDECL *)(uint32_t))0x004A97C0u)(ids[0]);
        if (a != b) {
            ClearIds();
        }
    }
    for (int32_t i = 0; i < count; i++, ids++) {
        if (selectedIds.Size() >= 0x64 && selectedIds.first != nullptr) {
            break;
        }
        const uint16_t id = *ids;
        uint8_t *object = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[id];
        if ((*reinterpret_cast<const uint32_t *>(object + 0x14) & 0x2000u) != 0) {
            *reinterpret_cast<uint32_t *>(object + 0x14) |= 0x200u;
            selectedIds.PushBack(id);
        }
    }
    DispatchSelectedKind();
    return false;
}

/* 0x4AD160 (table entry; thiscall, one stack argument, unused; ret 4; returns false). The owner of the ring object (0x4AD3C0)
   is given a record (0x49CC40, boundary) that holds the key of 0x7943D4 at +0x3C. From the table of 0x7943AC (count N at 0x7943A0):
   array 1 = the table values G, array 2 = G minus the entry values S (record +0x14+8i). The rest of 100 minus the sum of G goes to
   array 2, one step at a time over the entries of array 1 that are nonzero (sign steps). Then one CEvn_Logic 0x13A4 per entry goes
   to CNetGame when it exists: wParam = key low word << 16 | table low word; lParam = object index low word << 16 | array 2 low word.
   Deviations: the original loops forever when every entry of array 1 is zero and a rest remains; here the loop stops after one full
   cycle. The record is sized from N (the callee writes its entries there; the original's frame size is not reproduced). */
bool CInputProcessor::SendRingCounts(uint8_t *source)
{
    (void)source;
    const uint32_t key = *reinterpret_cast<const uint32_t *>(0x007943D4u);
    const int32_t r = FindOwnedObjectRing();
    if (r == 0) {
        return false;
    }
    const int32_t n = *reinterpret_cast<const int32_t *>(0x007943A0u);
    const size_t recSize = 0x14 + 8 * static_cast<size_t>(n > 0 ? n : 0) + 0x40;
    uint8_t *rec = util::NewBytes<uint8_t>(recSize);
    for (size_t k = 0; k < recSize; k++) {
        rec[k] = 0;
    }
    *reinterpret_cast<uint32_t *>(rec + 0x00) = 0x005D748Cu;
    *reinterpret_cast<uint32_t *>(rec + 0x04) = 0;
    rec[0x38] = 0;
    *reinterpret_cast<uint32_t *>(rec + 0x3C) = key;
    *reinterpret_cast<int32_t *>(rec + 0x40) = -1;
    void *owner = reinterpret_cast<void *const *>(0x007798A4u)[r];
    /* 0x49CC40 (boundary; thiscall on the owner, the record; ret 4) */
    ((void (CC_THISCALL *)(void *, uint8_t *))0x0049CC40u)(owner, rec);
    if (n <= 0) {
        util::Free(rec);
        return false;
    }
    uint32_t *a1 = util::NewArray<uint32_t>(static_cast<size_t>(n));
    uint32_t *a2 = util::NewArray<uint32_t>(static_cast<size_t>(n));
    int32_t sum = 0;
    for (int32_t i = 0; i < n; i++) {
        const uint32_t g = *reinterpret_cast<const uint32_t *>(0x007943ACu + 8u * static_cast<uint32_t>(i));
        const uint32_t s = *reinterpret_cast<const uint32_t *>(rec + 0x14 + 8 * static_cast<size_t>(i));
        a1[i] = g;
        a2[i] = g - s;
        sum += static_cast<int32_t>(g);
    }
    int32_t rest = 100 - sum;
    int32_t idx = 0;
    int32_t idle = 0;
    while (rest != 0) {
        if (a1[idx] != 0) {
            const int32_t step = (rest < 0) ? -1 : 1; /* 0x4AD140: +1 for a value >= 0, else -1 */
            a2[idx] += static_cast<uint32_t>(step);
            rest -= step;
            idle = 0;
        } else if (++idle >= n) {
            break; /* deviation: the original never leaves this loop when every entry of array 1 is zero */
        }
        if (++idx >= n) {
            idx = 0;
        }
    }
    const uint8_t player = *reinterpret_cast<const uint8_t *>(0x007D2080u);
    for (int32_t i = 0; i < n; i++) {
        const uint32_t tableDword = *reinterpret_cast<const uint32_t *>(0x007943A8u + 8u * static_cast<uint32_t>(i));
        const uint32_t wParam = ((key & 0xFFFFu) << 16) | (tableDword & 0xFFFFu);
        engine::CEvn_Logic ev(0x13A4u, wParam, player);
        ev.lParam = ((static_cast<uint32_t>(r) & 0xFFFFu) << 16) | (a2[i] & 0xFFFFu);
        game::net::CNetGame *net = game::net::CNetGame::Current();
        if (net != nullptr) {
            net->Send(&ev);
        }
    }
    util::Free(a1);
    util::Free(a2);
    util::Free(rec);
    return false;
}

/* 0x4ADB00 (table entry; thiscall, one stack argument; ret 4; returns false). With a kind n = [source+8] of 1..10 and a nonempty
   selection: up to 100 selected ids are copied into a game-heap buffer of 2 bytes each; a CEvn_Logic 0x13B1 carries the kind as
   wParam, the buffer as logic18 (the receiver owns it) and the byte count (2 * ids, low byte) as logic1c; it goes to CNetGame when
   it exists. The original writes the byte count into the argument slot and reads it back: the port passes it directly. */
bool CInputProcessor::SendSelectedIds(uint8_t *source)
{
    const uint32_t kind = *reinterpret_cast<const uint32_t *>(source + 8);
    if (kind < 1 || kind > 10) {
        return false;
    }
    if (selectedIds.first == nullptr) {
        return false;
    }
    int32_t count = static_cast<int32_t>(selectedIds.Size());
    if (count <= 0) {
        return false;
    }
    if (count > 0x64) {
        count = 0x64;
    }
    uint16_t *ids = util::NewArray<uint16_t>(static_cast<size_t>(count));
    for (int32_t i = 0; i < count; i++) {
        ids[i] = selectedIds.first[i];
    }
    const uint8_t player = *reinterpret_cast<const uint8_t *>(0x007D2080u);
    engine::CEvn_Logic ev(0x13B1u, kind, player);
    ev.logic18 = static_cast<unsigned>(reinterpret_cast<uintptr_t>(ids));
    ev.logic1c = static_cast<uint16_t>(static_cast<uint8_t>(count * 2));
    game::net::CNetGame *net = game::net::CNetGame::Current();
    if (net != nullptr) {
        net->Send(&ev);
    }
    return false;
}

/* 0x4AEA20 (thiscall, no arguments; ret 0): calls the update 0x4AEA30 (boundary, not rebuilt yet; thiscall, ret 0) and then clears
   the byte at +0x34. */
void CInputProcessor::CallUpdateClearFlag34()
{
    /* 0x4AEA30 (boundary; thiscall, no arguments; ret 0) */
    ((void (CC_THISCALL *)(void *))0x004AEA30u)(this);
    *(reinterpret_cast<uint8_t *>(this) + 0x34) = 0;
}

/* 0x4AEA30 (thiscall, no arguments; ret 0; the update behind CallUpdateClearFlag34). Gate: the byte at [0xA326C0]+0x65 must be set.
   The group A (begin +0x58, end +0x5C; uint16 ids) is walked: with +0x4C zero, the largest key 0x4A97C0 of the ids is taken; with a key
   (+0x4C, masked 0xFFFF00) the ids whose key 0x4A9790 matches and whose object lacks flag 0x200 get flag 0x200 and are appended to the
   selection (until 100). With key 0x10000 the walk stops after the first append and does nothing when the selection is nonempty.
   Tail: when +0x34 is zero, EmptySelection if the selection is empty, then DispatchSelectedKind; then A is emptied (end = begin) and
   +0x34, +0x6A, +0x4C and +0x64 are cleared. Jumps to 0x4AEB6D are taken as the tail (the code at 0x4AEB6D is not separately read). */
void CInputProcessor::UpdateKeyedSelection()
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    uint8_t *gameType = *reinterpret_cast<uint8_t *const *>(0x00A326C0u);
    if (gameType[0x65] == 0) {
        return;
    }
    uint16_t *aBegin = *reinterpret_cast<uint16_t **>(self + 0x58);
    uint16_t *aEnd = *reinterpret_cast<uint16_t **>(self + 0x5C);
    int32_t n = (aBegin != nullptr) ? static_cast<int32_t>(aEnd - aBegin) : 0;
    uint32_t &key = *reinterpret_cast<uint32_t *>(self + 0x4C);
    if (key == 0) {
        for (int32_t i = 0; i < n; i++) {
            /* 0x4A97C0 (boundary; cdecl, one id argument; ret 0) */
            const uint32_t v = ((uint32_t (CC_CDECL *)(uint32_t))0x004A97C0u)(aBegin[i]);
            if (static_cast<int32_t>(v & 0xFF0000u) > static_cast<int32_t>(key & 0xFF0000u)) {
                key = v & 0xFFFF00u;
            }
        }
    }
    if (static_cast<int32_t>(key) > 0) {
        if (key == 0x10000u && selectedIds.Size() != 0) {
            n = 0;
        }
        for (int32_t i = 0; i < n; i++) {
            if (selectedIds.Size() >= 0x64 && selectedIds.first != nullptr) {
                break;
            }
            uint8_t *object = reinterpret_cast<uint8_t *const *>(0x00738A4Cu)[aBegin[i]];
            /* 0x4A9790 (boundary; cdecl, one object argument; ret 0) */
            const uint32_t objKey = ((uint32_t (CC_CDECL *)(uint8_t *))0x004A9790u)(object);
            if ((objKey & 0xFFFF00u) != (key & 0xFFFF00u)) {
                continue;
            }
            if ((*reinterpret_cast<const uint32_t *>(object + 0x14) & 0x200u) != 0) {
                continue;
            }
            *reinterpret_cast<uint32_t *>(object + 0x14) |= 0x200u;
            selectedIds.PushBack(*reinterpret_cast<const uint16_t *>(object + 8));
            if (key == 0x10000u) {
                break;
            }
        }
    }
    if (*(self + 0x34) == 0) {
        if (selectedIds.Size() == 0) {
            EmptySelection();
        }
        DispatchSelectedKind();
    }
    *reinterpret_cast<uint32_t *>(self + 0x5C) = *reinterpret_cast<const uint32_t *>(self + 0x58);
    *(self + 0x34) = 0;
    *(self + 0x6A) = 0;
    key = 0;
    *reinterpret_cast<uint32_t *>(self + 0x64) = 0;
}

/* the slot 3 check on the sub-object at CStateGame+0xB0 (0x4AAA80): nonzero while an event is pending */
static uint8_t StateSub3(void *state)
{
    /* the slot returns a bool in AL; the upper bits of EAX are not defined, so only AL is tested (the original's test al,al) */
    void *sub = *reinterpret_cast<void *const *>(reinterpret_cast<uint8_t *>(state) + 0xB0);
    void *const *vt = *reinterpret_cast<void *const *const *>(sub);
    return ((uint8_t (CC_THISCALL *)(void *))vt[3])(sub);
}

/* 0x4AAA80 (thiscall, no arguments; ret 0): the update pump. Gate: the byte +0x34 calls 0x4AEA20, else the byte +0x6A calls 0x4AEA30;
   then 0x4AF680 (boundary). While the CStateGame sub-object reports an event (slot 3), the event is fetched by 0x4AABD0 (boundary) and
   dispatched on its type: 0x1389..0x13BC go to slot 0 of the object at 0x651514; 0x1DD (type 0x1AA when byte +8 has 0x14) and the
   other types go to 0x59BAB0 on this+8 (boundary); 0x1DF does nothing; 0x1E8 sends 0x13BB through 0x57C880 on 0xA32A38 (boundary).
   Each event's vtable is reset to CEvn_Event. The meanings of the types are inferred, not named in the repo. */
void CInputProcessor::RunUpdatePump()
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    if (self[0x34] != 0) {
        ((void (CC_THISCALL *)(void *))0x004AEA20u)(this);
    } else if (self[0x6A] != 0) {
        ((void (CC_THISCALL *)(void *))0x004AEA30u)(this);
    }
    ((void (CC_THISCALL *)(void *))0x004AF680u)(this);
    void *state = *reinterpret_cast<void *const *>(0x00A32A04u);
    if (StateSub3(state) == 0) {
        return;
    }
    do {
        uint8_t out[0x20];
        state = *reinterpret_cast<void *const *>(0x00A32A04u);
        /* 0x4AABD0 (boundary; thiscall on the CStateGame object, one out pointer; ret 4) */
        ((void (CC_THISCALL *)(void *, uint8_t *))0x004AABD0u)(state, out);
        uint32_t type = *reinterpret_cast<const uint32_t *>(out + 4);
        if (type >= 0x1389u && type <= 0x13BCu) {
            void *obj = *reinterpret_cast<void *const *>(0x00651514u);
            void *const *vt = *reinterpret_cast<void *const *const *>(obj);
            ((void (CC_THISCALL *)(void *, uint8_t *))vt[0])(obj, out);
        } else if (type == 0x1DDu) {
            if ((out[8] & 0x14) != 0) {
                type = 0x1AAu;
            }
            ((uint32_t (CC_THISCALL *)(void *, uint32_t, uint8_t *))0x0059BAB0u)(*reinterpret_cast<void *const *>(self + 8), type, out);
        } else if (type == 0x1DFu) {
            /* no call: only the vtable reset below */
        } else if (type == 0x1E8u) {
            ((void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint8_t))0x0057C880u)(
                *reinterpret_cast<void *const *>(0x00A32A38u), 0x13BBu,
                *reinterpret_cast<const uint32_t *>(out + 0x10), *reinterpret_cast<const uint32_t *>(out + 0x14), out[0x1E]);
        } else {
            ((uint32_t (CC_THISCALL *)(void *, uint32_t, uint8_t *))0x0059BAB0u)(*reinterpret_cast<void *const *>(self + 8), type, out);
        }
        *reinterpret_cast<uint32_t *>(out) = *reinterpret_cast<const uint32_t *>(0x005C10A8u);
    } while (StateSub3(*reinterpret_cast<void *const *>(0x00A32A04u)) != 0);
}

/* clamp of one dword to [low, high] (0x4AFE70, cdecl, ret 0) */
static void ClampLowHigh(int32_t *p, int32_t low, int32_t high)
{
    if (*p < low) {
        *p = low;
    } else if (*p > high) {
        *p = high;
    }
}

/* the commit of the window row (0x4AFF92): the packed value of +0x20 and +0x28 goes to 0x794B8C, the flag 0x794F00 is cleared */
static void CommitWindowRow(uint8_t *self)
{
    const uint32_t v = *reinterpret_cast<const uint32_t *>(self + 0x20);
    uint32_t ecx = ((v >> 1) & 1u) | ((v & 1u) << 1);
    const uint32_t eax = (v & 0xFFFFFF00u) | (v & 0xFCu);
    ecx |= eax;
    ecx += *reinterpret_cast<const uint32_t *>(self + 0x28);
    *reinterpret_cast<uint8_t *>(0x00794F00u) = 0;
    *reinterpret_cast<uint32_t *>(0x00794B8Cu) = ecx;
}

/* one node of the icon sparse map (0x681CEC, bucket row, sorted by key x): the pool block (0xA34540) gets key x, value and the link
   (0x4B0023-0x4B01E8; 0x4B0138 for the zero value). The pool guard, the refill (0x5888A0) and the debug mark (0x5888E0) run as in the original. */
/* the node pool of the icon map (0xA34540): a node of 12 bytes (key x at +0, link at +4, value byte at +8). The guard (0xA340FC), the
   refill (0x5888A0) and the debug mark (0x5888E0) run as in the original. Returns the node, or nullptr when the pool gives none. */
static uint8_t *AllocSparseNode()
{
    const uint8_t guard = *reinterpret_cast<const uint8_t *>(0x00A340FCu);
    if ((guard & 1u) == 0) {
        *reinterpret_cast<uint8_t *>(0x00A340FCu) = static_cast<uint8_t>(guard | 1u);
        /* 0x4036E0 (boundary; thiscall on the pool, perChunk 0x10, debug 0) */
        ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))0x004036E0u)(reinterpret_cast<void *>(0x00A34540u), 0x10u, 0u);
        ((void (CC_CDECL *)(void *))0x005B0204u)(reinterpret_cast<void *>(0x004036C0u));
    }
    uint32_t slot = *reinterpret_cast<const uint32_t *>(0x00A34550u);
    if (slot == 0) {
        /* 0x5888A0 (boundary; thiscall on the pool; refill) */
        ((void (CC_THISCALL *)(void *))0x005888A0u)(reinterpret_cast<void *>(0x00A34540u));
        slot = *reinterpret_cast<const uint32_t *>(0x00A34550u);
    }
    *reinterpret_cast<uint32_t *>(0x00A34550u) = *reinterpret_cast<const uint32_t *>(slot);
    uint32_t node = slot;
    if (*reinterpret_cast<const uint8_t *>(0x00A34554u) != 0) {
        /* 0x5888E0 (boundary; thiscall on the pool, one pointer argument; ret 4; the debug mark) */
        node = ((uint32_t (CC_THISCALL *)(void *, uint32_t *))0x005888E0u)(reinterpret_cast<void *>(0x00A34540u), &slot);
    }
    return node == 0 ? nullptr : reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(node));
}

/* 0x4B0940 (icon map insert; thiscall on the map, key x, row, value; ret 0xC; returns the new node or zero): the sorted row walk
   (unsigned keys; the first node with key >= x), a node linked after the last smaller one, the count +1. No key check: a duplicate is
   inserted before the existing node. The cursor (+0x24), the current row (+0x14) and the default byte (+0x28) are not touched. */
static uint8_t *InsertSparseNode(uint8_t *map, int32_t x, uint32_t row, uint8_t value)
{
    void *const *buckets = *reinterpret_cast<void *const *const *>(map + 8);
    uint8_t *prev = reinterpret_cast<uint8_t *>(buckets[row]);
    uint8_t *node = *reinterpret_cast<uint8_t *const *>(prev + 4);
    while (*reinterpret_cast<const uint32_t *>(node) < static_cast<uint32_t>(x)) {
        prev = node;
        node = *reinterpret_cast<uint8_t *const *>(node + 4);
    }
    uint8_t *const block = AllocSparseNode();
    if (block == nullptr) {
        return nullptr;
    }
    *reinterpret_cast<uint8_t *>(block + 8) = value;
    *reinterpret_cast<int32_t *>(block) = x;
    *reinterpret_cast<uint8_t **>(block + 4) = *reinterpret_cast<uint8_t *const *>(prev + 4);
    *reinterpret_cast<uint8_t **>(prev + 4) = block;
    *reinterpret_cast<uint32_t *>(map + 0x20) += 1;
    return block;
}

/* the icon map insert of the tile window (the map at 0x681CEC) */
static void InsertIconNode(int32_t row, int32_t x, uint8_t value)
{
    InsertSparseNode(*reinterpret_cast<uint8_t *const *>(0x00681CECu), x, static_cast<uint32_t>(row), value);
}

/* 0x4AFE90 (thiscall, three stack arguments: player, pos, flag; ret 0xC; returns false). The base of the node values is the low byte of
   this (or 0x4A when 0x4262C0 of pos is nonzero; the original reads the second stack argument, pos, not player): this is the original's behaviour, kept literally. With the flag: +0x20 = 0,
   the two GetClosestMapPoint of the gfx engine (1,1 and width-2, height-2), the four clamps to [4, [0x6829A8]-5], flag 0x794F00 = 1 and
   the commit. Without the flag: returns true when +0x20 >= 4; else the commit when 0x794F00 is set. Then two passes over the rows
   (+0x24..+0x30) with the bit of the player in the tile flags at 0x832828: the tile is built by 0x427610 (boundary; thiscall on
   0x6E4F80; x, row, player, pos, 0) and each set cell gets a node. */
bool CInputProcessor::InsertTileWindow(uint32_t player, uint32_t pos, uint32_t flag)
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    uint32_t base = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(this));
    if (((uint8_t (CC_CDECL *)(uint32_t))0x004262C0u)(pos) != 0) {
        base = 0x4Au;
    }
    const int32_t wLimit = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(0x006829A8u)) - 5;
    if (flag != 0) {
        *reinterpret_cast<int32_t *>(self + 0x20) = 0;
        void *gfx = *reinterpret_cast<void *const *>(0x00A32A08u);
        const int32_t width = ((int32_t (CC_STDCALL *)(void *))IAT_PTR(0x005C1218))(gfx);
        const int32_t height = ((int32_t (CC_STDCALL *)(void *))IAT_PTR(0x005C122C))(gfx);
        ((int32_t (CC_STDCALL *)(void *, int32_t, int32_t, int32_t *, int32_t *))IAT_PTR(0x005C1224))(
            gfx, 1, 1, reinterpret_cast<int32_t *>(self + 0x24), reinterpret_cast<int32_t *>(self + 0x28));
        ((int32_t (CC_STDCALL *)(void *, int32_t, int32_t, int32_t *, int32_t *))IAT_PTR(0x005C1224))(
            gfx, width - 2, height - 2, reinterpret_cast<int32_t *>(self + 0x2C), reinterpret_cast<int32_t *>(self + 0x30));
        ClampLowHigh(reinterpret_cast<int32_t *>(self + 0x24), 4, wLimit);
        ClampLowHigh(reinterpret_cast<int32_t *>(self + 0x28), 4, wLimit);
        ClampLowHigh(reinterpret_cast<int32_t *>(self + 0x2C), 4, wLimit);
        ClampLowHigh(reinterpret_cast<int32_t *>(self + 0x30), 4, wLimit);
        *reinterpret_cast<uint8_t *>(0x00794F00u) = 1;
        CommitWindowRow(self);
    } else {
        if (*reinterpret_cast<const int32_t *>(self + 0x20) >= 4) {
            return true;
        }
        if (*reinterpret_cast<const uint8_t *>(0x00794F00u) != 0) {
            CommitWindowRow(self);
        }
    }
    const uint8_t mask = static_cast<uint8_t>(static_cast<int32_t>(1u << (player & 31u)) >> 1);
    int32_t pass = 0;
    do {
        int32_t x = *reinterpret_cast<const int32_t *>(self + 0x24);
        while (x < *reinterpret_cast<const int32_t *>(self + 0x2C)) {
            const int32_t row = *reinterpret_cast<const int32_t *>(0x00794B8Cu);
            const int32_t idx = ((row >> 4) << 6) + (x >> 4);
            if ((*reinterpret_cast<const uint8_t *>(0x00832828u + 2u * static_cast<uint32_t>(idx)) & mask) == 0) {
                x = (x + 16) & ~15;
            } else {
                /* 0x427610 (boundary; thiscall on 0x6E4F80; x, row, player, pos, 0; ret 0x14) */
                const int32_t count = ((int32_t (CC_THISCALL *)(void *, int32_t, int32_t, uint32_t, uint32_t, uint32_t))0x00427610u)(
                    reinterpret_cast<void *>(0x006E4F80u), x, row, player, pos, 0u);
                if (count > 0) {
                    InsertIconNode(row, x, static_cast<uint8_t>(static_cast<uint32_t>(count) + static_cast<uint8_t>(base) - 1u));
                } else {
                    InsertIconNode(row, x, 0);
                }
            }
            x++;
        }
        const int32_t nextRow = *reinterpret_cast<const int32_t *>(0x00794B8Cu) + 4;
        *reinterpret_cast<int32_t *>(0x00794B8Cu) = nextRow;
        if (nextRow > *reinterpret_cast<const int32_t *>(self + 0x30)) {
            *reinterpret_cast<int32_t *>(self + 0x20) += 1;
            pass = 0xA;
            *reinterpret_cast<uint8_t *>(0x00794F00u) = 1;
        }
        pass++;
    } while (pass < 2);
    return false;
}

}

bool CC_THISCALL S4R_CInputProcessor_EmptySelectionReturnFalse(game::CInputProcessor *self, int unused)
{
    const bool r = self->EmptySelectionReturnFalse(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SetSelectionModeTen(game::CInputProcessor *self, int unused)
{
    const bool r = self->SetSelectionModeTen(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_StoreArgumentDword(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->StoreArgumentDword(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_ReturnTrue(game::CInputProcessor *self, int unused)
{
    const bool r = self->ReturnTrue(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_ReturnFalse140(game::CInputProcessor *self, int unused)
{
    const bool r = self->ReturnFalse(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_ReturnFalse124(game::CInputProcessor *self, int unused)
{
    const bool r = self->ReturnFalse(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_ClearLogicWords(game::CInputProcessor *self, int unused)
{
    const bool r = self->ClearLogicWords(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_ToggleFlag69(game::CInputProcessor *self, int unused)
{
    const bool r = self->ToggleFlag69(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SetSelectionModeNine(game::CInputProcessor *self, int unused)
{
    const bool r = self->SetSelectionModeNine(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder13A7(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder13A7(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder13A8(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder13A8(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder138B(game::CInputProcessor *self, int unused)
{
    const bool r = self->SendOrder138B(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder13B0(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder13B0(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder13B4(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder13B4(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_BeginModeSeven(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->BeginModeSeven(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SetLogicFlagFromArgument(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SetLogicFlagFromArgument(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_CallFirstSelectedObject(game::CInputProcessor *self, int unused)
{
    const bool r = self->CallFirstSelectedObject(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SetLogicCallback(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SetLogicCallback(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_RegisterSettlerStatisticInfo(game::CInputProcessor *self, int unused)
{
    const bool r = self->RegisterSettlerStatisticInfo(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_RegisterFreeCarrierInfo(game::CInputProcessor *self, int unused)
{
    const bool r = self->RegisterFreeCarrierInfo(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_RegisterSettlerProductionInfo(game::CInputProcessor *self, int unused)
{
    const bool r = self->RegisterSettlerProductionInfo(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendEvent278(game::CInputProcessor *self, int unused)
{
    const bool r = self->SendEvent278(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_RegisterInfo4A1760(game::CInputProcessor *self, int unused)
{
    const bool r = self->RegisterInfo4A1760(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SetGlobal7943D4AndRegister(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SetGlobal7943D4AndRegister(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_RegisterInfo794B58(game::CInputProcessor *self, int unused)
{
    const bool r = self->RegisterInfo794B58(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_ResetAndRegister7941A8(game::CInputProcessor *self, int unused)
{
    const bool r = self->ResetAndRegister7941A8(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_RegisterFirstSelectedInfo7940F0(game::CInputProcessor *self, int unused)
{
    const bool r = self->RegisterFirstSelectedInfo7940F0(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_RegisterFirstSelectedInfo794A10(game::CInputProcessor *self, int unused)
{
    const bool r = self->RegisterFirstSelectedInfo794A10(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_RegisterFirstSelectedInfo794828(game::CInputProcessor *self, int unused)
{
    const bool r = self->RegisterFirstSelectedInfo794828(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_RegisterFirstSelectedInfo793F38(game::CInputProcessor *self, int unused)
{
    const bool r = self->RegisterFirstSelectedInfo793F38(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_RegisterFirstSelectedInfo794B18(game::CInputProcessor *self, int unused)
{
    const bool r = self->RegisterFirstSelectedInfo794B18(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_RegisterFirstSelectedInfo794078(game::CInputProcessor *self, int unused)
{
    const bool r = self->RegisterFirstSelectedInfo794078(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_ResetIconMapAndRegister7943E0(game::CInputProcessor *self, int unused)
{
    const bool r = self->ResetIconMapAndRegister7943E0(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_RegisterFirstSelectedInfo7945C0(game::CInputProcessor *self, int unused)
{
    const bool r = self->RegisterFirstSelectedInfo7945C0(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder13AA(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder13AA(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder13AB(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder13AB(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder13A9(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder13A9(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder13B7(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder13B7(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder138E(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder138E(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_RegisterInfo7949B0(game::CInputProcessor *self, int unused)
{
    const bool r = self->RegisterInfo7949B0(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder138F(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder138F(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder1390(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder1390(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_InternalErrorReturnFalse(game::CInputProcessor *self, const void *unused)
{
    const bool r = self->InternalErrorReturnFalse(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendLookupEvent13(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendLookupEvent13(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_RegisterInfo7944C8(game::CInputProcessor *self, int unused)
{
    const bool r = self->RegisterInfo7944C8(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder13A6AndEmpty(game::CInputProcessor *self, int unused)
{
    const bool r = self->SendOrder13A6AndEmpty(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder13BA(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder13BA(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_RemoveSelectedOfKind(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->RemoveSelectedOfKind(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder1394OrEmpty(game::CInputProcessor *self, int unused)
{
    const bool r = self->SendOrder1394OrEmpty(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder1395OrClear(game::CInputProcessor *self, int unused)
{
    const bool r = self->SendOrder1395OrClear(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder1393AndEmpty(game::CInputProcessor *self, int unused)
{
    const bool r = self->SendOrder1393AndEmpty(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder1391ForEach(game::CInputProcessor *self, int unused)
{
    const bool r = self->SendOrder1391ForEach(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder1392ForEach(game::CInputProcessor *self, int unused)
{
    const bool r = self->SendOrder1392ForEach(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder13B9ForEachAndEmpty(game::CInputProcessor *self, int unused)
{
    const bool r = self->SendOrder13B9ForEachAndEmpty(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendSelectionCentroid(game::CInputProcessor *self, int unused)
{
    const bool r = self->SendSelectionCentroid(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder138C(game::CInputProcessor *self, int unused)
{
    const bool r = self->SendOrder138C(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendEvent260AndRegister(game::CInputProcessor *self, int unused)
{
    const bool r = self->SendEvent260AndRegister(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendPositionLogic(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendPositionLogic(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

uint32_t CC_CDECL S4R_CInputProcessor_FindOwnedNearCursor(void)
{
    const uint32_t r = game::CInputProcessor::FindOwnedNearCursor();
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder13A5AtCursor(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder13A5AtCursor(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder13A3AtCursor(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder13A3AtCursor(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

void CC_THISCALL S4R_CInputProcessor_DispatchSelectedKind(game::CInputProcessor *self)
{
    self->DispatchSelectedKind();
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder138AOrDispatch(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder138AOrDispatch(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_EnterModeFour(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->EnterModeFour(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendSelectionCopy139D(game::CInputProcessor *self, int unused)
{
    const bool r = self->SendSelectionCopy139D(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendOrder13AFAtCursor(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->SendOrder13AFAtCursor(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_ApplySelectionAction(game::CInputProcessor *self, const uint8_t *source)
{
    const bool r = self->ApplySelectionAction(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendSelectionBuffer1396(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->SendSelectionBuffer1396(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendSelectionBufferAll(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->SendSelectionBufferAll(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendSelectionBufferNegative(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->SendSelectionBufferNegative(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendNearestSettlerOrder(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->SendNearestSettlerOrder(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SelectNextSettlerOrder(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->SelectNextSettlerOrder(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SelectNextBuildingOrder(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->SelectNextBuildingOrder(source, 0x00426090u);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SelectNextBuildingOrder_B0C0(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->SelectNextBuildingOrder(source, 0x00426040u);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

void CC_STDCALL S4R_CInputProcessor_MarkObjectIconTiles(uint32_t objectId)
{
    game::CInputProcessor::MarkObjectIconTiles(objectId);
}

bool CC_THISCALL S4R_CInputProcessor_EnterIconModeForBuilding(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->EnterIconModeForBuilding(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_STDCALL S4R_CInputProcessor_FindTileNearObject(uint32_t objectId, int32_t *x, int32_t *y)
{
    return game::CInputProcessor::FindTileNearObject(objectId, x, y);
}

bool CC_THISCALL S4R_CInputProcessor_SelectNearestTileOrder(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->SelectNearestTileOrder(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendBuildingPairOrder(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->SendBuildingPairOrder(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SetBoxFromPositions(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->SetBoxFromPositions(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_PickTileObjects(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->PickTileObjects(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SelectAtPosition(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->SelectAtPosition(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SelectPickedObject(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->SelectPickedObject(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

int32_t CC_CDECL S4R_CInputProcessor_FindOwnedObjectRing(void)
{
    const int32_t r = game::CInputProcessor::FindOwnedObjectRing();
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_AppendFlaggedGroup(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->AppendFlaggedGroup(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendRingCounts(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->SendRingCounts(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_THISCALL S4R_CInputProcessor_SendSelectedIds(game::CInputProcessor *self, uint8_t *source)
{
    const bool r = self->SendSelectedIds(source);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

void CC_THISCALL S4R_CInputProcessor_CallUpdateClearFlag34(game::CInputProcessor *self)
{
    self->CallUpdateClearFlag34();
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
}

void CC_THISCALL S4R_CInputProcessor_UpdateKeyedSelection(game::CInputProcessor *self)
{
    self->UpdateKeyedSelection();
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
}

void CC_THISCALL S4R_CInputProcessor_RunUpdatePump(game::CInputProcessor *self)
{
    self->RunUpdatePump();
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
}

bool CC_THISCALL S4R_CInputProcessor_InsertTileWindow(game::CInputProcessor *self, uint32_t player, uint32_t pos, uint32_t flag)
{
    const bool r = self->InsertTileWindow(player, pos, flag);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 0xC (checkrets) */
    return r;
}


namespace game {

/* 0x4AF740 (hover step; thiscall, no arguments; ret 0): the cell under the cursor. Called by UpdateSelectionMode (0x4AF680).
   A changed cell first records the old cell (0x4B0940, boundary) when this+0x1C is set, then inserts the value of the new cell and of
   its six neighbours into the icon map. The tail sets the icon of the cell (10..17 or 74) and shows the gfx marker and the building image.
   On an unchanged cell the tail still runs, as in the original (0x4AF7FB -> 0x4AF976). */
void CInputProcessor::HoverStep()
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    const uint32_t bound = *reinterpret_cast<const uint32_t *>(0x006829A8u);
    /* gate: the cached cell must lie inside [0, bound) on both axes, else it is reset to (0, 0) */
    if (*reinterpret_cast<const uint32_t *>(0x00794F0Cu) >= bound || *reinterpret_cast<const uint32_t *>(0x00794F10u) >= bound) {
        *reinterpret_cast<uint32_t *>(0x00794F0Cu) = 0;
        *reinterpret_cast<uint32_t *>(0x00794F10u) = 0;
    }
    const uint32_t type = *reinterpret_cast<const uint32_t *>(self + 0x10);
    /* 0x4262C0 (boundary; cdecl, one argument; ret 0; the record kind is seven) */
    uint32_t code = 0x0Au;
    if (((uint8_t (CC_CDECL *)(uint32_t))0x004262C0u)(type) != 0) {
        code = 0x4Au;
    }
    void *const state = *reinterpret_cast<void *const *>(0x00A32A04u);
    void *const gfx = *reinterpret_cast<void *const *>(0x00A32A08u);
    const int32_t mouseX = *reinterpret_cast<const int32_t *>(reinterpret_cast<const uint8_t *>(state) + 0x40);
    const int32_t mouseY = *reinterpret_cast<const int32_t *>(reinterpret_cast<const uint8_t *>(state) + 0x44);
    int32_t curX = 0;
    int32_t curY = 0;
    const int32_t hit = ((int32_t (CC_STDCALL *)(void *, int32_t, int32_t, int32_t *, int32_t *))IAT_PTR(0x005C1224))(
        gfx, mouseX, mouseY, &curX, &curY);
    if (hit < 0 || static_cast<uint32_t>(curX) >= bound || static_cast<uint32_t>(curY) >= bound) {
        curX = 0;
        curY = 0;
    }
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    const int32_t cachedX = *reinterpret_cast<const int32_t *>(0x00794F0Cu);
    const int32_t cachedY = *reinterpret_cast<const int32_t *>(0x00794F10u);
    if (curX != cachedX || curY != cachedY) {
        const uint32_t pending = *reinterpret_cast<const uint32_t *>(self + 0x1C);
        if (pending != 0) {
            uint8_t kind = static_cast<uint8_t>(pending);
            InsertSparseNode(*reinterpret_cast<uint8_t *const *>(0x00681CECu), cachedX, static_cast<uint32_t>(cachedY), kind);
            *reinterpret_cast<uint32_t *>(self + 0x1C) = 0;
        }
        /* the value of the new cell: the building count (0x427610, boundary) plus the code, or zero */
        const int32_t count = ((int32_t (CC_THISCALL *)(void *, int32_t, int32_t, uint32_t, uint32_t, uint32_t))0x00427610u)(
            reinterpret_cast<void *>(0x006E4F80u), curX, curY, player, type, 0u);
        uint8_t value = 0;
        if (count > 0) {
            value = static_cast<uint8_t>(static_cast<uint32_t>(count) + code - 1u);
        }
        InsertSparseNode(*reinterpret_cast<uint8_t *const *>(0x00681CECu), curX, static_cast<uint32_t>(curY), value);
        /* the six neighbours (table 0x5F7F68, pairs dx, dy), those inside the map */
        const int32_t *offsets = reinterpret_cast<const int32_t *>(0x005F7F68u);
        for (int i = 0; i < 6; ++i) {
            const int32_t nx = curX + offsets[2 * i];
            const int32_t ny = curY + offsets[2 * i + 1];
            if (static_cast<uint32_t>(nx) >= bound || static_cast<uint32_t>(ny) >= bound) {
                continue;
            }
            const int32_t n = ((int32_t (CC_THISCALL *)(void *, int32_t, int32_t, uint32_t, uint32_t, uint32_t))0x00427610u)(
                reinterpret_cast<void *>(0x006E4F80u), nx, ny, player, type, 0u);
            if (n > 0) {
                InsertIconNode(ny, nx, static_cast<uint8_t>(static_cast<uint32_t>(n) + code - 1u));
            } else {
                InsertIconNode(ny, nx, 0);
            }
        }
    }
    /* the tail: the icon of the cell */
    S4R_GfxIconSelect(curY);
    const uint8_t icon = S4R_GfxIconGet(static_cast<uint32_t>(curX));
    if (icon == 0) {
        *reinterpret_cast<uint8_t *>(0x00794EFCu) = 0;
        ((void (CC_STDCALL *)(void *, void *))IAT_PTR(0x005C11A0))(gfx, reinterpret_cast<void *>(0x00794C20u));
        return;
    }
    if (icon >= 10 && icon <= 17) {
        *reinterpret_cast<uint32_t *>(self + 0x1C) = icon;
        *reinterpret_cast<int32_t *>(0x00794F0Cu) = curX;
        *reinterpret_cast<int32_t *>(0x00794F10u) = curY;
        InsertIconNode(curY, curX, static_cast<uint8_t>(icon - code + 0x12u));
    } else if (icon == 0x4A) {
        *reinterpret_cast<uint32_t *>(self + 0x1C) = icon;
        *reinterpret_cast<int32_t *>(0x00794F0Cu) = curX;
        *reinterpret_cast<int32_t *>(0x00794F10u) = curY;
        InsertIconNode(curY, curX, 0x4Bu);
    }
    /* the common tail: the gfx marker of the cell, the building image, the marker is set */
    *reinterpret_cast<int32_t *>(0x00794C24u) = curX;
    *reinterpret_cast<int32_t *>(0x00794C20u) = 1;
    *reinterpret_cast<int32_t *>(0x00794C28u) = curY;
    *reinterpret_cast<uint8_t *>(0x00794EFCu) = 1;
    uint32_t arg3 = type;
    if (type == 0x1Fu || type == 0x20u) {
        const uint32_t arg4 = (type == 0x1Fu) ? 0x3Au : 0x34u;
        /* 0x427DD0 (boundary; thiscall on 0x6E4F80; x, row, player, kind; ret 0x10) */
        arg3 = static_cast<uint32_t>(((int32_t (CC_THISCALL *)(void *, int32_t, int32_t, uint32_t, uint32_t))0x00427DD0u)(
            reinterpret_cast<void *>(0x006E4F80u), curX, curY, player, arg4));
    }
    const uint32_t recordField = *reinterpret_cast<const uint32_t *>(0x007D19B4u + player * 0x30u);
    /* 0x586370 (thiscall on [0xA32A1C]; buffer, record field, arg3, 1, 0; ret 0x14) */
    ((void (CC_THISCALL *)(void *, void *, uint32_t, uint32_t, uint32_t, uint32_t))0x00586370u)(
        *reinterpret_cast<void *const *>(0x00A32A1Cu), reinterpret_cast<void *>(0x00794C2Cu), recordField, arg3, 1u, 0u);
    ((void (CC_STDCALL *)(void *, void *))IAT_PTR(0x005C11A0))(gfx, reinterpret_cast<void *>(0x00794C20u));
}

} // namespace game

void CC_THISCALL S4R_CInputProcessor_HoverStep(game::CInputProcessor *self)
{
    self->HoverStep();
}


namespace game {

/* 0x4AEFD0 (spiral pick; thiscall, two stack arguments x and y; ret 8; the result is zero and not used by the caller 0x4AC99B).
   Walks the spiral offsets at 0x66E6ED (4 bytes each: dx at -1, dy at 0, signed) around (x, y): 3000 offsets, or 19823 when the flag at
   0x794F04 is set. An object of the player (kind byte >> 4 equals the player at 0x7D2080; flags 0x3000000 set and either 0x2000 set or
   kind byte 8) whose 0x4A9790 value equals this+0x4C and whose record word (0x9040FC + 20 * tile word) equals the kind word 0x794F08
   gets flag 0x200, and its id (word +8) is appended to the selection vector 0x794C08 (InsertN). Gates: the vector holds 100 ids or more,
   or this+0x4C is 0x10000 with ids present, or the kind word is not positive. The loop ends after 100 ids or after an object of kind 8. */
void CInputProcessor::SelectSpiralObjects(int32_t x, int32_t y)
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    const uint32_t begin = *reinterpret_cast<const uint32_t *>(0x00794C0Cu);
    const uint32_t end = *reinterpret_cast<const uint32_t *>(0x00794C10u);
    if (begin != 0 && ((end - begin) >> 1) >= 100u) {
        return;
    }
    if (*reinterpret_cast<const uint32_t *>(self + 0x4C) == 0x10000u && begin != 0 && ((end - begin) >> 1) >= 1u) {
        return;
    }
    const int32_t kind = *reinterpret_cast<const int32_t *>(0x00794F08u);
    if (kind <= 0) {
        return;
    }
    const uint32_t flag = *reinterpret_cast<const uint32_t *>(0x00794F04u);
    const int32_t iterations = 0xBB8 + (flag != 0 ? 0x41B7 : 0);
    const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8u);
    const uint16_t *const idMap = *reinterpret_cast<const uint16_t *const *>(0x00681E08u);
    const uint16_t *const tileWords = *reinterpret_cast<const uint16_t *const *>(0x00681DFCu);
    const int8_t *spiral = reinterpret_cast<const int8_t *>(0x0066E6EDu);
    for (int32_t i = 0; i < iterations; ++i, spiral += 4) {
        const int32_t nx = x + spiral[-1];
        const int32_t ny = y + spiral[0];
        if (static_cast<uint32_t>(nx) >= width || static_cast<uint32_t>(ny) >= width) {
            continue;
        }
        const uint16_t id = idMap[static_cast<uint32_t>(ny) * width + static_cast<uint32_t>(nx)];
        if (id == 0) {
            continue;
        }
        uint8_t *const obj = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * id);
        if (obj == nullptr || (static_cast<uint32_t>(obj[0x20] >> 4) != player)) {
            continue;
        }
        const uint32_t flags = *reinterpret_cast<const uint32_t *>(obj + 0x14);
        if ((flags & 0x3000000u) == 0) {
            continue;
        }
        if ((flags & 0x2000u) == 0 && obj[0x0A] != 8) {
            continue;
        }
        /* 0x4A9790 (boundary; cdecl, one argument; ret 0) */
        const uint32_t value = ((uint32_t (CC_CDECL *)(void *))0x004A9790u)(obj);
        if (value != *reinterpret_cast<const uint32_t *>(self + 0x4C)) {
            continue;
        }
        const uint32_t pos = *reinterpret_cast<const uint32_t *>(obj + 0x18);
        const uint32_t tileIndex = static_cast<uint32_t>(static_cast<int32_t>(pos) >> 16) * width + (pos & 0xFFFFu);
        const uint8_t *const record = reinterpret_cast<const uint8_t *>(0x009040FCu) + 20u * tileWords[tileIndex];
        if ((*reinterpret_cast<const uint32_t *>(record) & 0xFFFFu) != static_cast<uint32_t>(kind)) {
            continue;
        }
        /* flag 0x200 is set; the value is the id word (+8) in the low half and the high half of the flags */
        const uint32_t flags2 = *reinterpret_cast<const uint32_t *>(obj + 0x14) | 0x200u;
        *reinterpret_cast<uint32_t *>(obj + 0x14) = flags2;
        uint32_t valueWord = (flags2 & 0xFFFF0000u) | *reinterpret_cast<const uint16_t *>(obj + 0x08);
        /* 0x41E3F0 (boundary; thiscall on 0x794C08; end position, count 1, value pointer; ret 0xC; the InsertN of the vector) */
        ((void (CC_THISCALL *)(void *, void *, uint32_t, uint32_t *))0x0041E3F0u)(
            reinterpret_cast<void *>(0x00794C08u), *reinterpret_cast<void *const *>(0x00794C10u), 1u, &valueWord);
        if (obj[0x0A] == 8) {
            return;
        }
        const uint32_t begin2 = *reinterpret_cast<const uint32_t *>(0x00794C0Cu);
        const uint32_t end2 = *reinterpret_cast<const uint32_t *>(0x00794C10u);
        if (begin2 != 0 && ((end2 - begin2) >> 1) >= 100u) {
            return;
        }
    }
}

} // namespace game

void CC_THISCALL S4R_CInputProcessor_SelectSpiralObjects(game::CInputProcessor *self, int32_t x, int32_t y)
{
    self->SelectSpiralObjects(x, y);
}


namespace game {

/* 0x4AED70 (pick; thiscall, x and y stack arguments, ret 8; returns the picked object id or 0). Callers: SelectAtPosition (0x4AC900)
   and UpdateSelectionMode's neighbour (0x4AC6D0), through a pointer. Loop A (count = word 0x66E5C6 + 1 offsets of the spiral table
   at 0x66E6ED) calls 0x442240 for each object of the player with flags 0x6000 inside the map. The candidate list is then built by
   0x4AEBE0 (boundary). A found id is returned after 0x434930 (boundary; a no-op on disk) and the free of the list begin (0x5AFEF6).
   Otherwise loop B (count = word 0x66E5D2 + 1) takes the first id of the map 0x681E08 (or 0x6829A4 when that is zero) that is an object
   of the player with flags 0x6000 or kind 8, failing for kind 1 after index 1.
   The original's SEH frame (scope table 0x5B68F8, try region around the body) is not reproduced: the body does not raise. */
uint32_t CInputProcessor::PickObjectIdAt(int32_t x, int32_t y)
{
    /* the candidate vector of 0x4AEBE0 and 0x442240: SUShortVector layout (+4 begin, +8 end, +0xC capacity) */
    struct Candidates {
        uint32_t unused;
        uint32_t begin;
        uint32_t end;
        uint32_t capacity;
    };
    Candidates cand = {0u, 0u, 0u, 0u};
    const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8u);
    const uint16_t *const idMap = *reinterpret_cast<const uint16_t *const *>(0x00681E08u);
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    const int8_t *spiral = reinterpret_cast<const int8_t *>(0x0066E6EDu);

    const uint32_t countA = static_cast<uint32_t>(*reinterpret_cast<const uint16_t *>(0x0066E5C6u)) + 1u;
    for (uint32_t i = 0; i < countA; ++i, spiral += 4) {
        const int32_t nx = x + spiral[-1];
        const int32_t ny = y + spiral[0];
        if (static_cast<uint32_t>(nx) >= width || static_cast<uint32_t>(ny) >= width) {
            continue;
        }
        const uint16_t id = idMap[static_cast<uint32_t>(ny) * width + static_cast<uint32_t>(nx)];
        if (id == 0) {
            continue;
        }
        uint8_t *const obj = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * id);
        if (static_cast<uint32_t>(obj[0x20] >> 4) != player) {
            continue;
        }
        if ((*reinterpret_cast<const uint32_t *>(obj + 0x14) & 0x6000u) == 0) {
            continue;
        }
        uint32_t idValue = id;
        /* 0x442240 (boundary; thiscall on the candidates; the end value and the id pointer; ret 8; the result is not used) */
        ((void (CC_THISCALL *)(void *, uint32_t, uint32_t *))0x00442240u)(
            reinterpret_cast<void *>(&cand), cand.end, &idValue);
    }

    /* 0x4AEBE0 (boundary; stdcall, the candidates out pointer, x and y; ret 0xC; the ecx argument is ignored) */
    const uint32_t found = ((uint32_t (CC_STDCALL *)(void *, int32_t, int32_t))0x004AEBE0u)(
        reinterpret_cast<void *>(&cand), x, y);
    if (found != 0) {
        /* 0x434930 (boundary; thiscall on the candidates; begin, end; ret 8; a bare ret on disk) */
        ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))0x00434930u)(reinterpret_cast<void *>(&cand), cand.begin, cand.end);
        /* 0x5AFEF6 (boundary; cdecl operator delete of the candidates begin) */
        ((void (CC_CDECL *)(void *))0x005AFEF6u)(reinterpret_cast<void *>(cand.begin));
        return found;
    }

    const uint16_t *const tileIds = *reinterpret_cast<const uint16_t *const *>(0x006829A4u);
    const uint32_t countB = static_cast<uint32_t>(*reinterpret_cast<const uint16_t *>(0x0066E5D2u)) + 1u;
    spiral = reinterpret_cast<const int8_t *>(0x0066E6EDu);
    uint32_t result = 0;
    bool failed = false;
    for (uint32_t i = 0; i < countB && !failed; ++i, spiral += 4) {
        const int32_t nx = x + spiral[-1];
        const int32_t ny = y + spiral[0];
        if (static_cast<uint32_t>(nx) >= width || static_cast<uint32_t>(ny) >= width) {
            continue;
        }
        const uint32_t index = static_cast<uint32_t>(ny) * width + static_cast<uint32_t>(nx);
        const uint16_t id = idMap[index];
        if (id != 0) {
            uint8_t *const obj = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * id);
            if (static_cast<uint32_t>(obj[0x20] >> 4) != player) {
                continue;
            }
            if ((*reinterpret_cast<const uint32_t *>(obj + 0x14) & 0x6000u) == 0 && obj[0x0A] != 8) {
                continue;
            }
            /* test C: a kind 1 object after index 1 fails the whole pick */
            if (obj[0x0A] == 1 && i > 1) {
                failed = true;
                break;
            }
            result = id;
            break;
        }
        const uint16_t tileId = tileIds[index];
        if (tileId == 0) {
            continue;
        }
        uint8_t *const obj = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * tileId);
        if (static_cast<uint32_t>(obj[0x20] >> 4) != player) {
            continue;
        }
        if (obj[0x0A] == 8) {
            result = tileId;
            break;
        }
    }
    /* the exit: the candidates begin is freed (0x5AFEF6); the result is the found id or zero */
    ((void (CC_CDECL *)(void *))0x005AFEF6u)(reinterpret_cast<void *>(cand.begin));
    return failed ? 0u : result;
}

} // namespace game

uint32_t CC_THISCALL S4R_CInputProcessor_PickObjectIdAt(game::CInputProcessor *self, int32_t x, int32_t y)
{
    return self->PickObjectIdAt(x, y);
}


namespace game {

/* 0x4AEBE0 (candidate builder; stdcall-like, out pointer, x and y; ret 0xC; ECX ignored; static, no this).
   The out vector (begin +4, end +8, capacity +0xC: the candidate ids of 0x4AED70) is read: the screen offsets of the query
   point (x, y) are taken once (0x5C1230, static IAT, four stack arguments), then for each id: the object's kind, its
   attribute and its word +0x26 (zero skips) give the image rectangle R0..R3 (0x586860, thiscall on [0xA32A1C]); the object's
   map position (low word x, high word y) gives the screen offsets Q1, Q2 (0x5C1230). The id is accepted when
   C1 - Q1 in [-R2, R0 - R2] and C2 - Q2 in [-R3, R1 - R3] (signed, inclusive). Accepted ids go into a local vector (0x41E3F0,
   InsertN). The result is the accepted id with the largest map y (strict, so the first wins), or zero; the local vector is freed.
   The original SEH try frame (handler 0x5B68D8) is not reproduced; the body does not raise. */
uint32_t CInputProcessor::FindCandidateAt(void *candidatesPtr, int32_t x, int32_t y)
{
    struct Candidates {
        uint32_t unused;
        uint32_t begin;
        uint32_t end;
        uint32_t capacity;
    };
    Candidates *const out = static_cast<Candidates *>(candidatesPtr);
    Candidates local = {0u, 0u, 0u, 0u};
    int32_t c1 = 0;
    int32_t c2 = 0;
    /* 0x5C1230 (IGfxEngine::GetScreenOffsetsByMapIndices, static, stdcall; x, y, int*, int*) */
    ((int32_t (CC_STDCALL *)(int32_t, int32_t, int32_t *, int32_t *))IAT_PTR(0x005C1230))(x, y, &c1, &c2);
    uint32_t bestId = 0;
    int32_t bestY = 0;
    const uint32_t count = (out->end - out->begin) >> 1;
    for (uint32_t i = 0; out->begin != 0 && i < count; ++i) {
        const uint16_t id = reinterpret_cast<const uint16_t *>(out->begin)[i];
        uint8_t *const obj = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * id);
        if (*reinterpret_cast<const uint16_t *>(obj + 0x26) == 0) {
            continue;
        }
        int32_t rect[4] = {0, 0, 0, 0};
        /* 0x586860 (GfxGetImageRect; thiscall on [0xA32A1C]; out, kind, a, b; ret 0x10) */
        ((void (CC_THISCALL *)(void *, int32_t *, uint32_t, uint32_t, uint32_t))0x00586860u)(
            *reinterpret_cast<void *const *>(0x00A32A1Cu), rect, obj[0x0A],
            obj[0x20] & 0x0Fu, *reinterpret_cast<const uint16_t *>(obj + 0x26));
        const uint32_t pos = *reinterpret_cast<const uint32_t *>(obj + 0x18);
        const int32_t mapX = static_cast<int32_t>(pos & 0xFFFFu);
        const int32_t mapY = static_cast<int32_t>(pos) >> 16;
        int32_t q1 = 0;
        int32_t q2 = 0;
        ((int32_t (CC_STDCALL *)(int32_t, int32_t, int32_t *, int32_t *))IAT_PTR(0x005C1230))(mapX, mapY, &q1, &q2);
        const bool accepted = c1 >= q1 - rect[2] && c1 <= q1 + rect[0] - rect[2]
            && c2 >= q2 - rect[3] && c2 <= q2 + rect[1] - rect[3];
        if (!accepted) {
            continue;
        }
        /* 0x41E3F0 (InsertN of the local vector; thiscall; end position, count 1, value pointer into out; ret 0xC) */
        ((void (CC_THISCALL *)(void *, void *, uint32_t, const uint16_t *))0x0041E3F0u)(
            static_cast<void *>(&local), reinterpret_cast<void *>(local.end), 1u,
            reinterpret_cast<const uint16_t *>(out->begin) + i);
    }
    for (uint32_t j = 0; local.begin != 0 && j < ((local.end - local.begin) >> 1); ++j) {
        const uint16_t id = reinterpret_cast<const uint16_t *>(local.begin)[j];
        const int32_t mapY = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(
            *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * id) + 0x18)) >> 16;
        if (mapY > bestY) {
            bestY = mapY;
            bestId = id;
        }
    }
    /* 0x5AFEF6 (operator delete of the local vector begin; cdecl) */
    ((void (CC_CDECL *)(void *))0x005AFEF6u)(reinterpret_cast<void *>(local.begin));
    return bestId;
}

} // namespace game

uint32_t CC_STDCALL S4R_CInputProcessor_FindCandidateAt(void *candidates, int32_t x, int32_t y)
{
    return game::CInputProcessor::FindCandidateAt(candidates, x, y);
}


namespace game {

/* 0x4AD140 (sign of the rest; cdecl, one argument; ret 0): -1 for a negative value, else +1. Reads and writes no globals. */
int32_t CInputProcessor::RestSign(int32_t value)
{
    return value < 0 ? -1 : 1;
}

/* 0x4B0730 (value of the first selected object; cdecl, no arguments; ret 0): zero when the selection vector (0x794C0C begin,
   0x794C10 end, u16 ids) is empty; else the value of the object of the first id (0x738A4C table) through 0x4A9790 (boundary). */
uint32_t CInputProcessor::FirstSelectedValue()
{
    const uint8_t *begin = *reinterpret_cast<uint8_t *const *>(0x00794C0Cu);
    const uint32_t end = *reinterpret_cast<const uint32_t *>(0x00794C10u);
    if (begin == nullptr || ((end - reinterpret_cast<uintptr_t>(begin)) >> 1) == 0u) {
        return 0u;
    }
    const uint16_t id = *reinterpret_cast<const uint16_t *>(begin);
    void *const obj = *reinterpret_cast<void *const *>(0x00738A4Cu + 4u * id);
    /* 0x4A9790 (boundary; cdecl, one argument; ret 0) */
    return ((uint32_t (CC_CDECL *)(void *))0x004A9790u)(obj);
}

} // namespace game

int32_t CC_CDECL S4R_CInputProcessor_RestSign(int32_t value)
{
    return game::CInputProcessor::RestSign(value);
}

uint32_t CC_CDECL S4R_CInputProcessor_FirstSelectedValue()
{
    return game::CInputProcessor::FirstSelectedValue();
}

uint8_t *CC_THISCALL S4R_SparseMap_InsertNode(uint8_t *map, int32_t x, uint32_t row, const uint8_t *value)
{
    return game::InsertSparseNode(map, x, row, *value);
}


namespace game {

/* 0x4AABD0 (event fetch of the CStateGame event ring; thiscall on the CStateGame object, one stack argument: the out buffer (0x20 bytes);
   ret 4; void). The sub-object at +0xB0 is the CRingBuffer_CEvn_Logic; its vtable slot 2 (0x4E7340, take head entry) gives the entry,
   whose fields are copied to the out buffer at the same offsets: +4..+0x17 (dwords), out+0 = the dword at 0x5C10AC (the CEvn_Logic vtable),
   +0x18 dword, +0x1C word, +0x1E and +0x1F bytes. The caller tests the ring (slot 3) first. A null entry is not copied here (the original
   reads from address 0 in that case; the pump calls only after slot 3 is true). */
void CInputProcessor::FetchEvent(void *state, uint8_t *out)
{
    void *const sub = *reinterpret_cast<void *const *>(reinterpret_cast<const uint8_t *>(state) + 0xB0u);
    void *const *vt = *reinterpret_cast<void *const *const *>(sub);
    /* 0x4E7340 (TakeHeadEntry; thiscall, no arguments; ret 0; rebuilt) */
    const uint8_t *entry = ((const uint8_t *(CC_THISCALL *)(void *))vt[2])(sub);
    if (entry == nullptr) {
        return;
    }
    *reinterpret_cast<uint32_t *>(out + 0x04) = *reinterpret_cast<const uint32_t *>(entry + 0x04);
    *reinterpret_cast<uint32_t *>(out + 0x08) = *reinterpret_cast<const uint32_t *>(entry + 0x08);
    *reinterpret_cast<uint32_t *>(out + 0x0C) = *reinterpret_cast<const uint32_t *>(entry + 0x0C);
    *reinterpret_cast<uint32_t *>(out + 0x10) = *reinterpret_cast<const uint32_t *>(entry + 0x10);
    *reinterpret_cast<uint32_t *>(out + 0x14) = *reinterpret_cast<const uint32_t *>(entry + 0x14);
    *reinterpret_cast<uint32_t *>(out + 0x00) = *reinterpret_cast<const uint32_t *>(0x005C10ACu);
    *reinterpret_cast<uint32_t *>(out + 0x18) = *reinterpret_cast<const uint32_t *>(entry + 0x18);
    *reinterpret_cast<uint16_t *>(out + 0x1C) = *reinterpret_cast<const uint16_t *>(entry + 0x1C);
    out[0x1E] = entry[0x1E];
    out[0x1F] = entry[0x1F];
}

} // namespace game

void CC_THISCALL S4R_CStateGame_FetchEvent(void *state, uint8_t *out)
{
    game::CInputProcessor::FetchEvent(state, out);
}


/* the CInputProcessor event list (L = CInputProcessor+8, built by 0x59B810): +0 n buckets (1500), +4 table (16-byte entries: tag, payload,
   key, handler index; empty when the index is -1), +8 tag, +0x14 count, +0x18 the owner (CInputProcessor), +0x10 the sentinel pointer
   (a pointer to a 12-byte sentinel node set by 0x59B810 to point to itself: next +0, prev +4; the nodes are next, prev, record). A record is type and out. The handler table is a block of 84 dwords whose pointer is at the owner +4 (0x4AA680 stores into it). */
namespace game {

static int32_t ListHash(const uint8_t *list, uint32_t tag, int32_t key)
{
    const int32_t n = *reinterpret_cast<const int32_t *>(list);
    const int32_t v = static_cast<int32_t>((static_cast<uint32_t>(key) << 8) + tag);
    return v % n;
}

/* 0x59B9F0: the entry index for the key under the current tag (probes all n slots; -1 when none matches) */
static int32_t ListLookup(uint8_t *list, int32_t key)
{
    const int32_t n = *reinterpret_cast<const int32_t *>(list);
    uint8_t *const table = *reinterpret_cast<uint8_t *const *>(list + 4);
    const uint32_t tag = *reinterpret_cast<const uint32_t *>(list + 8);
    int32_t idx = ListHash(list, tag, key);
    for (int32_t i = 0; i < n; ++i) {
        const uint8_t *e = table + 16 * idx;
        if (*reinterpret_cast<const uint32_t *>(e) == tag && *reinterpret_cast<const int32_t *>(e + 8) == key) {
            return idx;
        }
        idx = idx + 1 == n ? 0 : idx + 1;
    }
    return -1;
}

/* 0x59B990: the first free entry (index -1) from the hash of tag and key; -1 when the table is full */
static int32_t ListFindFree(uint8_t *list, uint32_t tag, int32_t key)
{
    const int32_t n = *reinterpret_cast<const int32_t *>(list);
    uint8_t *const table = *reinterpret_cast<uint8_t *const *>(list + 4);
    int32_t idx = ListHash(list, tag, key);
    for (int32_t i = 0; i < n; ++i) {
        if (*reinterpret_cast<const int32_t *>(table + 16 * idx + 0xC) == -1) {
            return idx;
        }
        idx = idx + 1 == n ? 0 : idx + 1;
    }
    return -1;
}

/* 0x59BA60: insert (tag, payload, key, handler index) at the free entry; nothing happens when the table is full (no duplicate check) */
static void ListInsert(uint8_t *list, uint32_t tag, uint32_t payload, int32_t key, uint32_t index)
{
    const int32_t slot = ListFindFree(list, tag, key);
    if (slot < 0) {
        return;
    }
    uint8_t *const e = *reinterpret_cast<uint8_t *const *>(list + 4) + 16 * slot;
    *reinterpret_cast<uint32_t *>(e + 0) = tag;
    *reinterpret_cast<uint32_t *>(e + 4) = payload;
    *reinterpret_cast<int32_t *>(e + 8) = key;
    *reinterpret_cast<uint32_t *>(e + 0xC) = index;
}

/* 0x59B920: append a record (type, out) at the tail: record = new(8), node = new(0xC) (no null check, as the original); nothing when
   the record gives none. */
static void ListAppend(uint8_t *list, uint32_t type, uint32_t out)
{
    uint8_t *const record = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(
        ((uint32_t (CC_CDECL *)(uint32_t))0x005B0242u)(8u)));
    if (record == nullptr) {
        return;
    }
    *reinterpret_cast<uint32_t *>(record + 0) = type;
    *reinterpret_cast<uint32_t *>(record + 4) = out;
    uint8_t *const node = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(
        ((uint32_t (CC_CDECL *)(uint32_t))0x005B0242u)(0xCu)));
    uint8_t *const sentinel = *reinterpret_cast<uint8_t *const *>(list + 0x10);
    uint8_t *const oldTail = *reinterpret_cast<uint8_t *const *>(sentinel + 4);
    *reinterpret_cast<uint8_t **>(node + 0) = sentinel;
    *reinterpret_cast<uint8_t **>(node + 4) = oldTail;
    *reinterpret_cast<uint8_t **>(sentinel + 4) = node;
    *reinterpret_cast<uint8_t **>(oldTail + 0) = node;
    *reinterpret_cast<uint8_t **>(node + 8) = record;
    *reinterpret_cast<int32_t *>(list + 0x14) += 1;
}

/* 0x59BAB0: append (type, out), then drain the list: each head record is dispatched through the table (found and not -1) or table
   entry 0 (the error text); the tag becomes the payload of the entry used; the node and record are freed. Returns the low byte of
   the last handler result, zero for an empty list. The loop stops at an empty list (the original reads the sentinel record there,
   which only matters when the record allocation failed). */
static uint32_t ListDispatch(uint8_t *list, uint32_t type, uint32_t out)
{
    ListAppend(list, type, out);
    uint8_t *const owner = *reinterpret_cast<uint8_t *const *>(list + 0x18);
    uint8_t *const sentinel = *reinterpret_cast<uint8_t *const *>(list + 0x10);
    uint32_t result = 0;
    for (;;) {
        if (*reinterpret_cast<const int32_t *>(list + 0x14) == 0) {
            break;
        }
        uint8_t *const head = *reinterpret_cast<uint8_t *const *>(sentinel + 0);
        uint8_t *const rec = *reinterpret_cast<uint8_t *const *>(head + 8);
        if (rec == nullptr) {
            break;
        }
        const uint32_t key = *reinterpret_cast<const uint32_t *>(rec + 0);
        const int32_t idx = ListLookup(list, static_cast<int32_t>(key));
        uint32_t r;
        if (idx < 0 || *reinterpret_cast<const int32_t *>(*reinterpret_cast<uint8_t *const *>(list + 4) + 16 * idx + 0xC) == -1) {
            /* table entry 0: the error handler (0x4AAC60) */
            void *const handler = *reinterpret_cast<void *const *>(*reinterpret_cast<uint8_t *const *>(owner + 4));
            r = ((uint32_t (CC_THISCALL *)(void *, uint32_t))handler)(owner, key);
        } else {
            uint8_t *const e = *reinterpret_cast<uint8_t *const *>(list + 4) + 16 * idx;
            const int32_t handlerIndex = *reinterpret_cast<const int32_t *>(e + 0xC);
            void *const handler = *reinterpret_cast<void *const *>(*reinterpret_cast<uint8_t *const *>(owner + 4) + 4 * handlerIndex);
            r = ((uint32_t (CC_THISCALL *)(void *, uint32_t))handler)(owner, *reinterpret_cast<const uint32_t *>(rec + 4));
            *reinterpret_cast<uint32_t *>(list + 8) = *reinterpret_cast<const uint32_t *>(e + 4);
        }
        result = r & 0xFFu;
        /* unlink the head node, delete it and its record */
        uint8_t *const next = *reinterpret_cast<uint8_t *const *>(head + 0);
        uint8_t *const prev = *reinterpret_cast<uint8_t *const *>(head + 4);
        *reinterpret_cast<uint8_t **>(prev + 0) = next;
        *reinterpret_cast<uint8_t **>(next + 4) = prev;
        ((void (CC_CDECL *)(void *))0x005AFEF6u)(head);
        *reinterpret_cast<int32_t *>(list + 0x14) -= 1;
        ((void (CC_CDECL *)(void *))0x005AFEF6u)(rec);
    }
    return result;
}

} // namespace game

void CC_THISCALL S4R_ListAppend(void *list, uint32_t type, uint32_t out)
{
    game::ListAppend(static_cast<uint8_t *>(list), type, out);
}

int32_t CC_THISCALL S4R_ListLookup(void *list, int32_t key)
{
    return game::ListLookup(static_cast<uint8_t *>(list), key);
}

void CC_THISCALL S4R_ListInsert(void *list, uint32_t tag, uint32_t payload, int32_t key, uint32_t index)
{
    game::ListInsert(static_cast<uint8_t *>(list), tag, payload, key, index);
}

uint32_t CC_THISCALL S4R_ListDispatch(void *list, uint32_t type, uint32_t out)
{
    return game::ListDispatch(static_cast<uint8_t *>(list), type, out);
}


namespace game {

/* the 148 inserts of the event list builder (0x4A99F0, in call order): tag, payload, key, handler index; checked against the
   disassembly (the four pushes before each call to 0x59BA60) */
static const uint32_t kEventListRows[148][4] = {
    {0, 0, 0x191, 1},
    {0, 0, 0x1e0, 0},
    {0, 0, 0x192, 0x11},
    {0, 1, 0x1dd, 0x1c},
    {0, 1, 0x1de, 0x1b},
    {0, 1, 0x1aa, 0x1d},
    {0, 1, 0x198, 0xc},
    {0, 1, 0x1e6, 0xd},
    {0, 1, 0x1ab, 0xe},
    {0, 1, 0x1e4, 3},
    {0, 0, 0x1e2, 0x14},
    {0, 0, 0x1b4, 0x38},
    {0, 0, 0x1ac, 0x10},
    {0, 4, 0x1b5, 4},
    {0, 0, 0x1b6, 0xf},
    {0, 0, 0x1ad, 0x2c},
    {0, 0, 0x1ae, 0x2d},
    {0, 0, 0x1af, 0x2e},
    {0, 0, 0x1e5, 0x2f},
    {0, 1, 0x1b9, 0x30},
    {1, 1, 0x1b9, 0x30},
    {0, 0, 0x1ba, 0x31},
    {0, 0, 0x1e1, 0x4b},
    {0, 1, 0x1d8, 0x1e},
    {0, 1, 0x1d9, 0x21},
    {0, 0, 0x1b0, 0x32},
    {0, 0, 0x1b1, 0x33},
    {0, 0, 0x1b2, 0x34},
    {0, 0, 0x1bd, 0x36},
    {0, 0, 0x1be, 0x35},
    {0, 0, 0x1b3, 0x37},
    {0, 0, 0x1ca, 0x41},
    {0, 0, 0x1b8, 0x4a},
    {0, 0xa, 0x1e7, 0x53},
    {1, 0, 0x191, 1},
    {1, 1, 0x1dd, 0x1c},
    {1, 1, 0x1de, 0x1b},
    {1, 1, 0x1aa, 0x1d},
    {1, 1, 0x1e1, 0x4b},
    {1, 1, 0x1e0, 0x22},
    {1, 1, 0x19f, 0x28},
    {1, 1, 0x1a7, 0x29},
    {1, 1, 0x1d6, 0x20},
    {1, 1, 0x1d8, 0x1e},
    {1, 1, 0x1d9, 0x21},
    {1, 1, 0x1d7, 0x1f},
    {1, 1, 0x19b, 0x23},
    {1, 1, 0x19c, 0x24},
    {1, 9, 0x19e, 0x25},
    {9, 1, 0x191, 1},
    {9, 1, 0x1e0, 1},
    {9, 0, 0x192, 0x11},
    {9, 9, 0x1dd, 0x26},
    {1, 1, 0x1a6, 0x27},
    {1, 1, 0x1b3, 0x37},
    {1, 1, 0x1c0, 0x51},
    {1, 0, 0x192, 0x11},
    {1, 4, 0x1b5, 4},
    {1, 3, 0x193, 6},
    {1, 1, 0x194, 8},
    {1, 1, 0x195, 9},
    {1, 1, 0x196, 0xa},
    {1, 1, 0x197, 0xb},
    {1, 1, 0x198, 0xc},
    {1, 1, 0x1e6, 0xd},
    {1, 1, 0x1ab, 0xe},
    {1, 1, 0x1cd, 0x44},
    {1, 1, 0x1ce, 0x45},
    {1, 1, 0x1cf, 0x46},
    {1, 1, 0x1d0, 0x47},
    {1, 1, 0x1d4, 0x48},
    {1, 1, 0x1d5, 0x49},
    {1, 1, 0x1bf, 0x52},
    {1, 7, 0x199, 0x15},
    {1, 1, 0x1d1, 0x17},
    {1, 1, 0x1d2, 0x18},
    {1, 1, 0x1d3, 0x19},
    {1, 1, 0x1e3, 0x1a},
    {1, 1, 0x1bb, 0x12},
    {1, 1, 0x1bc, 0x13},
    {1, 8, 0x1c1, 0x39},
    {1, 1, 0x1c2, 0x3a},
    {1, 1, 0x1c3, 0x3b},
    {1, 1, 0x1c4, 0x3c},
    {1, 1, 0x1c5, 0x3d},
    {1, 1, 0x1c7, 0x3e},
    {1, 1, 0x1c8, 0x3f},
    {1, 1, 0x1c9, 0x40},
    {1, 1, 0x1cb, 0x42},
    {1, 1, 0x1cc, 0x43},
    {1, 1, 0x1a3, 0x4c},
    {1, 1, 0x1a5, 0x4d},
    {1, 1, 0x1a4, 0x4e},
    {1, 1, 0x1a1, 0x4f},
    {1, 1, 0x1a2, 0x50},
    {1, 0xa, 0x1e7, 0x53},
    {4, 0, 0x191, 1},
    {4, 0, 0x1e0, 1},
    {4, 0, 0x192, 0x11},
    {4, 0, 0x1ac, 0x10},
    {4, 1, 0x1de, 0x1b},
    {4, 4, 0x1b5, 4},
    {4, 4, 0x1dd, 5},
    {4, 4, 0x1b6, 0xf},
    {4, 0, 0x1ca, 0x41},
    {4, 0xa, 0x1e7, 0x53},
    {3, 1, 0x191, 1},
    {3, 1, 0x1e0, 1},
    {3, 0, 0x192, 0x11},
    {3, 1, 0x1de, 0x1b},
    {3, 3, 0x1dd, 7},
    {3, 1, 0x198, 1},
    {3, 1, 0x194, 1},
    {3, 1, 0x193, 1},
    {3, 1, 0x196, 1},
    {3, 1, 0x1c1, 1},
    {3, 1, 0x1c2, 1},
    {3, 1, 0x1c3, 1},
    {3, 1, 0x1c4, 1},
    {3, 1, 0x1c5, 1},
    {3, 1, 0x1c7, 1},
    {3, 1, 0x1c8, 1},
    {3, 1, 0x1c9, 1},
    {3, 1, 0x1cb, 1},
    {3, 0xa, 0x1e7, 0x53},
    {7, 1, 0x191, 1},
    {7, 1, 0x1e0, 1},
    {7, 0, 0x192, 0x11},
    {7, 7, 0x1dd, 0x16},
    {7, 0xa, 0x1e7, 0x53},
    {1, 8, 0x1da, 0x2a},
    {8, 8, 0x1da, 0x2a},
    {8, 8, 0x1e0, 0x2b},
    {8, 0, 0x192, 0x11},
    {8, 1, 0x1dd, 0x1c},
    {8, 0, 0x191, 1},
    {8, 1, 0x1cc, 1},
    {8, 1, 0x1de, 0x1b},
    {8, 8, 0x1d6, 0x20},
    {8, 8, 0x1d8, 0x1e},
    {8, 8, 0x1d9, 0x21},
    {8, 1, 0x19b, 0x23},
    {8, 1, 0x19c, 0x24},
    {8, 9, 0x19e, 0x25},
    {8, 1, 0x19f, 0x28},
    {8, 0xa, 0x1e7, 0x53},
    {0xa, 1, 0x1dd, 0x54},
    {0xa, 1, 0x1e0, 1},
};

/* 0x59B810 (event list constructor; thiscall on the new block (the list), stdcall-like stack arguments owner, n, tag; ret 0xC; returns the
   list): n buckets at +0 (the low byte of n at +0xC), the table of n 16-byte entries at +4 set to all -1, the tag at +8, the sentinel at
   +0x10 (a 12-byte node pointing to itself), the count zero, the owner at +0x18. The sentinel pointer is set before the table exists. */
static uint8_t *ListConstruct(uint8_t *list, uint8_t *owner, uint32_t n, uint32_t tag)
{
    *reinterpret_cast<uint32_t *>(list + 0x00) = n;
    *reinterpret_cast<uint8_t **>(list + 0x04) = nullptr;
    *reinterpret_cast<uint32_t *>(list + 0x08) = tag;
    *reinterpret_cast<uint8_t *>(list + 0x0C) = static_cast<uint8_t>(n);
    uint8_t *const sentinel = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(
        ((uint32_t (CC_CDECL *)(uint32_t))0x005B0242u)(0xCu)));
    *reinterpret_cast<uint8_t **>(sentinel + 0) = sentinel;
    *reinterpret_cast<uint8_t **>(sentinel + 4) = sentinel;
    *reinterpret_cast<uint8_t **>(list + 0x10) = sentinel;
    *reinterpret_cast<uint32_t *>(list + 0x14) = 0u;
    *reinterpret_cast<uint8_t **>(list + 0x18) = owner;
    const uint32_t bytes = n * 16u;
    uint8_t *const table = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(
        ((uint32_t (CC_CDECL *)(uint32_t))0x005B0242u)(bytes)));
    *reinterpret_cast<uint8_t **>(list + 0x04) = table;
    for (uint32_t i = 0; i < bytes; ++i) {
        table[i] = 0xFFu;
    }
    return list;
}

/* 0x59B8B0 (event list clear; thiscall on the list; ret 0): the table (+4) is freed (the pointer stays); every node of the ring is
   unlinked and freed (the records are not freed, as in the original); the sentinel is freed and its pointer and the count are zeroed. */
static void ListClear(uint8_t *list)
{
    uint8_t *const table = *reinterpret_cast<uint8_t *const *>(list + 0x04);
    if (table != nullptr) {
        ((void (CC_CDECL *)(void *))0x005AFEF6u)(table);
    }
    uint8_t *const sentinel = *reinterpret_cast<uint8_t *const *>(list + 0x10);
    uint8_t *node = *reinterpret_cast<uint8_t *const *>(sentinel + 0);
    while (node != sentinel) {
        uint8_t *const next = *reinterpret_cast<uint8_t *const *>(node + 0);
        uint8_t *const prev = *reinterpret_cast<uint8_t *const *>(node + 4);
        *reinterpret_cast<uint8_t **>(prev + 0) = next;
        *reinterpret_cast<uint8_t **>(next + 4) = prev;
        ((void (CC_CDECL *)(void *))0x005AFEF6u)(node);
        *reinterpret_cast<int32_t *>(list + 0x14) -= 1;
        node = next;
    }
    ((void (CC_CDECL *)(void *))0x005AFEF6u)(sentinel);
    *reinterpret_cast<uint8_t **>(list + 0x10) = nullptr;
    *reinterpret_cast<uint32_t *>(list + 0x14) = 0u;
}

/* 0x4A99F0 (event list builder; thiscall on the CInputProcessor, no arguments; ret 0): the list object is new(0x1C), built by 0x59B810
   (boundary; thiscall on the new block with this, 0x5DC, 0; ret 0xC), stored at +8, then the 148 inserts (0x59BA60, here ListInsert).
   A null allocation leaves +8 unset and builds nothing (the original would write through null). The SEH frame of the original
   (handler 0x5B635B) is not reproduced; the body does not raise. */
void CInputProcessor::BuildEventList()
{
    uint8_t *const block = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(
        ((uint32_t (CC_CDECL *)(uint32_t))0x005B0242u)(0x1Cu)));
    if (block == nullptr) {
        return;
    }
    ListConstruct(block, reinterpret_cast<uint8_t *>(this), 0x5DCu, 0u);
    *reinterpret_cast<uint8_t **>(reinterpret_cast<uint8_t *>(this) + 8) = block;
    for (const auto &row : kEventListRows) {
        ListInsert(block, row[0], row[1], static_cast<int32_t>(row[2]), row[3]);
    }
}

} // namespace game

void CC_THISCALL S4R_CInputProcessor_BuildEventList(game::CInputProcessor *self)
{
    self->BuildEventList();
}

uint8_t *CC_THISCALL S4R_ListConstruct(void *list, uint8_t *owner, uint32_t n, uint32_t tag)
{
    return game::ListConstruct(static_cast<uint8_t *>(list), owner, n, tag);
}

void CC_THISCALL S4R_ListClear(void *list)
{
    game::ListClear(static_cast<uint8_t *>(list));
}

/* 0x59B990 (free-slot probe of the list; thiscall on the list, tag and key; ret 8; the index or -1 when full) */
int32_t CC_THISCALL S4R_ListFindFree(void *list, uint32_t tag, int32_t key)
{
    return game::ListFindFree(static_cast<uint8_t *>(list), tag, key);
}

/* 0x59BB90 (forwarder to the list append; stdcall with two arguments, ret 8, the list is the caller's ecx; the thunk takes the list as
   its thiscall first argument, which the callee ignores for stdcall, so the calling code is the same) */
void CC_THISCALL S4R_ListForward(void *list, uint32_t first, uint32_t second)
{
    game::ListAppend(static_cast<uint8_t *>(list), first, second);
}

namespace game {

/* 0x4A9790 (object value; cdecl, one argument (the object), ret 0): zero for a null object; else the value of the object through 0x4A9710
   (boundary; cdecl; kind byte at +0xA, word at +0xC, flags at +0x14 and 0xF). */
uint32_t CInputProcessor::ObjectValue(const uint8_t *obj)
{
    if (obj == nullptr) {
        return 0u;
    }
    const uint32_t kind = obj[0x0A];
    const uint32_t word = *reinterpret_cast<const uint16_t *>(obj + 0x0C);
    const uint32_t flags = *reinterpret_cast<const uint32_t *>(obj + 0x14) & 0x0Fu;
    /* 0x4A9710 (boundary; cdecl; kind, word, flags; ret 0) */
    return ((uint32_t (CC_CDECL *)(uint32_t, uint32_t, uint32_t))0x004A9710u)(kind, word, flags);
}

} // namespace game

uint32_t CC_CDECL S4R_CInputProcessor_ObjectValue(const uint8_t *obj)
{
    return game::CInputProcessor::ObjectValue(obj);
}

namespace game {

/* 0x4A97C0 (object value of an id; cdecl, one argument (the id), ret 0): zero for an id of zero or less; else the value of the object of
   the id (table 0x738A4C) through ObjectValue (0x4A9790). */
uint32_t CInputProcessor::ObjectValueOfId(int32_t id)
{
    if (id <= 0) {
        return 0u;
    }
    uint8_t *const obj = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * static_cast<uint32_t>(id));
    return ObjectValue(obj);
}

} // namespace game

uint32_t CC_CDECL S4R_CInputProcessor_ObjectValueOfId(int32_t id)
{
    return game::CInputProcessor::ObjectValueOfId(id);
}

/* 0x4268D0 (entity forwarder to 0x41E0B0; cdecl with three arguments (first, second, id), ret 0): the object of the id (table 0x738A4C)
   is the target; ecx is its field at +0x58 and the callee takes the two arguments (first, then second) on the stack; returns the callee's
   value. No null check (the original reads the table entry at once). */
uint32_t CC_CDECL S4R_CInputProcessor_ForwardToObject41E0B0(uint32_t first, uint32_t second, uint32_t id)
{
    uint8_t *const obj = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * id);
    const uint32_t self = *reinterpret_cast<const uint32_t *>(obj + 0x58);
    return ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t, uint32_t))0x0041E0B0u)(self, first, second);
}

/* 0x4268F0 (entity forwarder to 0x436E20; same shape as 0x4268D0 with the callee at 0x436E20) */
uint32_t CC_CDECL S4R_CInputProcessor_ForwardToObject436E20(uint32_t first, uint32_t second, uint32_t id)
{
    uint8_t *const obj = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * id);
    const uint32_t self = *reinterpret_cast<const uint32_t *>(obj + 0x58);
    return ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t, uint32_t))0x00436E20u)(self, first, second);
}

/* 0x426910 (entity forwarder to 0x436FF0; same shape as 0x4268D0; cdecl with three arguments (first, second, id), ret 0) */
uint32_t CC_CDECL S4R_CInputProcessor_ForwardToObject436FF0(uint32_t first, uint32_t second, uint32_t id)
{
    uint8_t *const obj = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * id);
    const uint32_t self = *reinterpret_cast<const uint32_t *>(obj + 0x58);
    return ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t, uint32_t))0x00436FF0u)(self, first, second);
}

/* 0x426930 (entity forwarder to 0x43D720; same shape; cdecl with three arguments, ret 0) */
uint32_t CC_CDECL S4R_CInputProcessor_ForwardToObject43D720(uint32_t first, uint32_t second, uint32_t id)
{
    uint8_t *const obj = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * id);
    const uint32_t self = *reinterpret_cast<const uint32_t *>(obj + 0x58);
    return ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t, uint32_t))0x0043D720u)(self, first, second);
}

/* 0x426950 (entity forwarder to 0x43D5E0; same shape; cdecl with three arguments, ret 0) */
uint32_t CC_CDECL S4R_CInputProcessor_ForwardToObject43D5E0(uint32_t first, uint32_t second, uint32_t id)
{
    uint8_t *const obj = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * id);
    const uint32_t self = *reinterpret_cast<const uint32_t *>(obj + 0x58);
    return ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t, uint32_t))0x0043D5E0u)(self, first, second);
}

/* 0x426970 (entity forwarder to 0x43A630; same shape as 0x4268D0; cdecl with three arguments (first, second, id), ret 0) */
uint32_t CC_CDECL S4R_CInputProcessor_ForwardToObject43A630(uint32_t first, uint32_t second, uint32_t id)
{
    uint8_t *const obj = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * id);
    const uint32_t self = *reinterpret_cast<const uint32_t *>(obj + 0x58);
    return ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t, uint32_t))0x0043A630u)(self, first, second);
}

/* 0x475090 (fixed-object forwarder to 0x4749F0; cdecl with three arguments (first, second, third), ret 0; ecx is the global 0x733B00;
   the callee takes the three arguments on the stack and returns its value) */
uint32_t CC_CDECL S4R_CInputProcessor_ForwardFixed4749F0(uint32_t first, uint32_t second, uint32_t third)
{
    return ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t, uint32_t, uint32_t))0x004749F0u)(0x00733B00u, first, second, third);
}

/* 0x4750B0 (fixed-object forwarder to 0x474B50; same shape as 0x475090 with the callee at 0x474B50) */
uint32_t CC_CDECL S4R_CInputProcessor_ForwardFixed474B50(uint32_t first, uint32_t second, uint32_t third)
{
    return ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t, uint32_t, uint32_t))0x00474B50u)(0x00733B00u, first, second, third);
}

/* 0x426AB0 (entity forwarder to 0x443A40; cdecl with three arguments (first, second, id), ret 0; the first argument is not used: the
   callee's first argument is the constant 0x7945C0 and its second is the caller's second argument; ecx is the field +0x58 of the id's object) */
uint32_t CC_CDECL S4R_CInputProcessor_ForwardConstant443A40(uint32_t first, uint32_t second, uint32_t id)
{
    (void)first;
    uint8_t *const obj = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * id);
    const uint32_t self = *reinterpret_cast<const uint32_t *>(obj + 0x58);
    return ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t, uint32_t))0x00443A40u)(self, 0x007945C0u, second);
}

/* 0x4B2080 (leaf, thiscall with ecx as the object, no stack arguments, ret 0; the owner is not named: a helper of an object of nine flag
   bytes at +0x1C..+0x24, the result is their OR in al). The port returns the OR as a 32-bit value (the original keeps the upper bits of
   eax; callers that read al are unaffected). */
uint32_t CC_THISCALL S4R_FlagOr1C24(uint8_t *self)
{
    uint8_t result = 0u;
    for (unsigned i = 0; i < 9u; ++i) {
        result = static_cast<uint8_t>(result | self[0x1Cu + i]);
    }
    return result;
}

/* 0x4B16D0 (table forwarder to 0x4B2080; stdcall with one argument (the index), ret 4; ecx is the table 0x794F24 element of the index) */
uint32_t CC_STDCALL S4R_TableFlagOr1C24(uint32_t index)
{
    uint32_t *const table = *reinterpret_cast<uint32_t *const *>(0x00794F24u);
    return ((uint32_t (CC_THISCALL *)(uint32_t))0x004B2080u)(table[index]);
}

/* 0x4A9710 (value of an info triple; cdecl, three arguments (a1, a2, selector), ret 0; no globals, no calls).
   a1 == 8 gives 0x10000. Otherwise the selector (unsigned, 0..11) selects through a jump table at 0x4A9758:
   0 -> 0; 1..5 -> 0x30000 + selector; 6 -> 0x30000; 7 -> (a2 + 0x200) << 8; 8..9 -> 0x40000; 10..11 -> 0x50000; above 11 -> 0. */
uint32_t CC_CDECL S4R_CInputProcessor_InfoValue(uint32_t a1, uint32_t a2, uint32_t selector)
{
    if (a1 == 8u) {
        return 0x10000u;
    }
    if (selector > 11u) {
        return 0u;
    }
    switch (selector) {
    case 0u:
        return 0u;
    case 1u: case 2u: case 3u: case 4u: case 5u:
        return 0x30000u + selector;
    case 6u:
        return 0x30000u;
    case 7u:
        return (a2 + 0x200u) << 8;
    case 8u: case 9u:
        return 0x40000u;
    default: /* 10, 11 */
        return 0x50000u;
    }
}

/* 0x4B1BF0 (node lookup; thiscall with ecx = the container (a list head pointer block), one stack argument (obj), ret 4; no calls).
   Zero for a null obj. The kind word at obj+0xC selects the list: 0x20 uses the head at container+4, 0x21 uses the head at container+0x10;
   any other kind gives 0. The list is circular (next at +0 of each node, key dword at +8); the first node whose key equals the word at
   obj+8 gives node+8; otherwise 0. */
uint32_t CC_THISCALL S4R_NodeLookup4B1BF0(uint8_t *container, uint8_t *obj)
{
    if (obj == nullptr) {
        return 0u;
    }
    const uint32_t kind = *reinterpret_cast<const uint16_t *>(obj + 0x0C);
    uint8_t *head = nullptr;
    if (kind == 0x20u) {
        head = *reinterpret_cast<uint8_t *const *>(container + 4);
    } else if (kind == 0x21u) {
        head = *reinterpret_cast<uint8_t *const *>(container + 0x10);
    } else {
        return 0u;
    }
    const uint32_t key = *reinterpret_cast<const uint16_t *>(obj + 0x08);
    uint8_t *node = *reinterpret_cast<uint8_t *const *>(head);
    while (node != head) {
        if (*reinterpret_cast<const uint32_t *>(node + 8) == key) {
            return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(node + 8));
        }
        node = *reinterpret_cast<uint8_t *const *>(node);
    }
    return 0u;
}

/* 0x458000 (cdecl, no arguments, ret 0; returns eax): the object index of the local player at the cursor's tile. The projection
   0x4CA970 on the object at 0xA32A04 gives x and y. For each of the 100 ring offsets at 0x66E6ED (dx at -1, dy at 0; 4-byte stride)
   the cell (x + dx, y + dy) is tested against the map width at 0x6829A8 (unsigned, both coordinates). The tile word of the grid at
   0x681DFC gives a record of 20 bytes at 0x9040FC; its high word is the object index (0 = none), which becomes the result so far.
   The first index whose object (0x7798A4[index]) has owner byte +0x12 equal to the dword at 0x7D2080 is returned. Otherwise the
   result so far is returned: it is left as it was for out-of-map cells. */
static uint32_t FindOwnedObjectAtCursor458000(void)
{
    int32_t x = 0;
    int32_t y = 0;
    S4R_CStateGame_DividedPoint4CA970(*reinterpret_cast<uint8_t *const *>(0x00A32A04u), &x, &y);
    const uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8u);
    const uint16_t *grid = *reinterpret_cast<const uint16_t *const *>(0x00681DFCu);
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    uint32_t index = 0;
    for (const int8_t *offset = reinterpret_cast<const int8_t *>(0x0066E6EDu);
         offset < reinterpret_cast<const int8_t *>(0x0066E87Du); offset += 4) {
        const int32_t cx = x + offset[-1];
        const int32_t cy = y + offset[0];
        if (static_cast<uint32_t>(cx) >= width || static_cast<uint32_t>(cy) >= width) {
            continue;
        }
        const uint32_t cell = width * static_cast<uint32_t>(cy) + static_cast<uint32_t>(cx);
        const uint32_t record = grid[cell];
        index = *reinterpret_cast<const uint32_t *>(0x009040FCu + 20u * record) >> 16;
        if (index == 0) {
            continue;
        }
        const uint8_t *owner = *reinterpret_cast<const uint8_t *const *>(0x007798A4u + 4u * index);
        if (static_cast<uint32_t>(owner[0x12]) == player) {
            return index;
        }
    }
    return index;
}

uint32_t CC_CDECL S4R_FindOwnedObjectAtCursor458000(void)
{
    const uint32_t result = FindOwnedObjectAtCursor458000();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4CA970 (thiscall: ecx = the object, two stack out-pointers, ret 8; no calls). x = field +0x34 / (field +0x3C >> 16); y = field +0x38 /
   (field +0x3C >> 17); *out1 = x (stored first), *out2 = y, then *out1 = x + (y - sign(y)) / 2 (sign by the cdq value). Each divide is
   signed (idiv); a zero divisor raises the same divide exception as the original. */
void CC_THISCALL S4R_CStateGame_DividedPoint4CA970(uint8_t *self, int32_t *out1, int32_t *out2)
{
    const int32_t a = *reinterpret_cast<const int32_t *>(self + 0x34);
    const int32_t b = *reinterpret_cast<const int32_t *>(self + 0x38);
    const int32_t scale = *reinterpret_cast<const int32_t *>(self + 0x3C);
    const int32_t x = a / (scale >> 16);
    *out1 = x;
    const int32_t y = b / (scale >> 17);
    *out2 = y;
    *out1 = *out1 + ((y - (y >> 31)) >> 1);
}

namespace {

/* one 8-byte element (two dwords), as the msvc6 vector of 8-byte elements stores it */
inline void CopyElement8(uint8_t *dst, const uint8_t *src)
{
    const uint32_t lo = *reinterpret_cast<const uint32_t *>(src);
    const uint32_t hi = *reinterpret_cast<const uint32_t *>(src + 4);
    *reinterpret_cast<uint32_t *>(dst) = lo;
    *reinterpret_cast<uint32_t *>(dst + 4) = hi;
}

inline uint8_t *&VectorField(uint8_t *vec, uint32_t offset)
{
    return *reinterpret_cast<uint8_t **>(vec + offset);
}

} // namespace

/* 0x4B2370 (msvc6-style vector insert of count copies of one 8-byte value at pos; thiscall with ecx = the vector (begin +4, end +8,
   capacity end +0xC), stack pos, count, value pointer; ret 0xC). The value is re-read from memory on every copy, as in the original.
   Paths: in place with free >= count; in place with tail (end - pos) >= count (the tail is moved up, then the count copies go in at pos;
   returns pos + 8 count); in place with tail < count (the tail is copied to pos + 8 count, then the rest of the copies at end and pos);
   otherwise reallocation: new size = size + max(size, count), copy [begin, pos), count copies, copy [pos, end), free the old begin,
   then begin = block, end = block + 8 (size + count), capacity = block + 8 newsize; returns the new end. The allocation is not checked
   (as in the original); a null block skips the copies. Returns eax as the original does on each path (new end, pos + 8 count, or the
   old end for count zero). */
uint32_t CC_THISCALL S4R_Vector8InsertN(uint8_t *vec, uint8_t *pos, uint32_t count, const uint8_t *value)
{
    uint8_t *&vBegin = VectorField(vec, 4);
    uint8_t *&vEnd = VectorField(vec, 8);
    uint8_t *&vCap = VectorField(vec, 0x0C);
    const uint32_t n = count;

    const uint32_t freeCount = static_cast<uint32_t>(static_cast<int32_t>(reinterpret_cast<uintptr_t>(vCap) - reinterpret_cast<uintptr_t>(vEnd)) >> 3);
    if (freeCount >= n) {
        /* in place */
        const uint32_t tail = static_cast<uint32_t>(static_cast<int32_t>(reinterpret_cast<uintptr_t>(vEnd) - reinterpret_cast<uintptr_t>(pos)) >> 3);
        if (tail < n) {
            /* copy [pos, end) up by n elements, then fill n - tail at end and tail at pos */
            uint8_t *oldEnd = vEnd;
            uint8_t *src = pos;
            uint8_t *dst = pos + 8u * n;
            if (src != oldEnd) {
                do {
                    if (dst != nullptr) {
                        CopyElement8(dst, src);
                    }
                    src += 8;
                    dst += 8;
                } while (src != oldEnd);
            }
            uint8_t *e = oldEnd;
            for (uint32_t k = n - tail; k != 0; --k) {
                if (e != nullptr) {
                    CopyElement8(e, value);
                }
                e += 8;
            }
            uint8_t *p = pos;
            while (p != oldEnd) {
                CopyElement8(p, value);
                p += 8;
            }
            vEnd = oldEnd + 8u * n;
            return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(vEnd));
        }
        /* tail >= n: move the last n elements up, shift [pos, end - 8n) up, then fill n copies at pos */
        if (n == 0) {
            return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(vEnd));
        }
        uint8_t *oldEnd = vEnd;
        const uint32_t bytes = 8u * n;
        uint8_t *src = oldEnd - bytes;
        uint8_t *dst = oldEnd;
        do {
            if (dst != nullptr) {
                CopyElement8(dst, src);
            }
            src += 8;
            dst += 8;
        } while (src != oldEnd);
        uint8_t *s = oldEnd - bytes;
        uint8_t *d = oldEnd;
        if (s != pos) {
            do {
                s -= 8;
                d -= 8;
                CopyElement8(d, s);
            } while (s != pos);
        }
        uint8_t *e = pos;
        const uint8_t *const fillEnd = pos + bytes;
        while (e != fillEnd) {
            CopyElement8(e, value);
            e += 8;
        }
        vEnd = oldEnd + bytes;
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(fillEnd));
    }

    /* reallocation */
    uint8_t *const oldBegin = vBegin;
    uint8_t *const oldEnd = vEnd;
    int32_t size = 0;
    if (oldBegin != nullptr) {
        size = static_cast<int32_t>(reinterpret_cast<uintptr_t>(oldEnd) - reinterpret_cast<uintptr_t>(oldBegin)) >> 3;
    }
    int32_t newCount = size + (static_cast<uint32_t>(size) < n ? static_cast<int32_t>(n) : size);
    if (newCount < 0) {
        newCount = 0;
    }
    /* 0x5B0242: operator new (cdecl, one argument: the byte count) */
    uint8_t *const block = static_cast<uint8_t *>(((void *(CC_CDECL *)(uint32_t))0x005B0242u)(static_cast<uint32_t>(newCount) * 8u));

    uint8_t *c = block;
    for (uint8_t *s = oldBegin; s != pos; s += 8) {
        if (c != nullptr) {
            CopyElement8(c, s);
        }
        c += 8;
    }
    uint8_t *e = c;
    for (uint32_t k = n; k != 0; --k) {
        if (e != nullptr) {
            CopyElement8(e, value);
        }
        e += 8;
    }
    if (pos != oldEnd) {
        uint8_t *s = pos;
        uint8_t *d = c + 8u * n;
        do {
            if (d != nullptr) {
                CopyElement8(d, s);
            }
            s += 8;
            d += 8;
        } while (s != oldEnd);
    }
    /* 0x5AFEF6: operator delete (cdecl, one argument: the old begin), called even when it is null */
    ((void (CC_CDECL *)(void *))0x005AFEF6u)(oldBegin);

    vCap = block + static_cast<uint32_t>(newCount) * 8u;
    vBegin = block;
    vEnd = block + 8u * static_cast<uint32_t>(size + static_cast<int32_t>(n));
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(vEnd));
}

/* 0x4B1F20 (collects the entries of one of two lists whose node key is 4: thiscall with ecx = this (read only), stack out (the 16-byte
   out struct: flag byte +0, begin +4, end +8, capacity +0xC), and kind (0x20 walks the list at this+4, 0x21 the list at this+0x10, any
   other value walks nothing); ret 8; returns out). For each node, each of the 43 slots of 8 bytes at node+0x14 whose dword is 4 gives an
   element {node+8 value, slot index}; the elements are collected in a temporary msvc6 vector (S4R_Vector8InsertN, one at the end each),
   then copied into a new block that becomes out.begin; out.end = out.capacity = block + 8 count; the temporary vector is freed.
   The flag byte is the low byte of kind on every path. The SEH frame of the original (handler 0x5B6AD8) is not reproduced. */
static uint8_t *CollectTaggedSlots(uint8_t *self, uint8_t *out, uint32_t kind, uint32_t tag)
{
    uint8_t temp[16] = {};
    uint8_t *&tBegin = *reinterpret_cast<uint8_t **>(temp + 4);
    uint8_t *&tEnd = *reinterpret_cast<uint8_t **>(temp + 8);

    uint8_t *pos = nullptr;
    uint8_t *head = nullptr;
    if (kind == 0x20u) {
        head = *reinterpret_cast<uint8_t *const *>(self + 4);
    } else if (kind == 0x21u) {
        head = *reinterpret_cast<uint8_t *const *>(self + 0x10);
    }
    if (head != nullptr) {
        uint8_t *node = *reinterpret_cast<uint8_t *const *>(head);
        while (node != head) {
            for (uint32_t i = 0; i < 0x2Bu; ++i) {
                if (*reinterpret_cast<const uint32_t *>(node + 0x14 + 8u * i) == tag) {
                    uint32_t element[2];
                    element[0] = *reinterpret_cast<const uint32_t *>(node + 8);
                    element[1] = i;
                    S4R_Vector8InsertN(temp, pos, 1u, reinterpret_cast<const uint8_t *>(element));
                    pos = tEnd;
                }
            }
            node = *reinterpret_cast<uint8_t *const *>(node);
        }
    }

    /* finish: flag, block, copy, end and capacity, free the temporary */
    *out = static_cast<uint8_t>(kind);
    uint8_t *const first = tBegin;
    uint8_t *const last = tEnd;
    int32_t count = 0;
    if (first != nullptr) {
        count = static_cast<int32_t>(reinterpret_cast<uintptr_t>(last) - reinterpret_cast<uintptr_t>(first)) >> 3;
    }
    if (count < 0) {
        count = 0;
    }
    /* 0x5B0242: operator new (cdecl, one argument: the byte count) */
    uint8_t *const block = static_cast<uint8_t *>(((void *(CC_CDECL *)(uint32_t))0x005B0242u)(static_cast<uint32_t>(count) * 8u));
    *reinterpret_cast<uint8_t **>(out + 4) = block;
    uint8_t *dst = block;
    if (first != last) {
        for (uint8_t *src = first; src != last; src += 8) {
            if (dst != nullptr) {
                CopyElement8(dst, src);
            }
            dst += 8;
        }
    }
    *reinterpret_cast<uint8_t **>(out + 8) = dst;
    *reinterpret_cast<uint8_t **>(out + 0xC) = dst;
    /* 0x5AFEF6: operator delete (cdecl, one argument: the first element, called even when it is null) */
    ((void (CC_CDECL *)(void *))0x005AFEF6u)(first);
    return out;
}

uint8_t *CC_THISCALL S4R_CollectFlagged4B1F20(uint8_t *self, uint8_t *out, uint32_t kind)
{
    return CollectTaggedSlots(self, out, kind, 4u);
}

/* 0x4B1DC0 (the same collector as 0x4B1F20, for the slots whose tag dword is 8: thiscall, out and kind, ret 8, returns out; the
   SEH frame of the original (handler 0x5B6AB8) is not reproduced). */
uint8_t *CC_THISCALL S4R_CollectTagged4B1DC0(uint8_t *self, uint8_t *out, uint32_t kind)
{
    return CollectTaggedSlots(self, out, kind, 8u);
}

/* 0x4B1C50 (collects the 8-byte slots of the node found by key obj from the container's lists: thiscall with ecx = the container (set by
   the caller 0x4B0CB0), stack out (16-byte out struct) and obj; ret 8; returns out). out.flag = the low byte of the out pointer, as the
   original stores it (the byte read from the first argument, on both paths; kept literally, to be checked on the first real call).
   If the node is found (0x4B1BF0 with the container and obj: node + 8 = edi), for each of 43 slots at edi + 8 + 8 i whose second dword is 8,
   the pair {dword at edi, dword of the slot} is inserted at the end of a temporary vector (S4R_Vector8InsertN). Then out.begin is a new
   block of the temporary's count of 8-byte elements, copied from the temporary, out.end = out.capacity = its end; the temporary is freed
   (operator delete, also when null). The SEH frame of the original (handler 0x5B6A98) is not reproduced. */
uint8_t *CC_THISCALL S4R_CollectByKey4B1C50(uint8_t *container, uint8_t *out, uint8_t *obj)
{
    const uint8_t flag = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(out));
    uint8_t temp[16] = {};
    uint8_t *&tBegin = *reinterpret_cast<uint8_t **>(temp + 4);
    uint8_t *&tEnd = *reinterpret_cast<uint8_t **>(temp + 8);

    const uint32_t nodeValue = S4R_NodeLookup4B1BF0(container, obj);
    uint8_t *const edi = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(nodeValue));
    if (edi != nullptr) {
        for (uint32_t i = 0; i < 0x2Bu; ++i) {
            uint8_t *const esi = edi + 8u + 8u * i;
            if (*reinterpret_cast<const uint32_t *>(esi + 4) == 8u) {
                uint32_t pair[2];
                pair[0] = *reinterpret_cast<const uint32_t *>(edi);
                pair[1] = *reinterpret_cast<const uint32_t *>(esi);
                S4R_Vector8InsertN(temp, tEnd, 1u, reinterpret_cast<const uint8_t *>(pair));
            }
        }
    }

    *out = flag;
    int32_t count = 0;
    if (tBegin != nullptr) {
        count = static_cast<int32_t>(reinterpret_cast<uintptr_t>(tEnd) - reinterpret_cast<uintptr_t>(tBegin)) >> 3;
    }
    if (count < 0) {
        count = 0;
    }
    /* 0x5B0242: operator new (cdecl, one argument: the byte count) */
    uint8_t *const block = static_cast<uint8_t *>(((void *(CC_CDECL *)(uint32_t))0x005B0242u)(static_cast<uint32_t>(count) * 8u));
    *reinterpret_cast<uint8_t **>(out + 4) = block;
    uint8_t *dst = block;
    if (tBegin != tEnd) {
        for (uint8_t *src = tBegin; src != tEnd; src += 8) {
            CopyElement8(dst, src);
            dst += 8;
        }
    }
    *reinterpret_cast<uint8_t **>(out + 8) = dst;
    *reinterpret_cast<uint8_t **>(out + 0xC) = dst;
    /* 0x5AFEF6: operator delete (cdecl, one argument: the temporary's begin, called even when it is null) */
    ((void (CC_CDECL *)(void *))0x005AFEF6u)(tBegin);
    return out;
}

/* 0x4B0CB0 (table forwarder to 0x4B1C50; stdcall with out and obj, ret 8; returns out): the container is the entry of the table at 0x794F24
   selected by the high nibble of the byte at obj+0x20; the collector runs with that container as ecx. */
uint8_t *CC_STDCALL S4R_CollectByTable4B0CB0(uint8_t *out, uint8_t *obj)
{
    const uint32_t index = static_cast<uint32_t>(obj[0x20]) >> 4;
    uint32_t *const table = *reinterpret_cast<uint32_t *const *>(0x00794F24u);
    uint8_t *const container = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(table[index]));
    S4R_CollectByKey4B1C50(container, out, obj);
    return out;
}

/* 0x4B1920 (stdcall ret 8 with the caller's ecx passed through as this, which the collector 0x4B1F20 reads; key and flag on the stack;
   returns 1 when a collected slot has key as its second dword, else 0). It collects into a local block, scans [begin, end) with stride 8
   for the second dword == key, then frees begin (also when null). The original's eax after the call to free is not reproduced: the port
   returns 0 or 1 only. */
uint32_t CC_THISCALL S4R_ScanFlagged4B1920(uint8_t *self, uint32_t key, uint32_t flag)
{
    uint8_t block[16] = {};
    S4R_CollectFlagged4B1F20(self, block, flag);
    uint8_t *const begin = *reinterpret_cast<uint8_t *const *>(block + 4);
    uint8_t *const end = *reinterpret_cast<uint8_t *const *>(block + 8);
    bool found = false;
    for (uint8_t *p = begin; p != end; p += 8) {
        if (*reinterpret_cast<const uint32_t *>(p + 4) == key) {
            found = true;
            break;
        }
    }
    /* 0x5AFEF6: operator delete (cdecl, one argument: begin, called even when it is null) */
    ((void (CC_CDECL *)(void *))0x005AFEF6u)(begin);
    return found ? 1u : 0u;
}

/* 0x4B1980 (stdcall ret 0xC with the caller's ecx passed through as this; out, key and flag on the stack; returns 1 when a collected slot
   has key as its second dword, else 0). On a hit, *out = the first dword of that slot's element, written before begin is freed. The
   original's eax after the call to free is not reproduced: the port returns 0 or 1 only. */
uint32_t CC_THISCALL S4R_ScanFlagged4B1980(uint8_t *self, uint8_t *out, uint32_t key, uint32_t flag)
{
    uint8_t block[16] = {};
    S4R_CollectFlagged4B1F20(self, block, flag);
    uint8_t *const begin = *reinterpret_cast<uint8_t *const *>(block + 4);
    uint8_t *const end = *reinterpret_cast<uint8_t *const *>(block + 8);
    bool found = false;
    for (uint8_t *p = begin; p != end; p += 8) {
        if (*reinterpret_cast<const uint32_t *>(p + 4) == key) {
            *reinterpret_cast<uint32_t *>(out) = *reinterpret_cast<const uint32_t *>(p);
            found = true;
            break;
        }
    }
    /* 0x5AFEF6: operator delete (cdecl, one argument: begin, called even when it is null) */
    ((void (CC_CDECL *)(void *))0x005AFEF6u)(begin);
    return found ? 1u : 0u;
}

/* 0x4B1AE0 (thiscall with one stack argument obj, ret 4): if obj is set, the list selected by obj's kind word at +0xC is searched for the node
   whose dword at +8 equals obj's word at +8 (kind 0x20: the list at this+4, count at this+8; kind 0x21: the list at this+0x10, count at
   this+0x14). A found node is unlinked (its neighbours re-linked), freed with operator delete, and the count is decremented. The original's
   eax on exit is not reproduced (its only known caller, 0x4B1720, does not read it). */
static bool UnlinkNodeByKey4B1AE0(uint8_t *head, uint32_t key)
{
    uint8_t *node = *reinterpret_cast<uint8_t *const *>(head);
    while (node != head) {
        if (*reinterpret_cast<const uint32_t *>(node + 8) == key) {
            uint8_t *const prev = *reinterpret_cast<uint8_t *const *>(node + 4);
            uint8_t *const next = *reinterpret_cast<uint8_t *const *>(node);
            *reinterpret_cast<uint8_t **>(prev) = next;
            *reinterpret_cast<uint8_t **>(next + 4) = prev;
            /* 0x5AFEF6: operator delete (cdecl, one argument: the node) */
            ((void (CC_CDECL *)(void *))0x005AFEF6u)(node);
            return true;
        }
        node = *reinterpret_cast<uint8_t *const *>(node);
    }
    return false;
}

void CC_THISCALL S4R_RemoveNodeByKey4B1AE0(uint8_t *self, uint8_t *obj)
{
    if (obj == nullptr) {
        return;
    }
    const uint32_t kind = *reinterpret_cast<const uint16_t *>(obj + 0xC);
    const uint32_t key = *reinterpret_cast<const uint16_t *>(obj + 8);
    if (kind == 0x20u) {
        if (UnlinkNodeByKey4B1AE0(*reinterpret_cast<uint8_t *const *>(self + 4), key)) {
            *reinterpret_cast<uint32_t *>(self + 8) -= 1u;
        }
    } else if (kind == 0x21u) {
        if (UnlinkNodeByKey4B1AE0(*reinterpret_cast<uint8_t *const *>(self + 0x10), key)) {
            *reinterpret_cast<uint32_t *>(self + 0x14) -= 1u;
        }
    }
}

/* 0x4B1720 (stdcall with one stack argument obj, ret 4): if obj is set and its container (table 0x794F24 at the high nibble of obj+0x20)
   is set, removes obj from that container (S4R_RemoveNodeByKey4B1AE0). */
void CC_STDCALL S4R_RemoveFromTable4B1720(uint8_t *obj)
{
    if (obj == nullptr) {
        return;
    }
    uint32_t *const table = *reinterpret_cast<uint32_t *const *>(0x00794F24u);
    uint8_t *const container = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(table[static_cast<uint32_t>(obj[0x20]) >> 4]));
    if (container != nullptr) {
        S4R_RemoveNodeByKey4B1AE0(container, obj);
    }
}

/* 0x4B1BC0 (thiscall with ecx = the container, stack obj and index, ret 8; returns the dword at node + 0x14 + 8 index, where node is the
   node of obj in the container, or 0 when obj is null or not found). */
uint32_t CC_THISCALL S4R_SlotWord4B1BC0(uint8_t *container, uint8_t *obj, uint32_t index)
{
    if (obj == nullptr) {
        return 0u;
    }
    const uint32_t found = S4R_NodeLookup4B1BF0(container, obj);
    if (found == 0u) {
        return 0u;
    }
    return *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(found) + 8u * index + 0xCu);
}

/* 0x4B1B90 (thiscall with the caller's ecx passed through as the container (the node lookup reads it), stack obj, index and value, ret 0xC):
   if obj is found in the container, slot index of its node gets index as its first dword and value as its second. */
void CC_THISCALL S4R_SetSlotPair4B1B90(uint8_t *container, uint8_t *obj, uint32_t index, uint32_t value)
{
    if (obj == nullptr) {
        return;
    }
    const uint32_t found = S4R_NodeLookup4B1BF0(container, obj);
    if (found == 0u) {
        return;
    }
    uint8_t *const slot = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(found) + 8u * index);
    *reinterpret_cast<uint32_t *>(slot + 8) = index;
    *reinterpret_cast<uint32_t *>(slot + 0xC) = value;
}

/* 0x4B17C0 (stdcall with index, obj and flag on the stack, ret 0xC): returns 0 when obj is null; otherwise forwards obj and flag to the slot
   word 0x4B1BC0 with the container of table 0x794F24 at index as this, and returns its result. */
uint32_t CC_STDCALL S4R_ForwardSlotWord4B17C0(uint32_t index, uint8_t *obj, uint32_t flag)
{
    if (obj == nullptr) {
        return 0u;
    }
    uint32_t *const table = *reinterpret_cast<uint32_t *const *>(0x00794F24u);
    uint8_t *const container = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(table[index]));
    return S4R_SlotWord4B1BC0(container, obj, flag);
}

/* 0x4B2130 (stdcall with first and second on the stack, ret 8; returns the new block): allocates 0x168 bytes (operator new, 0x5B0242),
   the block's first dword is first (or the block itself when first is null), its second dword is second (or the block when second is
   null). The rest of the block is not written. */
uint8_t *CC_STDCALL S4R_NewListNode4B2130(uint8_t *first, uint8_t *second)
{
    /* 0x5B0242: operator new (cdecl, one argument: the byte count) */
    uint8_t *const node = static_cast<uint8_t *>(((void *(CC_CDECL *)(uint32_t))0x005B0242u)(0x168u));
    *reinterpret_cast<uint8_t **>(node) = (first != nullptr) ? first : node;
    *reinterpret_cast<uint8_t **>(node + 4) = (second != nullptr) ? second : node;
    return node;
}

/* 0x4B20F0 (thiscall on a vector whose end is at +8, stack dest and src, ret 8; returns dest): copies the dwords from src up to the vector's
   end to dest, and sets the vector's end to the end of the copy. (The original's store into its own argument slot is dead and not
   reproduced.) */
uint32_t CC_THISCALL S4R_CopyDwordsToVector4B20F0(uint8_t *vec, uint32_t *dest, const uint32_t *src)
{
    const uint32_t *const end = *reinterpret_cast<const uint32_t *const *>(vec + 8);
    uint32_t *out = dest;
    for (const uint32_t *p = src; p != end; ++p, ++out) {
        *out = *p;
    }
    *reinterpret_cast<uint32_t **>(vec + 8) = out;
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(dest));
}

/* 0x4B25C0 (cdecl with dst and src on the stack, no return value): copies 0x58 dwords (0x160 bytes) from src to dst; nothing is copied when
   dst is null. */
void CC_CDECL S4R_CopyBlock4B25C0(uint32_t *dst, const uint32_t *src)
{
    if (dst == nullptr) {
        return;
    }
    for (uint32_t i = 0; i < 0x58u; ++i) {
        dst[i] = src[i];
    }
}

/* 0x4B1750 (stdcall with index, obj, second index and value on the stack, ret 0x10): when obj is set, the container of table 0x794F24 at index
   is set on the slot pair of obj at second index with value (S4R_SetSlotPair4B1B90). */
void CC_STDCALL S4R_SetSlotPairByTable4B1750(uint32_t index, uint8_t *obj, uint32_t slotIndex, uint32_t value)
{
    if (obj == nullptr) {
        return;
    }
    uint32_t *const table = *reinterpret_cast<uint32_t *const *>(0x00794F24u);
    uint8_t *const container = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(table[index]));
    S4R_SetSlotPair4B1B90(container, obj, slotIndex, value);
}

/* 0x4B1780 (stdcall with index, obj and flag on the stack, ret 0xC): when obj is set, reads the slot word of obj in the container at index
   (S4R_ForwardSlotWord4B17C0), takes (word + 1) modulo 3 with signed division, and stores it into the slot pair of obj (0x4B1750 with
   flag as the second index). The caller's ecx is not used. */
void CC_STDCALL S4R_CycleSlotPair4B1780(uint32_t index, uint8_t *obj, uint32_t flag)
{
    if (obj == nullptr) {
        return;
    }
    const int32_t word = static_cast<int32_t>(S4R_ForwardSlotWord4B17C0(index, obj, flag));
    const int32_t remainder = (word + 1) % 3;
    S4R_SetSlotPairByTable4B1750(index, obj, flag, static_cast<uint32_t>(remainder));
}

/* 0x4B2160 (msvc6-style insert of count DWORD elements at pos into a vector (begin +4, end +8, capacity +0xC); thiscall with ecx = the vector,
   stack pos, count and value pointer, ret 0xC; returns the end on the paths the original does; the 4-byte analogue of S4R_Vector8InsertN). The
   value is read through its pointer at each copy, as in the original (a value inside the vector is therefore re-read after the shift). */
static void CopyDword4(uint8_t *dst, const uint8_t *src)
{
    *reinterpret_cast<uint32_t *>(dst) = *reinterpret_cast<const uint32_t *>(src);
}

uint32_t CC_THISCALL S4R_VectorDwordInsertN(uint8_t *vec, uint8_t *pos, uint32_t count, const uint8_t *value)
{
    uint8_t *&vBegin = VectorField(vec, 4);
    uint8_t *&vEnd = VectorField(vec, 8);
    uint8_t *&vCap = VectorField(vec, 0x0C);
    const uint32_t n = count;

    const uint32_t freeCount = static_cast<uint32_t>(static_cast<int32_t>(reinterpret_cast<uintptr_t>(vCap) - reinterpret_cast<uintptr_t>(vEnd)) >> 2);
    if (freeCount >= n) {
        const uint32_t tail = static_cast<uint32_t>(static_cast<int32_t>(reinterpret_cast<uintptr_t>(vEnd) - reinterpret_cast<uintptr_t>(pos)) >> 2);
        if (tail < n) {
            uint8_t *oldEnd = vEnd;
            uint8_t *src = pos;
            uint8_t *dst = pos + 4u * n;
            if (src != oldEnd) {
                do {
                    if (dst != nullptr) {
                        CopyDword4(dst, src);
                    }
                    src += 4;
                    dst += 4;
                } while (src != oldEnd);
            }
            uint8_t *e = oldEnd;
            for (uint32_t k = n - tail; k != 0; --k) {
                if (e != nullptr) {
                    CopyDword4(e, value);
                }
                e += 4;
            }
            uint8_t *p = pos;
            while (p != oldEnd) {
                CopyDword4(p, value);
                p += 4;
            }
            vEnd = oldEnd + 4u * n;
            return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(vEnd));
        }
        if (n == 0) {
            return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(vEnd));
        }
        uint8_t *oldEnd = vEnd;
        const uint32_t bytes = 4u * n;
        uint8_t *src = oldEnd - bytes;
        uint8_t *dst = oldEnd;
        do {
            if (dst != nullptr) {
                CopyDword4(dst, src);
            }
            src += 4;
            dst += 4;
        } while (src != oldEnd);
        uint8_t *s = oldEnd - bytes;
        uint8_t *d = oldEnd;
        if (s != pos) {
            do {
                s -= 4;
                d -= 4;
                CopyDword4(d, s);
            } while (s != pos);
        }
        uint8_t *e = pos;
        const uint8_t *const fillEnd = pos + bytes;
        while (e != fillEnd) {
            CopyDword4(e, value);
            e += 4;
        }
        vEnd = oldEnd + bytes;
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(fillEnd));
    }

    /* reallocation */
    uint8_t *const oldBegin = vBegin;
    uint8_t *const oldEnd = vEnd;
    int32_t size = 0;
    if (oldBegin != nullptr) {
        size = static_cast<int32_t>(reinterpret_cast<uintptr_t>(oldEnd) - reinterpret_cast<uintptr_t>(oldBegin)) >> 2;
    }
    int32_t newCount = size + (static_cast<uint32_t>(size) < n ? static_cast<int32_t>(n) : size);
    if (newCount < 0) {
        newCount = 0;
    }
    /* 0x5B0242: operator new (cdecl, one argument: the byte count) */
    uint8_t *const block = static_cast<uint8_t *>(((void *(CC_CDECL *)(uint32_t))0x005B0242u)(static_cast<uint32_t>(newCount) * 4u));

    uint8_t *c = block;
    for (uint8_t *s = oldBegin; s != pos; s += 4) {
        if (c != nullptr) {
            CopyDword4(c, s);
        }
        c += 4;
    }
    uint8_t *e = c;
    for (uint32_t k = n; k != 0; --k) {
        if (e != nullptr) {
            CopyDword4(e, value);
        }
        e += 4;
    }
    if (pos != oldEnd) {
        uint8_t *s = pos;
        uint8_t *d = c + 4u * n;
        do {
            if (d != nullptr) {
                CopyDword4(d, s);
            }
            s += 4;
            d += 4;
        } while (s != oldEnd);
    }
    /* 0x5AFEF6: operator delete (cdecl, one argument: the old begin), called even when it is null */
    ((void (CC_CDECL *)(void *))0x005AFEF6u)(oldBegin);

    vCap = block + static_cast<uint32_t>(newCount) * 4u;
    vBegin = block;
    vEnd = block + 4u * static_cast<uint32_t>(size + static_cast<int32_t>(n));
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(vEnd));
}

/* 0x4B0AA0 (cdecl with one byte argument, no return value): stores the argument in the byte at 0x794F20 and zeroes the container table
   pointers at 0x794F24, 0x794F28 and 0x794F2C. This is the initial state of the tables. */
void CC_CDECL S4R_InitTables4B0AA0(uint8_t flag)
{
    *reinterpret_cast<uint8_t *>(0x00794F20u) = flag;
    *reinterpret_cast<uint32_t *>(0x00794F24u) = 0u;
    *reinterpret_cast<uint32_t *>(0x00794F28u) = 0u;
    *reinterpret_cast<uint32_t *>(0x00794F2Cu) = 0u;
}

/* 0x4B0AD0 (cdecl, no arguments, no return value): if bit 0 of the flag byte at 0x794F18 is clear, sets it, frees the table block at 0x794F24
   with operator delete (0x5AFEF6, called even when it is null) and zeroes the three table pointers (0x794F24, 0x794F28, 0x794F2C). */
void CC_CDECL S4R_ReleaseTables4B0AD0(void)
{
    const uint8_t flags = *reinterpret_cast<const uint8_t *>(0x00794F18u);
    if ((flags & 1u) != 0u) {
        return;
    }
    *reinterpret_cast<uint8_t *>(0x00794F18u) = static_cast<uint8_t>(flags | 1u);
    void *const block = *reinterpret_cast<void *const *>(0x00794F24u);
    ((void (CC_CDECL *)(void *))0x005AFEF6u)(block);
    *reinterpret_cast<uint32_t *>(0x00794F24u) = 0u;
    *reinterpret_cast<uint32_t *>(0x00794F28u) = 0u;
    *reinterpret_cast<uint32_t *>(0x00794F2Cu) = 0u;
}

/* 0x4B19E0 (thiscall on the container with one stack argument src, ret 4, no SEH frame; returns eax): when src is set, the byte at +0x20 of src
   (>> 4) is stored at this+0x18, and a 0x160-byte block is built from src: dword 0 = the word at src+8, dword 1 = the kind (src's word at +0xC),
   the rest 0. For kind 0x20 a node is linked after this+4 (S4R_NewListNode4B2130 with the list head and its next node), this+8 is counted up,
   and the block is copied to node+8; the result is the new count. For kind 0x21 the node is allocated inline (operator new of 0x168 bytes)
   and linked after the head at this+0x10, this+0x14 is counted up, and the block is copied to node+8; the result is the node. Other kinds
   change nothing more; a null src changes nothing (returns 0 here, the original's eax is undefined). */
uint32_t CC_THISCALL S4R_LinkBlockNode4B19E0(uint8_t *self, uint8_t *src)
{
    if (src == nullptr) {
        return 0u;
    }
    *reinterpret_cast<uint32_t *>(self + 0x18) = static_cast<uint32_t>(src[0x20]) >> 4;
    const uint32_t kind = *reinterpret_cast<const uint16_t *>(src + 0xC);

    uint32_t block[0x58] = {};
    block[0] = *reinterpret_cast<const uint16_t *>(src + 8);
    block[1] = kind;

    if (kind == 0x20u) {
        uint8_t *const first = *reinterpret_cast<uint8_t *const *>(self + 4);
        uint8_t *const second = *reinterpret_cast<uint8_t *const *>(first + 4);
        uint8_t *const node = S4R_NewListNode4B2130(first, second);
        *reinterpret_cast<uint8_t **>(first + 4) = node;
        **reinterpret_cast<uint8_t ***>(node + 4) = node;
        S4R_CopyBlock4B25C0(reinterpret_cast<uint32_t *>(node + 8), block);
        *reinterpret_cast<uint32_t *>(self + 8) += 1u;
        return *reinterpret_cast<const uint32_t *>(self + 8);
    }
    if (kind == 0x21u) {
        uint8_t *const head = *reinterpret_cast<uint8_t *const *>(self + 0x10);
        /* 0x5B0242: operator new (cdecl, one argument: the byte count) */
        uint8_t *const node = static_cast<uint8_t *>(((void *(CC_CDECL *)(uint32_t))0x005B0242u)(0x168u));
        *reinterpret_cast<uint8_t **>(node) = (head != nullptr) ? head : node;
        uint8_t *second = *reinterpret_cast<uint8_t *const *>(head + 4);
        if (second == nullptr) {
            second = node;
        }
        *reinterpret_cast<uint8_t **>(node + 4) = second;
        *reinterpret_cast<uint8_t **>(head + 4) = node;
        **reinterpret_cast<uint8_t ***>(node + 4) = node;
        for (uint32_t i = 0; i < 0x58u; ++i) {
            reinterpret_cast<uint32_t *>(node + 8)[i] = block[i];
        }
        *reinterpret_cast<uint32_t *>(self + 0x14) += 1u;
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(node));
    }
    return kind;
}

/* 0x4B17F0 (stdcall with two object ids on the stack, ret 8; returns eax): both ids index the object table at 0x738A4C (no range check). An
   object is valid when it is set and its byte at +0xA is 8. When the first is invalid, the result is 0. When the second is invalid or the
   kinds (word at +0xC) differ, the result is the first object's pointer with its low byte cleared (the original leaves the upper bits and
   sets al = 0; callers are assumed to test al). Otherwise the result is the grid comparison of the dwords at +0x50 (kind 0x20) or +0x4C
   (other kinds): each dword is (y in the high word, signed; x in the low word); each cell gives a record index from the uint16 map at
   0x681DFC (row width 0x6829A8); the 20-byte records at 0x9040FC are equal when their first words match; the result is 1 or 0. */
static uint32_t GridCellRecord4B17F0(uint32_t position)
{
    const int32_t width = *reinterpret_cast<const int32_t *>(0x006829A8u);
    const uint16_t *const map = *reinterpret_cast<const uint16_t *const *>(0x00681DFCu);
    const int32_t y = static_cast<int32_t>(position) >> 16;
    const uint32_t x = position & 0xFFFFu;
    const int32_t index = y * width + static_cast<int32_t>(x);
    return map[index];
}

uint32_t CC_STDCALL S4R_CompareObjectsGrid4B17F0(uint32_t id1, uint32_t id2)
{
    uint8_t *const a = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + id1 * 4u);
    const bool aValid = a != nullptr && a[0xA] == 8;
    uint8_t *const b = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + id2 * 4u);
    const bool bValid = b != nullptr && b[0xA] == 8;
    if (!aValid) {
        return 0u;
    }
    const uint32_t aPointer = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(a));
    if (!bValid || *reinterpret_cast<const uint16_t *>(a + 0xC) != *reinterpret_cast<const uint16_t *>(b + 0xC)) {
        return aPointer & ~0xFFu;
    }
    const uint32_t offset = (*reinterpret_cast<const uint16_t *>(a + 0xC) == 0x20u) ? 0x50u : 0x4Cu;
    const uint32_t p = *reinterpret_cast<const uint32_t *>(a + offset);
    const uint32_t q = *reinterpret_cast<const uint32_t *>(b + offset);
    const uint32_t cellP = GridCellRecord4B17F0(p);
    const uint32_t cellQ = GridCellRecord4B17F0(q);
    const uint32_t recP = 0x009040FCu + cellP * 20u;
    const uint32_t recQ = 0x009040FCu + cellQ * 20u;
    const uint32_t wordP = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(recP));
    const uint32_t wordQ = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(recQ));
    return ((wordP ^ wordQ) & 0xFFFFu) == 0u ? 1u : 0u;
}

/* 0x4B0CF0 (stdcall with three stack arguments a1, a2, a3, ret 0xC; returns an id or 0; SEH frame with handler 0x5B6A20, dropped here:
   the state slot is never read by the body). a1 is the container of the outer collection and the out slot of the inner scan (its first
   dword is overwritten with -1 before each call, as the original does); a2 is the container of the scans; a3 is the object whose tag is the
   word at +0xC. The outer collection (0x4B1C50) gives pairs {key, value}; for each pair the scan 0x4B1920 must hit, the inner collection
   (0x4B1DC0, tag) is searched: each entry's value is scanned (0x4B1980, out a1), the grid comparison (0x4B17F0) must match the pair's key
   against a1's id, and both objects (valid by id, type byte 8) get their +0x58 values (0x43DEE0) and counts (0x441CD0) compared; a match
   returns the inner entry's key. The inner buffer is freed after its loop, the outer buffer on every exit. The original's own frees
   (operator delete 0x5AFEF6) are called through their address. */
uint32_t CC_STDCALL S4R_FindMatchedId4B0CF0(uint8_t *a1, uint8_t *a2, uint8_t *a3)
{
    if (a1 == nullptr || a2 == nullptr || a3 == nullptr) {
        return 0u;
    }
    const uint32_t tag = *reinterpret_cast<const uint16_t *>(a3 + 0xC);
    uint8_t outer[16] = {};
    S4R_CollectByKey4B1C50(a1, outer, a3);
    uint8_t *const outerBegin = *reinterpret_cast<uint8_t *const *>(outer + 4);
    uint8_t *const outerEnd = *reinterpret_cast<uint8_t *const *>(outer + 8);
    /* 0x5AFEF6: operator delete (cdecl, one argument: the block) */
    const auto deleteBlock = [](void *block) { ((void (CC_CDECL *)(void *))0x005AFEF6u)(block); };
    uint32_t result = 0u;
    for (uint8_t *o = outerBegin; o != outerEnd; o += 8) {
        const uint32_t oKey = *reinterpret_cast<const uint32_t *>(o);
        const uint32_t oValue = *reinterpret_cast<const uint32_t *>(o + 4);
        if (S4R_ScanFlagged4B1920(a2, oValue, tag) == 0u) {
            continue;
        }
        uint8_t inner[16] = {};
        S4R_CollectTagged4B1DC0(a2, inner, tag);
        uint8_t *const innerBegin = *reinterpret_cast<uint8_t *const *>(inner + 4);
        uint8_t *const innerEnd = *reinterpret_cast<uint8_t *const *>(inner + 8);
        for (uint8_t *i = innerBegin; i != innerEnd; i += 8) {
            const uint32_t iKey = *reinterpret_cast<const uint32_t *>(i);
            const uint32_t iValue = *reinterpret_cast<const uint32_t *>(i + 4);
            *reinterpret_cast<uint32_t *>(a1) = 0xFFFFFFFFu;
            if (S4R_ScanFlagged4B1980(a2, a1, oValue, tag) == 0u) {
                continue;
            }
            const uint32_t aId = *reinterpret_cast<const uint32_t *>(a1);
            if (S4R_CompareObjectsGrid4B17F0(oKey, aId) == 0u) {
                continue;
            }
            uint8_t *objA = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + aId * 4u);
            if (objA != nullptr && objA[0xA] != 8) {
                objA = nullptr;
            }
            uint8_t *const objB = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + oKey * 4u);
            if (objB == nullptr || objB[0xA] != 8) {
                continue;
            }
            if (objA == nullptr) {
                continue;
            }
            /* 0x43DEE0: thiscall, one argument, ret 4 (int result) */
            const int32_t r1 = ((int32_t (CC_THISCALL *)(uint8_t *, uint32_t))0x0043DEE0u)(objA + 0x58, iValue);
            const int32_t r2 = ((int32_t (CC_THISCALL *)(uint8_t *, uint32_t))0x0043DEE0u)(objB + 0x58, oValue);
            /* 0x441CD0: thiscall, no arguments, ret 0 (int result) */
            const int32_t n1 = ((int32_t (CC_THISCALL *)(uint8_t *))0x00441CD0u)(objA + 0x58);
            const int32_t n2 = ((int32_t (CC_THISCALL *)(uint8_t *))0x00441CD0u)(objB + 0x58);
            if (r2 >= 0x10 && r1 >= r2) {
                result = (n2 * 8 >= r2 && n1 * 8 >= r1) ? iKey : 0u;
                deleteBlock(innerBegin);
                deleteBlock(outerBegin);
                return result;
            }
        }
        deleteBlock(innerBegin);
    }
    deleteBlock(outerBegin);
    return 0u;
}

/* 0x4AA550 (thiscall, no stack argument, ret 0; the original also overwrites its first stack slot with the old end of the table at this+0x5C,
   which its only real caller (0x4A9961, inside a SEH function) never reads; the port does not write it): if this+8 holds a list, the list is
   cleared (S4R_ListClear), its block freed (operator delete 0x5AFEF6) and this+8 set to 0; the event list is then rebuilt
   (S4R_CInputProcessor_BuildEventList); the global word vector at 0x794C10 takes the end of 0x794C0C (the copy between the two ends is empty
   in the original); this+0x5C takes this+0x58; this+0x4C, +0x64, +0x18, +0x1C are zeroed and the byte at +0x6A is cleared. */
void CC_THISCALL S4R_ResetEventTables4AA550(uint8_t *self)
{
    uint8_t *const list = *reinterpret_cast<uint8_t *const *>(self + 8);
    if (list != nullptr) {
        S4R_ListClear(list);
        /* 0x5AFEF6: operator delete (cdecl, one argument: the block) */
        ((void (CC_CDECL *)(void *))0x005AFEF6u)(list);
        *reinterpret_cast<uint32_t *>(self + 8) = 0u;
    }
    S4R_CInputProcessor_BuildEventList(reinterpret_cast<game::CInputProcessor *>(self));
    *reinterpret_cast<uint32_t *>(0x00794C10u) = *reinterpret_cast<const uint32_t *>(0x00794C0Cu);
    *reinterpret_cast<uint32_t *>(self + 0x5C) = *reinterpret_cast<const uint32_t *>(self + 0x58);
    *reinterpret_cast<uint32_t *>(self + 0x4C) = 0u;
    *reinterpret_cast<uint32_t *>(self + 0x64) = 0u;
    *(self + 0x6A) = 0u;
    *reinterpret_cast<uint32_t *>(self + 0x18) = 0u;
    *reinterpret_cast<uint32_t *>(self + 0x1C) = 0u;
}

/* 0x4B1190 (cdecl, no arguments, ret 0; SEH frame with handler 0x5B6A83 dropped: its state slot is never read by the body). Builds the
   table of block pointers at 0x794F24 (the vector at 0x794F20) for indices 0..N (N at 0x7D207C) once, guarded by the byte at 0x794F30: the
   vector is grown to N + 1 entries (S4R_VectorDwordInsertN) or trimmed (S4R_CopyDwordsToVector4B20F0), then each entry i gets a 0x28-byte
   block (operator new 0x5B0242) with a kind byte (at +0 and +0xC), two list nodes (S4R_NewListNode4B2130) at +4 and +0x10, zeros at
   +8, +0x14, +0x1C, +0x20 and +0x24, and the index i at +0x18. DECISION: the kind byte is the original's uninitialised stack byte at E-21,
   which the port sets to 0 (the first option; the original's value is not derivable from the code). */
void CC_CDECL S4R_InitTables4B1190(void)
{
    if (*reinterpret_cast<const uint8_t *>(0x00794F30u) != 0u) {
        return;
    }
    const uint32_t n = *reinterpret_cast<const uint32_t *>(0x007D207Cu);
    const uint32_t need = n + 1u;
    const uint8_t kind = 0u;
    uint32_t zero = 0u;
    uint8_t *const vec = reinterpret_cast<uint8_t *>(0x00794F20u);
    uint32_t size = 0u;
    {
        const uint32_t tb = *reinterpret_cast<const uint32_t *>(0x00794F24u);
        const uint32_t te = *reinterpret_cast<const uint32_t *>(0x00794F28u);
        if (tb != 0u) {
            size = static_cast<uint32_t>(static_cast<int32_t>(te - tb) >> 2);
        }
    }
    if (size < need) {
        const uint32_t te = *reinterpret_cast<const uint32_t *>(0x00794F28u);
        S4R_VectorDwordInsertN(vec, reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(te)), need - size, reinterpret_cast<const uint8_t *>(&zero));
    } else {
        const uint32_t tb = *reinterpret_cast<const uint32_t *>(0x00794F24u);
        if (tb != 0u) {
            const uint32_t te = *reinterpret_cast<const uint32_t *>(0x00794F28u);
            const uint32_t count = static_cast<uint32_t>(static_cast<int32_t>(te - tb) >> 2);
            if (need < count) {
                S4R_CopyDwordsToVector4B20F0(vec, reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(tb + need * 4u)),
                                             reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(te)));
            }
        }
    }
    if (static_cast<int32_t>(n) >= 0) {
        for (uint32_t i = 0u; static_cast<int32_t>(i) <= static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(0x007D207Cu)); ++i) {
            /* 0x5B0242: operator new (cdecl, one argument: the byte count) */
            uint8_t *const b = static_cast<uint8_t *>(((void *(CC_CDECL *)(uint32_t))0x005B0242u)(0x28u));
            if (b != nullptr) {
                b[0] = kind;
                *reinterpret_cast<uint32_t *>(b + 4) = reinterpret_cast<uintptr_t>(S4R_NewListNode4B2130(nullptr, nullptr));
                *reinterpret_cast<uint32_t *>(b + 8) = 0u;
                b[0xC] = kind;
                *reinterpret_cast<uint32_t *>(b + 0x10) = reinterpret_cast<uintptr_t>(S4R_NewListNode4B2130(nullptr, nullptr));
                *reinterpret_cast<uint32_t *>(b + 0x14) = 0u;
                *reinterpret_cast<int32_t *>(b + 0x18) = -1;
                *reinterpret_cast<uint32_t *>(b + 0x1C) = 0u;
                *reinterpret_cast<uint32_t *>(b + 0x20) = 0u;
                b[0x24] = 0u;
            }
            uint32_t *const table = *reinterpret_cast<uint32_t **>(0x00794F24u);
            table[i] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(b));
            *reinterpret_cast<int32_t *>(static_cast<uintptr_t>(table[i]) + 0x18) = static_cast<int32_t>(i);
        }
    }
    *reinterpret_cast<uint8_t *>(0x00794F30u) = 1u;
}

/* 0x4AFB20 (thiscall, three stack arguments: player, pos, flag; ret 0xC; returns al). The drag step of the tile window. The base value is
   0x4A when 0x4262C0(pos) is nonzero, else 0x0A. With the flag (the low byte of the third argument): +0x20 = 0, the window corners from the
   gfx engine ((1,1) and (width-2, height-2)) are clamped to [4, [0x6829A8]-5] (four clamps). Without the flag the call returns true when
   +0x20 >= 0x14. Then the window rows are scanned: from +0x28 plus an offset with step 4 over columns +0x24..+0x2C when +0x20 < 4, else from
   row +0x20 with step 0x10 over columns 4..limit. A tile whose bit for the player is set in the byte flags at 0x832828 gets a node of the icon
   map (0x681CEC) unless its kind (the sparse-map cursor walk of the row's bucket; default at +0x28) is 0x0A..0x11 or 0x4A. The node value is
   base + count - 1 (count from 0x427610: x, row, player, pos, 0). The node is inserted in key order and the map's +0x20 is incremented.
   The exit increments this+0x20 and returns false. */
static bool TileWindowStepBody(uint8_t *self, uint32_t player, uint32_t pos, uint32_t flag)
{
    uint8_t base = 0x0Au;
    if (((uint8_t (CC_CDECL *)(uint32_t))0x004262C0u)(pos) != 0) {
        base = 0x4Au;
    }
    const int32_t limit = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(0x006829A8u)) - 5;
    if (static_cast<uint8_t>(flag) != 0) {
        *reinterpret_cast<int32_t *>(self + 0x20) = 0;
        void *gfx = *reinterpret_cast<void *const *>(0x00A32A08u);
        const int32_t width = ((int32_t (CC_STDCALL *)(void *))IAT_PTR(0x005C1218))(gfx);
        const int32_t height = ((int32_t (CC_STDCALL *)(void *))IAT_PTR(0x005C122C))(gfx);
        ((int32_t (CC_STDCALL *)(void *, int32_t, int32_t, int32_t *, int32_t *))IAT_PTR(0x005C1224))(
            gfx, 1, 1, reinterpret_cast<int32_t *>(self + 0x24), reinterpret_cast<int32_t *>(self + 0x28));
        ((int32_t (CC_STDCALL *)(void *, int32_t, int32_t, int32_t *, int32_t *))IAT_PTR(0x005C1224))(
            gfx, width - 2, height - 2, reinterpret_cast<int32_t *>(self + 0x2C), reinterpret_cast<int32_t *>(self + 0x30));
        game::ClampLowHigh(reinterpret_cast<int32_t *>(self + 0x24), 4, limit);
        game::ClampLowHigh(reinterpret_cast<int32_t *>(self + 0x28), 4, limit);
        game::ClampLowHigh(reinterpret_cast<int32_t *>(self + 0x2C), 4, limit);
        game::ClampLowHigh(reinterpret_cast<int32_t *>(self + 0x30), 4, limit);
    } else if (*reinterpret_cast<const int32_t *>(self + 0x20) >= 0x14) {
        return true;
    }

    const int32_t c = *reinterpret_cast<const int32_t *>(self + 0x20);
    int32_t xStart;
    int32_t rowStart;
    int32_t xEnd;
    int32_t rowEnd;
    int32_t step;
    if (c < 4) {
        const int32_t offset = ((c >> 1) & 1) | ((c & 1) << 1) | (c & ~3);
        xStart = *reinterpret_cast<const int32_t *>(self + 0x24);
        rowStart = offset + *reinterpret_cast<const int32_t *>(self + 0x28);
        xEnd = *reinterpret_cast<const int32_t *>(self + 0x2C);
        rowEnd = *reinterpret_cast<const int32_t *>(self + 0x30);
        step = 4;
    } else {
        xStart = 4;
        rowStart = c;
        xEnd = limit;
        rowEnd = limit;
        step = 0x10;
    }

    /* the player bit: (1 << player) >> 1 with the shift count masked to 5 bits; only its low byte is compared */
    const uint8_t mask = static_cast<uint8_t>(static_cast<int32_t>(1u << (player & 31u)) >> 1);
    uint8_t *const map = *reinterpret_cast<uint8_t *const *>(0x00681CECu);
    void *const pool = reinterpret_cast<void *>(0x00A34540u);

    for (int32_t row = rowStart; row <= rowEnd; row += step) {
        const int32_t rowBase = (row >> 4) << 6;
        for (int32_t x = xStart; x < xEnd; x++) {
            if ((*reinterpret_cast<const uint8_t *>(0x00832828u + 2u * static_cast<uint32_t>(rowBase + (x >> 4))) & mask) == 0) {
                x = (x + 16) & ~15;
                continue;
            }

            /* kind: the sparse-map cursor walk of the row's bucket (the cursor is kept in the map at +0x24) */
            uint8_t *const *const bucketArray = *reinterpret_cast<uint8_t *const *const *>(map + 8);
            uint8_t *const sentinel = bucketArray[row];
            uint8_t *cursor = *reinterpret_cast<uint8_t *const *>(sentinel + 4);
            *reinterpret_cast<uint8_t **>(map + 0x24) = cursor;
            if (*reinterpret_cast<const uint32_t *>(cursor) < static_cast<uint32_t>(x)) {
                do {
                    cursor = *reinterpret_cast<uint8_t *const *>(cursor + 4);
                    *reinterpret_cast<uint8_t **>(map + 0x24) = cursor;
                } while (*reinterpret_cast<const uint32_t *>(cursor) < static_cast<uint32_t>(x));
            }
            cursor = *reinterpret_cast<uint8_t *const *>(map + 0x24);
            const uint8_t kind = (*reinterpret_cast<const uint32_t *>(cursor) == static_cast<uint32_t>(x))
                                     ? *(cursor + 8)
                                     : *(map + 0x28);
            if ((kind >= 0x0Au && kind <= 0x11u) || kind == 0x4Au) {
                continue;
            }

            /* 0x427610 (thiscall on 0x6E4F80; x, row, player, pos, 0; ret 0x14) */
            const int32_t count = ((int32_t (CC_THISCALL *)(void *, int32_t, int32_t, uint32_t, uint32_t, uint32_t))0x00427610u)(
                reinterpret_cast<void *>(0x006E4F80u), x, row, player, pos, 0u);
            if (count <= 0) {
                continue;
            }
            const uint8_t value = static_cast<uint8_t>(static_cast<uint8_t>(base + static_cast<uint8_t>(count)) - 1u);

            /* insertion point in the key-ordered bucket: prev is the sentinel or the last node with a smaller key */
            uint8_t *prev = sentinel;
            uint8_t *node = *reinterpret_cast<uint8_t *const *>(prev + 4);
            while (*reinterpret_cast<const uint32_t *>(node) < static_cast<uint32_t>(x)) {
                prev = node;
                node = *reinterpret_cast<uint8_t *const *>(node + 4);
            }

            /* pool setup once: flag bit 0 of 0xA340FC, the pool init 0x4036E0 (ecx = pool; perChunk 0x10, debug 0), atexit 0x4036C0 */
            const uint8_t guard = *reinterpret_cast<const uint8_t *>(0x00A340FCu);
            if ((guard & 1u) == 0u) {
                *reinterpret_cast<uint8_t *>(0x00A340FCu) = static_cast<uint8_t>(guard | 1u);
                ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))0x004036E0u)(pool, 0x10u, 0u);
                ((int (CC_CDECL *)(void *))0x005B0204u)(reinterpret_cast<void *>(0x004036C0u));
            }
            if (*reinterpret_cast<const uint32_t *>(0x00A34540u) < 0xCu) {
                /* 0x5B0280: throws the "Sizes mismatch." exception (a C++ throw, ThrowInfo 0x60C4C8); it does not return */
                const char *message = reinterpret_cast<const char *>(0x00626550u);
                ((void (CC_CDECL *)(const char **, void *))0x005B0280u)(&message, reinterpret_cast<void *>(0x0060C4C8u));
                continue;
            }

            /* pop the free list (refill 0x5888A0 when empty); the debug variant 0x5888E0 (ecx = pool, one argument) replaces the node */
            uint8_t *fresh = *reinterpret_cast<uint8_t *const *>(0x00A34550u);
            if (fresh == nullptr) {
                ((void (CC_THISCALL *)(void *))0x005888A0u)(pool);
                fresh = *reinterpret_cast<uint8_t *const *>(0x00A34550u);
            }
            *reinterpret_cast<uint8_t **>(0x00A34550u) = *reinterpret_cast<uint8_t *const *>(fresh);
            if (*reinterpret_cast<const uint8_t *>(0x00A34554u) != 0u) {
                fresh = ((uint8_t * (CC_THISCALL *)(void *, uint8_t **))0x005888E0u)(pool, &fresh);
            }
            if (fresh != nullptr) {
                fresh[8] = value;
                *reinterpret_cast<int32_t *>(fresh) = x;
                *reinterpret_cast<uint8_t **>(fresh + 4) = *reinterpret_cast<uint8_t *const *>(prev + 4);
                *reinterpret_cast<uint8_t **>(prev + 4) = fresh;
                *reinterpret_cast<int32_t *>(map + 0x20) += 1;
            }
        }
    }

    *reinterpret_cast<int32_t *>(self + 0x20) += 1;
    return false;
}

bool CC_THISCALL S4R_CInputProcessor_TileWindowStep4AFB20(game::CInputProcessor *self, uint32_t player, uint32_t pos, uint32_t flag)
{
    const bool r = TileWindowStepBody(reinterpret_cast<uint8_t *>(self), player, pos, flag);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 0xC (checkrets) */
    return r;
}

/* 0x41CB60 (thiscall, no stack argument, ret 0): returns the dword at this+8 (a getter of the object at +0x58 of the table entries) */
uint32_t CC_THISCALL S4R_ReadSlot8_41CB60(void *self)
{
    const uint32_t r = *reinterpret_cast<const uint32_t *>(static_cast<uint8_t *>(self) + 8);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 0 (checkrets) */
    return r;
}

/* 0x441CD0 (thiscall, no stack argument, ret 0): counts the entries of the table at this+0x264 (n = the byte at +0x39 of the object at
   this+0x178; ids are words) whose object (the id's entry in the object table 0x738A4C, valid only when its byte +0xA is 0x10) gives a
   zero from 0x41CB60 applied to its +0x58 pointer. A missing object reads address 0x58, as the original does. */
static uint32_t CountZeroSlotEntries441CD0(uint8_t *self)
{
    uint32_t count = 0;
    const int32_t n = static_cast<int8_t>(*(*reinterpret_cast<uint8_t *const *>(self + 0x178) + 0x39));
    for (int32_t i = 0; i < n; ++i) {
        uint8_t *const table = *reinterpret_cast<uint8_t *const *>(self + 0x264);
        const uint32_t id = *reinterpret_cast<const uint16_t *>(table + 2 * i);
        uint8_t *obj = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * id);
        if (obj == nullptr || obj[0xA] != 0x10) {
            obj = nullptr;
        }
        uint8_t *const slotObj = *reinterpret_cast<uint8_t *const *>(obj + 0x58);
        if (*reinterpret_cast<const uint32_t *>(slotObj + 8) == 0u) {
            ++count;
        }
    }
    return count;
}

uint32_t CC_THISCALL S4R_CountZeroSlotEntries441CD0(void *self)
{
    const uint32_t r = CountZeroSlotEntries441CD0(static_cast<uint8_t *>(self));
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 0 (checkrets) */
    return r;
}

/* 0x43DEE0 (thiscall, one stack argument (index, range 0..0x2A, else 0); ret 4): for each entry i of the table at this+0x264 (count: the
   byte +0x39 of the object at this+0x178) whose object has byte +0xA 0x10 and whose +0x58 pointer's 0x41CB60 value is 1 or 3, calls
   the object's virtual slot 0x3C (thiscall, no argument); when it equals the index, adds the result of virtual slot 0x28. Returns the sum.
   A missing object reads address 0x58, as the original does. */
static uint32_t SumMatchedSlots43DEE0(uint8_t *self, int32_t index)
{
    if (index < 0 || index >= 0x2B) {
        return 0;
    }
    uint32_t acc = 0;
    const int32_t n = static_cast<int8_t>(*(*reinterpret_cast<uint8_t *const *>(self + 0x178) + 0x39));
    if (n <= 0) {
        return acc;
    }
    for (int32_t i = 0; i < static_cast<int32_t>(static_cast<int8_t>(*(*reinterpret_cast<uint8_t *const *>(self + 0x178) + 0x39))); ++i) {
        uint8_t *const table = *reinterpret_cast<uint8_t *const *>(self + 0x264);
        const uint32_t id = *reinterpret_cast<const uint16_t *>(table + 2 * i);
        uint8_t *obj = *reinterpret_cast<uint8_t *const *>(0x00738A4Cu + 4u * id);
        if (obj == nullptr || obj[0xA] != 0x10) {
            obj = nullptr;
        }
        uint8_t *const slotObj = *reinterpret_cast<uint8_t *const *>(obj + 0x58);
        const uint32_t kindValue = *reinterpret_cast<const uint32_t *>(slotObj + 8);
        if (kindValue != 1u && kindValue != 3u) {
            continue;
        }
        void **const vt = *reinterpret_cast<void ***>(obj);
        using Slot = uint32_t (CC_THISCALL *)(void *);
        const uint32_t r = reinterpret_cast<Slot>(vt[0x3C / 4])(obj);
        if (r == static_cast<uint32_t>(index)) {
            acc += reinterpret_cast<Slot>(vt[0x28 / 4])(obj);
        }
    }
    return acc;
}

uint32_t CC_THISCALL S4R_SumMatchedSlots43DEE0(void *self, int32_t index)
{
    const uint32_t r = SumMatchedSlots43DEE0(static_cast<uint8_t *>(self), index);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

/* 0x420470 (thiscall, ecx = a vector object (begin at +4, end at +8), no arguments, ret 0): the element count (end - begin) >> 2, or 0
   when begin is null. */
uint32_t CC_THISCALL S4R_VectorCount420470(void *self)
{
    uint8_t *const v = static_cast<uint8_t *>(self);
    uint32_t r = 0u;
    const uint32_t begin = *reinterpret_cast<const uint32_t *>(v + 4);
    if (begin != 0u) {
        const int32_t diff = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(v + 8) - begin);
        r = static_cast<uint32_t>(diff >> 2);
    }
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 0 (checkrets) */
    return r;
}

/* 0x427DD0 (stdcall, four stack arguments x, row, player, kind; ecx unused; ret 0x10): clears the result word at 0x6E4F7C; kind 0x3A calls
   0x428440 (x, row, player, 0x1F, 0), kind 0x34 calls it with 0x20 and 0 (the continuation at 0x427E10); both return the word at
   0x6E4F7C as the callee left it. Any other kind returns 0. 0x428440 is called through its original address (stdcall, ret 0x14). */
uint32_t CC_STDCALL S4R_CallSiteKind427DD0(int32_t x, int32_t row, int32_t player, int32_t kind)
{
    uint32_t r = 0u;
    *reinterpret_cast<uint32_t *>(0x006E4F7Cu) = 0u;
    if (kind == 0x3A) {
        ((int32_t (CC_STDCALL *)(int32_t, int32_t, int32_t, int32_t, int32_t))0x00428440u)(x, row, player, 0x1F, 0);
        r = *reinterpret_cast<const uint32_t *>(0x006E4F7Cu);
    } else if (kind == 0x34) {
        ((int32_t (CC_STDCALL *)(int32_t, int32_t, int32_t, int32_t, int32_t))0x00428440u)(x, row, player, 0x20, 0);
        r = *reinterpret_cast<const uint32_t *>(0x006E4F7Cu);
    }
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 0x10 (checkrets) */
    return r;
}

/* 0x523020 (stdcall, five stack arguments; ret 0x14; returns al): the row-mask conflict test of the window. L = S*y + B + x with
   S = [0x9A4134] (row stride in bytes) and B = [0x9A4140]; the arguments are x (a byte offset added directly), y (scaled), the row count,
   a pointer to one dword of row bits per row, and a mask byte replicated into all four byte lanes (M32). For each row the word is read
   MSB nibble first, eight nibbles at most; a nibble n hits when (T[n] & M32 & the dword at L_row + 4k) is nonzero, k the nibble index, the
   row pointer advancing by the stride per row. A hit returns false; no hit returns true. T is the 16-entry dword table at 0x5F91CC. A
   count of 0 runs the do-while as the original does (the counter wraps), so callers must pass at least 1. */
bool CC_STDCALL S4R_RowMaskConflict523020(int32_t x, int32_t y, uint32_t count, const uint32_t *rows, uint32_t mask)
{
    const uint32_t stride = *reinterpret_cast<const uint32_t *>(0x009A4134u);
    const uint32_t base = *reinterpret_cast<const uint32_t *>(0x009A4140u);
    const uint32_t l = stride * static_cast<uint32_t>(y) + base + static_cast<uint32_t>(x);
    const uint32_t m32 = static_cast<uint32_t>(static_cast<uint8_t>(mask)) * 0x01010101u;
    const uint32_t *const table = reinterpret_cast<const uint32_t *>(0x005F91CCu);
    uint8_t *row = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(l));
    bool result = true;
    uint32_t remaining = count;
    do {
        uint32_t w = *rows;
        if (w != 0u) {
            for (int k = 0; k < 8; ++k) {
                const uint32_t n = w >> 28;
                if ((table[n] & m32 & *reinterpret_cast<const uint32_t *>(row + 4 * k)) != 0u) {
                    result = false;
                    goto done;
                }
                w <<= 4;
                if (w == 0u) {
                    break;
                }
            }
        }
        ++rows;
        row += stride;
        --remaining;
    } while (remaining != 0u);
done:
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 0x14 (checkrets) */
    return result;
}

/* Owner low nibble of the 20-byte object record at 0x9040F8 + 20*index (index from a word map). */
static int32_t S4R_RecordOwner428440(uint32_t index)
{
    return static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(0x009040F8u + index * 20u)) & 0xFu);
}

/* True when none of the six layer maps (dword offsets at 0x681E20..0x681E34 from the flags map) has flag 0x5F at the cell. */
static bool S4R_LayersClear428440(int32_t cell)
{
    uint8_t *const flags = *reinterpret_cast<uint8_t *const *>(0x00681CF0u);
    for (uintptr_t addr = 0x00681E20u; addr < 0x00681E38u; addr += 4u) {
        const int32_t offset = *reinterpret_cast<const int32_t *>(addr);
        if ((flags[offset + cell] & 0x5Fu) != 0u) {
            return false;
        }
    }
    return true;
}

/* 0x428440 (stdcall, five stack arguments x, y, player, kind, state; ret 0x14; returns 1 or -1): the site search of the building
   helper, recursive. Cell = y*W + x with W = [0x6829A8]. Maps: flags [0x681CF0] (byte per cell), terrain [0x6829A0] (kind byte at
   cell*4+1, high nibble), owner words [0x9A4124] (object index per cell), object words [0x681DFC] (same index, used by the list rows),
   shape words [0xA094C8] (one word per cell), and six layer offsets at 0x681E20..0x681E34 (added to the flags map). Object records are
   20 bytes at 0x9040F8 with the owner in the low nibble. Candidate record R = 0x68CFB0 + 0x350*E, E = T[j] + 83*B, T the 0x1F table at
   0x5C48A4 or the 0x20 table at 0x5C48C4, B = [0x7D19B4 + 0x30*player]. j runs 0..7 when state < 10, otherwise only j = state-10.
   The three masks of R (vectors at +0x310, +0x320, +0x340) and the list at +0x2D4 are scanned element by element: element e is row
   y-b1+e, and set bit p (MSB first) is column x-b0-1+32-p. A candidate's score counts only kind-0 cells of the first mask. The best j
   has the highest score (ties keep the lower j). A state >= 10 returns on that record; a smaller state recurses twice into the two
   neighbours of the best j (order table 0x5C48E4, offsets from 0x5F7F68/0x5F7F6C), and a child that returns 1 makes the parent fail
   (this is the original's jg). Successes write T[best] to 0x6E4F7C and return 1; failures write 0 and return -1; early rejects return
   -1 without writing. The mask test goes through the virtual slot +0x40 of the object at [0x5F916C] (the same slot as 0x523020). */
int32_t CC_STDCALL S4R_SiteSearch428440(int32_t x, int32_t y, int32_t player, int32_t kind, int32_t state)
{
    const int32_t width = *reinterpret_cast<const int32_t *>(0x006829A8u);
    const int32_t last = width - 1;
    uint8_t *const flags = *reinterpret_cast<uint8_t *const *>(0x00681CF0u);
    uint8_t *const terrain = *reinterpret_cast<uint8_t *const *>(0x006829A0u);
    const uint16_t *const ownerWords = *reinterpret_cast<const uint16_t *const *>(0x009A4124u);
    const uint16_t *const shapeWords = *reinterpret_cast<const uint16_t *const *>(0x00A094C8u);
    const int32_t cell0 = y * width + x;

    if ((flags[cell0] & 0x5Fu) != 0u) {
        return -1;
    }
    if (S4R_RecordOwner428440(ownerWords[cell0]) != player) {
        return -1;
    }
    const uint32_t terrainKind = terrain[cell0 * 4 + 1] & 0xF0u;
    if (terrainKind == 0x30u) {
        if (!S4R_LayersClear428440(cell0)) {
            return -1;
        }
    } else if (terrainKind != 0x10u) {
        return -1;
    }
    const int32_t *table = nullptr;
    if (kind == 0x1F) {
        table = reinterpret_cast<const int32_t *>(0x005C48A4u);
    } else if (kind == 0x20) {
        table = reinterpret_cast<const int32_t *>(0x005C48C4u);
    } else {
        return -1;
    }
    const uint32_t b = *reinterpret_cast<const uint32_t *>(0x007D19B4u + static_cast<uint32_t>(player) * 0x30u);
    const int32_t jLow = state < 10 ? 0 : state - 10;
    const int32_t jHigh = state < 10 ? 7 : state - 10;
    int32_t best = -1;
    int32_t bestCount = 0;

    if (jLow > jHigh) {
        *reinterpret_cast<int32_t *>(0x006E4F7Cu) = 0;
        return -1;
    }
    /* Object table entries read by the mask tests (20 bytes each): the owner low nibble. */
    uint16_t *const objectWords = *reinterpret_cast<uint16_t *const *>(0x00681DFCu);

    for (int32_t j = jLow; j <= jHigh; ++j) {
        const uint32_t entry = static_cast<uint32_t>(table[j]) + 83u * b;
        const int8_t *const rec = reinterpret_cast<const int8_t *>(static_cast<uintptr_t>(0x0068CFB0u + entry * 0x350u));
        const int32_t b0 = rec[0x00];
        const int32_t b1 = rec[0x01];

        if (x + rec[0x34] <= 0 || x + rec[0x35] >= last) {
            continue;
        }
        if (y + rec[0x36] <= 0 || y + rec[0x37] >= last) {
            continue;
        }
        if ((shapeWords[(x + rec[0x2A]) + (y + rec[0x2B]) * width] & 0xC300u) != 0xC000u) {
            continue;
        }

        /* Vector test through the virtual slot +0x40 of the object at [0x5F916C]. */
        const uint32_t *const listBegin = *reinterpret_cast<const uint32_t *const *>(rec + 0x2D4);
        const uint32_t *const listEnd = *reinterpret_cast<const uint32_t *const *>(rec + 0x2D8);
        const int32_t listCount = listBegin != nullptr ? static_cast<int32_t>(listEnd - listBegin) : 0;
        void *const testObject = *reinterpret_cast<void *const *>(0x005F916Cu);
        void *const *const testVtable = *reinterpret_cast<void *const *const *>(testObject);
        typedef uint8_t(CC_THISCALL * VectorTestFn)(void *, int32_t, int32_t, int32_t, const uint32_t *, uint32_t);
        const VectorTestFn testFn = reinterpret_cast<VectorTestFn>(testVtable[16]);
        if (testFn(testObject, x - b0, y - b1, listCount, listBegin, 0x5Fu) == 0u) {
            continue;
        }

        /* Score: kind-0 cells of the first mask (vector at +0x310). Other kinds only reject. */
        int32_t score = 0;
        bool ok = true;
        const uint32_t *const firstBegin = *reinterpret_cast<const uint32_t *const *>(rec + 0x314);
        const uint32_t *const firstEnd = *reinterpret_cast<const uint32_t *const *>(rec + 0x318);
        {
            int32_t row = y - b1;
            const int32_t startCol = x - b0 - 1;
            for (const uint32_t *e = firstBegin; ok && e != firstEnd; ++e, ++row) {
                for (int bit = 31; ok && bit >= 0; --bit) {
                    if (((*e >> bit) & 1u) == 0u) {
                        continue;
                    }
                    const int32_t cell = row * width + (startCol + 32 - bit);
                    const uint32_t cellKind = terrain[cell * 4 + 1] & 0xF0u;
                    if (cellKind == 0u) {
                        if ((flags[cell] & 0x08u) != 0u || (shapeWords[cell] & 0x200u) != 0u) {
                            ok = false;
                        } else {
                            ++score;
                        }
                    } else if (cellKind == 0x10u || cellKind == 0x30u) {
                        if ((flags[cell] & 0x5Fu) != 0u) {
                            ok = false;
                        }
                    } else {
                        ok = false;
                    }
                }
            }
        }
        if (!ok || score <= bestCount) {
            continue;
        }

        /* Second mask (vector at +0x320): every set cell must be free of flag 8 and match the 0xC200 shape. */
        {
            const uint32_t *const begin = *reinterpret_cast<const uint32_t *const *>(rec + 0x324);
            const uint32_t *const end = *reinterpret_cast<const uint32_t *const *>(rec + 0x328);
            int32_t row = y - b1;
            const int32_t startCol = x - b0 - 1;
            for (const uint32_t *e = begin; ok && e != end; ++e, ++row) {
                for (int bit = 31; ok && bit >= 0; --bit) {
                    if (((*e >> bit) & 1u) == 0u) {
                        continue;
                    }
                    const int32_t cell = row * width + (startCol + 32 - bit);
                    if ((flags[cell] & 0x08u) != 0u || (shapeWords[cell] & 0xC200u) != 0xC000u) {
                        ok = false;
                    }
                }
            }
        }
        if (!ok) {
            continue;
        }

        /* Third mask (vector at +0x340): every set cell must be free of flag 8 and match the 0xCB00 shape. */
        {
            const uint32_t *const begin = *reinterpret_cast<const uint32_t *const *>(rec + 0x344);
            const uint32_t *const end = *reinterpret_cast<const uint32_t *const *>(rec + 0x348);
            int32_t row = y - b1;
            const int32_t startCol = x - b0 - 1;
            for (const uint32_t *e = begin; ok && e != end; ++e, ++row) {
                for (int bit = 31; ok && bit >= 0; --bit) {
                    if (((*e >> bit) & 1u) == 0u) {
                        continue;
                    }
                    const int32_t cell = row * width + (startCol + 32 - bit);
                    if ((flags[cell] & 0x08u) != 0u || (shapeWords[cell] & 0xCB00u) != 0xC000u) {
                        ok = false;
                    }
                }
            }
        }
        if (!ok) {
            continue;
        }

        /* List of dword rows (at +0x2D4): the owner of every set cell must be the player, and the kind must be 0x10, or 0x30 with
           the layers clear. */
        {
            int32_t row = y - b1;
            const int32_t startCol = x - b0 - 1;
            for (const uint32_t *e = listBegin; ok && e != listEnd; ++e, ++row) {
                for (int bit = 31; ok && bit >= 0; --bit) {
                    if (((*e >> bit) & 1u) == 0u) {
                        continue;
                    }
                    const int32_t cell = row * width + (startCol + 32 - bit);
                    if (S4R_RecordOwner428440(objectWords[cell]) != player) {
                        ok = false;
                        continue;
                    }
                    const uint32_t cellKind = terrain[cell * 4 + 1] & 0xF0u;
                    if (cellKind == 0x10u) {
                        continue;
                    }
                    if (cellKind == 0x30u && S4R_LayersClear428440(cell)) {
                        continue;
                    }
                    ok = false;
                }
            }
        }
        if (!ok) {
            continue;
        }

        best = j;
        bestCount = score;
    }

    uint32_t *const result = reinterpret_cast<uint32_t *>(0x006E4F7Cu);
    if (best < 0) {
        *result = 0u;
        return -1;
    }
    if (state >= 10) {
        *result = static_cast<uint32_t>(table[best]);
        return 1;
    }

    /* Recurse into the two neighbours of the best j, in the order table direction, cycling 0..5. A child that returns 1 fails the parent
       (the original's jg). */
    int32_t d = *reinterpret_cast<const int32_t *>(0x005C48E4u + static_cast<uint32_t>(best) * 4u);
    for (int child = 0; child < 2; ++child) {
        const int32_t dx = *reinterpret_cast<const int32_t *>(0x005F7F68u + static_cast<uint32_t>(d) * 8u);
        const int32_t dy = *reinterpret_cast<const int32_t *>(0x005F7F6Cu + static_cast<uint32_t>(d) * 8u);
        const int32_t r = S4R_SiteSearch428440(x + dx, y + dy, player, kind, best + 10);
        if (r > 0) {
            *result = 0u;
            return -1;
        }
        d = d < 5 ? d + 1 : 0;
    }
    *result = static_cast<uint32_t>(table[best]);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 0x14 (checkrets) */
    return 1;
}

namespace {

uint32_t CallLogicHelper4261D0(uint32_t player, uint32_t kind, uint32_t mode)
{
    return ((uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x004261D0u)(
        reinterpret_cast<void *>(uintptr_t(0x006E4F80u)), player, kind, mode);
}

uint32_t &DwordAtLogicRecord(uint8_t *base, uint32_t offset) { return *reinterpret_cast<uint32_t *>(base + offset); }

} /* namespace */

uint32_t CC_CDECL S4R_LogicRecordCommand426710(void *recordPtr, uint32_t eventFlag, uint32_t selectFlag)
{
    uint8_t *const record = static_cast<uint8_t *>(recordPtr);
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    const uint32_t race = *reinterpret_cast<const uint32_t *>(0x007D19B4u + 48u * player);
    const uint8_t selectByte = static_cast<uint8_t>(selectFlag);
    record[0x09] = selectByte;
    int32_t index = -1;
    if (selectByte != 0) {
        index = static_cast<int32_t>(((uint32_t(CC_CDECL *)(void))0x004A1D00u)());
    }

    for (uint32_t i = 0; i < 10; ++i) {
        uint8_t *const entry = record + 0x10u + 16u * i;
        const uint32_t kind = *reinterpret_cast<const uint32_t *>(record + 0x0Cu + 16u * i);
        uint32_t out1 = 0; /* entry +0x10 */
        uint32_t out2 = 0; /* entry +0x14 */
        uint8_t b0 = 0;    /* entry +0x18 */
        uint8_t b1 = 0;    /* entry +0x19 */
        uint8_t b2 = 0;    /* entry +0x1A */
        if (static_cast<int32_t>(kind) > 0 && kind < 0x53u) {
            if (index == -1) {
                CallLogicHelper4261D0(player, kind, 0u); /* the result is not stored */
                out1 = CallLogicHelper4261D0(player, kind, 1u);
            } else if (index > 0) {
                ((uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t))0x00428390u)(
                    reinterpret_cast<void *>(uintptr_t(0x006E4F80u)), player, kind, static_cast<uint32_t>(index),
                    static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&out2)), static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&out1)));
            }
            uint32_t kind2 = kind;
            if (kind == 0x1Fu) {
                kind2 = 0x3Au;
            } else if (kind == 0x20u) {
                kind2 = 0x34u;
            }
            /* the row of the table 0x68CFB0: 848 bytes (53 * 16) per index kind2 + 83 * race */
            const uintptr_t cell = 0x0068CFB0u + 848u * (kind2 + 83u * race);
            b0 = *reinterpret_cast<const uint8_t *>(cell + 3u);
            b1 = *reinterpret_cast<const uint8_t *>(cell + 2u);
            b2 = *reinterpret_cast<const uint8_t *>(cell + 4u);
        }
        DwordAtLogicRecord(entry, 0x00) = out1;
        DwordAtLogicRecord(entry, 0x04) = out2;
        entry[0x08] = b0;
        entry[0x09] = b1;
        entry[0x0A] = b2;
    }

    DwordAtLogicRecord(record, 0x04) = 0x1C;
    const unsigned type = 0x25Au + (static_cast<uint8_t>(eventFlag) != 0 ? 2u : 0u);
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    engine::CEvn_Event ev(type, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(record)));
    uint32_t result = 0;
    if (events != nullptr) {
        result = events->SendAMessage(ev) ? 1u : 0u;
    }
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_CDECL S4R_LogicRecordCommand426990(void *recordPtr, uint32_t flag)
{
    uint8_t *const record = static_cast<uint8_t *>(recordPtr);
    const uint32_t player = *reinterpret_cast<const uint32_t *>(0x007D2080u);
    const uint32_t race = *reinterpret_cast<const uint32_t *>(0x007D19B4u + 48u * player);
    for (uint32_t i = 0; i < 12; ++i) {
        uint8_t *const entry = record + 0x0Cu + 16u * i;
        const uint32_t kind = *reinterpret_cast<const uint32_t *>(entry - 4);
        if (kind == 0) {
            continue;
        }
        DwordAtLogicRecord(entry, 0x00) = CallLogicHelper4261D0(player, kind, 1u);
        DwordAtLogicRecord(entry, 0x04) = CallLogicHelper4261D0(player, kind, 0u);
        const uintptr_t cell = 0x0068CFB0u + 848u * (kind + 83u * race);
        entry[0x08] = *reinterpret_cast<const uint8_t *>(cell + 3u);
        entry[0x09] = *reinterpret_cast<const uint8_t *>(cell + 2u);
        entry[0x0A] = *reinterpret_cast<const uint8_t *>(cell + 4u);
    }

    DwordAtLogicRecord(record, 0x04) = 0x1B;
    const unsigned type = static_cast<uint8_t>(flag) != 0 ? 0x25Eu : 0x25Fu;
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    engine::CEvn_Event ev(type, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(record)));
    uint32_t result = 0;
    if (events != nullptr) {
        result = events->SendAMessage(ev) ? 1u : 0u;
    }
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4A19B0: the cursor object's record command (cdecl, record and flag; ret 0). See the declaration in CInputProcessor.hpp. */
void CC_CDECL S4R_CursorRecord4A19B0(void *record, uint32_t flag)
{
    uint8_t *const rec = static_cast<uint8_t *>(record);
    *reinterpret_cast<uint32_t *>(rec + 0x04u) = 0x21u;
    void *const object = ((void *(CC_CDECL *)())0x004A1E10u)();
    if (object != nullptr) {
        ((void(CC_THISCALL *)(void *, void *))0x0049CCB0u)(object, record);
        rec[0x08] = 1u;
    } else {
        rec[0x08] = 0u;
    }
    const unsigned type = static_cast<uint8_t>(flag) != 0 ? 0x25Cu : 0x25Au;
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    engine::CEvn_Event ev(type, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(record)));
    if (events != nullptr) {
        events->SendAMessage(ev);
    }
    S4R_NO_TAIL_JUMP();
}

/* 0x4A18C0: the cursor object's record update (cdecl, one argument; ret 0). See the declaration in CInputProcessor.hpp. */
void CC_CDECL S4R_CursorRecord4A18C0(void *record)
{
    if (record == nullptr) {
        S4R_NO_TAIL_JUMP();
        return;
    }
    uint8_t *const rec = static_cast<uint8_t *>(record);
    const uint32_t player = *reinterpret_cast<const uint32_t *>(uintptr_t(0x007D2080u));
    *reinterpret_cast<uint32_t *>(rec + 0x04u) = 0x22u;
    *reinterpret_cast<uint32_t *>(rec + 0x0Cu) = *reinterpret_cast<const uint32_t *>(uintptr_t(0x007D19B4u) + 48u * player);
    uint32_t id = 0xFFFFFFFFu;
    void *const object = ((void *(CC_CDECL *)())0x004A1E10u)();
    if (object != nullptr) {
        uint8_t *const obj = static_cast<uint8_t *>(object);
        const uint32_t current = *reinterpret_cast<const uint32_t *>(rec + 0x40u);
        id = *reinterpret_cast<const uint16_t *>(obj + 0x10u);
        if (id != current) {
            if (static_cast<uint32_t>(obj[0x12]) == player) {
                ((void(CC_THISCALL *)(void *, void *))0x0049CC40u)(object, record);
            } else {
                rec[0x08] = 0u;
            }
        }
    } else {
        rec[0x08] = 0u;
    }
    if (*reinterpret_cast<const uint32_t *>(rec + 0x40u) != id) {
        *reinterpret_cast<uint32_t *>(rec + 0x40u) = id;
        engine::IEventEngine *const events = engine::IEventEngine::Current();
        if (events != nullptr) {
            engine::CEvn_Event ev(0x25Cu, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(record)));
            events->SendAMessage(ev);
        }
    }
    S4R_NO_TAIL_JUMP();
}

/* 0x46C500: the selection count record command (cdecl, record and flag; ret 0). See the declaration in CInputProcessor.hpp. */
void CC_CDECL S4R_SelectionCounts46C500(void *record, uint32_t eventFlag)
{
    uint8_t *const rec = static_cast<uint8_t *>(record);
    for (uint32_t i = 0; i < 8u; ++i) {
        reinterpret_cast<uint32_t *>(rec)[i] = 0u;
    }
    *reinterpret_cast<uint32_t *>(rec + 0x08u) = 4u;
    *reinterpret_cast<uint32_t *>(rec + 0x10u) = 1u;
    *reinterpret_cast<uint32_t *>(rec + 0x18u) = 2u;
    const uintptr_t end = *reinterpret_cast<const uintptr_t *>(uintptr_t(0x00794C10u));
    for (uintptr_t cursor = *reinterpret_cast<const uintptr_t *>(uintptr_t(0x00794C0Cu)); cursor != end; cursor += 2u) {
        const uint16_t id = *reinterpret_cast<const uint16_t *>(cursor);
        const uint8_t *const obj = *reinterpret_cast<const uint8_t *const *>(uintptr_t(0x00738A4Cu) + 4u * id);
        const uint16_t kind = *reinterpret_cast<const uint16_t *>(obj + 0x0Cu);
        if (kind == 1u) {
            ++*reinterpret_cast<uint32_t *>(rec + 0x14u);
        } else if (kind == 2u) {
            ++*reinterpret_cast<uint32_t *>(rec + 0x1Cu);
        } else if (kind == 4u) {
            ++*reinterpret_cast<uint32_t *>(rec + 0x0Cu);
        }
    }
    *reinterpret_cast<uint32_t *>(rec + 0x04u) = 0x14u;
    const unsigned type = static_cast<uint8_t>(eventFlag) != 0 ? 0x25Cu : 0x25Au;
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    if (events != nullptr) {
        engine::CEvn_Event ev(type, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(record)));
        events->SendAMessage(ev);
    }
    S4R_NO_TAIL_JUMP();
}

/* 0x4A1D00: the cursor index (cdecl, no arguments). See the declaration in CInputProcessor.hpp. */
uint32_t CC_CDECL S4R_CursorIndex4A1D00(void)
{
    const uint32_t player = *reinterpret_cast<const uint32_t *>(uintptr_t(0x007D2080u));
    uint32_t x = 0;
    uint32_t y = 0;
    const uintptr_t self = *reinterpret_cast<const uintptr_t *>(uintptr_t(0x00A32A04u));
    ((void(CC_THISCALL *)(void *, uint32_t *, uint32_t *))0x004CA970u)(reinterpret_cast<void *>(self), &x, &y);
    const uint32_t width = *reinterpret_cast<const uint32_t *>(uintptr_t(0x006829A8u));
    if (!(x < width && y < width)) {
        S4R_NO_TAIL_JUMP();
        return 0;
    }
    const uint32_t count = *reinterpret_cast<const uint16_t *>(uintptr_t(0x0066E5FAu));
    const uint8_t *const cells = *reinterpret_cast<const uint8_t *const *>(uintptr_t(0x009A4124u));
    const uint8_t *const objects = *reinterpret_cast<const uint8_t *const *>(uintptr_t(0x00681DFCu));
    for (uint32_t i = 0; i <= count; ++i) {
        const int8_t dx = *reinterpret_cast<const int8_t *>(uintptr_t(0x0066E6ECu + 4u * i));
        const int8_t dy = *reinterpret_cast<const int8_t *>(uintptr_t(0x0066E6EDu + 4u * i));
        const uint32_t nx = x + static_cast<uint32_t>(static_cast<int32_t>(dx));
        const uint32_t ny = y + static_cast<uint32_t>(static_cast<int32_t>(dy));
        if (!(nx < width && ny < width)) {
            continue;
        }
        const uint32_t idx = width * ny + nx;
        const uint16_t cell = *reinterpret_cast<const uint16_t *>(cells + 2u * idx);
        const uint32_t owner = *reinterpret_cast<const uint32_t *>(uintptr_t(0x009040F8u) + 20u * cell) & 0xFu;
        if (owner != player) {
            continue;
        }
        const uint16_t id = *reinterpret_cast<const uint16_t *>(objects + 2u * idx);
        const uint32_t high = *reinterpret_cast<const uint32_t *>(uintptr_t(0x009040FCu) + 20u * id) >> 16;
        if (high != 0u) {
            S4R_NO_TAIL_JUMP();
            return high;
        }
    }
    S4R_NO_TAIL_JUMP();
    return 0;
}

/* 0x4CA970: the view position in cells (thiscall on self, two out-pointers; ret 8). See the declaration in CInputProcessor.hpp. */
void CC_THISCALL S4R_CursorCell4CA970(void *self, int32_t *outX, int32_t *outY)
{
    const uint8_t *const obj = static_cast<const uint8_t *>(self);
    const int32_t scale = *reinterpret_cast<const int32_t *>(obj + 0x3Cu);
    const int32_t x0 = *reinterpret_cast<const int32_t *>(obj + 0x34u) / (scale >> 16);
    *outX = x0;
    const int32_t y0 = *reinterpret_cast<const int32_t *>(obj + 0x38u) / (scale >> 17);
    *outY = y0;
    const int32_t adjusted = y0 - (y0 < 0 ? -1 : 0);
    *outX = *outX + (adjusted >> 1);
    S4R_NO_TAIL_JUMP();
}
