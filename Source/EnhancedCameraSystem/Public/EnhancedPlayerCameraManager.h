// Copyright (c) 2026 Shankharaj Datta. All Rights Reserved. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "CameraModeConfigs/CameraModeConfigBase.h"
#include "CameraModeMap.h"
#include "EnhancedCameraTypes.h"
#include "Engine/Scene.h"
#include "EnhancedPlayerCameraManager.generated.h"

USTRUCT()
struct FCameraStackEntry
{
    GENERATED_BODY()

    UPROPERTY()
    UCameraModeConfigBase* Mode = nullptr;

    UPROPERTY()
    FGameplayTag Tag;
};

/**
 * Enhanced PlayerCameraManager which reads camera mode data assets and applies transforms.
 */
UCLASS()
class ENHANCEDCAMERASYSTEM_API AEnhancedPlayerCameraManager : public APlayerCameraManager
{
    GENERATED_BODY()

public:
    AEnhancedPlayerCameraManager();

    /** Map asset (tag -> config) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera")
    UCameraModeMap* CameraModeMapAsset;

    /** Currently active mode */
    UPROPERTY(BlueprintReadOnly, Category="Camera")
    UCameraModeConfigBase* ActiveMode;

    /** Associated tag */
    UPROPERTY(BlueprintReadOnly, Category="Camera")
    FGameplayTag ActiveModeTag;

    /** Simple LIFO non-additive stack (push/pop) */
    UPROPERTY()
    TArray<FCameraStackEntry> CameraStack;

    /** Set mode by tag at runtime */
    UFUNCTION(BlueprintCallable, Category="Camera")
    void SetCameraModeByTag(
        UPARAM(meta = (Categories = "EGCM.Mode")) const FGameplayTag ModeTag
    );

    /** Directly set mode */
    UFUNCTION(BlueprintCallable, Category="Camera")
    void SetCameraModeConfig(
        UCameraModeConfigBase* NewMode,
        UPARAM(meta = (Categories = "EGCM")) const FGameplayTag OptionalTag
    );

    /** Push new mode (saves previous) */
    UFUNCTION(BlueprintCallable, Category="Camera")
    void PushCameraMode(
        UCameraModeConfigBase* NewMode,
        UPARAM(meta = (Categories = "EGCM")) const FGameplayTag OptionalTag
    );

    /** Pop to previous mode */
    UFUNCTION(BlueprintCallable, Category="Camera")
    void PopCameraMode();

    /** Replace the CameraModeMap asset at runtime */
    UFUNCTION(BlueprintCallable, Category="Camera")
    void SetCameraModeMap(UCameraModeMap* NewMap);

    /** Read-only transition blend alpha in [0, 1]. */
    float GetCurrentBlendAlpha() const { return CurrentBlendAlpha; }

    /** Whether smoothing state has been initialized (independent of world origin). */
    bool HasInitializedSmoothing() const { return bHasInitializedSmoothing; }

    /** Number of saved entries currently on the LIFO camera stack. */
    int32 GetCameraStackNum() const { return CameraStack.Num(); }

    /** Computes a safe collision-adjusted camera target pushed away from the hit surface along ImpactNormal. */
    static FVector ComputeSafeCollisionTarget(
        const FVector& PivotLocation,
        const FVector& HitPointOnSweep,
        const FVector& ImpactNormal,
        const FVector& UnitSweepDir,
        float MinDistanceFromPivot);

    /** Applies view-angle clamps from ActiveMode or restores saved defaults when unclamped/null. */
    void ApplyViewAngleClampsForMode(const UCameraModeConfigBase* Mode);

    /** Advances blend alpha and interpolates PreviousTransform -> InOutPOV using ease-in-out. */
    void AdvanceAndApplyTransitionBlend(float DeltaTime, FMinimalViewInfo& InOutPOV);

protected:
    // blending helpers
    float CurrentBlendAlpha;
    float BlendDuration;
    FCameraTransformResult PreviousTransform;

    virtual void UpdateCamera(float DeltaTime) override;

    FVector LastSmoothedPivot;
    FVector LastSmoothedLocation;
    FRotator LastSmoothedRotation;
    FVector LastCollisionLocation;

    bool bHasInitializedSmoothing = false;
    bool bHasInitializedCollision = false;
    bool bHasSavedDefaultViewClamps = false;

    float DefaultViewPitchMin = -89.9f;
    float DefaultViewPitchMax = 89.9f;
    float DefaultViewYawMin = 0.0f;
    float DefaultViewYawMax = 359.999f;
    float DefaultViewRollMin = -89.9f;
    float DefaultViewRollMax = 89.9f;

private:
    void BeginBlendToMode(UCameraModeConfigBase* NewMode, const FGameplayTag& Tag);
    void SaveDefaultViewClampsIfNeeded();
};
