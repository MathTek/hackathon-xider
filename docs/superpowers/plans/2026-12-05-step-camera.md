# Step Camera Implementation Plan

> **For agentic workers:** Use executing-plans inline and requesting-code-review for the final independent check.

**Goal:** Inspect every intervention route point with a guided desktop camera.
**Architecture:** Plain camera/lens state and eased pose transitions; shared route toolbar and anchored focus calculation; desktop host consumes requests through the pinned evan swapchain API.
**Tech Stack:** C++20, guillaume/utility, CMake/CTest.
**Spec:** docs/superpowers/specs/2026-12-05-step-camera-design.md

## Constraints and review focus

Preserve saved plan formats and all main/room assets. No edits to dependencies,
Python bindings or physical XR tracking. Prevent editing while touring, bound
step indices, retain the original pose across rapid step changes, and restore it
on quit/Escape/scene exit. Keep controls visible and ignore their clicks for
surface picking. Commit in English as Hugo Carolin and push to the existing MR.

- [x] Add failing CameraTour tests for lifecycle, bounds, interruption, interpolation, invalid lenses/poses and focus geometry.
- [x] Implement building/CameraTour.* and register domain tests.
- [x] Add failing scene coverage for Suivre, navigation, editing guards, plan preservation and stop/teardown.
- [x] Implement scenes/RouteCamera.* with a camera-relative toolbar; integrate it without growing the main toolbox.
- [x] Publish desktop frame/lens values and apply requested poses in the host; support Escape and preserve input dispatch.
- [x] Document desktop use and XR availability; run formatting, strict build, all tests and graphical smoke checks.
- [x] Review and fix findings.
Release sequence: restore `APP_DEV_MODE=OFF`, commit and push the feature to MR #2,
then launch the viewer for testing.

## Validation

- Strict desktop build with `APP_DEV_MODE=ON` and clang-format 21.1.8 passed.
- All 12 CTests passed, including transient tour state and rotated HUD clicks.
- The production viewer loaded `room/room-display.obj` and exited after 120 frames.
- An isolated native preview traversed four saved demo points, returned to the
  exact initial pose, and consumed a simulated right-button release during the
  tour without subsequent rotation. The toolbar was visually inspected.
- Independent review found a viewport button-state issue. The host now consumes
  viewport input and pins the guided pose after engine update; follow-up review
  found no further actionable issue. An upstream prefilled issue form was opened.
- Physical mouse interactions, Android compilation and Quest hardware remain
  unverified locally. No Python bindings or dependency pins changed.
