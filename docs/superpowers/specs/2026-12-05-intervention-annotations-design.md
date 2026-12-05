# Building intervention annotations

The user asked to place access points and risk zones on the building, and selected
circular risk zones with adjustable size. This extends the existing viewer; no
real scan is available yet. Preserve the current model import and camera controls.

## Approach

Place green access markers and red circular surface zones by clicking the model.
Store the point, surface normal, radius and label in original model coordinates,
so annotations follow the model's rotation and zoom. Picking uses the nearest
triangle hit, not a 2D screen position. A planar overlay or a freehand polygon was
considered; the user chose adjustable circles. Use an outline to keep the building
texture visible.

Provide explicit placement modes and cancellation, names, selection, previous/next
annotation navigation, radius decrease/increase, deletion, and automatic local
saving. Associate each saved plan with a deterministic geometry fingerprint to
avoid displaying an old plan on a replacement scan. Empty or failed picks do not
create annotations. A failed save remains visible and must not silently discard
edits on model changes. No measurements in metres are implied.

## Implementation decisions

- C++20 geometry and plan serialization use the standard library only.
- guillaume entities/components render markers; LocalStorage persists plans.
- Host-only evan adapters relay pointer rays while retaining guillaume's event
  callback. Shared code receives plain rays and does not include evan/mais.
- The active annotation scene processes input before the next UI frame, and
  clears its callback/input state on exit. Keyboard input in the name field
  temporarily disables camera controls on both hosts.
- Use the existing example for desktop tests. Android receives the same shared
  scene and pointer adapter; headset testing remains conditional on hardware.
- Do not change pinned library sources, commit, push or remove previous work.

## Validation

Test front/nearest triangle picking, missed or invalid rays, stable model keys,
plan validation/round-trip, radius bounds and targeted deletion. Exercise real
scene callbacks for placement/editing, save/reload and marker transforms. Run all
CTest tests, development-mode compilation, clang-format 21.1.8 and graphical
smoke checks. Review the complete change independently before handoff.
