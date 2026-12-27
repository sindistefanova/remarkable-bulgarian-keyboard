# Turns rmpp-lang's Bulgarian keymap files into C++ tables.
import sys
def load(path):
    keys, alt = {}, {}
    for line in open(path, encoding="utf-8"):
        line = line.rstrip("\n")
        if not line or line.startswith("#"): continue
        k, _, v = line.partition(" = ")
        parts = v.split(" ")
        lo, hi = parts[0], (parts[1] if len(parts) > 1 else parts[0])
        (alt if k.startswith("altgr.") else keys)[k.replace("altgr.", "")] = (lo, hi)
    return keys, alt
def ch(c):
    if ord(c) < 128: return {'"': '\\"', '\\': '\\\\'}.get(c, c)
    return f"\\u{ord(c):04x}"
def cstr(s): return 'u"' + "".join(ch(c) for c in s) + '"'
out = ["// Generated from rmpp-lang (GPL-3.0); layout data from xkeyboard-config symbols/bg,",
       "// Copyright (C) 1999, 2000, 2007, 2009 by Anton Zinoviev <anton@lml.bas.bg>.",
       "struct KeyEntry { char base; const char16_t *lo; const char16_t *hi; };"]
for name, f in [("traditional", "keymap-traditional.conf"), ("phonetic", "keymap-phonetic.conf"), ("bds", "keymap.conf")]:
    keys, alt = load(f)
    for tag, tbl in [("", keys), ("_altgr", alt)]:
        rows = [f"    {{'{chr(92)+k if k in (chr(92), chr(39)) else k}', {cstr(lo)}, {cstr(hi)}}}," for k, (lo, hi) in tbl.items()]
        out.append(f"static const KeyEntry k_{name}{tag}[] = {{\n" + "\n".join(rows) + "\n    {0, nullptr, nullptr}\n};")
open(sys.argv[1], "w", encoding="utf-8").write("\n".join(out) + "\n")
