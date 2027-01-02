# User guide sources

Markdown sources for the guides that ship in `doc/`. This folder is **not shipped**: everything in `doc/` is copied
into every install, so sources and original screenshots live here and only the generated HTML and PDF go to `doc/`.

| Guide | Sources | Output (names fixed: the app opens these files) |
|---|---|---|
| User's Guide | `users-guide/NN-*.md` (merged in file-name order) | `DM Helper Users Guide.html` / `.pdf` |
| Getting Started | `getting-started/*.md` | `DM Helper Getting Started.html` / `.pdf` |
| Ruleset & Templates | `ruleset/ruleset.md` (moved from `doc/` in WP4; `_md2html.py` and the `.docx` were retired) | `DM Helper Ruleset and Templates.html` / `.pdf` |

## Build

Needs:
- **pandoc 3.11** on `PATH`. The version is pinned in `build_docs.py`; change it deliberately, and rebuild and
  review every guide when you do.
- **Chrome or Edge**, version 131 or later, for the PDF. It's found automatically, or set `DMH_DOCS_BROWSER` to the
  executable.
- Python 3 (standard library only).

From `DMHelper/src`:

```
python doc-src/build_docs.py                  # all guides -> ../out/docs (HTML + PDF)
python doc-src/build_docs.py users-guide      # one guide
python doc-src/build_docs.py --html-only      # skip the PDF
python docs-project/tools/check_docs.py       # links, anchors, PDF bookmarks, feature crosswalk
python doc-src/build_docs.py --publish        # release step (WP6): also copy into doc/
```

Builds go to `../out/docs` and never touch `doc/` unless you pass `--publish`. `build-info.json` in the output folder
records the app version, date, pandoc and browser versions used.

How it works: pandoc merges the chapter files into one self-contained HTML file (stylesheet and images embedded),
with a table of contents and the app version from `dmversion.h` in the title block. Headless Chrome prints that HTML
to PDF, using the `@media print` rules in `shared/guide.css` (US Letter, page numbers, a page per chapter, bookmarks
from the headings).

## Review markers

Unconfirmed statements and missing pictures are tracked as comments in the sources (stripped from the output):
`<!-- VERIFY: ... -->`, `<!-- VERIFY (user): ... -->` and `<!-- SCREENSHOT: ... -->`. List them with
`python docs-project/tools/list_markers.py` (or `--count`). Resolve a marker by checking the app, fixing the text if
needed, and deleting the comment.

## Release checklist

Also in `release notes/Release Process.txt`, step 2.

1. Changed features: update the guide section and the feature's row in `docs-project/feature-coverage.csv`
   (`guide_section`, `smoke_status`, `last_verified_version`). New shipped data files: classify them in
   `dev/architecture/data-files.md` first.
2. `list_markers.py --count`: no open markers, or each one consciously accepted.
3. `build_docs.py --publish`, then `check_docs.py`: 0 errors, 0 warnings.
4. CTest passes; run the P0 cases of `docs-project/smoke/manual-checklist.md` on the release build.
5. On macOS, the guides, `DMHelper Realm.xml` and `Images/` must sit in `DMHelper.app/Contents/Resources/` (flat):
   the app looks for them there (`welcomeframe.cpp`). No script in the repo stages them; do it as part of the Mac build.

## Writing conventions

- **One chapter per file**, starting with a level-1 heading that has a stable anchor: `# Maps and world travel {#ch-maps}`.
  Don't rename anchors: `docs-project/feature-coverage.csv` (`guide_section`) and other guides link to them. Give
  sub-sections their own anchors when features or links point at them: `## Fog of war {#fog}`.
- Chapters are numbered automatically (User's Guide); write headings without numbers. Unnumbered headings get
  `{.unnumbered}`.
- **Writer briefs** go in `<!-- -->` comments at the top of a chapter. They are stripped from the output.
- **Labels** must match the app exactly; take them from `docs-project/ui-labels.md`. Write button and tab names in
  bold and keys as `<kbd>Ctrl</kbd>+<kbd>S</kbd>`.
- **Callouts:** fenced divs `::: note`, `::: tip`, `::: warning`, closed with `:::`.
- **Images:** put them next to the chapter (e.g. `users-guide/images/maps-fog.png`) and reference them relatively
  with alt text and a caption: `![Fog of war tools on the Map tab](images/maps-fog.png)`. A missing image fails the
  build.
- **Shared rules:** where a chapter describes behaviour covered by `dev/architecture/`, take the wording from that
  file's "User-facing summary" instead of restating the rules.
- **Font:** the stylesheet uses Trebuchet MS (DMHelper's UI font). Chrome 158 duplicates the PDF bookmark titles with
  some fonts (Calibri, Segoe UI, Verdana). If you change the font, run `check_docs.py`, which checks for this.
