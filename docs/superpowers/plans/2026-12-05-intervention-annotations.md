# Intervention annotations implementation plan

> **For agentic workers:** Implement the geometry/plan domain and viewer integration in separate files, then use requesting-code-review for the whole change.

**Goal:** Place, name, resize, select, delete and reload access/risk annotations on the model.
**Architecture:** Original-model-space annotations, nearest-triangle picking, shared guillaume scene, host pointer relay and LocalStorage keyed by geometry.
**Tech stack:** C++20, guillaume/utility, standard library, CMake/CTest.
**Spec:** docs/superpowers/specs/2026-12-05-intervention-annotations-design.md

## Constraints and review focus

Preserve the existing uncommitted viewer and branch; no commits/pushes. No evan in shared code, no Python binding changes. Keep mouse camera controls functional and suppress them while typing a name. Test misses, back surfaces, transforms after rotation/zoom, per-model isolation, invalid storage and save failures. Geometry and persistence are bounded to 128 annotations and 120-byte labels.

## Task 1: Geometry and plan domain

- [x] Implement the exact interfaces in src/building/Annotations.hpp in Annotations.cpp.
- [x] Add meaningful standard-library C++ tests in tests/AnnotationsTest.cpp; verify failure before implementation and success afterward.
- [x] Do not edit scene, host or CMake files in this task.

## Task 2: Pointer relay and shared scene

- [x] Add plain pointer queue/camera-capture state to Context and event conversion in building/PointerInput.*.
- [x] Relay host events through an evan subclass inside each host, preserving the existing UI callback.
- [x] Cache triangles, transform rays to model space, and update anchored marker geometry with the current model transform.
- [x] Add placement/selection/name/radius/delete/save controls and model-keyed storage; handle failures without overwriting corrupt plans.
- [x] Register code/tests in CMake and update the viewer guide.

## Task 3: Validation

- [x] Run CTest, development-mode build, formatting and graphical smoke checks.
- [x] Exercise scene behavior with a recording/headless harness and inspect the native UI.
- [x] Review and fix material findings; leave changes uncommitted and report unavailable hardware checks.

## Validation notes

- Geometry and pointer tests were observed failing before their implementations;
  the scene test initially failed because the Accès tool was absent.
- The failed-save navigation regression failed before gating Accueil, then passed.
- Shared-scene tests cover add/edit/delete/restore, corrupt-plan preservation,
  failed-write retention and retry, blocked model/home navigation, camera focus,
  and unchanged model-space anchors across turn/zoom.
- A recording harness exercised the pinned MeshRender and RingRender systems:
  marker centers remain 0.7 dp above the emitted building geometry before and
  after rotation/zoom; circle vertices remain in the corresponding surface plane.
- Native panel layout was inspected. CUA synthetic click coordinates did not match
  GLFW's queried cursor position on this machine, so native click interaction was
  not certified by that inspection; commands and picking were exercised separately.
- Android SDK/JDK are absent. No APK or physical headset check was performed.
- Controller events match the pinned backend's A-button path, including Unknown
  hand metadata. Upstream metadata issue: https://github.com/etib-corp/evan/issues/213.
- Final desktop checks: development-mode compilation and clang-format 21.1.8
  succeeded; all 9 CTests passed; the building scene ran 120 frames with exit 0.
  APP_DEV_MODE was restored to OFF after verification.
