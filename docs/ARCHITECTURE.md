# Enhanced Camera System — Architecture

**Module Type:** `Runtime` (`ENHANCEDCAMERASYSTEM_API` exported)  
**Target Engine:** Unreal Engine 5.8+

## Core Classes
- **`AEnhancedPlayerCameraManager`**: Manages the LIFO `FCameraStackEntry` stack, view-limit save/restore, `PreviousTransform` transition blending, and collision occlusion caching.
- **`UCameraModeConfigBase`**: Abstract base DataAsset defining camera behavior.
  - `UGenericCameraModeConfig`
  - `UInputFollowCameraModeConfig` (uses shortest-path `FMath::UnwindDegrees` pitch delta)
  - `UInputToDistanceCurveCameraModeConfig`
- **`UCameraModeMap`**: Maps `FGameplayTag` keys to camera mode configs for GAS/Blueprint switching.

## Key Engineering Guarantees
- **Immediate Pull-In Anti-Clipping**: Snaps `LastCollisionLocation` immediately on init and when pulling toward the pivot (`ECC_Camera` sweep, `+Hit.ImpactNormal * MinDistanceFromPivot`), using smooth `VInterpTo` only when pushing back out.
- **Explicit Initialization Flags**: Uses `bHasInitializedSmoothing` / `bHasInitializedCollision` instead of `IsNearlyZero()` sentinels.
- **View Clamp Restoration**: Saves default `ViewPitchMin/Max`, `ViewYawMin/Max`, `ViewRollMin/Max` and restores them when switching to unclamped or null modes.
