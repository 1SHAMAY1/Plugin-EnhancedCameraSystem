# Changelog

## [1.0.0] - 2026-12-28

### Changed
- Promoted plugin to repository root for **Unreal Engine 5.8+** (`EngineVersion: "5.8.0"`, `IsExperimentalVersion: false`); removed legacy `5.3/` folder and old `.pdb` binaries.
- Updated `release.yml` to build a clean `EnhancedCameraSystem-UE5.8-v1.0.0.zip` with structured release notes from `RELEASE_NOTES.md`.
- Updated `README.md` to accurately describe the LIFO camera stack and UE 5.8+ root installation.

### Fixed
- Added `ENHANCEDCAMERASYSTEM_API` export macro to `AEnhancedPlayerCameraManager`.
- Fixed inverted collision offset normal (`+ Hit.ImpactNormal * MinDistanceFromPivot`) via `ComputeSafeCollisionTarget`.
- Implemented live ease-in-out `PreviousTransform` transition blending in `UpdateCamera` (`AdvanceAndApplyTransitionBlend`).
- Saved and restored default `ViewPitchMin/Max`, `ViewYawMin/Max`, and `ViewRollMin/Max` when switching to unclamped or null modes.
- Replaced `IsNearlyZero()` sentinels with explicit `bHasInitializedSmoothing` / `bHasInitializedCollision` flags.
- Fixed `UInputFollowCameraModeConfig` pitch delta sign bug using `FMath::UnwindDegrees(Clamped.Pitch - CurrentCameraRotation.Pitch)`.
- Removed stray `UPARAM(...)` macros from `.cpp` definitions.

### Added
- Snapped `LastCollisionLocation` immediately on init and when pulling in toward the pivot so the camera never clips behind walls for multiple frames (caught by the new `CornerClippingAndBounds` Chaos `UWorld` test); smooth interpolation still applies when pushing back out.
- **8/8** headless automation tests passing on UE 5.8.4 (`EXIT CODE: 0`), including real `UWorld` wall/corner clipping and origin smoothness/no-jitter tests.
- Pure-vector 1280×640 `Resources/social-preview.png` banner embedding `Resources/Icon128.png`.
- `RELEASE_NOTES.md` and pre-compiled Win64 UE 5.8 editor binaries (`.dll` + `.modules` only, zero `.pdb`).
