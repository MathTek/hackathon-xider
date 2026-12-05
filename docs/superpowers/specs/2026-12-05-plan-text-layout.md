# Bounded plan text editing

The file path and route instruction must remain fully editable without growing
past the plan card. Import/export, schema validation and confirmations keep their
current behavior. Work is authorized by the request to improve these two inputs
and open a MR with separate English Conventional Commits.

## Approach

A width-only TextField does not constrain its child text. Synthetic newlines
would corrupt editing offsets, and the renderer does not lay them out. Use an
application-owned UTF-8 edit buffer, a bounded view around its byte cursor, and a
read-only guillaume TextField for the visible slice. Existing root focus and Tab
navigation stay in guillaume. Shared event conversion edits only the active plain
buffer; desktop clipboard access stays in its host. No library sources change.

Measured glyph advances bound every visible slice. Keyboard insertion, deletion,
selection and clipboard operate on canonical text; no display caret, abbreviation
or hidden prefix is ever serialized. Mouse/controller releases can reposition the
cursor within the visible slice. Oversized/invalid input is rejected explicitly
without mutating the previous value. Instructions retain existing plan validation.

The scene uses fixed-width Files/Instructions tabs, bounded feedback and a wrapped
read-only instruction preview. Actions stay visible independently of text length.
No native file picker, schema change, Android SDK installation or spatial AR work.

## Verification

Reproduce overflowing paths and instructions; verify exact exported values after
editing both hidden ends, UTF-8 boundaries, selection/copy/paste, cancel/confirm,
invalid notes and focus/scene cleanup. Inspect native previews, run strict build,
full CTest suite, 120-frame smoke, formatter and desktop/Android CI. No Quest is
connected; physical headset checks remain unavailable.
