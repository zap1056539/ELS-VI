"""Checks the translation tables of the module, the installer and the HTML pages.

Every interface text in the C sources needs an entry, every entry needs all
languages, and the printf placeholders must match. Run: python verificar_idiomas.py
"""
from pathlib import Path
import json
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")
root = Path(__file__).resolve().parent
LANGS = 5
STRING = r'"(?:[^"\\]|\\.)*"'
SPEC = re.compile(r"%(?:%|[-0-9.]*(?:ll|l|h)?[a-zA-Z])")
# Names and plain formats that read the same in every language.
NEUTRAL = {"ELS VI", "AUTO   %02d / %d", "TEQUILA     /     WINDOWS x64     ·     v1.3.1", "Q   /   %s",
           "%.1f km/h", "—", "Consolas", "Segoe UI",
           "LPDFR", "ViceNativeELS",
           "Sin módulo identificado"}  # stored in the report, translated by the viewer
errors = []


def strip_comments(text):
    return re.sub(rf'({STRING})|//[^\n]*|/\*.*?\*/', lambda m: m.group(1) or "", text, flags=re.S)


def read_table(path, name):
    text = strip_comments(path.read_text(encoding="utf-8"))
    body = text[text.index(name + "[]={"):]
    body = body[:body.index("\n};")]
    table = {}
    for row in re.findall(r"\{\{(.*?)\}\}", body, flags=re.S):
        # A row may join adjacent literals, like any C string.
        cells = [""]
        for string, comma in re.findall(rf'L?({STRING})|(,)', row):
            if comma:
                cells.append("")
            else:
                cells[-1] += string[1:-1]
        key = cells[0]
        if key in table:
            errors.append(f"{path.name}: duplicate key {key!r}")
        if len(cells) != LANGS or not all(cells):
            errors.append(f"{path.name}: {key!r} needs {LANGS} texts, has {len(cells)}")
        for cell in cells[1:]:
            if SPEC.findall(cell) != SPEC.findall(key):
                errors.append(f"{path.name}: placeholders differ in {cell!r}")
        table[key] = cells
    # A translated text can pass through tr() again. It must not change.
    for key, cells in table.items():
        for lang, cell in enumerate(cells):
            if cell in table and lang < len(table[cell]) and table[cell][lang] != cell:
                errors.append(f"{path.name}: {cell!r} is also a key with another translation")
    return table


def calls(text, names):
    for m in re.finditer(rf"\b(?:{names})\(", text):
        depth, i, start = 1, m.end(), m.end()
        while depth and i < len(text):
            quoted = re.compile(STRING).match(text, i)
            if quoted:
                i = quoted.end()
                continue
            depth += {"(": 1, ")": -1}.get(text[i], 0)
            i += 1
        yield text[start:i - 1]


def check_sources(files, names, table):
    used = set()
    for path in files:
        text = strip_comments(path.read_text(encoding="utf-8"))
        found = [body for body in calls(text, names)]
        found += re.findall(r"(?:Name|Text|actions|lines|map|nombres)\[\]\s*=\s*\{(.*?)\};", text, flags=re.S)
        for body in found:
            for parts in re.findall(rf'(?:L?{STRING}\s*)+', body):
                value = "".join(s[1:-1] for s in re.findall(STRING, parts))
                used.add(value)
                if value not in table and value not in NEUTRAL and re.search(r"[^\W\d_]{2}", SPEC.sub("", value)):
                    errors.append(f"{path.name}: no translation for {value!r}")
    return used


lab = read_table(root / "lab/lang.h", "translations")
used = check_sources([root / "lab" / n for n in ("engine.h", "link.h", "patrol.h", "plugin.c", "presets.h")],
                     "tr|tx|strcpy|note|notify|advise|linkMsg|info|cancelPreset|autoStop", lab)
errors += [f"lang.h: unused entry {k!r}" for k in lab if k not in used and k not in
           (root / "lab/plugin.c").read_text(encoding="utf-8") + (root / "lab/link.h").read_text(encoding="utf-8")]
inst = read_table(root / "installer/idiomas.h", "traducciones")
check_sources([root / "installer/instalar.c"], "tr|aviso|error|detalle|texto|AppendMenuW|MessageBoxW", inst)

pages = 0
for name in ("Controles.html", "Ver-informes.html"):
    page = (root.parent / name).read_text(encoding="utf-8")
    texts = json.loads(re.search(r'<script type="application/json" id="texts">(.*?)</script>', page, re.S).group(1))
    for key, row in texts.items():
        pages += 1
        if set(row) != {"es", "de", "fr", "pt"} or not all(row.values()):
            errors.append(f"{name}: {key!r} needs es, de, fr and pt")
        for cell in row.values():
            if sorted(re.findall(r"\{\d\}", cell)) != sorted(re.findall(r"\{\d\}", key)):
                errors.append(f"{name}: placeholders differ in {cell!r}")

# The viewer shows report values with the same words as the module.
page = (root.parent / "Ver-informes.html").read_text(encoding="utf-8")
values = json.loads(re.search(r'<script type="application/json" id="values">(.*?)</script>', page, re.S).group(1))
for key, row in values.items():
    if key in lab and [row["en"], row["de"], row["fr"], row["pt"]] != lab[key][1:]:
        errors.append(f"Ver-informes.html: value {key!r} differs from lang.h")

print("\n".join(errors) or f"OK. {len(lab)} module, {len(inst)} installer and {pages} page texts in {LANGS} languages.")
sys.exit(bool(errors))
