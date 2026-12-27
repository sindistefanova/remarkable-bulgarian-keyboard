import json, sys
ALT = {"и": ["ѝ"], "-": ["–", "—"], "$": ["€"], '"': ["„", "“", "«", "»"], "#": ["№"]}
def v(c): return [c] + ALT.get(c, [])
def L(c): return {"default": v(c), "shifted": [x.upper() for x in v(c)]}
def S(p): return {"default": v(p[0]), "shifted": v(p[1])}
SH = {"special": "shift"}
SYM = [list(zip("1234567890", "[]{}#%^*+=")), list(zip('-/:;()$&@"', "_\\|~<>€£¥•")),
       [("", ""), ("", ""), ("?", "¿"), ("!", "¡"), ("'", "'"), ("", ""), ("", "")]]
LAYOUTS = {
  # traditional phonetic (ЯВЕРТЪ)
  "phonetic": ("явертъуиопш", "асдфгхйклщч", "зьцжбнмю"),
  # BDS traditional
  "bds": ("уеишщксдзцб", "ьяаожгтнвмч", "юйъфхпрл"),
}
r1, r2, r3 = LAYOUTS[sys.argv[1]]
assert len(set(r1 + r2 + r3)) == 30
out = {"inherits": "en_US",
  "alphabetic": [[L(c) for c in r1], [L(c) for c in r2], [SH] + [L(c) for c in r3] + [{"special": "backspace", "width": 1}]],
  "symbolic": [[S(p) for p in SYM[0]], [S(p) for p in SYM[1]], [SH] + [S(p) for p in SYM[2]] + [{"special": "backspace"}]]}
json.dump(out, open(sys.argv[2], "w", encoding="utf-8"), ensure_ascii=False, indent=2)
