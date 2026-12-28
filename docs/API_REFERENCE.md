# EnhancedCameraSystem — C++ & Blueprint API Reference

> Part of the nested documentation for **EnhancedCameraSystem**: [README](../README.md) · [User Guide](USER_GUIDE.md) · [Architecture](ARCHITECTURE.md)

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
