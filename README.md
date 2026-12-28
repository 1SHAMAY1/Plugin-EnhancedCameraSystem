# Enhanced Camera System (ECS) for Unreal Engine 5

[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8%2B-blue?logo=unrealengine&logoColor=white)](https://www.unrealengine.com/)
[![Tests](https://img.shields.io/badge/Automation%20Tests-8%2F8%20Passing-brightgreen)](#verified-automation-tests)
[![Pre-Compiled](https://img.shields.io/badge/Binaries-Win64%20Pre--Compiled%20Included-brightgreen)](README.md)
[![License](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Author](https://img.shields.io/badge/Author-Shankharaj%20Datta-blue?logo=linkedin)](https://www.linkedin.com/in/shankharaj-datta-45921a28a/)

A modular, data-driven camera framework for **Unreal Engine 5.8+** built around `AEnhancedPlayerCameraManager` and a **LIFO non-additive camera stack** (`FCameraStackEntry`).

> [!TIP]
> **Zero Compilation Required for Blueprint Users**: Pre-compiled Win64 editor binaries (`.dll` + `.modules`) for Unreal Engine 5.8 are included at the repository root.

---

## Key Features

- **LIFO Camera Stack**: Deterministic `PushCameraMode` / `PopCameraMode` / `SetCameraModeByTag` / `SetCameraModeConfig` state management inside `AEnhancedPlayerCameraManager`.
- **Data-Driven Mode Assets**: Subclass `UCameraModeConfigBase` or use the included configs:
  - `UGenericCameraModeConfig`
  - `UInputFollowCameraModeConfig`
  - `UInputToDistanceCurveCameraModeConfig`
- **Ease-In-Out Transition Blending**: Live interpolation of Location, Rotation, and FOV from `PreviousTransform` using `TransitionDuration`.
- **Safe Sphere-Sweep Collision**: Sweeps from pawn pivot to desired camera location on `ECC_Camera`, offsets away from blocking surfaces (`+ImpactNormal`), and preserves minimum pivot clearance.
- **View-Angle Clamp Management**: Applies per-mode pitch/yaw/roll clamps and automatically restores saved defaults when switching to unclamped or null modes.
- **GameplayTag Mapping**: `UCameraModeMap` maps `FGameplayTag` keys to camera mode configs for clean GAS/Blueprint switching.

---

## Installation

Clone or extract the repository directly into your project's `Plugins/` folder:
```text
YourProject/
└── Plugins/
    └── EnhancedCameraSystem/
        ├── EnhancedCameraSystem.uplugin
        ├── Binaries/Win64/
        ├── Resources/
        └── Source/
```
Enable **Enhanced Camera System** under **Edit > Plugins > Gameplay** and set your PlayerController's `PlayerCameraManagerClass` to `AEnhancedPlayerCameraManager`.

---

## Debug Console Commands

- `EnhancedCameraSystem.Debug [0|1]` — Toggle live camera debug spheres, lines, and HUD readout.
- `EnhancedCameraSystem.DebugSet [0|1]` — Explicitly set debug drawing state.

---

## Verified Automation Tests

All **8/8** headless automation tests pass on **Unreal Engine 5.8.4** (`EXIT CODE: 0`), including real Chaos `UWorld` wall/corner clipping and origin smoothness tests:
- `EnhancedCamera.Collision.OffsetMovesAwayFromWall`
- `EnhancedCamera.Blending.TransitionAdvancesAndCompletes`
- `EnhancedCamera.Clamps.RestoreDefaultsOnUnclampedMode`
- `EnhancedCamera.InputFollow.PitchDeltaUsesShortestUnwind`
- `EnhancedCamera.Stack.PushPopPreservesModesAtOrigin`
- `EnhancedCamera.Physics.WallClippingAndBounds`
- `EnhancedCamera.Physics.CornerClippingAndBounds`
- `EnhancedCamera.Smoothness.LagAndNoJitterAtOrigin`

---

## License & Attribution

Distributed under the **MIT License**. See [LICENSE](LICENSE) for details.

Created by **[Shankharaj Datta](https://www.linkedin.com/in/shankharaj-datta-45921a28a/)**.

---

> Part of the [**Unreal Essential Suite**](https://github.com/1SHAMAY1/Unreal-Essential-Suite) — [Live Web Portal & Docs](https://1shamay1.github.io/Unreal-Essential-Suite/)
