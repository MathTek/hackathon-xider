# Bounded plan text implementation plan

Execute inline; request an independent review after implementation. User already
selected implementation and a MR, so no additional approval/menu is needed.

- [x] File input feature: add ui/EditableText model with UTF-8 edit/selection and
  measured viewport APIs; add shared capture adapter and desktop clipboard bridge.
  Add ui/BoundedTextField wrapping the existing field; bind the file path without
  shortening its saved value. Regression tests must fail before implementation.
  Keep error/confirmation text bounded. Build, test, smoke, format and commit
  `feat(plan): keep file paths within the plan editor`.
- [ ] Instruction feature: reuse the buffer for notes, split Files/Instructions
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
