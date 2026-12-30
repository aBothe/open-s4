#!/usr/bin/env python3
"""Puts the figures of tools/independence.py into the table of docs/independence.md and adds one note sentence.

usage (from the repository root): independence_doc.py <output of independence.py> "<note sentence>"
"""
import re
import sys

LABELS = (('code addresses', 'dll code'), ('vtable addresses', 'dll vtable'), ('data addresses written', 'dll written'),
          ('data addresses only read', 'dll read'), ('data addresses only passed around', 'dll address'),
          ('constants (', 'dll constant'), ('import slots', 'dll import'),
          ('addresses the sources write as literals', 'source literals'))
figures = open(sys.argv[1], encoding='utf-8-sig', errors='replace').read()
if not re.search(r'dll code\s+\d', figures):
    figures = open(sys.argv[1], encoding='utf-16').read()
path = 'docs/independence.md'
text = open(path, encoding='utf-8', newline='').read()
for label, key in LABELS:
    value = re.search(key + r'\s+(\d+)', figures)[1]
    text, count = re.subn(r'(\| %s[^|]*(?:\|[^|\n]*){3}\| )\d+( \|)' % re.escape(label),
                          lambda m: m.group(1) + value + m.group(2), text, count=1)
    assert count == 1, label
anchor = '<!-- notes:'
assert anchor in text, anchor
text = text.replace(anchor, '- ' + sys.argv[2] + '\n' + anchor, 1)
open(path, 'w', encoding='utf-8', newline='').write(text)
