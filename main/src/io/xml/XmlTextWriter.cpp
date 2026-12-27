/**
 * @file XmlTextWriter.cpp
 * @brief io::xml::XmlTextWriter: the level functions of the XML text writer (0x5A1660, 0x5A1690)
 */

#include "io/xml/XmlTextWriter.hpp"

namespace {
/* 0x5A1570: the line function of the writer, still original (thiscall, no arguments, plain ret) */
constexpr uintptr_t kCloseLineAddr = 0x005A1570u;
} // namespace

namespace io {
namespace xml {

/* 0x5A1660 (thiscall, no arguments; ret 0). The depth is stored before the line functions run, since they read it. */
void XmlTextWriter::EnterLevel()
{
    ++depth;
    if ((suspended & 1) == 0) {
        FlushPending();
        CloseLine();
        pending = 0;
    }
}

/* 0x5A1690 (thiscall, no arguments; ret 0). The depth is read after the line functions, as the original does. */
void XmlTextWriter::LeaveLevel()
{
    if ((suspended & 1) == 0) {
        if (pending != 0) {
            FlushPending();
            CloseLine();
        }
        MarkLevelLeft();
    }
}

/* 0x5A16C0 (thiscall, no arguments; ret 0) */
void XmlTextWriter::MarkLevelLeft()
{
    pending = 1;
    --depth;
}

/* 0x5A1570 (original, called by its address) */
void XmlTextWriter::CloseLine()
{
    reinterpret_cast<void(CC_THISCALL *)(XmlTextWriter *)>(kCloseLineAddr)(this);
}

} // namespace xml
} // namespace io

void CC_THISCALL S4R_XmlTextWriter_EnterLevel(io::xml::XmlTextWriter *self)
{
    self->EnterLevel();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_XmlTextWriter_LeaveLevel(io::xml::XmlTextWriter *self)
{
    self->LeaveLevel();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_XmlTextWriter_MarkLevelLeft(io::xml::XmlTextWriter *self)
{
    self->MarkLevelLeft();
    S4R_NO_TAIL_JUMP();
}
