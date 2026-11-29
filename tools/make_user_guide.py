"""The user guide as HTML pages for the installer (P8-09).

docs/user-guide/*.md -> <out>/index.html (from README.md) and one page per chapter, with a small stylesheet in
each page. Handles the Markdown the guide uses: headings, paragraphs, bullet and numbered lists (one level of
nesting), tables, fenced code, inline code, bold, italics and links (.md links become .html). No dependencies.

Usage: python tools/make_user_guide.py [--out build/installer/user-guide]
"""

import argparse
import html
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCE = ROOT / "docs" / "user-guide"

STYLE = """
body { font-family: "Segoe UI", system-ui, sans-serif; max-width: 52rem; margin: 2rem auto; padding: 0 1rem;
       line-height: 1.55; color: #e8e8ee; background: #16161b; }
a { color: #ff6b70; }
h1, h2, h3 { line-height: 1.25; }
h1 { border-bottom: 3px solid #e0383e; padding-bottom: .3rem; }
code { font-family: Consolas, monospace; background: #24242c; padding: .1rem .3rem; border-radius: 3px; }
pre { background: #0e0e12; padding: .8rem 1rem; border-radius: 6px; overflow-x: auto; }
pre code { background: none; padding: 0; }
table { border-collapse: collapse; margin: 1rem 0; }
th, td { border: 1px solid #3a3a46; padding: .35rem .6rem; text-align: left; vertical-align: top; }
th { background: #22222a; }
nav { margin-bottom: 1.5rem; font-size: .95rem; }
"""


def inline(text):
    text = html.escape(text, quote=False)
    parts = re.split(r"(`[^`]+`)", text)
    out = []
    for p in parts:
        if p.startswith("`") and p.endswith("`") and len(p) > 1:
            out.append("<code>" + p[1:-1] + "</code>")
            continue
        p = re.sub(r"\[([^\]]+)\]\(([^)]+)\)",
                   lambda m: '<a href="%s">%s</a>' % (re.sub(r"\.md$", ".html", m.group(2)).replace("README.html", "index.html"), m.group(1)), p)
        p = re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", p)
        p = re.sub(r"(?<![\w*])\*([^*\s][^*]*?)\*(?![\w*])", r"<em>\1</em>", p)
        out.append(p)
    return "".join(out)


def convert(md):
    lines = md.splitlines()
    out, i = [], 0
    para = []

    def flush():
        if para:
            out.append("<p>" + inline(" ".join(para)) + "</p>")
            para.clear()

    while i < len(lines):
        line = lines[i]
        if line.startswith("```"):
            flush()
            lang = line[3:].strip()
            code = []
            i += 1
            while i < len(lines) and not lines[i].startswith("```"):
                code.append(lines[i])
                i += 1
            out.append('<pre><code class="%s">%s</code></pre>' % (lang, html.escape("\n".join(code), quote=False)))
            i += 1
            continue
        m = re.match(r"(#{1,3}) (.*)", line)
        if m:
            flush()
            n = len(m.group(1))
            out.append("<h%d>%s</h%d>" % (n, inline(m.group(2)), n))
            i += 1
            continue
        if line.startswith("|"):
            flush()
            rows = []
            while i < len(lines) and lines[i].startswith("|"):
                rows.append([c.strip() for c in lines[i].strip().strip("|").split("|")])
                i += 1
            body = [r for r in rows if not all(re.fullmatch(r":?-+:?", c) for c in r if c)]
            head, rest = body[0], body[1:]
            t = ["<table><thead><tr>" + "".join("<th>%s</th>" % inline(c) for c in head) + "</tr></thead><tbody>"]
            for r in rest:
                t.append("<tr>" + "".join("<td>%s</td>" % inline(c) for c in r) + "</tr>")
            out.append("".join(t) + "</tbody></table>")
            continue
        m = re.match(r"(\s*)([-*]|\d+\.) (.*)", line)
        if m:
            flush()
            items = []  # (indent, ordered, text)
            while i < len(lines):
                mm = re.match(r"(\s*)([-*]|\d+\.) (.*)", lines[i])
                if mm:
                    items.append([len(mm.group(1)), mm.group(2)[-1] == ".", mm.group(3)])
                elif lines[i].startswith("  ") and lines[i].strip() and items:
                    items[-1][2] += " " + lines[i].strip()  # a wrapped item
                else:
                    break
                i += 1
            out.append(render_list(items))
            continue
        if not line.strip():
            flush()
        else:
            para.append(line.strip())
        i += 1
    flush()
    return "\n".join(out)


def render_list(items):
    top = items[0][0]
    tag = "ol" if items[0][1] else "ul"
    html_ = ["<%s>" % tag]
    j = 0
    while j < len(items):
        indent, _, text = items[j]
        html_.append("<li>" + inline(text))
        k = j + 1
        children = []
        while k < len(items) and items[k][0] > top:
            children.append(items[k])
            k += 1
        if children:
            html_.append(render_list(children))
        html_.append("</li>")
        j = k
    html_.append("</%s>" % tag)
    return "".join(html_)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=str(ROOT / "build" / "installer" / "user-guide"))
    args = ap.parse_args()
    out = pathlib.Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    pages = sorted(SOURCE.glob("*.md"))
    if not pages:
        print("make_user_guide: no pages in " + str(SOURCE), file=sys.stderr)
        return 1
    for page in pages:
        md = page.read_text(encoding="utf-8")
        title = next((l[2:] for l in md.splitlines() if l.startswith("# ")), page.stem)
        name = "index.html" if page.name == "README.md" else page.with_suffix(".html").name
        nav = "" if name == "index.html" else '<nav><a href="index.html">&larr; Devil-DJ user guide</a></nav>'
        doc = ('<!doctype html>\n<html lang="en"><head><meta charset="utf-8">'
               '<meta name="viewport" content="width=device-width, initial-scale=1">'
               "<title>%s</title><style>%s</style></head><body>%s\n%s\n</body></html>\n"
               % (html.escape(title), STYLE, nav, convert(md)))
        (out / name).write_text(doc, encoding="utf-8")
    print("make_user_guide: %d pages in %s" % (len(pages), out))
    return 0


if __name__ == "__main__":
    sys.exit(main())
