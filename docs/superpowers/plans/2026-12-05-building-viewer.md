# Building viewer implementation plan

> **For agentic workers:** Use superpowers:executing-plans for inline execution.

**Goal:** Prepare the first milestone of `hackathon.md` without the unavailable
building scan: an explorable example and a documented way to import the real OBJ.

**Architecture:** Keep the existing shared HackathonPage and make it a dedicated
viewer. Package the example and optional scan through the existing desktop/APK
asset pipeline. A desktop Python tool validates and imports an OBJ and one
optional texture atlas; application scripts and bindings stay unchanged.

**Tech stack:** C++20, pinned guillaume, CMake/CTest, Python standard library.

**Spec:** `hackathon.md`, plus the user's instruction to prepare the rest before
the scan is available. Model rotation, bounded zoom and reset are implementation
choices; annotations and spatial AR registration remain later milestones.

## Global constraints

- Shared scenes use guillaume only; no evan, mais or pybind11 in scene code.
- Preserve the desktop and Android hosts, gallery navigation and Python fallbacks.
- No library source changes, commits or pushes.
- Show that the example is fictitious; do not imply a scan is already present.
- Work on `feat/building-viewer` in the current checkout.

## Review focus

- Missing or invalid scan keeps the example usable and reports the failure.
- Depth-dominant models fit the view; finite dimensions and a nonempty mesh are required.
- Repeated zoom/tilt cannot invert or lose the model; reset restores the overview.
- Invalid imports cannot overwrite an existing good scan; OBJ indices and numeric data are validated.
- A texture-less replacement removes the previous atlas; multiple materials are explicitly unsupported.

## Task 1: Import workflow

- [x] Add black-box CLI tests in `tests/test_import_building.py`; observe failure.
- [x] Implement `tools/import-building.py`: OBJ validation, triangle conversion,
      optional PNG/JPEG atlas, replace only with `--force`, configurable output directory.
- [x] Run the tests and register them with CTest.

## Task 2: Shared building viewer

- [x] Add meaningful C++ tests for view bounds and depth-aware fit sizing.
- [x] Implement `src/building/ViewState.hpp` and adapt HackathonPage: example/scan
      selection, clear status, yaw/tilt, zoom, reset and return to the starter.
- [x] Add a lightweight textured example under `assets/building/`.
- [x] Use a shared scene-presentation callback to orient the model relative to
      the page after guillaume places it, with cleanup on exit.
- [x] Keep the existing home button and direct launch via `GETTING_STARTED_PAGE=12`.

## Task 3: Verification and handoff

- [x] Document import/export requirements and desktop/headset launch in `docs/building-viewer.md`.
- [x] Build, run CTest, run the viewer for 120 frames, inspect the window and verify the actual scene callbacks with a headless harness.
- [x] Run development-mode compilation and clang-format 21.1.8.
- [x] Review the final diff and report any validation that could not run.

## Progress

- Repository clean before work. CMake, Ninja and Vulkan/MoltenVK tooling installed
  locally because they were missing; dependencies remain at their pinned revisions.
- Native execution selected under the user's instruction to proceed without the scan.

- Validation: APP_DEV_MODE=ON build passed; six CTests passed. Three graphical
  runs completed 120 frames with the example, an imported test model and an
  invalid scan. Native screenshots confirm the textured model is visible.
- Review fixes: runtime building resources are mirrored to remove stale atlases;
  polygon simplicity is checked; failed pair replacements restore prior files;
  model placement compensates the pinned renderer's depth offset. Regression
  tests failed before these fixes and pass afterward.
- Real MeshRender recording harness: at yaw 180 all demo vertices remain ahead
  of the page after compensation. A separate scene harness exercised rotation,
  tilt, zoom, reset, failed scan selection, example selection and cleanup.
- Synthetic OS clicks were inconclusive with the native automation surface;
  physical pointer interaction and headset/APK testing were not validated.
- Four upstream prefilled reports were opened (not submitted): GLFW loader
  discovery in evan; model cache and material ID typing in utility; mesh depth
  placement in guillaume. Pinned library sources/revisions remain unchanged.
- Large-scan performance remains a limitation of the current Mesh renderer and
  the observed utility cache omission. The real scan is still unavailable.
