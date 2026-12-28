# Enhanced Camera System

> Data-driven **Unreal Engine 5.8+** camera framework built around `AEnhancedPlayerCameraManager` and a prioritized LIFO push/pop camera stack with immediate pull-in anti-clipping collision caching and ease-in-out transition blending.

[![UE 5.8+](https://img.shields.io/badge/Unreal%20Engine-5.8%2B-black.svg?logo=unrealengine)](https://www.unrealengine.com)
[![Tests](https://img.shields.io/badge/Tests-8%2F8%20Passing-brightgreen.svg)](docs/USER_GUIDE.md#verified-automation-tests)
[![License: MIT](https://img.shields.io/badge/License-MIT-gold.svg)](LICENSE)

![EnhancedCameraSystem Banner](Resources/social-preview.png)

## Highlights
- **LIFO Camera Stack**: `PushCameraMode`, `PopCameraMode`, `SetCameraModeByTag`, and `SetCameraModeConfig`.
- **Data-Driven Mode Assets**: `UGenericCameraModeConfig`, `UInputFollowCameraModeConfig`, `UInputToDistanceCurveCameraModeConfig`, and `UCameraModeMap`.
- **Anti-Clipping Collision**: Sphere-sweep on `ECC_Camera` with immediate pull-in snap on wall/corner contact and smooth pull-out interpolation.
- **Pre-Compiled Win64**: Drop-in `.dll` + `.modules` included.

## How It Works

```mermaid
flowchart LR
    Trigger["GAS / Input / Blueprint Trigger"] --> Mgr["AEnhancedPlayerCameraManager"]
    Map["UCameraModeMap (EGCM.Mode Tags)"] --> Mgr
    Mgr --> Stack["LIFO CameraStack (Push / Pop)"]
    Stack --> Calc["UCameraModeConfigBase::CalculateCamera"]
    Calc --> Coll["Safe Collision Pull-In + LastCollisionLocation"]
    Coll --> Blend["Clamp Save/Restore + Ease-In-Out Blend"]
```

## Quick Install
1. Download `EnhancedCameraSystem-UE5.8-v1.0.0.zip` from [Releases](https://github.com/1SHAMAY1/Plugin-EnhancedCameraSystem/releases/tag/v1.0.0) (or clone into `Plugins/EnhancedCameraSystem/`).
2. Enable under **Edit > Plugins > Gameplay** and set `PlayerCameraManagerClass` to `AEnhancedPlayerCameraManager`.

## Documentation
| Guide | Description |
| :--- | :--- |
| [docs/USER_GUIDE.md](docs/USER_GUIDE.md) | Setup, console commands, and headless tests |
| [docs/API_REFERENCE.md](docs/API_REFERENCE.md) | Full C++ & Blueprint API reference (signatures, access & purpose) |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Camera stack, blending, collision, and view-limit restore |
| [CHANGELOG.md](CHANGELOG.md) | Version history and release notes |
| [CONTRIBUTING.md](CONTRIBUTING.md) | How to contribute, code style, and PR checklist |
| [SECURITY.md](SECURITY.md) | Private vulnerability reporting |

---
Part of the [**Unreal Essential Suite**](https://github.com/1SHAMAY1/Unreal-Essential-Suite) · [MIT License](LICENSE) · [Shankharaj Datta](https://www.linkedin.com/in/shankharaj-datta-45921a28a/)
