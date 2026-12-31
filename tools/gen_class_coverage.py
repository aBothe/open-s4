"""Write docs/class-coverage.md: which RTTI classes of S4_Main.exe the source tree defines and hooks.

Usage: python -I tools/gen_class_coverage.py [repository root]   (default: the repository of this script)
"""
import datetime, re, subprocess, sys, pathlib
root = (pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else pathlib.Path(__file__).parents[1]).resolve()
out = subprocess.run([sys.executable, "-I", str(root / "tools/rtti.py"), str(root.parents[1] / "S4_Main.exe")], capture_output=True, text=True, encoding="utf-8", errors="replace").stdout
classes = {}
for line in out.splitlines():
    m = re.match(r"\.\?AV(.+?)@@\s+vtable (\w+)", line)
    if not m:
        continue
    name = m.group(1)
    if name.startswith("?$") or "@" in name:
        name = name.split("@")[0] if name.count("@") == 0 else name
        if name.startswith("?$"):
            key = name
        else:
            key = name.split("@")[0]
    else:
        key = name
    classes.setdefault(key, m.group(2))
src = root / "main" / "src"
decl = {}
# headers first: a class defined in a header and again locally in a .cpp is listed with its header
for p in sorted([*src.rglob("*"), *(root / "common").rglob("*")], key=lambda p: (p.suffix not in (".hpp", ".h"), p)):
    if p.suffix not in (".hpp", ".h", ".cpp", ".inc"):
        continue
    text = p.read_text(encoding="utf-8", errors="replace")
    for m in re.finditer(r"^\s*(?:class|struct)\s+(\w+)\s*(?:final\s*)?(?::(?!:)[^;{]*)?\{", text, re.M):
        decl.setdefault(m.group(1), str(p.relative_to(src)).replace("\\", "/"))
hooks = re.findall(r'"([^"]*)"\},?\s*$', (root / "main/src/GameStart.cpp").read_text(encoding="utf-8", errors="replace"), re.M)
rows = []
cov = dec = nd = 0
for name in sorted(classes, key=lambda s: s.lower()):
    vt = classes[name]
    simple = name
    d = decl.get(simple, "")
    h = sum(1 for x in hooks if re.search(r"(?<![A-Za-z0-9_])" + re.escape(simple) + r"(?![A-Za-z0-9_])", x))
    if d and h:
        status = "covered (declared, hooked)"; cov += 1
    elif d:
        status = "declared only"; dec += 1
    else:
        status = "not declared"; nd += 1
    rows.append(f"| {name} | {vt} | {status} | {d} | {h} |")
total = len(classes)
head = ["# Class coverage (RTTI classes of S4_Main.exe, %s)" % datetime.date.today(), "",
        'Generated from `tools\\rtti.py` (the binary\'s RTTI names) and the source tree: "declared" = a `class` or `struct` definition (forward declarations do not count) under `main\\src`; "hook entries" = the hook-table entries whose name mentions the class. Library and template classes (MSVC runtime, BaseLib, CRT) are listed too and show as not declared. Approximate, see docs/open-points.md.', "",
        "| class | vtable | status | declared in | hook entries |", "|---|---|---|---|---:|"]
totals = f"Totals: covered {cov}, declared only {dec}, not declared {nd}, of {total} distinct names."
if not classes:
    sys.exit("no RTTI classes read from S4_Main.exe; docs/class-coverage.md left unchanged")
(root / "docs/class-coverage.md").write_text("\n".join(head + rows + ["", totals, ""]), encoding="utf-8")
print(totals)

