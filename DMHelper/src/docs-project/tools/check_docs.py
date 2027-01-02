"""Check the built DMHelper guides and the feature crosswalk.

Run after doc-src/build_docs.py (from DMHelper/src):
  python docs-project/tools/check_docs.py

Errors (exit code 1):
  - an in-page link whose #anchor doesn't exist
  - a link to another guide that doesn't exist or lacks the #anchor
  - an image that wasn't embedded (missing source file)
  - a PDF bookmark whose title doesn't match a heading (Chrome bug guard, see doc-src/shared/guide.css)
  - a feature-coverage.csv row that isn't excluded but has no valid guide_section, or points at a missing anchor
Warnings: excluded rows that still have a guide_section; sections in guides that aren't built yet.

Standard library only.
"""
import argparse
import csv
import json
import re
import sys
from collections import Counter
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote

SRC_ROOT = Path(__file__).resolve().parents[2]                # DMHelper/src
DEFAULT_BUILT = SRC_ROOT.parent / "out" / "docs"
DEFAULT_CSV = SRC_ROOT / "docs-project" / "feature-coverage.csv"
# Guides that features may point at before they are built by build_docs.py
PENDING_GUIDES = {}  # e.g. {"ruleset": "WP4 (Ruleset & Templates guide)"} while a guide is being written
SECTION_PATTERN = re.compile(r"^([a-z0-9-]+)(?:#([A-Za-z0-9_-]+))?$")


class GuideParser(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.ids, self.links, self.images, self.headings = set(), [], [], []
        self._heading_depth, self._heading_text = 0, []

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if "id" in attrs:
            self.ids.add(attrs["id"])
        if tag == "a" and "href" in attrs:
            self.links.append(attrs["href"])
        if tag == "img":
            self.images.append(attrs.get("src", ""))
        if re.fullmatch(r"h[1-6]", tag):
            self._heading_depth += 1
            self._heading_text = []

    def handle_endtag(self, tag):
        if re.fullmatch(r"h[1-6]", tag) and self._heading_depth:
            self._heading_depth -= 1
            self.headings.append(" ".join("".join(self._heading_text).split()))

    def handle_data(self, data):
        if self._heading_depth:
            self._heading_text.append(data)


def parse_html(path):
    parser = GuideParser()
    parser.feed(path.read_text(encoding="utf-8"))
    return parser


def pdf_string(raw):
    """Decode a PDF literal '(...)' body or hex '<...>' body."""
    if raw.startswith("<"):
        data = bytes.fromhex(raw[1:-1])
        return data[2:].decode("utf-16-be") if data[:2] == b"\xfe\xff" else data.decode("latin-1")
    body = raw[1:-1]
    out, i = [], 0
    escapes = {"n": "\n", "r": "\r", "t": "\t", "b": "\b", "f": "\f", "(": "(", ")": ")", "\\": "\\"}
    while i < len(body):
        ch = body[i]
        if ch == "\\" and i + 1 < len(body):
            nxt = body[i + 1]
            if nxt in escapes:
                out.append(escapes[nxt]); i += 2; continue
            octal = re.match(r"[0-7]{1,3}", body[i + 1:])
            if octal:
                out.append(chr(int(octal.group(0), 8))); i += 1 + len(octal.group(0)); continue
            i += 1; continue
        out.append(ch); i += 1
    text = "".join(out)
    if text.startswith("\xfe\xff"):
        text = text[2:].encode("latin-1").decode("utf-16-be")
    return text


def pdf_bookmarks(path):
    # Chrome writes uncompressed outline objects: /Title (..) or /Title <FEFF..>
    data = path.read_bytes().decode("latin-1")
    titles = re.findall(r"/Title\s*(\((?:\\.|[^\\)])*\)|<[0-9A-Fa-f\s]*>)", data)
    return [" ".join(pdf_string(t.replace("\n", "") if t.startswith("<") else t).split()) for t in titles]


def main():
    parser = argparse.ArgumentParser(description="Check built guides and the feature crosswalk.")
    parser.add_argument("--built", type=Path, default=DEFAULT_BUILT, help=f"build output folder (default: {DEFAULT_BUILT})")
    parser.add_argument("--csv", type=Path, default=DEFAULT_CSV, help="feature-coverage.csv")
    options = parser.parse_args()

    errors, warnings = [], []
    info_path = options.built / "build-info.json"
    if not info_path.exists():
        print(f"ERROR: {info_path} not found; run doc-src/build_docs.py first", file=sys.stderr)
        return 1
    info = json.loads(info_path.read_text(encoding="utf-8"))

    guides = {}
    for key, files in info["guides"].items():
        html = options.built / files["html"]
        if not html.exists():
            errors.append(f"{key}: {html.name} listed in build-info.json but missing")
            continue
        guides[key] = {"files": files, "parsed": parse_html(html)}
    by_filename = {g["files"]["html"]: key for key, g in guides.items()}

    for key, guide in guides.items():
        parsed = guide["parsed"]
        for href in parsed.links:
            if re.match(r"^[a-z]+:", href):
                continue                                       # external (http:, mailto:, data:)
            target, _, anchor = href.partition("#")
            target = unquote(target)
            if not target:
                if anchor not in parsed.ids:
                    errors.append(f"{key}: broken in-page link #{anchor}")
                continue
            other = by_filename.get(target)
            if other is None:
                if not (options.built / target).exists() and not (SRC_ROOT / "doc" / target).exists():
                    errors.append(f"{key}: link to missing file {target}")
            elif anchor and anchor not in guides[other]["parsed"].ids:
                errors.append(f"{key}: link to {target}#{anchor}, which has no such anchor")
        for src in parsed.images:
            if not src.startswith("data:"):
                errors.append(f"{key}: image not embedded (missing file?): {src}")

        pdf_name = guide["files"].get("pdf")
        if pdf_name and (options.built / pdf_name).exists():
            headings = set(parsed.headings)
            for title in pdf_bookmarks(options.built / pdf_name):
                if title not in headings:
                    errors.append(f"{key}: PDF bookmark doesn't match any heading: {title!r}")

    # Crosswalk: every included feature points at an existing guide section
    with options.csv.open(encoding="utf-8", newline="") as handle:
        rows = list(csv.DictReader(handle))
    per_section = Counter()
    for row in rows:
        fid, section, excluded = row["feature_id"], row["guide_section"].strip(), row["doc_status"] == "excluded"
        if excluded:
            if section:
                warnings.append(f"{fid}: excluded but has guide_section {section}")
            continue
        if not section:
            errors.append(f"{fid}: no guide_section")
            continue
        match = SECTION_PATTERN.match(section)
        if not match:
            errors.append(f"{fid}: guide_section {section!r} isn't 'guide' or 'guide#anchor'")
            continue
        guide_key, anchor = match.groups()
        per_section[section] += 1
        if guide_key in PENDING_GUIDES:
            continue
        if guide_key not in guides:
            errors.append(f"{fid}: guide_section {section} names an unknown or unbuilt guide")
        elif anchor and anchor not in guides[guide_key]["parsed"].ids:
            errors.append(f"{fid}: guide_section {section}: no such anchor in {guides[guide_key]['files']['html']}")
    for key, reason in PENDING_GUIDES.items():
        pending = sum(n for s, n in per_section.items() if s.split("#")[0] == key)
        if pending:
            warnings.append(f"{pending} features point at '{key}', not built yet: {reason}")

    print(f"Checked {len(guides)} guide(s), {len(rows)} feature rows.")
    print("Features per section:")
    for section, count in sorted(per_section.items()):
        print(f"  {count:4}  {section}")
    for message in warnings:
        print(f"WARNING: {message}")
    for message in errors:
        print(f"ERROR: {message}")
    print(f"{len(errors)} error(s), {len(warnings)} warning(s)")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
