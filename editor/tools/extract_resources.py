"""extract_resources.py - writes the non-art resources of S4Editor.exe as a text resource script.

The output is editor\\resources\\S4Editor.rc, included by editor\\resources\\editor.rc. Artwork (icons, cursors, bitmaps
and their groups) is not copied: it is listed in comments only. Every resource type that is not artwork must have a
writer below; an unknown type stops the script, so that nothing is dropped without notice.

Kept exactly: resource ids, languages, version fixed info, the order and the text of the version strings, and the
version's translation. Left blank on purpose: CompanyName and LegalCopyright.

Usage (from the repository root):
    python -I editor\\tools\\extract_resources.py "..\\..\\..\\Editor\\S4Editor.exe" editor\\resources\\S4Editor.rc
"""
import sys

import pefile

RESOURCE_TYPE_VERSION = 16
RESOURCE_TYPE_MANIFEST = 24
ARTWORK_TYPES = {1: "RT_CURSOR", 2: "RT_BITMAP", 3: "RT_ICON", 12: "RT_GROUP_CURSOR", 14: "RT_GROUP_ICON"}
BLANK_VERSION_STRINGS = {"CompanyName", "LegalCopyright"}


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


def main(argv):
    if len(argv) != 3:
        sys.stderr.write("usage: extract_resources.py <S4Editor.exe> <output.rc>\n")
        return 2
    text = build_script(argv[1])
    with open(argv[2], "w", encoding="ascii", newline="\n") as output:
        output.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
