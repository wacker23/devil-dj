"""Every TRANS("...") string in src/ has a Korean entry in src/app/lang/ko.txt (P8-05).

Fails (exit 1) when one is missing, so a new English string can't ship untranslated; lists the table's entries no
code uses (a warning). Usage: python tools/check_translations.py [--write-missing FILE]
"""

import argparse
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
TABLE = ROOT / "src" / "app" / "lang" / "ko.txt"

LITERAL = r'"((?:[^"\\]|\\.)*)"'
# One literal, or adjacent literals the compiler joins: TRANS("a " "b").
TRANS = re.compile(r"\b(?:NEEDS_)?TRANS\s*\(\s*((?:" + LITERAL + r"\s*)+)\)")  # NEEDS_TRANS: kept in a table
PIECE = re.compile(LITERAL)
ENTRY = re.compile(r"^\s*" + LITERAL + r"\s*=\s*" + LITERAL + r"\s*$")


def unescape(s):
    return s.replace('\\"', '"').replace("\\\\", "\\")


def used():
    keys = {}
    for path in sorted((ROOT / "src").rglob("*")):
        if path.suffix not in (".cpp", ".h"):
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        for m in TRANS.finditer(text):
            key = unescape("".join(p.group(1) for p in PIECE.finditer(m.group(1))))
            keys.setdefault(key, f"{path.relative_to(ROOT)}:{text.count(chr(10), 0, m.start()) + 1}")
    return keys


def table():
    entries = {}
    for line in TABLE.read_text(encoding="utf-8").splitlines():
        m = ENTRY.match(line)
        if m:
            entries[unescape(m.group(1))] = unescape(m.group(2))
    return entries


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--write-missing", help="append the missing keys to this file as table lines (to translate)")
    args = ap.parse_args()
    keys, entries = used(), table()
    missing = [k for k in keys if k not in entries]
    unused = [k for k in entries if k not in keys]
    empty = [k for k, v in entries.items() if not v.strip()]
    for k in unused:
        print(f"check_translations: unused entry: {k!r}")
    if args.write_missing and missing:
        with open(args.write_missing, "a", encoding="utf-8") as f:
            for k in missing:
                f.write('"%s" = ""\n' % k.replace('"', '\\"'))
    if missing or empty:
        for k in missing:
            print(f"check_translations: MISSING Korean for {k!r} ({keys[k]})")
        for k in empty:
            print(f"check_translations: EMPTY Korean for {k!r}")
        return 1
    print(f"check_translations: {len(keys)} strings, all in Korean ({len(unused)} unused entries)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
