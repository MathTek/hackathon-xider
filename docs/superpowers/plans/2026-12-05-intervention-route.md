# Intervention Route Implementation Plan

> **For agentic workers:** Use superpowers:executing-plans for inline implementation and requesting-code-review for the final review.

**Goal:** Draw, edit and persist a manual route between access/risk annotations.
**Architecture:** Extend the plain intervention plan and its versioned format; keep route drawing in a dedicated guillaume controller, driven by the existing model transform and pointer picker.
**Tech Stack:** C++20, guillaume/utility, CMake/CTest.
**Spec:** docs/superpowers/specs/2026-12-05-intervention-route-design.md

## Global constraints

Preserve all existing uncommitted changes. No commit/push, dependency updates,
engine API in src, or Python bindings. Read existing version-1 plans unchanged;
write version 2 in the same model-specific storage key. Maximum 128 route points.

## Review focus

- Missing/deleted annotation references must not produce dangling or shortcut legs.
- Corrupt or unsupported saved payloads must retain their bytes.
- Clicks outside the viewport must not add steps; duplicate consecutive references must not add zero-length steps.
- Route geometry must match actual renderer coordinates after rotation and zoom.
- Save failures must retain route edits and block navigation until a successful retry.

## Task 1: Plan domain and persistence

- [x] Add RoutePoint and InterventionPlan.route; reference IDs or free position/normal.
- [x] Write and run failing tests for access-only start, waypoint append, ordering, limits, undo/clear, annotation deletion, legacy parsing and v2 round trips/rejection.
- [x] Implement appendRouteAnnotation(plan,id), appendRouteSurface(plan,hit), undoRoute(plan), clearRoute(plan), resolveRoutePoint(plan,index).
- [x] Extend validation/parser/serializer, retaining v1 support. Run all domain tests.

## Task 2: Shared editor and route drawing

- [x] Write and run a scene regression for Tracer/+ repère/Terminer, waypoint picking, undo/clear, restore and save faults.
- [x] Add route controls and a persistent tracing mode to BuildingAnnotations.
- [x] Create scenes/RouteVisuals.* to own and render anchored segments, chevrons, dots and ordered labels.
- [x] Register the new source in src/CMakeLists.txt and document the workflow.

## Task 3: Verification and review

- [x] Run formatting, strict desktop build, all CTests and a 120-frame graphical smoke check.
- [x] Validate emitted line geometry with a recording renderer and attempt native inspection; report any unavailable visual check.
- [x] Request independent code review, address findings, restore APP_DEV_MODE and relaunch the viewer.
- [x] Report untested real-scan/headset interactions; no SDK is installed locally.

## Validation results

- Route domain RED: starting from an access failed with stub implementations;
  domain tests now pass along with the prior annotation tests.
- Shared-scene RED: missing Tracer button; final interactions pass including
  access/risk clicks, surface points, ordered labels after reload, undo/clear,
  misses outside the viewport, deleted references and failed-save retry.
- Reviewer identified flat route ribbons disappearing at some 3D angles. The
  actual LineRender regression reproduced the failure. Page-facing roll fixes
  the projected area; endpoint checks also cover rotation, scale and near -X.
  Independent reviewer confirmed the fix and found no remaining material issue.
- Final strict desktop build and clang-format 21.1.8 succeeded. All 11 CTests
  passed. The building viewer ran 120 frames with exit 0.
- A separate preview runtime was seeded with test data, preserving user storage.
  Native inspection could not run because macOS was locked. The test preview
  process was stopped; no lock settings or authentication were changed.
- Android SDK/JDK are absent; APK, headset and real-scan checks were not run.
- APP_DEV_MODE was restored to OFF and the local launcher updated after verification.
