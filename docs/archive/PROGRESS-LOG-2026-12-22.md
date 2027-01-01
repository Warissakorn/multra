# PROGRESS archive — 2026-12-22

Whole entries moved from the live PROGRESS log, newest first.

## 2026-11-27 — The development pipeline, an early sanitizer, and BA263's use-after-free (D678–D679)

- **CI:** PR #232's `linux (sanitizer)` job failed on `linestop`. ASan found BA263 (D661) holding a reference into a
  temporary scenario. The row now copies the vehicle type: under `build/sanitizer`, the failure reproduced before the
  fix and the group passes 20/20 after it.
- **Owner:** asked for the most suitable pipeline, then "ตามแนะนำ".
- **Done** ([DEV_PIPELINE](../plans/DEV_PIPELINE.md), D678):
  - `native.yml` runs on every push to `claude/**`;
  - a local sanitizer step joins the ladder;
  - one package per sitting, at most five owner items a round, one pull request per topic.
- **Contract only:** [UI_GEOMETRY](../reference/UI_GEOMETRY.md), dialog geometry checked on Linux. Options U1–U3, with
  U1 then U2 recommended; the owner chooses.
- **Review, then "ตามแนะนำ" (D679):**
  - the push trigger ran every job twice and cancelled Windows runs, so only `early (sanitizer)` (`early.yml`) now
    runs on push;
  - kept unticked values could carry a number into another project with the same behaviour id. They are now cleared
    on open, on new and on recovery. A row checks this, and it fails without the fix;
  - the `lineSetback` note now says the field's number is used only when ticked.
  - verified on Linux only: `check` passes, `ctest` 378/378.
- **Also asked:** whether the repository is bloated. Answered in chat with measurements, no change: docs are
  16 MB of the 28 MB tracked, against 4.3 MB of source.

## 2026-11-27 — The owner's Windows checks F8 and F12 pass on package #155

- **Owner, on package #155** (`fca6669`, D676–D677): "F8 ผ่าน F12 d และ e ผ่านทั้งหมด".
  - **F8:** the CC1 table, its muted look under *Fixed*, and cell editors on their cells.
  - **F12 d:** an unticked value comes back when ticked again.
  - **F12 e:** no `lineRest` box, a 1 m rest by default, 0 at the line, and the warning for a file saved with it off.
  - **F12 a and c**, then: "F12 a และ c ผ่าน". The field and its default note fit, and 0.5 survives save and reopen
    and leaves the file when unticked.
- **Closed:** F8 and F12, removed from the [Windows sheet](../plans/OWNER_SITTING_WINDOWS.md). F12 b, at a red, is
  covered by e. Section F of the sheet is now empty.
