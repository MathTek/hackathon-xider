# Intervention Plan Workflow Implementation Plan

> Execute inline with executing-plans, then request one independent branch review.

**Goal:** Prepare, exchange and review an intervention plan on desktop and Quest.
**Architecture:** Shared bounded archive and plan state, UI scenes using guillaume,
host-only runtime directories and optional evan AR integration.
**Tech Stack:** C++20, Python standard library for verification, CMake/CTest.
**Spec:** docs/superpowers/specs/2026-12-05-plan-workflow-design.md

## Constraints and review focus

Preserve old saved plans, exact model identity, current user data, and physical
headset tracking. Failed/cancelled imports and exports must leave prior data
available. Model switching and geometry editing stay blocked during guidance.
Each feature gets a separate English Conventional Commit and one shared MR.

- [x] Reproduce translated placement failure, add scene regressions, repair UI
  precedence and geometry picking, run full tests/strict build; commit d24a618.
- [x] PlanArchive.*: test round-trip, mismatch, invalid/truncated/oversized files,
  existing-file protection and replacement; implement and register domain test.
- [x] Add InterventionPlanScene: file path, export/import, confirmation, clear
  feedback; restore model/view and apply validated pending import on return.
  Test real scene callbacks and persistence failures, then commit file exchange.
- [x] Extend route steps with instructions/completion and backward-compatible
  serialization. Test migration and guided validation; commit the feature.
- [x] Prepare optional Quest AR through pinned APIs and document calibration and
  device test limits. Verify Android through CI when local tools are absent.
- [x] Fix formatter exclusions, cover traversal, verify strict desktop build,
  full tests, 120-frame runs, and the branch's CI; commit quality changes.
- [x] Independent review; fix findings; push branch and open MR #3 against main.

## Evidence and rulings

The new scene regression failed on the fixed-viewport guard and passed after
switching to actual geometry picking. All 12 tests passed before the fix commit.
No Quest is connected; the local machine has no Android SDK or JDK. Per the
android-headset skill, dependency installation is left to the user's setup and
Android compilation is delegated to the repository's existing CI job.

Portable exchange evidence: domain and scene REDs were observed, then the 14-test
suite passed. Integration coverage confirms restoring the displaced overview and
persisting an imported plan; injected save failure retains the candidate and
blocks navigation until a successful retry. Snapshot export from an unreadable
local plan is disabled, but a validated replacement can repair it.

Step evidence: instruction/completion APIs failed their new route tests before
implementation; the editor and guided validation failed missing-field/control
tests before their UI implementation. All 14 tests now pass. Plan schema 3 reads
schemas 1 and 2, keeping the geometry-specific storage key unchanged.
CI was disabled on the fork; it is now enabled. Formatting run 47525142136 passed;
Build CI run 47525142140 started the three desktop jobs and Android packaging.
The formatter traversal audit now includes src/building and excludes build/_deps.

Android CI exposed an existing shared parser incompatibility: the pinned NDK 27.3
libc++ deletes the floating `from_chars` overload. The parser now uses a classic-
locale double stream and guarded float conversion, retaining finite extremes,
subnormals, strict token validation and locale independence. This is an application
fix; no dependency was patched.

Independent review found two concrete edge cases. New tests reproduced both:
full-capacity escaped plans exceeded the old 64 KiB budget, and clicks in a
button's accessibility margin could reach geometry. Payload/archive bounds are
now consistent at 128/129 KiB, serialization checks its own bound before storage,
and picking uses guillaume's actual hit margin. File-navigation callbacks catch
archive errors so the active plan remains available.

Passthrough implementation: official evan v2026.4.22 passed strict desktop tests
and graphical smoke. A host-neutral state machine passed its RED/GREEN lifecycle
checks, including rejecting a queued acknowledgment as actual success. Android
uses the public platform's actual result and the renderer's public transparency
setter; the derived engine stops passthrough before base teardown. Independent
source review accepted this integration. Quest hardware validation and metric
registration/persistent anchors remain unavailable, explicitly not claimed.

Native visual validation found that the pinned text renderer does not lay out
newlines. The HUD now renders up to five separate UTF-8 lines, with matching
control geometry and an expanded camera fit. A maximum-size instruction test
failed before the fix and passed afterward; native preview confirms all lines
and four controls are visible. The file card follows intrinsic field width so
long values retain their contrasting background. Text inputs still use the
library's intrinsic single-line sizing; exceptionally long values can require
more viewport space.

CI run 47527639291 compiled and packaged Android successfully, verified its APK
contents, and passed Linux/macOS tests. Its strict Windows build found a mixed
float/double copysign return warning; returning the signed float limit directly
avoids narrowing. The final head must pass the rerun before the MR is ready.

The strict Windows rerun found a second narrowing warning in the model-bounds
loop: utility vectors use an int index while the local array uses size_t. The
known 0..2 axis is now explicitly converted only at the vector boundary. A local
precision-warning build reproduced all three reported sites before the fix.
An expanded conversion audit of all 43 owned translation units then passed,
including integer and floating narrowing warnings.
