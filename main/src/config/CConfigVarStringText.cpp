/**
 * @file CConfigVarStringText.cpp
 * @brief config::CConfigVarString text slots: Value (0x5997F0, slot 2), SetString (0x5999E0, slot 5), SetText (0x599930, slot 6)
 * @details
 *   The three functions act on the std::string at +8 (m_text). The original inlines the library string code; the
 *   copy, assign and length calls here are the members of MsvcString (msvc6_string.cpp), which do the same on the same object.
 *   The same three addresses are also slots 12, 15 and 16 of the float variable vtable 0x604E34, where they act on the
 *   same memory, so the bodies do not depend on the vtable.
 */

#include "msvc6.h"
#include "msvc6_string.h"
#include "msvc6_runtime.hpp"
#include "config/CConfigVarString.hpp"

namespace config {

/* 0x5997F0 Value (virtual slot 2 of 0x604E5C; thiscall, one stack argument: the out string; ret 4; returns out) (original listing, to its last ret):
 *   005997f0 push ecx
 *   005997f1 mov al, byte ptr [ecx + 8]
 *   005997f4 push ebx
 *   005997f5 push ebp
 *   005997f6 mov ebp, dword ptr [esp + 0x10]
 *   005997fa push esi
 *   005997fb lea esi, [ecx + 8]
 *   005997fe push edi
 *   005997ff xor edi, edi
 *   00599801 mov byte ptr [ebp], al
 *   00599804 mov dword ptr [ebp + 4], edi
 *   00599807 mov dword ptr [ebp + 8], edi
 *   0059980a mov dword ptr [ebp + 0xc], edi
 *   0059980d mov ecx, dword ptr [0x5c1558] ; MSVCP60.dll!?npos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@2IB
 *   00599813 mov dword ptr [esp + 0x10], edi
 *   00599817 mov eax, dword ptr [ecx]
 *   00599819 mov ecx, dword ptr [esi + 8]
 *   0059981c mov ebx, ecx
 *   0059981e cmp eax, ebx
 *   00599820 jae 0x599824
 *   00599822 mov ebx, eax
 *   00599824 cmp ebp, esi
 *   00599826 jne 0x59988f
 *   00599828 cmp ebx, edi
 *   0059982a mov esi, eax
 *   0059982c jbe 0x599834
 *   0059982e call dword ptr [0x5c14a4] ; MSVCP60.dll!?_Xran@std@@YAXXZ
 *   00599834 mov ecx, ebp
 *   00599836 call dword ptr [0x5c1550] ; MSVCP60.dll!?_Split@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXXZ
 *   0059983c mov eax, dword ptr [ebp + 8]
 *   0059983f sub eax, ebx
 *   00599841 cmp eax, esi
 *   00599843 jae 0x599847
 *   00599845 mov esi, eax
 *   00599847 cmp esi, edi
 *   00599849 jbe 0x59987d
 *   0059984b mov edx, dword ptr [ebp + 4]
 *   0059984e sub eax, esi
 *   00599850 add ebx, edx
 *   00599852 push eax
 *   00599853 lea eax, [ebx + esi]
 *   00599856 push eax
 *   00599857 push ebx
 *   00599858 call dword ptr [0x5c1718] ; MSVCRT.dll!memmove
 *   0059985e mov ebx, dword ptr [ebp + 8]
 *   00599861 add esp, 0xc
 *   00599864 sub ebx, esi
 *   00599866 mov ecx, ebp
 *   00599868 push edi
 *   00599869 push ebx
 *   0059986a call dword ptr [0x5c154c] ; MSVCP60.dll!?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z
 *   00599870 test al, al
 *   00599872 je 0x59987d
 *   00599874 push ebx
 *   00599875 mov ecx, ebp
 *   00599877 call dword ptr [0x5c1548] ; MSVCP60.dll!?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z
 *   0059987d mov ecx, ebp
 *   0059987f call dword ptr [0x5c1550] ; MSVCP60.dll!?_Split@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXXZ
 *   00599885 pop edi
 *   00599886 mov eax, ebp
 *   00599888 pop esi
 *   00599889 pop ebp
 *   0059988a pop ebx
 *   0059988b pop ecx
 *   0059988c ret 4
 *   0059988f cmp ebx, edi
 *   00599891 jbe 0x5998e0
 *   00599893 cmp ebx, ecx
 *   00599895 jne 0x5998e0
 *   00599897 mov eax, dword ptr [esi + 4]
 *   0059989a cmp eax, edi
 *   0059989c jne 0x5998a3
 *   0059989e mov eax, dword ptr [0x5c1478] ; MSVCP60.dll!?_C@?1??_Nullstr@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@CAPBDXZ@4DB
 *   005998a3 cmp byte ptr [eax - 1], 0xfe
 *   005998a7 jae 0x5998e0
 *   005998a9 push 1
 *   005998ab mov ecx, ebp
 *   005998ad call dword ptr [0x5c153c] ; MSVCP60.dll!?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z
 *   005998b3 mov eax, dword ptr [esi + 4]
 *   005998b6 cmp eax, edi
 *   005998b8 jne 0x5998bf
 *   005998ba mov eax, dword ptr [0x5c1478] ; MSVCP60.dll!?_C@?1??_Nullstr@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@CAPBDXZ@4DB
 *   005998bf mov dword ptr [ebp + 4], eax
 *   005998c2 mov ecx, dword ptr [esi + 8]
 *   005998c5 mov dword ptr [ebp + 8], ecx
 *   005998c8 mov edx, dword ptr [esi + 0xc]
 *   005998cb mov dword ptr [ebp + 0xc], edx
 *   005998ce mov cl, byte ptr [eax - 1]
 *   005998d1 inc cl
 *   005998d3 pop edi
 *   005998d4 mov byte ptr [eax - 1], cl
 *   005998d7 mov eax, ebp
 *   005998d9 pop esi
 *   005998da pop ebp
 *   005998db pop ebx
 *   005998dc pop ecx
 *   005998dd ret 4
 *   005998e0 push 1
 *   005998e2 push ebx
 *   005998e3 mov ecx, ebp
 *   005998e5 call dword ptr [0x5c154c] ; MSVCP60.dll!?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z
 *   005998eb test al, al
 *   005998ed je 0x599919
 *   005998ef mov esi, dword ptr [esi + 4]
 *   005998f2 cmp esi, edi
 *   005998f4 jne 0x5998fc
 *   005998f6 mov esi, dword ptr [0x5c1478] ; MSVCP60.dll!?_C@?1??_Nullstr@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@CAPBDXZ@4DB
 *   005998fc mov edi, dword ptr [ebp + 4]
 *   005998ff mov ecx, ebx
 *   00599901 mov eax, ecx
 *   00599903 shr ecx, 2
 *   00599906 rep movsd dword ptr es:[edi], dword ptr [esi]
 *   00599908 mov ecx, eax
 *   0059990a and ecx, 3
 *   0059990d rep movsb byte ptr es:[edi], byte ptr [esi]
 *   0059990f mov ecx, dword ptr [ebp + 4]
 *   00599912 mov dword ptr [ebp + 8], ebx
 *   00599915 mov byte ptr [ebx + ecx], 0
 *   00599919 pop edi
 *   0059991a mov eax, ebp
 *   0059991c pop esi
 *   0059991d pop ebp
 *   0059991e pop ebx
 *   0059991f pop ecx
 *   00599920 ret 4
 */
msvc6::MsvcString *CConfigVarString::StringValue(msvc6::MsvcString *out)
{
    /* the original (0x5997F0) copies the allocator byte of m_text into out, clears ptr, len and res with plain stores (no _Tidy),
     * then assigns the text (assign(text, 0, npos)) */
    out->allocator = m_text.allocator;
    out->ptr = nullptr;
    out->len = 0;
    out->res = 0;
    out->Assign(m_text);
    return out;
}

/* 0x599930 SetText (virtual slot 6 of 0x604E5C; thiscall, one stack argument: the text; ret 4) (original listing, to its last ret):
 *   00599930 push ebx
 *   00599931 push ebp
 *   00599932 push esi
 *   00599933 mov esi, dword ptr [esp + 0x10]
 *   00599937 push edi
 *   00599938 lea ebp, [ecx + 8]
 *   0059993b mov edi, esi
 *   0059993d or ecx, 0xffffffff
 *   00599940 xor eax, eax
 *   00599942 repne scasb al, byte ptr es:[edi]
 *   00599944 not ecx
 *   00599946 dec ecx
 *   00599947 mov ebx, ecx
 *   00599949 cmp ebx, -3
 *   0059994c jbe 0x599954
 *   0059994e call dword ptr [0x5c1560] ; MSVCP60.dll!?_Xlen@std@@YAXXZ
 *   00599954 mov ecx, dword ptr [ebp + 4]
 *   00599957 xor edx, edx
 *   00599959 cmp ecx, edx
 *   0059995b je 0x599981
 *   0059995d mov al, byte ptr [ecx - 1]
 *   00599960 test al, al
 *   00599962 je 0x599981
 *   00599964 cmp al, 0xff
 *   00599966 je 0x599981
 *   00599968 cmp ebx, edx
 *   0059996a jne 0x5999ac
 *   0059996c dec al
 *   0059996e pop edi
 *   0059996f mov byte ptr [ecx - 1], al
 *   00599972 mov dword ptr [ebp + 4], edx
 *   00599975 mov dword ptr [ebp + 8], edx
 *   00599978 mov dword ptr [ebp + 0xc], edx
 *   0059997b pop esi
 *   0059997c pop ebp
 *   0059997d pop ebx
 *   0059997e ret 4
 *   00599981 cmp ebx, edx
 *   00599983 jne 0x599996
 *   00599985 push 1
 *   00599987 mov ecx, ebp
 *   00599989 call dword ptr [0x5c153c] ; MSVCP60.dll!?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z
 *   0059998f pop edi
 *   00599990 pop esi
 *   00599991 pop ebp
 *   00599992 pop ebx
 *   00599993 ret 4
 *   00599996 mov eax, dword ptr [ebp + 0xc]
 *   00599999 cmp eax, 0x1f
 *   0059999c ja 0x5999a2
 *   0059999e cmp eax, ebx
 *   005999a0 jae 0x5999b5
 *   005999a2 push 1
 *   005999a4 mov ecx, ebp
 *   005999a6 call dword ptr [0x5c153c] ; MSVCP60.dll!?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z
 *   005999ac push ebx
 *   005999ad mov ecx, ebp
 *   005999af call dword ptr [0x5c155c] ; MSVCP60.dll!?_Copy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z
 *   005999b5 mov edi, dword ptr [ebp + 4]
 *   005999b8 mov ecx, ebx
 *   005999ba mov eax, ecx
 *   005999bc shr ecx, 2
 *   005999bf rep movsd dword ptr es:[edi], dword ptr [esi]
 *   005999c1 mov ecx, eax
 *   005999c3 and ecx, 3
 *   005999c6 rep movsb byte ptr es:[edi], byte ptr [esi]
 *   005999c8 mov ecx, dword ptr [ebp + 4]
 *   005999cb pop edi
 *   005999cc mov dword ptr [ebp + 8], ebx
 *   005999cf pop esi
 *   005999d0 mov byte ptr [ecx + ebx], 0
 *   005999d4 pop ebp
 *   005999d5 pop ebx
 *   005999d6 ret 4
 */
void CConfigVarString::SetText(const char *text)
{
    m_text.Assign(text); /* assign(text): the length by strlen, then the library assign */
}

/* 0x5999E0 SetString (virtual slot 5 of 0x604E5C; thiscall, one stack argument: the source string; ret 4) (original listing, to its last ret):
 *   005999e0 mov eax, dword ptr [0x5c1558] ; MSVCP60.dll!?npos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@2IB
 *   005999e5 push ebx
 *   005999e6 push ebp
 *   005999e7 push esi
 *   005999e8 mov esi, dword ptr [eax]
 *   005999ea push edi
 *   005999eb mov edi, dword ptr [esp + 0x14]
 *   005999ef lea ebp, [ecx + 8]
 *   005999f2 mov eax, dword ptr [edi + 8]
 *   005999f5 mov ebx, eax
 *   005999f7 cmp esi, ebx
 *   005999f9 jae 0x5999fd
 *   005999fb mov ebx, esi
 *   005999fd cmp ebp, edi
 *   005999ff jne 0x599a65
 *   00599a01 cmp dword ptr [ebp + 8], ebx
 *   00599a04 jae 0x599a0c
 *   00599a06 call dword ptr [0x5c14a4] ; MSVCP60.dll!?_Xran@std@@YAXXZ
 *   00599a0c mov ecx, ebp
 *   00599a0e call dword ptr [0x5c1550] ; MSVCP60.dll!?_Split@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXXZ
 *   00599a14 mov eax, dword ptr [ebp + 8]
 *   00599a17 sub eax, ebx
 *   00599a19 cmp eax, esi
 *   00599a1b jae 0x599a1f
 *   00599a1d mov esi, eax
 *   00599a1f test esi, esi
 *   00599a21 jbe 0x599a56
 *   00599a23 mov ecx, dword ptr [ebp + 4]
 *   00599a26 sub eax, esi
 *   00599a28 add ebx, ecx
 *   00599a2a push eax
 *   00599a2b lea edx, [ebx + esi]
 *   00599a2e push edx
 *   00599a2f push ebx
 *   00599a30 call dword ptr [0x5c1718] ; MSVCRT.dll!memmove
 *   00599a36 mov edi, dword ptr [ebp + 8]
 *   00599a39 add esp, 0xc
 *   00599a3c sub edi, esi
 *   00599a3e mov ecx, ebp
 *   00599a40 push 0
 *   00599a42 push edi
 *   00599a43 call dword ptr [0x5c154c] ; MSVCP60.dll!?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z
 *   00599a49 test al, al
 *   00599a4b je 0x599a56
 *   00599a4d push edi
 *   00599a4e mov ecx, ebp
 *   00599a50 call dword ptr [0x5c1548] ; MSVCP60.dll!?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z
 *   00599a56 mov ecx, ebp
 *   00599a58 call dword ptr [0x5c1550] ; MSVCP60.dll!?_Split@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXXZ
 *   00599a5e pop edi
 *   00599a5f pop esi
 *   00599a60 pop ebp
 *   00599a61 pop ebx
 *   00599a62 ret 4
 */
void CConfigVarString::SetString(const msvc6::MsvcString *src)
{
    m_text.Assign(*src); /* assign(src, 0, npos); aliasing (src == this) is handled by the library assign */
}

} /* namespace config */

/* thiscall thunks of the members above */
msvc6::MsvcString *CC_THISCALL S4R_CConfigVarString_Value(config::CConfigVarString *self, msvc6::MsvcString *out)
{
    msvc6::MsvcString *const result = self->config::CConfigVarString::StringValue(out);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CConfigVarString_SetText(config::CConfigVarString *self, const char *text)
{
    self->config::CConfigVarString::SetText(text);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CConfigVarString_SetString(config::CConfigVarString *self, const msvc6::MsvcString *src)
{
    self->config::CConfigVarString::SetString(src);
    S4R_NO_TAIL_JUMP();
}
