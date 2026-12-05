# Bounded plan text implementation plan

Execute inline; request an independent review after implementation. User already
selected implementation and a MR, so no additional approval/menu is needed.

- [x] File input feature: add ui/EditableText model with UTF-8 edit/selection and
  measured viewport APIs; add shared capture adapter and desktop clipboard bridge.
  Add ui/BoundedTextField wrapping the existing field; bind the file path without
  shortening its saved value. Regression tests must fail before implementation.
  Keep error/confirmation text bounded. Build, test, smoke, format and commit
  `feat(plan): keep file paths within the plan editor`.
- [x] Instruction feature: reuse the buffer for notes, split Files/Instructions
  into fixed-width tabs, add a bounded full-note preview and validation feedback.
  Verify long valid/invalid notes, edits away from the visible end, step navigation
  and exact export/return persistence. Commit
  `feat(plan): keep intervention instructions readable while editing`.
- [ ] Review, fix findings, inspect rendered screens, restore APP_DEV_MODE=OFF,
  push and open a MR to main; follow final-head checks and report hardware limits.

Review focus: data loss while scrolling, byte/character cursor mismatch, paste
replacement and UTF-8 validation, hidden UI focus consuming events, stale scene
callbacks, unbounded error strings, Windows conversion warnings and Android
shared-code boundaries.

File feature evidence: the measured scene regression failed on the original long
path. The canonical model and real-event adapter had RED failures before their
implementation. Strict build, all 16 tests, and a 120-frame viewer run passed.
The scene regression exports the complete path after editing both hidden ends,
and confirms that a modal releases editing ownership. No dependency was patched.

Instruction evidence: the 120-byte-wide-glyph regression failed on the original
field. The new scene tests verify bounded rendering and a complete preview,
exact export after tab changes, invalid-draft retention, and per-step persistence.
A separate stale-pointer regression reproduced string_view::substr after replacing
a long draft before its next frame; picking now recomputes the current span.

Ruling: tab switches rebuild only the fixed-height body in the next presentation
callback. This avoids mutating ECS registries inside a button callback and avoids
assuming that excluding children from a layout hides their render components.
Canonical drafts remain in Context while old widgets are removed.

Independent review found an evan integration defect: held camera-arrow events
were mixed with native Shift+arrow input. A desktop platform adapter now removes
only the pinned continuous-key prefix while editing; native callbacks retain
modifiers, releases and OS repeats. The exact mixed-stream regression failed
before the fix and passed afterward. Review recheck found no remaining issue.
Strict build, all 17 CTests, the precision audit of 48 owned translation units
and another 120-frame graphical smoke passed. Native macOS inspection at the
default 1280x800 window confirmed bounded paths and the 120-byte instruction
preview. Native Shift selection and accented clipboard paste were exercised.

Native AZERTY input exposed a second shortcut issue: the printed A arrives as
physical GLFW Q. Desktop editing now resolves the current key name before
handling command shortcuts. A French Q-to-A regression failed before the fix;
plain-key and AltGr mappings remain untouched. Independent recheck passed.

Linux GCC CI exposed unqualified `advance` calls with string literals selecting
`std::advance` through the std::function argument's associated namespace. The
private glyph-width helper is now named `measuredAdvance`, removing that overload
collision. Existing cursor-window and wrapped-preview tests exercise both calls.

Windows MSVC /WX identified the forwarded integer width in make_unique<WrappedText>
as C4244 inside the standard library. All four call sites now pass 560.0f,
matching the constructor type explicitly. No layout dimension changed.
