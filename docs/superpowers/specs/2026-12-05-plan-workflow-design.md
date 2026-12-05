# Portable intervention planning workflow

Implement the accepted audit roadmap in order: repair translated picking,
exchange plans between desktop and headset, enrich intervention steps, and
prepare headset/CI validation. The user authorized separate English Conventional
Commits and a new merge request. No physical headset is currently connected.

## Decisions

- Surface picking follows the transformed mesh; actual UI controls take precedence.
- Portable `.xiderplan` text files wrap the existing bounded plan serialization
  with a version and exact geometry fingerprint. A mismatched/corrupt document is
  rejected before applying anything. No geometry, textures or executable code is
  embedded. Export preserves an existing file until explicit replacement.
- A dedicated shared plan scene exposes file paths and transfer actions without
  growing the annotation toolbox. The host provides a writable default directory.
  Returning restores the selected model and view; validated imports require an
  explicit replace action and use existing local-save failure protections.
- Intervention steps gain a short instruction and completion state, migrated from
  older plans with empty instructions and incomplete status. Guided review keeps
  previous/next/quit and gains explicit completion, without moving the tracked
  headset camera.
- Headset work preserves physical tracking and adds optional AR support only
  through evan's pinned public APIs. Hardware validation is reported separately.
- Fix formatter traversal and verify CI on the actual branch. No dependency patch,
  Python binding, destructive cleanup or automatic merge is authorized.

## Alternatives

A cloud service would add infrastructure before a demonstrated need. Raw local
storage copies do not validate geometry or provide a portable user workflow.
A versioned file plus explicit confirmation fits the prototype and all hosts.
