**Enhanced Camera System (ECS)** is a modular, runtime-switchable, data-driven camera framework for **Unreal Engine 5.8+**. It decouples camera logic from character actors and manages perspectives, transitions, and safe collision via a centralized LIFO stack inside `AEnhancedPlayerCameraManager`.

### Key Features
- **Centralized LIFO Camera Stack**: Implements `FCameraStackEntry` push/pop state management inside `AEnhancedPlayerCameraManager` (`PushCameraMode`, `PopCameraMode`, `SetCameraModeByTag`, `SetCameraModeConfig`).
- **Data-Driven Mode Configurations**: All camera properties (FOV, Boom Length, Lag, Transition Duration, View Clamps, Collision) live inside `UCameraModeConfigBase` subclasses (`UGenericCameraModeConfig`, `UInputFollowCameraModeConfig`, `UInputToDistanceCurveCameraModeConfig`).
- **`BlueprintNativeEvent` Extensibility**: `CalculateCamera` is exposed to both C++ and Blueprints for custom per-mode camera behavior.
- **Smooth Transition Blending**: Ease-in-out interpolation from `PreviousTransform` (Location, Rotation, FOV) driven by `TransitionDuration`.
- **Safe Sphere-Sweep Collision**: Performs `ECC_Camera` sweep from pivot to desired location and offsets cleanly away from blocking surfaces.
- **GAS-Ready Tag Indexing**: Maps `FGameplayTag` keys to camera mode configs via `UCameraModeMap`.

### Bug Fixes & Hardening (v1.0.0)
- **Fixed Inverted Collision Offset**: Changed `HitPointOnSweep - Hit.ImpactNormal * MinDistanceFromPivot` → `+` so the camera pushes **off** the wall toward open space instead of into geometry (extracted testable `ComputeSafeCollisionTarget`).
- **Implemented Live Transition Blending**: `UpdateCamera` now advances `CurrentBlendAlpha` and lerps `PreviousTransform` → `NewPOV` (previously stored but never applied).
- **View-Angle Clamp Restoration**: Saves default `ViewPitchMin/Max`, `ViewYawMin/Max`, and `ViewRollMin/Max` and restores them when switching to unclamped or `nullptr` modes.
- **Origin-Safe Initialization Flags**: Replaced `IsNearlyZero()` sentinels with explicit `bHasInitializedSmoothing` / `bHasInitializedCollision` booleans so world origin `(0, 0, 0)` never causes false snaps.
- **Fixed `InputFollowCameraModeConfig` Pitch Delta Bug**: Replaced `Clamped.Pitch + CurrentCameraRotation.Pitch` (when `< 90°`) with `FMath::UnwindDegrees(Clamped.Pitch - CurrentCameraRotation.Pitch)`.
- **Instant Pull-In Collision Clamping**: Caught by our new Chaos `UWorld` corner clipping test — pulling in toward a wall or initializing `LastCollisionLocation` now snaps cleanly instead of interpolating slowly from behind geometry, while still smoothly interpolating outward when a wall clears.
- **Added `ENHANCEDCAMERASYSTEM_API` Export Macro** on `AEnhancedPlayerCameraManager` for proper cross-module C++ linkage & subclassing.
- **Removed stray `UPARAM` macros** from `.cpp` definitions and legacy `Unreal_Engine_5.3` `.pdb`-bloated zip.

### Technical Specs
- **Engine Version**: Unreal Engine 5.8+ (root plugin layout; legacy `5.3/` folder removed, `IsExperimentalVersion: false`)
- **Platform**: Win64 Pre-Compiled (`.dll` + `.modules` included; zero `.pdb` bloat)
- **Verified Tests**: `8/8` headless automation tests passing on UE 5.8.4 (`EXIT CODE: 0`), including real `UWorld` Chaos wall/corner clipping, wall-removal recovery, and zero-jitter origin lag convergence.
- **License**: MIT

### Quick Installation
1. Download `EnhancedCameraSystem-UE5.8-v1.0.0.zip` below.
2. Extract the `EnhancedCameraSystem` folder into `<YourProject>/Plugins/`.
3. Open Unreal Editor and confirm **Enhanced Camera System** is enabled under **Edit > Plugins > Gameplay**.

---

Part of the [**Unreal Essential Suite**](https://github.com/1SHAMAY1/Unreal-Essential-Suite) — [Live Web Portal & Docs](https://1shamay1.github.io/Unreal-Essential-Suite/)
