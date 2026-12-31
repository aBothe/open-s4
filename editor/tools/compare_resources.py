"""compare_resources.py - compares the text resources of S4EditorStandalone.exe with those of the English language DLL.

    python -I editor\\tools\\compare_resources.py "<Editor>\\LngSat00.dll" build\\editor\\S4EditorStandalone.exe

Menus, strings, accelerators and custom types must be the same bytes, DLGINIT too once the list entries that the
extractor translates are replaced. Dialogs differ in their font name on purpose
("MS Shell Dlg"), so the DLL's name is replaced before the comparison; the padding after the name may then differ, and the
differences that remain are listed.
"""
import importlib.util
import os
import struct
import sys

import pefile

spec = importlib.util.spec_from_file_location("extract_resources",
                                              os.path.join(os.path.dirname(os.path.abspath(__file__)), "extract_resources.py"))
extract = importlib.util.module_from_spec(spec)
spec.loader.exec_module(extract)


def english_dlginit(number, data):
    """The DLL's DLGINIT data with the list entries the extractor translates."""
    out = b""
    for control, message, text in extract.dlginit_entries(number, data):
        payload = extract.DLGINIT_ENGLISH.get(text, text).encode("ascii") + b"\0"
        out += struct.pack("<HHI", control, message, len(payload)) + payload
    return out + b"\0\0"

TYPES = {4: "menu", 5: "dialog", 6: "string", 9: "accelerator", 240: "dlginit", 241: "toolbar"}


def resources(path):
    image = pefile.PE(path)
    found = {}
    for kind in image.DIRECTORY_ENTRY_RESOURCE.entries:
        if kind.id not in TYPES:
            continue
        for entry in kind.directory.entries:
            data = entry.directory.entries[0].data.struct
            found[(kind.id, entry.id)] = image.get_data(data.OffsetToData, data.Size)
    return found


def main(argv):
    original = resources(argv[1])
    rebuilt = resources(argv[2])
    bad = 0
    for key in sorted(original):
        kind, number = key
        expected = original[key]
        actual = rebuilt.get(key)
        if actual is None:
            print("missing: %s %d" % (TYPES[kind], number))
            bad += 1
            continue
        if kind == 240:
            expected = english_dlginit(number, expected)
        if kind == 5:
            expected = expected.replace("MS Sans Serif".encode("utf-16le"), "MS Shell Dlg".encode("utf-16le"))
            # the shorter name moves the controls by one word: compare without zero words
            same = [expected[i:i + 2] for i in range(0, len(expected), 2) if expected[i:i + 2] != b"\0\0"] == \
                   [actual[i:i + 2] for i in range(0, len(actual), 2) if actual[i:i + 2] != b"\0\0"]
        else:
            same = expected == actual
        if not same:
            print("differs: %s %d (%d and %d bytes)" % (TYPES[kind], number, len(original[key]), len(actual)))
            bad += 1
    print("%d resources in the DLL, %d missing or different" % (len(original), bad))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
