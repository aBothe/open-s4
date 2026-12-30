#!/usr/bin/env python3
"""Measures what still depends on the game's engine DLLs (docs/independence.md, "Engine DLLs").

usage: enginedependence.py <S4_Main.exe> [--program build/S4Rebuild.exe] [--update] [--exports DLL]

Per DLL:
  imports    exports that S4_Main.exe or a game DLL imports (what the game's own binaries use)
  functions  found by dllfuncs.py; hooked: hook rows in main/src; open: functions without one (0 for a replaced DLL)
  data B, rsrc B  writable data and resources
  addresses  literals in the sources inside the DLL's image, past its header page (0x10000000 is also a flag); slots: of those, the exe's import slots of its functions
  names      mangled names of its exports in the sources (the .def files are counted as "program")
  program    functions of the DLL that the built S4Rebuild.exe imports: the DLL is needed to start
  loads      strings in the sources that name the DLL file (LoadLibrary, GetModuleHandle, GetProcAddress, hooks)
  calls      virtual calls into objects of the DLL (tools/enginedependence_calls.txt: DLL, file, pattern)
--update writes tools/enginedependence_baseline.json and refuses when a figure has risen. --exports lists the
imported exports of one DLL with their importers.

A function counted as open may be statically linked library code: the script cannot tell the two apart. A DLL whose
whole interface is replaced (REPLACED) has no open functions.
"""
import argparse
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # -I leaves the script's folder out

import pefile

import dllfuncs

ENGINE = ["VideoEngine", "EventEngine", "SoundEngine", "BB_Support", "MapAccess", "GuiEngine2", "MapGenerator",
          "EconomyAI", "GfxEngine", "S4_BBGCClient", "RTComp", "Utility"]
# a game DLL that neither the exe nor another DLL imports or names: listed so that nothing is overlooked
OTHER = ["SaveGameAccess"]
HERE = os.path.dirname(os.path.abspath(__file__))
SOURCES = os.path.join(HERE, "..", "main")
BASELINE = os.path.join(HERE, "enginedependence_baseline.json")
# replaced by the rebuild and no longer loaded (launcher/launcher.cpp): no function of theirs is left to port
# BB_Support is still mapped, because GfxEngine.dll imports one function of it, which is redirected to the rebuild
REPLACED = ["SoundEngine", "VideoEngine", "EventEngine", "MapGenerator", "MapAccess", "GuiEngine2", "BB_Support", "S4_BBGCClient", "Utility", "EconomyAI", "RTComp"]
# figures that no step may raise ("hooked" only grows)
FALLING = ["imports", "open", "addresses", "slots", "names", "program", "loads", "calls"]


def source_files():
    for folder, _, files in os.walk(SOURCES):
        for name in files:
            if name.endswith((".cpp", ".hpp", ".h", ".inc", ".def")):
                with open(os.path.join(folder, name), encoding="latin-1") as source:
                    yield name, source.read()


def without_comments(text):
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    return re.sub(r"//[^\n]*", " ", text)


def imports_of(path):
    pe = pefile.PE(path, fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
    for library in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []):
        yield library.dll.decode().rsplit(".", 1)[0].lower(), [
            (i.name.decode() if i.name else "ordinal%d" % i.ordinal, i.address) for i in library.imports]


def virtual_calls():
    """DLL -> how often the patterns of enginedependence_calls.txt match their file"""
    count = {}
    with open(os.path.join(HERE, "enginedependence_calls.txt")) as rows:
        for row in rows:
            if row.startswith("#") or not row.strip():
                continue
            dll, path, pattern = row.split(None, 2)
            path = os.path.join(HERE, "..", path)
            if os.path.exists(path):
                with open(path, encoding="latin-1") as source:
                    count[dll] = count.get(dll, 0) + len(re.findall(pattern.strip(), without_comments(source.read())))
    return count


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("exe")
    parser.add_argument("--program", default=os.path.join(HERE, "..", "build", "S4Rebuild.exe"))
    parser.add_argument("--update", action="store_true")
    parser.add_argument("--exports")
    arguments = parser.parse_args()
    folder = os.path.dirname(os.path.abspath(arguments.exe))
    names = [n for n in ENGINE + OTHER if os.path.exists(os.path.join(folder, n + ".dll"))]

    used = {n.lower(): {} for n in names}  # dll -> export -> importers
    slots = {n.lower(): set() for n in names}  # the exe's import slots
    for importer, path in [("S4_Main", arguments.exe)] + [(n, os.path.join(folder, n + ".dll")) for n in names]:
        for library, imported in imports_of(path):
            if library in used:
                for name, address in imported:
                    used[library].setdefault(name, []).append(importer)
                    if importer == "S4_Main":
                        slots[library].add(address)
    if arguments.exports:
        for name, importers in sorted(used[arguments.exports.lower()].items()):
            print(name, ",".join(importers))
        return 0

    with open(os.path.join(HERE, "enginedependence_converted.txt")) as source:
        converted = {int(line, 16) for line in source if line.startswith("0x")}
    program = {library: len(imported) for library, imported in imports_of(arguments.program)}
    calls = virtual_calls()
    hooked_rows, values, mangled, strings = set(), [], [], []
    for name, text in source_files():
        code = without_comments(text)
        rows = re.compile(r"\{\s*(0x1[0-9A-Fa-f]{7})[uU]?\s*,\s*\{[^}]*\}")
        hooked_rows.update(int(a, 16) for a in rows.findall(code))
        code = rows.sub("", code)
        if name != "ExeWipe.cpp" and not name.startswith("DllStarts"):
            values.extend(int(a, 16) for a in re.findall(r"\b0x([0-9A-Fa-f]{6,8})[uU]?\b", code))
        if not name.endswith(".def"):
            strings.extend(s for line in code.splitlines() if "S4R_Log" not in line
                           for s in re.findall(r'"((?:[^"\\\n]|\\.)*)"', line) if not line.lstrip().startswith("#include"))
            mangled.extend(re.findall(r"\?\??[A-Za-z0-9_]+@[A-Za-z0-9_@?$]*@@[A-Za-z0-9_@?$]+", code))

    figures = {}
    print("%-14s %7s %9s %6s %6s %8s %8s %9s %5s %5s %7s %5s %5s" % (
        "DLL", "imports", "functions", "hooked", "open", "data B", "rsrc B", "addresses", "slots", "names", "program",
        "loads", "calls"))
    for name in names:
        dll = dllfuncs.Dll(os.path.join(folder, name + ".dll"))
        functions = dllfuncs.inventory(dll)
        real = [a for a, f in functions.items() if dllfuncs.kind(dll, f) in ("code", "seh")]
        base, size = dll.base, dll.pe.OPTIONAL_HEADER.SizeOfImage
        hooked = [a for a in hooked_rows if base <= a < base + size]  # as many as the game log installs
        data = sum(s.Misc_VirtualSize for s in dll.pe.sections if s.Characteristics & 0x80000000)
        resources = sum(s.Misc_VirtualSize for s in dll.pe.sections if s.Name.startswith(b".rsrc"))
        exports = set(dll.exports.values())
        figure = {
            "imports": len(used[name.lower()]),
            "functions": len(real),
            "hooked": len(hooked),
            "open": 0 if name in REPLACED else len([a for a in real if a not in hooked_rows | converted]),
            "data": data,
            "resources": resources,
            "addresses": sum(1 for v in values if base + 0x1000 <= v < base + size),
            "slots": sum(1 for v in values if v in slots[name.lower()]),
            "names": sum(1 for m in mangled if m in exports),
            "program": program.get(name.lower(), 0),
            "loads": sum(1 for s in strings if re.search(r"(?i)\b%s(\.dll)?$" % name, s)),
            "calls": calls.get(name, 0),
        }
        figures[name] = figure
        print("%-14s %7d %9d %6d %6d %8d %8d %9d %5d %5d %7d %5d %5d" % (
            name, figure["imports"], figure["functions"], figure["hooked"], figure["open"], data, resources,
            figure["addresses"], figure["slots"], figure["names"], figure["program"], figure["loads"], figure["calls"]))

    if os.path.exists(BASELINE):
        with open(BASELINE) as source:
            baseline = json.load(source)
        risen = ["%s %s %d -> %d" % (n, k, baseline[n][k], figures[n][k])
                 for n in figures if n in baseline for k in FALLING if k in baseline[n] and figures[n][k] > baseline[n][k]]
        for line in risen:
            print("risen:", line)
        if risen:
            return 1
    if arguments.update:
        with open(BASELINE, "w", newline="\r\n") as out:
            json.dump(figures, out, indent=1)
            out.write("\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
