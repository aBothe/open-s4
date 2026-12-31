"""extract_resources.py - writes the non-art resources of the editor's files as text resource scripts.

Two modes:

1. S4Editor.exe -> editor\\resources\\S4Editor.rc (the version resource, included by editor\\resources\\editor.rc):
       python -I editor\\tools\\extract_resources.py "..\\..\\..\\Editor\\S4Editor.exe" editor\\resources\\S4Editor.rc

2. The English language module Editor\\LngSat00.dll -> editor\\resources\\LngSat00.rc
   (included by editor\\standalone\\S4EditorStandalone.rc):
       python -I editor\\tools\\extract_resources.py --lng "..\\..\\..\\Editor" editor\\resources

Artwork (cursors, bitmaps, icons and their groups) is not copied: it is listed in comments only and stays in the game's
LngSat DLL. Every other resource type needs a writer below; an unknown type stops the script, so that nothing is dropped.

Kept exactly: resource ids, styles, extended styles, fonts (point size, face, weight, italic, charset), the text of every
string, menu item flags, accelerator flags and keys, toolbar buttons, combo box entries of DLGINIT. The generated script
is checked byte for byte with the resource data of the DLL by editor\\tools\\compare_resources.py.

Language: only the English module is written (LngSat00.dll; its text is English, LngSat01.dll is German and is not
imported). The standalone exe takes its texts from this script; its resources are tagged 0x0409 (English).

Version info of S4Editor.exe: left blank on purpose are CompanyName and LegalCopyright.
"""
import struct
import sys

import pefile

RESOURCE_TYPE_MENU = 4
RESOURCE_TYPE_DIALOG = 5
RESOURCE_TYPE_STRING = 6
RESOURCE_TYPE_ACCELERATOR = 9
RESOURCE_TYPE_VERSION = 16
RESOURCE_TYPE_DLGINIT = 240
RESOURCE_TYPE_TOOLBAR = 241
ARTWORK_TYPES = {1: "RT_CURSOR", 2: "RT_BITMAP", 3: "RT_ICON", 12: "RT_GROUP_CURSOR", 14: "RT_GROUP_ICON"}
BLANK_VERSION_STRINGS = {"CompanyName", "LegalCopyright"}

# Artwork that the standalone exe replaces by text (see editor\src\resources\ReplacedBitmap.hpp for the original ids and what
# they showed). Logo 120: the picture in the about box (dialog 119). Portraits: the six pictures of each garrison dialog
# (144, 237, 238, 268); the text is the same for all of them, no code maps a picture to a soldier type.
SS_TYPE_MASK = 0x1F
SS_CENTER = 0x01
REPLACED_ARTWORK_TEXT = {
    120: "The Settlers IV",
    **{identifier: "Soldier" for identifier in (
        204, 206, 207, 209, 210, 212,
        213, 215, 216, 218, 219, 221,
        222, 224, 225, 227, 228, 230,
        249, 251, 252, 254, 255, 257)},
}

# only LngSat00.dll (English) is written; (primary, sublanguage) of its LANGUAGE statement in the standalone exe
LANGUAGE_OF_MODULE = {0: (0x09, 0x01)}

DS_SETFONT = 0x40
DIALOG_CLASS_NAMES = {0x80: "BUTTON", 0x81: "EDIT", 0x82: "STATIC", 0x83: "LISTBOX", 0x84: "SCROLLBAR", 0x85: "COMBOBOX"}
MENU_POPUP = 0x10
MENU_END = 0x80
MENU_ITEM_FLAG_WORDS = {0x0001: "GRAYED", 0x0002: "INACTIVE", 0x0008: "CHECKED", 0x0020: "MENUBARBREAK",
                        0x0040: "MENUBREAK", 0x4000: "HELP"}
ACCELERATOR_FLAG_WORDS = {0x02: "NOINVERT", 0x04: "SHIFT", 0x08: "CONTROL", 0x10: "ALT"}
ACCELERATOR_VIRTUAL_KEY = 0x01
ACCELERATOR_END = 0x80


def leaves(pe):
    """Yields (type id, name id, language id, data bytes) of every resource leaf, in the file's order."""
    for type_entry in pe.DIRECTORY_ENTRY_RESOURCE.entries:
        if type_entry.name is not None:
            raise ValueError("named resource type %s is not supported" % type_entry.name)
        for name_entry in type_entry.directory.entries:
            if name_entry.name is not None:
                raise ValueError("named resource %s is not supported" % name_entry.name)
            for language_entry in name_entry.directory.entries:
                data_entry = language_entry.data.struct
                data = pe.get_data(data_entry.OffsetToData, data_entry.Size)
                yield type_entry.id, name_entry.id, language_entry.id, data


def rc_text(value):
    """A version string as an rc string literal. Only ASCII is written; the blanked strings are the only others."""
    if any(ord(character) > 0x7E or (ord(character) < 0x20 and character not in "\t") for character in value):
        raise ValueError("non-ASCII version string %r: write it by hand" % value)
    return '"' + value.replace('"', '""') + '"'


def version_resource(pe, language_id, name_id):
    fixed = pe.VS_FIXEDFILEINFO[0]
    lines = []
    lines.append("LANGUAGE 0x%x, 0x%x" % (language_id & 0xFF, language_id >> 10))
    lines.append("%d VERSIONINFO" % name_id)
    lines.append("FILEVERSION %d,%d,%d,%d" % (fixed.FileVersionMS >> 16, fixed.FileVersionMS & 0xFFFF,
                                             fixed.FileVersionLS >> 16, fixed.FileVersionLS & 0xFFFF))
    lines.append("PRODUCTVERSION %d,%d,%d,%d" % (fixed.ProductVersionMS >> 16, fixed.ProductVersionMS & 0xFFFF,
                                                fixed.ProductVersionLS >> 16, fixed.ProductVersionLS & 0xFFFF))
    lines.append("FILEFLAGSMASK 0x%xL" % fixed.FileFlagsMask)
    lines.append("FILEFLAGS 0x%xL" % fixed.FileFlags)
    lines.append("FILEOS 0x%xL" % fixed.FileOS)
    lines.append("FILETYPE 0x%xL" % fixed.FileType)
    lines.append("FILESUBTYPE 0x%xL" % fixed.FileSubtype)
    lines.append("BEGIN")
    string_tables = []
    translations = []
    for file_info in pe.FileInfo[0]:
        if file_info.Key == b"StringFileInfo":
            string_tables = file_info.StringTable
        elif file_info.Key == b"VarFileInfo":
            translations = [var for var in file_info.Var if var.entry.get(b"Translation") is not None]
    if len(string_tables) != 1:
        raise ValueError("expected one string table, found %d" % len(string_tables))
    table = string_tables[0]
    lines.append('    BLOCK "StringFileInfo"')
    lines.append("    BEGIN")
    language_block = table.LangID.decode("ascii") if isinstance(table.LangID, bytes) else str(table.LangID)
    lines.append('        BLOCK "%s"' % language_block)
    lines.append("        BEGIN")
    for key, value in table.entries.items():
        name = key.decode("ascii")
        text = "" if name in BLANK_VERSION_STRINGS else value.decode("utf-8")
        lines.append("            VALUE %s, %s" % (rc_text(name), rc_text(text)))
    lines.append("        END")
    lines.append("    END")
    lines.append('    BLOCK "VarFileInfo"')
    lines.append("    BEGIN")
    if len(translations) != 1:
        raise ValueError("expected one translation, found %d" % len(translations))
    words = parse_translation(translations[0].entry[b"Translation"])
    lines.append("        VALUE \"Translation\", %s" % ", ".join("0x%04x" % word for word in words))
    lines.append("    END")
    lines.append("END")
    return "\n".join(lines)


def parse_translation(value):
    """The translation words of a VarFileInfo entry. pefile keeps them as the text '0x0407 0x04b0'."""
    text = value.decode("ascii") if isinstance(value, bytes) else str(value)
    return [int(word, 16) for word in text.split()]


def build_script(exe_path):
    pe = pefile.PE(exe_path)
    header = [
        "// S4Editor.rc - the non-art resources of Editor\\S4Editor.exe, generated by editor\\tools\\extract_resources.py.",
        "// Do not edit by hand: change the generator and run it again. Included by editor\\resources\\editor.rc.",
        "// Artwork is not copied (see the comments below); the editor's own artwork goes in another file.",
        "",
    ]
    body = []
    artwork = []
    for type_id, name_id, language_id, data in leaves(pe):
        if type_id in ARTWORK_TYPES:
            artwork.append("// not copied: %s id %d language 0x%04x, %d bytes (artwork)"
                           % (ARTWORK_TYPES[type_id], name_id, language_id, len(data)))
        elif type_id == RESOURCE_TYPE_VERSION:
            body.append(version_resource(pe, language_id, name_id))
        else:
            raise ValueError("resource type %d (id %d, language 0x%04x) has no writer" % (type_id, name_id, language_id))
    return "\n".join(header + ["// artwork in S4Editor.exe, listed only:"] + artwork + [""] + body) + "\n"


# ---------------------------------------------------------------------------------------------------------------------
# the language modules: menus, dialogs, strings, accelerators, DLGINIT and toolbars (no artwork)


class ArtworkReference(ValueError):
    """A dialog whose control names an artwork resource by ordinal (a bitmap or icon): it is not copied, see module_script."""

    def __init__(self, dialog_id, artwork_id):
        super().__init__("dialog %d shows artwork %d" % (dialog_id, artwork_id))
        self.dialog_id = dialog_id
        self.artwork_id = artwork_id


class Reader:
    """Little-endian reads of a resource's bytes, with the string and ordinal forms of the dialog and menu templates."""

    def __init__(self, data):
        self.data = data
        self.position = 0

    def word(self):
        value = struct.unpack_from("<H", self.data, self.position)[0]
        self.position += 2
        return value

    def signed_word(self):
        value = struct.unpack_from("<h", self.data, self.position)[0]
        self.position += 2
        return value

    def dword(self):
        value = struct.unpack_from("<I", self.data, self.position)[0]
        self.position += 4
        return value

    def byte(self):
        value = self.data[self.position]
        self.position += 1
        return value

    def align_dword(self):
        self.position = (self.position + 3) & ~3

    def text(self):
        """A zero-terminated UTF-16 string."""
        end = self.position
        while self.data[end:end + 2] != b"\0\0":
            end += 2
        value = self.data[self.position:end].decode("utf-16-le")
        self.position = end + 2
        return value

    def text_or_ordinal(self):
        """A menu or class or title: 0xFFFF and a word for an ordinal, else a string. Returns ("ord", n) or ("str", s)."""
        if struct.unpack_from("<H", self.data, self.position)[0] == 0xFFFF:
            self.position += 2
            return ("ord", self.word())
        return ("str", self.text())

    def at_end(self):
        return self.position >= len(self.data)


def rc_string(text):
    """A text as an rc string literal: quotes doubled, control characters as C escapes or three octal digits (no hex
    escapes: in a narrow string they take two digits only), the rest as written (UTF-8, code page 65001)."""
    out = []
    for character in text:
        if character == '"':
            out.append('""')
        elif ord(character) < 0x20:
            out.append({"\t": "\\t", "\n": "\\n", "\r": "\\r"}.get(character, "\\%03o" % ord(character)))
        else:
            out.append(character)
    return '"' + "".join(out) + '"'


def rc_ascii_text(text):
    """A text that the DLGINIT data holds as ANSI bytes: only ASCII is written."""
    if any(ord(character) > 0x7E or (ord(character) < 0x20) for character in text):
        raise ValueError("non-ASCII or control text in an ANSI resource %r: write it by hand" % text)
    return rc_string(text)


def rc_flags(flags, names, where):
    out = []
    for bit, name in names.items():
        if flags & bit:
            out.append(name)
            flags &= ~bit
    if flags:
        raise ValueError("%s: flags 0x%x have no rc keyword" % (where, flags))
    return out


def menu_items(reader, depth):
    """The items of one menu list (until the item with MF_END), as rc lines."""
    lines = []
    indent = "    " * depth
    while True:
        flags = reader.word()
        if flags & MENU_POPUP:
            text = reader.text()
            if flags & ~(MENU_POPUP | MENU_END):
                raise ValueError("popup %r with flags 0x%x: write it by hand" % (text, flags))
            lines.append("%sPOPUP %s" % (indent, rc_string(text)))
            lines.append("%sBEGIN" % indent)
            lines.extend(menu_items(reader, depth + 1))
            lines.append("%sEND" % indent)
        else:
            identifier = reader.word()
            text = reader.text()
            options = rc_flags(flags & ~MENU_END, MENU_ITEM_FLAG_WORDS, "menu item %r" % text)
            line = "%sMENUITEM %s, %d" % (indent, rc_string(text), identifier)
            if options:
                line += ", " + ", ".join(options)
            lines.append(line)
        if flags & MENU_END:
            return lines


def menu_resource(name, data):
    reader = Reader(data)
    if reader.word() != 0 or reader.word() != 0:
        raise ValueError("menu %d: only the plain MENU header (version 0, no header) is written" % name)
    lines = ["%d MENU" % name, "BEGIN"]
    lines.extend(menu_items(reader, 1))
    lines.append("END")
    if not reader.at_end():
        raise ValueError("menu %d: %d bytes after the items" % (name, len(data) - reader.position))
    return "\n".join(lines)


def accelerator_resource(name, data):
    if len(data) % 8:
        raise ValueError("accelerator table %d: %d bytes is not a whole number of entries" % (name, len(data)))
    lines = ["%d ACCELERATORS" % name, "BEGIN"]
    for offset in range(0, len(data), 8):
        flags, key, command, padding = struct.unpack_from("<HHHH", data, offset)
        if padding != 0:
            raise ValueError("accelerator table %d: padding 0x%x" % (name, padding))
        last = bool(flags & ACCELERATOR_END)
        flags &= ~ACCELERATOR_END
        if not flags & ACCELERATOR_VIRTUAL_KEY:
            raise ValueError("accelerator table %d: ASCII keys are not written (key 0x%x)" % (name, key))
        options = ["VIRTKEY"] + rc_flags(flags & ~ACCELERATOR_VIRTUAL_KEY, ACCELERATOR_FLAG_WORDS, "accelerator")
        lines.append("    0x%x, %d, %s" % (key, command, ", ".join(options)))
        if last != (offset == len(data) - 8):
            raise ValueError("accelerator table %d: the end flag is not on the last entry" % name)
    lines.append("END")
    return "\n".join(lines)


def toolbar_resource(name, data):
    version, width, height, count = struct.unpack_from("<HHHH", data, 0)
    if version != 1 or len(data) != 8 + 2 * count:
        raise ValueError("toolbar %d: unexpected header %r" % (name, data[:8]))
    lines = ["%d TOOLBAR %d, %d" % (name, width, height), "BEGIN"]
    for index in range(count):
        identifier = struct.unpack_from("<H", data, 8 + 2 * index)[0]
        lines.append("    SEPARATOR" if identifier == 0 else "    BUTTON %d" % identifier)
    lines.append("END")
    return "\n".join(lines)


# the English DLL has German list entries in dialog 265 (random map): the standalone is English only
DLGINIT_ENGLISH = dict(
    [("%d0 %% Landmasse" % tenth, "%d0 %% land" % tenth) for tenth in range(1, 10)]
    + [("Keine", "None"), ("Horizontal", "Horizontal"), ("Vertikal", "Vertical"), ("Beide Achsen", "Both axes"),
       ("Wenig Rohstoffe", "Few raw materials"), ("Mittlere Rohstoffmenge", "Medium raw materials"),
       ("Viele Rohstoffe", "Many raw materials")])


def dlginit_entries(name, data):
    """The (control, message, text) entries of a DLGINIT resource, which ends with a zero word."""
    if len(data) < 2 or struct.unpack_from("<H", data, len(data) - 2)[0] != 0:
        raise ValueError("DLGINIT %d: no zero word at the end" % name)
    reader = Reader(data[:-2])
    entries = []
    while not reader.at_end():
        identifier = reader.word()
        message = reader.word()
        length = reader.dword()
        payload = data[reader.position:reader.position + length]
        reader.position += length
        if message not in (0x0403, 0x0180):
            raise ValueError("DLGINIT %d: message 0x%x is not a string entry: write it by hand" % (name, message))
        if payload[-1:] != b"\0":
            raise ValueError("DLGINIT %d: entry %d does not end with a NUL byte" % (name, identifier))
        entries.append((identifier, message, payload[:-1].decode("ascii")))
    return entries


def dlginit_resource(name, data):
    # raw data of type 240: the resource compiler's own DLGINIT statement drops the entry lengths
    lines = ["%d 240" % name, "BEGIN"]
    for identifier, message, text in dlginit_entries(name, data):
        text = DLGINIT_ENGLISH.get(text, text)
        lines.append('    %d, 0x%x, %dL, "%s\\0",' % (identifier, message, len(text) + 1, rc_ascii_text(text)[1:-1]))
    lines += ["    0", "END"]
    return "\n".join(lines)


def string_blocks(data_by_block):
    """The string tables: each block holds sixteen strings, id = (block - 1) * 16 + index. Every id is written, also the
    empty ones, so that the block is the same in the rc."""
    lines = []
    for block_id in sorted(data_by_block):
        base = (block_id - 1) * 16
        data = data_by_block[block_id]
        reader = Reader(data)
        lines.append("STRINGTABLE")
        lines.append("BEGIN")
        for index in range(16):
            length = reader.word()
            text = data[reader.position:reader.position + 2 * length].decode("utf-16-le")
            reader.position += 2 * length
            lines.append("    %d, %s" % (base + index, rc_string(text)))
        lines.append("END")
        if not reader.at_end():
            raise ValueError("string block %d: %d bytes after its sixteen strings" % (block_id, len(data) - reader.position))
    return lines


def dialog_resource(name, data):
    extended = struct.unpack_from("<H", data, 2)[0] == 0xFFFF
    reader = Reader(data)
    if extended:
        reader.word()                                   # dlgVer (1)
        reader.word()                                   # signature (0xFFFF)
        help_identifier = reader.dword()
        extended_style = reader.dword()
        style = reader.dword()
    else:
        style = reader.dword()
        extended_style = reader.dword()
    count = reader.word()
    x, y, cx, cy = reader.signed_word(), reader.signed_word(), reader.signed_word(), reader.signed_word()
    menu = reader.text_or_ordinal()
    dialog_class = reader.text_or_ordinal()
    title = reader.text_or_ordinal()
    if title[0] != "str":
        raise ValueError("dialog %d: an ordinal title is written by hand" % name)
    font = None
    if style & DS_SETFONT:
        if extended:
            point_size = reader.word()
            weight = reader.word()
            italic = reader.byte()
            charset = reader.byte()
            face = reader.text()
            font = (point_size, face, weight, italic, charset)
        else:
            point_size = reader.word()
            face = reader.text()
            font = (point_size, face)
    keyword = "DIALOGEX" if extended else "DIALOG"
    header = "%d %s %d, %d, %d, %d" % (name, keyword, x, y, cx, cy)
    if extended and help_identifier:
        header += ", %d" % help_identifier
    lines = [header, "STYLE 0x%08x" % style]
    if extended_style:
        lines.append("EXSTYLE 0x%08x" % extended_style)
    if title[1]:
        lines.append("CAPTION %s" % rc_string(title[1]))
    if menu[0] == "ord" or menu[1]:
        if menu[0] != "str":
            raise ValueError("dialog %d: an ordinal menu is written by hand" % name)
        lines.append("MENU %s" % rc_string(menu[1]))
    if dialog_class[0] != "str" or dialog_class[1]:
        raise ValueError("dialog %d: a dialog class is written by hand" % name)
    if font is not None:
        if extended:
            # the standalone exe uses "MS Shell Dlg" for Wine compatibility (same point size); MS Sans Serif is the DLL's name
            face = "MS Shell Dlg" if font[1] == "MS Sans Serif" else font[1]
            lines.append("FONT %d, %s, %d, %d, %d" % (font[0], rc_string(face), font[2], font[3], font[4]))
        else:
            face = "MS Shell Dlg" if font[1] == "MS Sans Serif" else font[1]
            lines.append("FONT %d, %s" % (font[0], rc_string(face)))
    lines.append("BEGIN")
    for _ in range(count):
        reader.align_dword()
        if extended:
            item_help = reader.dword()
            item_extended = reader.dword()
            item_style = reader.dword()
            ix, iy, icx, icy = reader.signed_word(), reader.signed_word(), reader.signed_word(), reader.signed_word()
            item_identifier = reader.dword()
        else:
            item_style = reader.dword()
            item_extended = reader.dword()
            ix, iy, icx, icy = reader.signed_word(), reader.signed_word(), reader.signed_word(), reader.signed_word()
            item_identifier = reader.word()
            item_help = 0
        item_class = reader.text_or_ordinal()
        item_title = reader.text_or_ordinal()
        creation = reader.word()
        reader.position += creation
        if creation:
            raise ValueError("dialog %d: creation data of a control is written by hand" % name)
        if item_title[0] != "str":
            # a bitmap or icon of the language DLL: the standalone exe has none, so the control becomes a text
            if item_title[1] not in REPLACED_ARTWORK_TEXT:
                raise ArtworkReference(name, item_title[1])
            item_title = ("str", REPLACED_ARTWORK_TEXT[item_title[1]])
            item_style = (item_style & ~SS_TYPE_MASK) | SS_CENTER
        if item_class[0] == "ord":
            class_text = "0x%04x" % item_class[1]
        else:
            class_text = rc_string(item_class[1])
        if item_identifier == 0xFFFFFFFF:
            identifier_text = "-1"
        else:
            identifier_text = "%d" % item_identifier
        line = "    CONTROL %s, %s, %s, 0x%08x, %d, %d, %d, %d" % (
            rc_string(item_title[1]), identifier_text, class_text, item_style, ix, iy, icx, icy)
        if item_extended or item_help:
            line += ", 0x%08x" % item_extended
        if item_help:
            line += ", %d" % item_help
        lines.append(line)
    lines.append("END")
    if not reader.at_end():
        raise ValueError("dialog %d: %d bytes after its controls" % (name, len(data) - reader.position))
    return "\n".join(lines)


def module_script(module_path, number, language_id):
    pe = pefile.PE(module_path)
    primary, sublanguage = LANGUAGE_OF_MODULE[number]
    lines = [
        "// LngSat%02d.rc - the menus, dialogs, strings, accelerators, DLGINIT and toolbars of %s (language %s)."
        % (number, module_path.split("\\")[-1].split("/")[-1], language_id),
        "// Generated by editor\\tools\\extract_resources.py --lng. Do not edit by hand: change the generator and run it again.",
        "// Artwork (bitmaps, icons, cursors) is not copied: it stays in the game's LngSat DLL (see the comments below).",
        "// Code page 65001: the file is UTF-8, the strings are UTF-16 in the resources, as in the DLL.",
        "#pragma code_page(65001)",
        "",
    ]
    artwork = []
    strings = {}
    body = []
    lines.append("LANGUAGE 0x%02x, 0x%02x" % (primary, sublanguage))
    pending = []
    for type_id, name_id, language_id, data in leaves(pe):
        if type_id in ARTWORK_TYPES:
            artwork.append("// not copied: %s id %d, %d bytes (artwork)" % (ARTWORK_TYPES[type_id], name_id, len(data)))
            continue
        if type_id == RESOURCE_TYPE_STRING:
            strings[name_id] = data
            continue
        if type_id == RESOURCE_TYPE_VERSION:
            pending.append("// version information: not written here (see S4Editor.rc)")
            continue
        if type_id == RESOURCE_TYPE_MENU:
            body.append(menu_resource(name_id, data))
        elif type_id == RESOURCE_TYPE_DIALOG:
            try:
                body.append(dialog_resource(name_id, data))
            except ArtworkReference as reference:
                # the control shows a bitmap or icon of the LngSat module: the dialog is not copied, the standalone
                # takes it from the module of the language (mainwindow::ArtModule)
                artwork.append("// not copied: dialog %d shows artwork id %d (the dialog is loaded from the LngSat module)"
                               % (reference.dialog_id, reference.artwork_id))
        elif type_id == RESOURCE_TYPE_ACCELERATOR:
            body.append(accelerator_resource(name_id, data))
        elif type_id == RESOURCE_TYPE_DLGINIT:
            body.append(dlginit_resource(name_id, data))
        elif type_id == RESOURCE_TYPE_TOOLBAR:
            body.append(toolbar_resource(name_id, data))
        else:
            raise ValueError("resource type %d (id %d) has no writer" % (type_id, name_id))
    # the string blocks come after the other resources, in the order of their ids
    body.extend(string_blocks(strings))
    return "\n".join(lines + ["// artwork, listed only:"] + artwork + pending + [""] + body) + "\n"


def build_module_scripts(editor_folder, output_folder):
    names = {0: "English"}
    for number in sorted(LANGUAGE_OF_MODULE):
        module_path = "%s\\LngSat%02d.dll" % (editor_folder.rstrip("\\/"), number)
        text = module_script(module_path, number, names[number])
        output_path = "%s\\LngSat%02d.rc" % (output_folder.rstrip("\\/"), number)
        with open(output_path, "w", encoding="utf-8", newline="\n") as output:
            output.write(text)


def main(argv):
    if len(argv) == 4 and argv[1] == "--lng":
        build_module_scripts(argv[2], argv[3])
        return 0
    if len(argv) != 3:
        sys.stderr.write("usage: extract_resources.py <S4Editor.exe> <output.rc>\n"
                         "       extract_resources.py --lng <Editor folder> <output folder>\n")
        return 2
    text = build_script(argv[1])
    with open(argv[2], "w", encoding="ascii", newline="\n") as output:
        output.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
