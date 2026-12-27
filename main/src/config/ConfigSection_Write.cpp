/* config/ConfigSection_Write.cpp - ConfigSection::Write (0x595CF0), the text dump of one configuration section.
 *
 * Original (thiscall, the section in ecx, one stack argument: the path; ret 4; bool in al). Its frame holds an io::CFile (name
 * "test", delimiters " /\n\r\t", field14 = 1, field2c = 0), a buffer of 0x270 bytes and a std::string value:
 *   try {
 *     file.Open(path, 0xA, trace, 0)
 *     "//" header comment, then "[name]\r\n{\r\n" (snprintf with the name)
 *     for each key of the section (the key map, in order):
 *       the element is a CConfigVar: its kind is byte +5 (1 int, 2 int array, 3 float, 4 string), its array count byte +6
 *         1: "    %s = %d\r\n"                      (slot 0)
 *         2: "    %s[%d] = " then "%d," per item, "%d" and "\r\n", the parts written one by one (slot 4); nothing when the array is null or the count is 0
 *         3: "    %s = %f\r\n"                      (slot 1, the x87 result as a double)
 *         4: "    %s = \"%s\"\r\n"                  (slot 2: a std::string out argument, copied into value, then released)
 *         other: an empty text
 *       the text is written with one CFile::Write of strlen(text) bytes (a null array writes the previous text again)
 *     Write("}\r\n", 1, 1)                          (only the "}" is written: size and count are both 1)
 *     file.Close()
 *     value released (inline release), then the CFile destructor: Close again, delimiters and name released
 *     return true
 *   } catch (CBBFileException &) {
 *     file.Close(); delimiters and name freed (Tidy); return false
 *   }
 * The value string is freed when a throw leaves the loop (the unwind action of the state that holds it).
 */
#include "msvc6.h"
#include "msvc6_crt.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "io/CFile.hpp"
#include "config/CConfigVar.hpp"
#include "config/CConfigManager.hpp"
#include "config/ConfigSection.hpp"

using config::CConfigManager;
using config::CConfigVar;
using config::ConfigSection;
using io::CFile;
using msvc6::CatchTypeFrame; /* CATCH_TYPE_TRY names it unqualified */
using msvc6::MsvcString;
using ValueNode = config::CConfigManager::ValueNode;

namespace {

/* the file name the original passes to CFile's open, write and close (BaseLib's trace name) */
constexpr const char *kSourceFileTrace = "Include\\File.h";
/* the CFile mode bits the original opens the file with */
constexpr int kWriteModeBits = 0x0A;
/* the text buffer of the original's frame (0x270 bytes; snprintf is limited to 0x1FF) */
constexpr unsigned kTextBufferSize = 0x270;
constexpr int kSnprintfLimit = 0x1FF;

/* the nil node of the section key maps (the tree's sentinel, shared by all sections) */
ValueNode *KeyMapNil()
{
    return GAME_VAR(ValueNode *, 0x00A32B78);
}

/* the element of a key node: the CConfigVar pointer at +0x1C (ValueNode::value holds it as a 32-bit word) */
CConfigVar *ElementOf(const ValueNode *node)
{
    return reinterpret_cast<CConfigVar *>(static_cast<uintptr_t>(static_cast<uint32_t>(node->value)));
}

/* in-order successor of a key node (_Tree::_Increment with the section nil node) */
ValueNode *NextKeyNode(ValueNode *node)
{
    ValueNode *nil = KeyMapNil();
    if (node->right != nil) {
        node = node->right;
        while (node->left != nil)
            node = node->left;
        return node;
    }
    ValueNode *parent = node->parent;
    while (node == parent->right) {
        node = parent;
        parent = parent->parent;
    }
    if (node->right != parent)
        node = parent;
    return node;
}

/* the original's CFile::Write of the text in buffer: strlen bytes, as one item */
void WriteText(CFile *file, const char *text)
{
    S4R_CFile_Write(file, text, 1, strlen(text), kSourceFileTrace, 0);
}

/* the text of one configuration variable is formatted into buffer (and written by the caller) */
void FormatVariable(CFile *file, char *buffer, const char *name, CConfigVar *variable, MsvcString *value)
{
    switch (static_cast<unsigned>(variable->m_flag5) - 1u) {
    case 0: {
        int32_t number = ((int32_t(CC_THISCALL *)(void *))VFUNC(variable, 0))(variable);
        crt_sprintf(buffer, "    %s = %d\r\n", name, number);
        break;
    }
    case 1: {
        int32_t *numbers = ((int32_t * (CC_THISCALL *)(void *))VFUNC(variable, 4))(variable);
        unsigned count = variable->m_flag6;
        if (numbers != nullptr && count != 0) {
            crt_sprintf(buffer, "    %s[%d] = ", name, count);
            WriteText(file, buffer);
            for (unsigned index = 0; index + 1 < count; ++index) {
                crt_sprintf(buffer, "%d,", numbers[index]);
                WriteText(file, buffer);
            }
            crt_sprintf(buffer, "%d", numbers[count - 1]);
            WriteText(file, buffer);
            crt_sprintf(buffer, "\r\n");
        }
        break;
    }
    case 2: {
        double number = ((double(CC_THISCALL *)(void *))VFUNC(variable, 1))(variable);
        crt_sprintf(buffer, "    %s = %f\r\n", name, number);
        break;
    }
    case 3: {
        MsvcString text; /* the out argument of slot 2: built by the callee */
        ((MsvcString * (CC_THISCALL *)(void *, MsvcString *))VFUNC(variable, 2))(variable, &text);
        value->Assign(text);
        text.ReleaseShared();
        crt_sprintf(buffer, "    %s = \"%s\"\r\n", name, value->CStr());
        break;
    }
    default:
        crt_sprintf(buffer, "");
        break;
    }
}

/* the body of the try block: the header, the keys, the closing brace, then the close of the file and the release of value */
__attribute__((noinline)) void WriteSectionBody(ConfigSection *section, CFile *file, const char *path)
{
    MsvcString value;
    value.InitEmpty();
    msvc6::UnwindGuard releaseValue([&value] { value.Free(); });

    char buffer[kTextBufferSize];
    S4R_CFile_OpenC(file, path, kWriteModeBits, kSourceFileTrace, 0);
    crt_sprintf(buffer, "//\r\n// Automatically generated file. Do not edit!\r\n// \r\n\r\n");
    WriteText(file, buffer);
    crt_snprintf(buffer, kSnprintfLimit, "[%s]\r\n{\r\n", section->name.CStr());
    WriteText(file, buffer);

    ValueNode *head = reinterpret_cast<ValueNode *>(section->keys.head);
    for (ValueNode *node = head->left; node != head; node = NextKeyNode(node)) {
        FormatVariable(file, buffer, node->key.CStr(), ElementOf(node), &value);
        WriteText(file, buffer);
    }

    S4R_CFile_Write(file, "}\r\n", 1, 1, kSourceFileTrace, 0);
    S4R_CFile_Close(file, kSourceFileTrace, 0);
    value.ReleaseShared();
    releaseValue.Dismiss();
}

} /* namespace */

/* 0x595CF0 (thiscall, one stack argument: the path; ret 4; bool in al) */
bool ConfigSection::Write(const char *path)
{
    CFile file{};
    file.name.Init("test");
    file.field14 = 1;
    file.delimiters.Init(" /\n\r\t");
    file.field2c = 0;
    file.vptr = VTBL_CFile;

    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        WriteSectionBody(this, &file, path);
        CatchType_End(frame);
        /* the CFile destructor: Close again, then the delimiters and the name are released */
        file.vptr = VTBL_CFile;
        S4R_CFile_Close(&file, kSourceFileTrace, 0);
        file.delimiters.ReleaseShared();
        file.name.ReleaseShared();
        return true;
    }

    /* catch (CBBFileException &): the file is closed, the strings are freed */
    S4R_CFile_Close(&file, kSourceFileTrace, 0);
    file.delimiters.Free();
    file.name.Free();
    return false;
}

/* hook thunk of 0x595CF0 */
bool CC_THISCALL S4R_ConfigSection_Write(config::ConfigSection *self, const char *path)
{
    bool written = self->Write(path);
    S4R_NO_TAIL_JUMP();
    return written;
}
