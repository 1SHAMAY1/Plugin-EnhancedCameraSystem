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
- **`AEnhancedPlayerCameraManager`**: Overrides `UpdateCamera` directly (zero actor tick overhead) and maintains a prioritized push/pop stack of `FCameraStackEntry` items.
- **`UCameraModeMap`**: Maps `FGameplayTag` identifiers to `UCameraModeConfigBase` DataAssets for decoupled, GAS-friendly switching.
- **`UCameraModeConfigBase`**: Base DataAsset exposing `CalculateCamera` as a `BlueprintNativeEvent` for custom C++ or Blueprint camera behavior.

---

## 4. Creating Camera Mode Configs
Create DataAssets from any of the built-in config classes:
- **`UGenericCameraModeConfig`**: Standard offset, FOV, lag, smoothing, and view-limit config (e.g., Exploration, Sprint, ADS).
- **`UInputFollowCameraModeConfig`**: Camera framing responsive to player movement/look input.
- **`UInputToDistanceCurveCameraModeConfig`**: Drives camera boom distance using a curve mapped from player input.

---

## 5. Pushing & Popping Modes at Runtime
- Push a mode onto the camera stack by `FGameplayTag` (or config reference) when entering ADS, sprinting, climbing, or a cinematic trigger.
- Pop the mode when the state ends — the manager restores the next highest-priority entry on the stack and restores saved view limits cleanly.
- Works naturally with **Gameplay Ability System (GAS)** activation/deactivation callbacks.

---

## 6. Anti-Clipping Occlusion & Blending
- Immediate pull-in occlusion checks prevent the camera from clipping through walls or corners.
- `LastCollisionLocation` caching dampens erratic snapping across thin geometry or edge grazes.
- Ease-in-out transition blending produces smooth FOV, location, and rotation transitions across frame rates.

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

## Complete C++ & Blueprint API Reference (Extracted from Headers)

> Exact function signatures extracted directly from `Source/**/Public/*.h` (zero unverified names).

### `UCameraModeConfigBase` (`Source\EnhancedCameraSystem\Public\CameraModeConfigs\CameraModeConfigBase.h`)

| Signature | Access |
| :--- | :---: |
| `virtual FCameraTransformResult CalculateCamera_Implementation(APawn* TargetPawn, const FVector& CurrentCameraLocation, const FRotator& CurrentCameraRotation, const FRotator& ControlRotation, float DeltaTime) const` | BP Native Event |

### `UInputToDistanceCurveCameraModeConfig` (`Source\EnhancedCameraSystem\Public\CameraModeConfigs\InputToDistanceCurveCameraModeConfig.h`)

| Signature | Access |
| :--- | :---: |
| `UFUNCTION(BlueprintCallable, Category="Camera\|Curve") void SetYawCurveAsset(UCurveFloat* CurveAsset)` | BP Callable |
| `// Implementation virtual FCameraTransformResult CalculateCamera_Implementation( APawn* TargetPawn, const FVector& CurrentCameraLocation, const FRotator& CurrentCameraRotation, const FRotator& ControlRotation, float DeltaTime) const override` | BP Callable |

### `UCameraModeMap` (`Source\EnhancedCameraSystem\Public\CameraModeMap.h`)

| Signature | Access |
| :--- | :---: |
| `}` | BP Callable |

### `AEnhancedPlayerCameraManager` (`Source\EnhancedCameraSystem\Public\EnhancedPlayerCameraManager.h`)

| Signature | Access |
| :--- | :---: |
| `)` | BP Callable |
| `)` | BP Callable |
| `)` | BP Callable |
| `/** Replace the CameraModeMap asset at runtime */ UFUNCTION(BlueprintCallable, Category="Camera") void SetCameraModeMap(UCameraModeMap* NewMap)` | BP Callable |
| `/** Read-only transition blend alpha in [0, 1]. */ float GetCurrentBlendAlpha() const` | BP Callable |
