# Text entries on the Player's Window

**Status:** built 2026-12-31 (steps 1–3 of the crawl performance review, then step 4 the same day). Untested by the
user.

## Decision

A published text entry (still or animated "crawl") is drawn by `PublishGLTextRenderer` from its own copy of the
editor's document (`QTextDocument::clone`, made by `EncounterTextEdit::createPublishDocument`).

- **Layout:** at the width the text is shown at on the Player's Window, in device pixels (logical width ×
  devicePixelRatio), with the entry's text width as a margin on both sides. Never scaled up from a smaller picture.
- **Strips:** the laid-out text is drawn in horizontal strips of `STRIP_HEIGHT` (1024) device pixels, one texture
  each. Only the strips on screen and `STRIP_LOOKAHEAD` (1) beyond are kept, so a long text never needs one huge
  texture. Textures are premultiplied, `GL_LINEAR`, clamped at the edges.
- **Scrolling:** one step per shown frame (the window's `frameSwapped`), the distance from the time since the last
  frame (capped at `MAX_SCROLL_STEP_NS`). A paused text is placed on whole device pixels, so it's sharp.
- **Edits while published (step 4):** the editor sends a new clone after its debounce
  (`ENCOUNTERTEXTEDIT_PUBLISH_INTERVAL`). Once the text is shown (renderer initialised, layout known), the new copy is
  laid out and its visible strips are drawn **on a worker thread** (`QThread::create`), while the old text keeps
  moving. `paintGL` then swaps it in and only uploads the strips (no layout, no text drawing in the GL paint). Measured
  before the change (debug build): one 2880×1024 strip took 75–270 ms to draw, a 20 000-word layout 360 ms, both in
  `paintGL` on the GUI thread, so every edit of a playing crawl stalled it.

## Threading rules

- The worker owns the new document while it runs: the document is moved to the worker thread before the start
  (`moveToThread`, so the layout's timers belong there) and moves itself back to the renderer's thread at the end.
  The worker touches nothing else of the renderer: its input and output are a `PreparedText` held by a
  `std::shared_ptr`, read by the renderer only after the thread has finished.
- The document has everything it draws in itself, so the worker never calls back into a widget or uses a pixmap
  (both GUI-thread only). `EncounterTextEdit::createPublishDocument` loads every picture the text uses (image formats
  and background images, through the edited document and its browser) on the GUI thread and adds it to the copy as a
  `QImage`; the copy has no resource provider. (Fixed 2027-01-01 after the independent review: the copy used to load
  pictures through a provider that called the browser's `loadResource` from the worker.)
- The worker never makes GL calls. The helpers it uses (`layoutDocument`, `drawStripImage`, `isStripNeeded`) are
  static and take everything as parameters; `paintGL` uses the same helpers when it lays the text out itself.
- One job at a time. A text that comes while a job runs waits in `_pendingDocument`; only the newest is kept, and
  an out-of-date result is dropped.
- A finished job is swapped in at the next `paintGL`. If the window, turn, scene or text width changed meanwhile (or
  the content was marked for rebuilding), only its document is taken and `paintGL` lays it out again.
- Without a GL context (`cleanupGL` ran) only the document is taken (`adoptPreparedDocumentOnly`).
- The destructor and the not-shown path wait for a running job (`finishPreparation`: one layout and a few strips).
  A job's `finished` signal carries its number, so a late signal of a job already waited for is ignored.
- Not shown yet (first publish, a new Player's Window): laid out in `paintGL`, as before.

## Not done

- The stream capture (Share on network) still reads back every frame (at vsync rate while a crawl plays).

## Code

`publishgltextrenderer.h/.cpp` (`setTextDocument`, `startPreparation`, `handlePreparationFinished`, `adoptPrepared`,
`adoptPreparedDocumentOnly`, `finishPreparation`, `layoutDocument`, `drawStripImage`, `isStripNeeded`),
`encountertextedit.cpp` (`createPublishDocument`, the publish debounce in `timerEvent`).

## User-facing summary

Editing a text while it's shown on the Player's Window no longer makes a scrolling text stop and jump: the new text
is prepared in the background and appears when ready (usually within a fraction of a second).
