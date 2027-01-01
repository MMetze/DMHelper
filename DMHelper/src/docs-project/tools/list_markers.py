"""List the open review markers in the guide sources.

Markers are HTML comments in doc-src/**/*.md:
  <!-- VERIFY: ... -->       behaviour read from code but not yet confirmed in the running app
  <!-- VERIFY (user): ... -->  a decision or check only the maintainer can make
  <!-- SCREENSHOT: ... -->   a picture to capture
A tag in brackets, such as (user) or (macOS), is printed at the start of the item as [user].

Usage (from DMHelper/src):
  python docs-project/tools/list_markers.py              # Markdown checklist on stdout
  python docs-project/tools/list_markers.py --count      # counts only (for the release checklist)

Standard library only.
"""
import argparse
import re
from pathlib import Path

SRC_ROOT = Path(__file__).resolve().parents[2]
DOC_SRC = SRC_ROOT / "doc-src"
MARKER = re.compile(r"<!--\s*(VERIFY(?:\s*\([^)]*\))?|SCREENSHOT)\s*:?\s*(.*?)-->", re.S)
TAG = re.compile(r"\(([^)]*)\)")
HEADING = re.compile(r"^#{1,3}\s+(.*?)\s*(\{#([A-Za-z0-9_-]+)[^}]*\})?\s*$")


def markers():
    for path in sorted(DOC_SRC.rglob("*.md")):
        if path.name == "README.md":
            continue
        text = path.read_text(encoding="utf-8")
        headings = []
        for number, line in enumerate(text.splitlines(), 1):
            match = HEADING.match(line)
            if match:
                headings.append((number, match.group(1), match.group(3)))
        for match in MARKER.finditer(text):
            line = text.count("\n", 0, match.start()) + 1
            section = next(((title, anchor) for n, title, anchor in reversed(headings) if n <= line), ("", None))
            kind = "SCREENSHOT" if match.group(1).startswith("SCREENSHOT") else "VERIFY"
            tag = TAG.search(match.group(1))
            body = " ".join(match.group(2).split())
            if tag:
                body = f"[{tag.group(1).strip()}] {body}"
            yield path.relative_to(SRC_ROOT).as_posix(), line, kind, section, body


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--count", action="store_true", help="print counts only")
    options = parser.parse_args()

    found = list(markers())
    if options.count:
        for kind in ("VERIFY", "SCREENSHOT"):
            print(f"{kind}: {sum(1 for m in found if m[2] == kind)}")
        return

    for kind, title in (("VERIFY", "Check in the app"), ("SCREENSHOT", "Screenshots to capture")):
        items = [m for m in found if m[2] == kind]
        print(f"### {title} ({len(items)})\n")
        current = None
        for path, line, _, (section, _anchor), body in items:
            if path != current:
                print(f"\n**{path}**\n")
                current = path
            where = f" ({section})" if section else ""
            print(f"- [ ] `{path.split('/')[-1]}:{line}`{where}: {body}")
        print()


if __name__ == "__main__":
    main()
