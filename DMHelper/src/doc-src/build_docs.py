"""Build the DMHelper user guides from Markdown into HTML and PDF.

Pipeline (see doc-src/README.md):
  Markdown chapters --pandoc--> one self-contained HTML file per guide
  HTML --headless Chromium print--> PDF (same stylesheet, @media print rules)

Standard library only. Requires pandoc (pinned version below) and Chrome or Edge.

Usage (from DMHelper/src):
  python doc-src/build_docs.py                 # build all guides into ../out/docs
  python doc-src/build_docs.py users-guide     # build one guide
  python doc-src/build_docs.py --html-only     # skip the PDF step
  python doc-src/build_docs.py --publish       # also copy outputs into doc/ (release step, WP6)
"""
import argparse
import datetime
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

# Pinned toolchain. Change deliberately, and rebuild and review every guide when you do.
PANDOC_VERSION = "3.11"
MIN_BROWSER_MAJOR = 131  # first Chromium with CSS @page margin boxes (page numbers)
BROWSER_TIMEOUT_SECONDS = 300
PANDOC_TIMEOUT_SECONDS = 300
TOC_DEPTH = 2

SRC_ROOT = Path(__file__).resolve().parent.parent        # DMHelper/src
DOC_SRC = SRC_ROOT / "doc-src"
SHARED = DOC_SRC / "shared"
STYLESHEET = SHARED / "guide.css"
DEFAULT_OUT = SRC_ROOT.parent / "out" / "docs"           # DMHelper/out/docs (not shipped)
PUBLISH_DIR = SRC_ROOT / "doc"                           # shipped with the app
VERSION_HEADER = SRC_ROOT / "dmversion.h"

# Output names must stay as they are: the app opens these files by name
# (welcomeframe.cpp, Help dialog, File ribbon).
GUIDES = {
    "users-guide": {
        "title": "DM Helper User's Guide",
        "source": DOC_SRC / "users-guide",
        "output": "DM Helper Users Guide",
        "number_sections": True,
    },
    "getting-started": {
        "title": "DM Helper Getting Started",
        "source": DOC_SRC / "getting-started",
        "output": "DM Helper Getting Started",
        "number_sections": False,
    },
    "ruleset": {
        "title": "DM Helper Ruleset and Templates",
        "source": DOC_SRC / "ruleset",
        "output": "DM Helper Ruleset and Templates",
        "number_sections": True,
    },
}

BROWSER_CANDIDATES = [
    r"C:\Program Files\Google\Chrome\Application\chrome.exe",
    r"C:\Program Files (x86)\Google\Chrome\Application\chrome.exe",
    r"C:\Program Files\Microsoft\Edge\Application\msedge.exe",
    r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
    "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
    "/Applications/Microsoft Edge.app/Contents/MacOS/Microsoft Edge",
]


def fail(message):
    print(f"ERROR: {message}", file=sys.stderr)
    sys.exit(1)


def app_version():
    text = VERSION_HEADER.read_text(encoding="utf-8")
    parts = []
    for name in ("MAJOR", "MINOR", "ENGINEERING"):
        match = re.search(rf"DMHELPER_{name}_VERSION\s*=\s*(\d+)", text)
        if not match:
            fail(f"DMHELPER_{name}_VERSION not found in {VERSION_HEADER}")
        parts.append(match.group(1))
    return ".".join(parts)


def find_pandoc(allow_other_version):
    pandoc = shutil.which("pandoc")
    if not pandoc:
        fail("pandoc not found on PATH (https://pandoc.org/installing.html, version " + PANDOC_VERSION + ")")
    first_line = subprocess.run([pandoc, "--version"], capture_output=True, text=True, check=True).stdout.splitlines()[0]
    version = first_line.split()[-1]
    if version != PANDOC_VERSION:
        message = f"pandoc {version} found, the docs are pinned to {PANDOC_VERSION}"
        if not allow_other_version:
            fail(message + " (use --allow-other-versions to build anyway)")
        print("WARNING: " + message)
    return pandoc, version


def browser_version(path):
    # Windows Chrome/Edge don't print --version to a console; their install
    # folder has a subfolder named after the version instead.
    folder = Path(path).parent
    versions = sorted((p.name for p in folder.iterdir() if p.is_dir() and re.fullmatch(r"\d+(\.\d+){3}", p.name)),
                      key=lambda v: [int(x) for x in v.split(".")])
    if versions:
        return versions[-1]
    try:
        output = subprocess.run([path, "--version"], capture_output=True, text=True, timeout=30).stdout
        match = re.search(r"(\d+(\.\d+){3})", output)
        return match.group(1) if match else ""
    except (OSError, subprocess.TimeoutExpired):
        return ""


def find_browser():
    override = os.environ.get("DMH_DOCS_BROWSER")
    candidates = [override] if override else BROWSER_CANDIDATES
    for candidate in candidates:
        if candidate and Path(candidate).is_file():
            version = browser_version(candidate)
            major = int(version.split(".")[0]) if version else 0
            if major < MIN_BROWSER_MAJOR:
                fail(f"{candidate} is version {version or 'unknown'}; version {MIN_BROWSER_MAJOR} or later is needed")
            return candidate, version
    fail("Chrome or Edge not found (set DMH_DOCS_BROWSER to its executable)")


def chapter_files(source_dir):
    files = sorted(source_dir.glob("*.md"))
    if not files:
        fail(f"no Markdown files in {source_dir}")
    return files


def build_html(pandoc, key, guide, out_dir, version, date):
    html_path = out_dir / (guide["output"] + ".html")
    args = [
        pandoc,
        "--from", "markdown",
        "--to", "html5",
        "--standalone",
        "--embed-resources",
        "--strip-comments",          # writer briefs live in <!-- --> comments; keep them out of the output
        "--toc", f"--toc-depth={TOC_DEPTH}",
        "--css", str(STYLESHEET),
        "--resource-path", os.pathsep.join([str(guide["source"]), str(SHARED)]),
        "--metadata", f"title={guide['title']}",
        "--metadata", f"subtitle=Version {version}",
        "--metadata", f"date={date}",
        "--metadata", "lang=en",
        "--fail-if-warnings",
        "--output", str(html_path),
    ]
    if guide["number_sections"]:
        args.append("--number-sections")
    args += [str(p) for p in chapter_files(guide["source"])]
    result = subprocess.run(args, capture_output=True, text=True, timeout=PANDOC_TIMEOUT_SECONDS)
    if result.returncode != 0:
        fail(f"pandoc failed for {key}:\n{result.stderr}")
    return html_path


def build_pdf(browser, html_path):
    pdf_path = html_path.with_suffix(".pdf")
    if pdf_path.exists():
        pdf_path.unlink()
    with tempfile.TemporaryDirectory(prefix="dmh-docs-browser-") as profile:
        args = [
            browser,
            "--headless",
            "--disable-gpu",
            "--no-first-run",
            "--no-default-browser-check",
            "--disable-extensions",
            f"--user-data-dir={profile}",     # never touch the user's own browser profile
            "--no-pdf-header-footer",
            "--generate-pdf-document-outline",  # PDF bookmarks from the headings
            f"--print-to-pdf={pdf_path}",
            html_path.as_uri(),
        ]
        subprocess.run(args, capture_output=True, text=True, timeout=BROWSER_TIMEOUT_SECONDS)
    if not pdf_path.is_file() or pdf_path.stat().st_size == 0:
        fail(f"the browser did not produce {pdf_path}")
    return pdf_path


def main():
    parser = argparse.ArgumentParser(description="Build the DMHelper user guides.")
    parser.add_argument("guides", nargs="*", help=f"guides to build: {', '.join(sorted(GUIDES))} (default: all)")
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT, help=f"output folder (default: {DEFAULT_OUT})")
    parser.add_argument("--html-only", action="store_true", help="skip the PDF step")
    parser.add_argument("--date", default=datetime.date.today().isoformat(), help="date shown in the guides")
    parser.add_argument("--publish", action="store_true", help="copy the outputs into doc/ (release step)")
    parser.add_argument("--allow-other-versions", action="store_true", help="build with a pandoc version other than the pinned one")
    options = parser.parse_args()

    keys = options.guides or sorted(GUIDES)
    unknown = [key for key in keys if key not in GUIDES]
    if unknown:
        fail(f"unknown guide(s): {', '.join(unknown)}; choose from {', '.join(sorted(GUIDES))}")
    out_dir = options.out.resolve()
    out_dir.mkdir(parents=True, exist_ok=True)
    version = app_version()
    pandoc, pandoc_version = find_pandoc(options.allow_other_versions)
    browser, browser_ver = (None, None) if options.html_only else find_browser()

    built = {}
    for key in keys:
        guide = GUIDES[key]
        html_path = build_html(pandoc, key, guide, out_dir, version, options.date)
        outputs = [html_path]
        if browser:
            outputs.append(build_pdf(browser, html_path))
        built[key] = {"html": html_path.name, "pdf": None if options.html_only else html_path.with_suffix(".pdf").name}
        for path in outputs:
            print(f"built {path}")
        if options.publish:
            for path in outputs:
                shutil.copy2(path, PUBLISH_DIR / path.name)
                print(f"published {PUBLISH_DIR / path.name}")

    # Record what produced the outputs; the checker reads the guide list from here.
    info_path = out_dir / "build-info.json"
    info = json.loads(info_path.read_text(encoding="utf-8")) if info_path.exists() else {"guides": {}}
    info["guides"].update(built)
    info.update({
        "app_version": version,
        "date": options.date,
        "pandoc": pandoc_version,
        "browser": None if options.html_only else f"{Path(browser).name} {browser_ver}",
    })
    info_path.write_text(json.dumps(info, indent=2), encoding="utf-8")


if __name__ == "__main__":
    main()
