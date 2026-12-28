# Enhanced Camera System — User Guide & Developer Manual

> **Plugin Version:** 1.0.0  
> **Target Engine:** Unreal Engine 5.8+  
> **Module Type:** Runtime (`EnhancedCameraSystem`)  
> **Verified Tests:** `8/8` headless Chaos `UWorld` automation tests passing on UE 5.8.4  
> **Author:** Shankharaj Datta · **License:** MIT

---

## Table of Contents
1. [Installation](#1-installation)
2. [Directory Structure](#2-directory-structure)
3. [Core Architecture](#3-core-architecture)
4. [Creating Camera Mode Configs](#4-creating-camera-mode-configs)
5. [Pushing & Popping Modes at Runtime](#5-pushing--popping-modes-at-runtime)
6. [Anti-Clipping Occlusion & Blending](#6-anti-clipping-occlusion--blending)
7. [Automated Verification](#7-automated-verification)

---

## 1. Installation
1. Download `EnhancedCameraSystem-UE5.8-v1.0.0.zip` or clone into `<YourProject>/Plugins/EnhancedCameraSystem/`.
2. Enable **EnhancedCameraSystem** under **Edit → Plugins**.
3. Set your PlayerController's `PlayerCameraManagerClass` to **`AEnhancedPlayerCameraManager`** (or a Blueprint subclass of it).

---

## 2. Directory Structure

```text
Plugin-EnhancedCameraSystem/
├── docs/
│   ├── ARCHITECTURE.md
│   └── USER_GUIDE.md
├── Resources/
│   ├── EnhancedCameraIcon.svg
│   ├── Icon128.png
│   ├── social-preview.png
│   └── social-preview.svg
├── Source/
│   └── EnhancedCameraSystem/
│       ├── Private/
│       │   ├── CameraModeConfigs/
│       │   │   ├── CameraModeConfigBase.cpp
│       │   │   ├── GenericCameraModeConfig.cpp
│       │   │   ├── InputFollowCameraModeConfig.cpp
│       │   │   └── InputToDistanceCurveCameraModeConfig.cpp
│       │   ├── Tests/
│       │   │   └── EnhancedCameraTests.cpp
│       │   ├── CameraModeMap.cpp
│       │   ├── EnhancedCameraSystem.cpp
│       │   ├── EnhancedCameraTypes.cpp
│       │   └── EnhancedPlayerCameraManager.cpp
│       ├── Public/
│       │   ├── CameraModeConfigs/
│       │   │   ├── CameraModeConfigBase.h
│       │   │   ├── GenericCameraModeConfig.h
│       │   │   ├── InputFollowCameraModeConfig.h
│       │   │   └── InputToDistanceCurveCameraModeConfig.h
│       │   ├── CameraModeMap.h
│       │   ├── EnhancedCameraSystem.h
│       │   ├── EnhancedCameraTypes.h
│       │   └── EnhancedPlayerCameraManager.h
│       └── EnhancedCameraSystem.Build.cs
├── .gitattributes
├── .gitignore
├── CHANGELOG.md
├── CODE_OF_CONDUCT.md
├── CONTRIBUTING.md
├── EnhancedCameraSystem.uplugin
├── LICENSE
├── README.md
├── RELEASE_NOTES.md
└── SECURITY.md
```

---

## 3. Core Architecture

| Class | Role |
| :--- | :--- |
| **`AEnhancedPlayerCameraManager`** | Subclass of `APlayerCameraManager`. Overrides `UpdateCamera(float DeltaTime)` directly (zero actor tick overhead) and manages `ActiveMode`, `ActiveModeTag`, `CameraModeMapAsset`, and a **LIFO non-additive stack** (`TArray<FCameraStackEntry> CameraStack`). |
| **`UCameraModeMap`** | DataAsset mapping `FGameplayTag` keys (`EGCM.Mode.*`) to `UCameraModeConfigBase` instances via `FindModeByTag(const FGameplayTag& Tag)`. |
| **`UCameraModeConfigBase`** | Abstract `EditInlineNew` / `DefaultToInstanced` `UObject` defining camera parameters and the `BlueprintNativeEvent` `CalculateCamera(...)`. |

### Execution Flow Inside `UpdateCamera(DeltaTime)`
1. Evaluates the currently active `UCameraModeConfigBase::CalculateCamera(...)` using `TargetPawn`, `CurrentCameraLocation`, `CurrentCameraRotation`, `ControlRotation`, and `DeltaTime`.
2. Applies positional lag (`bEnableLag` / `LagSpeed`) when enabled.
3. Applies safe collision sweep adjustment (`ComputeSafeCollisionTarget`) when `bEnableSafeCollisionUpdate = true`.
4. Applies or restores view-angle clamps (`ApplyViewAngleClampsForMode`).
5. Advances and interpolates the transition blend from `PreviousTransform` → target `FMinimalViewInfo` (`AdvanceAndApplyTransitionBlend`).

---

## 4. Creating Camera Mode Configs

All camera modes derive from `UCameraModeConfigBase` and share these configurable properties:

| Property | Type | Default | Purpose |
| :--- | :---: | :---: | :--- |
| `bEnableSafeCollisionUpdate` | `bool` | `true` | Enables collision sweep & safe pull-in away from hit surfaces. |
| `CameraCollisionProbeSize` | `float` | `28.0f` | Sphere sweep probe radius for occlusion checks. |
| `CameraCollisionInterpSpeed` | `float` | `10.0f` | Recovery smoothing speed when geometry clears. |
| `CameraBoomLength` | `float` | `400.f` | Target arm length behind pivot (`0` for first-person). |
| `TransitionDuration` | `float` | `0.5f` | Ease-in-out blend duration (seconds) when entering this mode. |
| `ModeFOV` | `float` | `90.f` | Target field of view (`<= 0` keeps manager default). |
| `bEnableLag` | `bool` | `true` | Enables smooth positional follow lag. |
| `LagSpeed` | `float` | `10.f` | Follow responsiveness when `bEnableLag` is enabled. |
| `bClampPitch` / `PitchClamp` | `bool` / `FVector2D` | `true` / `(-89, 89)` | Per-mode pitch view clamp. |
| `bClampYaw` / `YawClamp` | `bool` / `FVector2D` | `true` / `(0, 359)` | Per-mode yaw view clamp. |
| `bClampRoll` / `RollClamp` | `bool` / `FVector2D` | `true` / `(-89, 89)` | Per-mode roll view clamp. |

### Built-In Config Subclasses
- **`UGenericCameraModeConfig`**: Standard third-person/over-the-shoulder/ADS/sprint camera with offset, FOV, lag, smoothing, and view clamps.
- **`UInputFollowCameraModeConfig`**: Dynamic framing driven by player movement and look input.
- **`UInputToDistanceCurveCameraModeConfig`**: Modulates boom distance using pitch/yaw `UCurveFloat` assets (supports runtime swapping via `SetPitchCurveAsset` / `SetYawCurveAsset`).

---

## 5. Switching, Pushing & Popping Modes at Runtime

### Blueprint Usage
1. Assign your `UCameraModeMap` DataAsset to `CameraModeMapAsset` on your `AEnhancedPlayerCameraManager` subclass (or call **`Set Camera Mode Map`** at runtime).
2. Switch directly by GameplayTag (category `EGCM.Mode`):
   - Call **`Set Camera Mode By Tag`** (`ModeTag = EGCM.Mode.ADS`).
3. Temporarily override and cleanly restore the previous mode using the **LIFO stack**:
   - Enter state (e.g., ADS / Cover / Climbing): call **`Push Camera Mode`** (`NewMode`, `OptionalTag`).
   - Exit state: call **`Pop Camera Mode`** to restore the previous mode and its view clamps.

### C++ Usage
```cpp
if (AEnhancedPlayerCameraManager* CamMgr = Cast<AEnhancedPlayerCameraManager>(PC->PlayerCameraManager))
{
    // Switch by GameplayTag defined in CameraModeMapAsset
    CamMgr->SetCameraModeByTag(FGameplayTag::RequestGameplayTag(TEXT("EGCM.Mode.Sprint")));

    // Temporary LIFO push/pop (e.g., inside a GameplayAbility)
    CamMgr->PushCameraMode(ADSCameraConfig, FGameplayTag::RequestGameplayTag(TEXT("EGCM.Mode.ADS")));
    // On ability end:
    CamMgr->PopCameraMode();
}
```

---

## 6. Anti-Clipping Occlusion & Blending
- **Safe Collision Target (`ComputeSafeCollisionTarget`):** Computes a pull-in target pushed away from the hit surface along `ImpactNormal` while respecting `MinDistanceFromPivot`.
- **Origin-Independent Smoothing:** `bHasInitializedSmoothing` and `bHasInitializedCollision` track initialization explicitly rather than comparing vectors against `(0, 0, 0)`, preventing first-frame snaps near the world origin.
- **LastCollisionLocation Caching:** Prevents harsh snapping across thin geometry or edge grazes.
- **View-Angle Clamp Save/Restore (`ApplyViewAngleClampsForMode`):** Saves the manager's original `DefaultViewPitch/Yaw/Roll` clamps once (`bHasSavedDefaultViewClamps`) and restores them whenever an active mode disables clamping or is null.
- **Ease-In-Out Transition Blending (`AdvanceAndApplyTransitionBlend`):** Interpolates `PreviousTransform` → `InOutPOV` over `TransitionDuration` with frame-rate-independent `DeltaTime`; inspect `GetCurrentBlendAlpha()` (`[0, 1]`) and `GetCameraStackNum()` in C++ tests or debug overlays.

---

## 7. Automated Verification
Run all **8** headless Chaos `UWorld` tests (including wall/corner clipping and origin smoothness) in UE 5.8+:
```powershell
UnrealEditor-Cmd.exe "<YourProject>.uproject" `
  -ExecCmds="Automation RunTests EnhancedCamera; Quit" `
  -unattended -nopause -nullrhi -nosplash -NoSound
```
Test suite location: `Source/EnhancedCameraSystem/Private/Tests/EnhancedCameraTests.cpp`.

---

## Complete C++ & Blueprint API Reference

> Verified directly from `Source/**/Public/*.h`. Every signature, access flag, and description below matches the actual header declarations.

### `UCameraModeConfigBase` (`Source/EnhancedCameraSystem/Public/CameraModeConfigs/CameraModeConfigBase.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `FCameraTransformResult CalculateCamera(APawn* TargetPawn, const FVector& CurrentCameraLocation, const FRotator& CurrentCameraRotation, const FRotator& ControlRotation, float DeltaTime) const` | BP Native Event | Compute the camera transform for this mode. Added ControlRotation so the data asset can respect player input. BlueprintNativeEvent so you can override in BP DataAsset. |

### `UInputToDistanceCurveCameraModeConfig` (`Source/EnhancedCameraSystem/Public/CameraModeConfigs/InputToDistanceCurveCameraModeConfig.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `void SetPitchCurveAsset(UCurveFloat* CurveAsset)` | BP Callable | Blueprint-friendly setters to copy external UCurveFloat assets into the runtime curves |
| `void SetYawCurveAsset(UCurveFloat* CurveAsset)` | BP Callable | — |

### `UCameraModeMap` (`Source/EnhancedCameraSystem/Public/CameraModeMap.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `UCameraModeConfigBase* FindModeByTag(const FGameplayTag& Tag) const` | BP Callable | — |

### `AEnhancedPlayerCameraManager` (`Source/EnhancedCameraSystem/Public/EnhancedPlayerCameraManager.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `void SetCameraModeByTag(UPARAM(meta = (Categories = "EGCM.Mode")) const FGameplayTag ModeTag)` | BP Callable | Set mode by tag at runtime |
| `void SetCameraModeConfig(UCameraModeConfigBase* NewMode, UPARAM(meta = (Categories = "EGCM")) const FGameplayTag OptionalTag)` | BP Callable | Directly set mode |
| `void PushCameraMode(UCameraModeConfigBase* NewMode, UPARAM(meta = (Categories = "EGCM")) const FGameplayTag OptionalTag)` | BP Callable | Push new mode (saves previous) |
| `void PopCameraMode()` | BP Callable | Pop to previous mode |
| `void SetCameraModeMap(UCameraModeMap* NewMap)` | BP Callable | Replace the CameraModeMap asset at runtime |
