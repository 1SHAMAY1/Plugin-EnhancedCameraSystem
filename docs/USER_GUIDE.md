# Enhanced Camera System — User Guide

## Installation
1. Extract `EnhancedCameraSystem` into `<YourProject>/Plugins/EnhancedCameraSystem/`.
2. Enable **Enhanced Camera System** under **Edit > Plugins > Gameplay**.
3. Set your `PlayerController`'s `PlayerCameraManagerClass` to `AEnhancedPlayerCameraManager`.

## Debug Console Commands
- `EnhancedCameraSystem.Debug [0|1]` — Toggle live debug spheres, lines, and HUD readout.
- `EnhancedCameraSystem.DebugSet [0|1]` — Explicitly set debug state.

## Verified Automation Tests
Run locally on UE 5.8+:
```bat
UnrealEditor-Cmd.exe "YourProject.uproject" -NullRHI -NoSound -unattended -nopause -ExecCmds="Automation RunTests EnhancedCamera; Quit" -TestExit="Automation Test Queue Empty"
```

All **8/8** passing on UE 5.8.4 (`EXIT CODE: 0`), including Chaos `UWorld` physics tests:
- `EnhancedCamera.Collision.OffsetMovesAwayFromWall`
- `EnhancedCamera.Blending.TransitionAdvancesAndCompletes`
- `EnhancedCamera.Clamps.RestoreDefaultsOnUnclampedMode`
- `EnhancedCamera.InputFollow.PitchDeltaUsesShortestUnwind`
- `EnhancedCamera.Stack.PushPopPreservesModesAtOrigin`
- `EnhancedCamera.Physics.WallClippingAndBounds`
- `EnhancedCamera.Physics.CornerClippingAndBounds`
- `EnhancedCamera.Smoothness.LagAndNoJitterAtOrigin`
