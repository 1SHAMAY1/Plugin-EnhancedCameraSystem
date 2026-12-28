// Copyright (c) 2026 Shankharaj Datta. All Rights Reserved. Licensed under the MIT License.

#include "EnhancedPlayerCameraManager.h"

#include "GameFramework/Pawn.h"
#include "Camera/CameraTypes.h"
#include "Components/MeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"

#include "HAL/IConsoleManager.h"

// Console variable: 0 = off, 1 = on
static TAutoConsoleVariable<int32> CVarEnhancedCameraDebug(
    TEXT("EnhancedCameraSystem.Debug"),
    0,
    TEXT("Toggle debug drawing for Enhanced Camera System.\n")
    TEXT("0 = Off, 1 = On"),
    ECVF_Default
);

// Console command: set debug state explicitly (0 or 1)
static FAutoConsoleCommand CmdSetEnhancedCameraDebug(
    TEXT("EnhancedCameraSystem.DebugSet"),
    TEXT("Set Enhanced Camera System debug state (0 = Off, 1 = On)"),
    FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
    {
        if (Args.Num() == 0)
        {
            UE_LOG(LogTemp, Warning, TEXT("Usage: EnhancedCameraSystem.DebugSet [0|1]"));
            return;
        }

        int32 InputValue = FCString::Atoi(*Args[0]);
        int32 NewValue = (InputValue != 0) ? 1 : 0;

        IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("EnhancedCameraSystem.Debug"));
        if (Var)
        {
            Var->Set(NewValue, ECVF_SetByConsole);
            UE_LOG(LogTemp, Log, TEXT("[EnhancedCameraSystem] Debug state set to: %d"), NewValue);
        }
    })
);

// -----------------------------------------------------------------------------
// AEnhancedPlayerCameraManager
// -----------------------------------------------------------------------------

AEnhancedPlayerCameraManager::AEnhancedPlayerCameraManager()
    : CameraModeMapAsset(nullptr)
{
    PrimaryActorTick.bCanEverTick = true;
    CurrentBlendAlpha = 1.f;
    BlendDuration = 0.f;
    ActiveMode = nullptr;
    bHasInitializedSmoothing = false;
    bHasInitializedCollision = false;
    bHasSavedDefaultViewClamps = false;

    PrimaryActorTick.TickGroup = TG_PostUpdateWork;
}

void AEnhancedPlayerCameraManager::SaveDefaultViewClampsIfNeeded()
{
    if (!bHasSavedDefaultViewClamps)
    {
        DefaultViewPitchMin = ViewPitchMin;
        DefaultViewPitchMax = ViewPitchMax;
        DefaultViewYawMin = ViewYawMin;
        DefaultViewYawMax = ViewYawMax;
        DefaultViewRollMin = ViewRollMin;
        DefaultViewRollMax = ViewRollMax;
        bHasSavedDefaultViewClamps = true;
    }
}

void AEnhancedPlayerCameraManager::ApplyViewAngleClampsForMode(const UCameraModeConfigBase* Mode)
{
    SaveDefaultViewClampsIfNeeded();

    if (!Mode)
    {
        ViewPitchMin = DefaultViewPitchMin;
        ViewPitchMax = DefaultViewPitchMax;
        ViewYawMin = DefaultViewYawMin;
        ViewYawMax = DefaultViewYawMax;
        ViewRollMin = DefaultViewRollMin;
        ViewRollMax = DefaultViewRollMax;
        return;
    }

    ViewPitchMin = Mode->bClampPitch ? Mode->PitchClamp.X : DefaultViewPitchMin;
    ViewPitchMax = Mode->bClampPitch ? Mode->PitchClamp.Y : DefaultViewPitchMax;
    ViewYawMin = Mode->bClampYaw ? Mode->YawClamp.X : DefaultViewYawMin;
    ViewYawMax = Mode->bClampYaw ? Mode->YawClamp.Y : DefaultViewYawMax;
    ViewRollMin = Mode->bClampRoll ? Mode->RollClamp.X : DefaultViewRollMin;
    ViewRollMax = Mode->bClampRoll ? Mode->RollClamp.Y : DefaultViewRollMax;
}

void AEnhancedPlayerCameraManager::AdvanceAndApplyTransitionBlend(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
    if (CurrentBlendAlpha >= 1.f)
    {
        return;
    }

    if (BlendDuration > KINDA_SMALL_NUMBER && DeltaTime > KINDA_SMALL_NUMBER)
    {
        CurrentBlendAlpha = FMath::Clamp(CurrentBlendAlpha + (DeltaTime / BlendDuration), 0.f, 1.f);
    }
    else if (BlendDuration <= KINDA_SMALL_NUMBER)
    {
        CurrentBlendAlpha = 1.f;
    }

    const float SmoothAlpha = FMath::InterpEaseInOut(0.f, 1.f, CurrentBlendAlpha, 2.f);
    InOutPOV.Location = FMath::Lerp(PreviousTransform.Location, InOutPOV.Location, SmoothAlpha);
    InOutPOV.Rotation = FMath::Lerp(FQuat(PreviousTransform.Rotation), FQuat(InOutPOV.Rotation), SmoothAlpha).Rotator();
    InOutPOV.FOV = FMath::Lerp(PreviousTransform.FOV, InOutPOV.FOV, SmoothAlpha);
}

FVector AEnhancedPlayerCameraManager::ComputeSafeCollisionTarget(
    const FVector& PivotLocation,
    const FVector& HitPointOnSweep,
    const FVector& ImpactNormal,
    const FVector& UnitSweepDir,
    float MinDistanceFromPivot)
{
    // Push camera away from wall surface along +ImpactNormal (toward open space / pivot).
    FVector TargetLocation = HitPointOnSweep + ImpactNormal * MinDistanceFromPivot;

    const float DistFromPivot = FVector::Dist(TargetLocation, PivotLocation);
    if (DistFromPivot < MinDistanceFromPivot)
    {
        TargetLocation = PivotLocation + (UnitSweepDir * MinDistanceFromPivot);
    }
    return TargetLocation;
}

void AEnhancedPlayerCameraManager::SetCameraModeMap(UCameraModeMap* NewMap)
{
    CameraModeMapAsset = NewMap;
}

void AEnhancedPlayerCameraManager::SetCameraModeByTag(const FGameplayTag ModeTag)
{
    if (!CameraModeMapAsset) return;
    UCameraModeConfigBase* Mode = CameraModeMapAsset->FindModeByTag(ModeTag);
    SetCameraModeConfig(Mode, ModeTag);
}

void AEnhancedPlayerCameraManager::SetCameraModeConfig(UCameraModeConfigBase* NewMode, const FGameplayTag OptionalTag)
{
    if (!NewMode)
    {
        ActiveMode = nullptr;
        ActiveModeTag = FGameplayTag();
        CurrentBlendAlpha = 1.f;
        BlendDuration = 0.f;
        ApplyViewAngleClampsForMode(nullptr);
        return;
    }

    BeginBlendToMode(NewMode, OptionalTag);
}

void AEnhancedPlayerCameraManager::PushCameraMode(UCameraModeConfigBase* NewMode, const FGameplayTag OptionalTag)
{
    FCameraStackEntry Entry;
    Entry.Mode = ActiveMode;
    Entry.Tag = ActiveModeTag;
    CameraStack.Push(Entry);

    SetCameraModeConfig(NewMode, OptionalTag);
}

void AEnhancedPlayerCameraManager::PopCameraMode()
{
    if (CameraStack.Num() == 0) return;
    FCameraStackEntry Prev = CameraStack.Pop();
    SetCameraModeConfig(Prev.Mode, Prev.Tag);
}

void AEnhancedPlayerCameraManager::BeginBlendToMode(UCameraModeConfigBase* NewMode, const FGameplayTag& Tag)
{
    PreviousTransform.Location = GetCameraLocation();
    PreviousTransform.Rotation = GetCameraRotation();
    PreviousTransform.FOV = GetFOVAngle();
    PreviousTransform.bHasPostProcess = false;

    ActiveMode = NewMode;
    ActiveModeTag = Tag;
    ApplyViewAngleClampsForMode(ActiveMode);

    BlendDuration = FMath::Max(0.f, ActiveMode->TransitionDuration);
    CurrentBlendAlpha = (BlendDuration <= KINDA_SMALL_NUMBER) ? 1.f : 0.f;
}

void AEnhancedPlayerCameraManager::UpdateCamera(float DeltaTime)
{
    Super::UpdateCamera(DeltaTime);

    if (!PCOwner)
    {
        return;
    }

    APawn* OwnerPawn = PCOwner->GetPawn();
    if (!OwnerPawn)
    {
        return;
    }

    FMinimalViewInfo CurrentCachePOV = GetCameraCacheView();
    const FVector CurCamLoc = CurrentCachePOV.Location;
    const FRotator CurCamRot = CurrentCachePOV.Rotation;
    const float CurFOV = CurrentCachePOV.FOV;

    if (!ActiveMode)
    {
        ApplyViewAngleClampsForMode(nullptr);
        return;
    }

    ApplyViewAngleClampsForMode(ActiveMode);

    // --- 1) Ask the active mode for the desired (raw) camera transform. ---
    FCameraTransformResult RawDesired = ActiveMode->CalculateCamera(
        OwnerPawn,
        CurCamLoc,
        CurCamRot,
        PCOwner->GetControlRotation(),
        DeltaTime
    );

    if (ActiveMode->ModeFOV <= 0.f)
    {
        RawDesired.FOV = CurFOV;
    }

    // --- 2) Apply lag / smoothing to location and rotation using explicit initialization flags. ---
    const float ArmLength = ActiveMode->CameraBoomLength;
    const float SnapDist = FMath::Max(ArmLength * 2.f, 200.f);

    if (!bHasInitializedSmoothing)
    {
        LastSmoothedLocation = RawDesired.Location;
        LastSmoothedRotation = RawDesired.Rotation;
        bHasInitializedSmoothing = true;
    }
    else
    {
        if (FVector::Dist(LastSmoothedLocation, RawDesired.Location) > SnapDist)
        {
            LastSmoothedLocation = RawDesired.Location;
        }
        else if (ActiveMode->bEnableLag && DeltaTime > KINDA_SMALL_NUMBER)
        {
            LastSmoothedLocation = FMath::VInterpTo(LastSmoothedLocation, RawDesired.Location, DeltaTime, ActiveMode->LagSpeed);
        }
        else
        {
            LastSmoothedLocation = RawDesired.Location;
        }

        if (ActiveMode->bEnableLag && DeltaTime > KINDA_SMALL_NUMBER)
        {
            LastSmoothedRotation = FMath::RInterpTo(LastSmoothedRotation, RawDesired.Rotation, DeltaTime, ActiveMode->LagSpeed);
        }
        else
        {
            LastSmoothedRotation = RawDesired.Rotation;
        }
    }

    // --- Compute final POV (pre-blend / pre-collision) ---
    FMinimalViewInfo NewPOV;
    NewPOV.Location = LastSmoothedLocation;
    NewPOV.Rotation = LastSmoothedRotation;
    NewPOV.FOV = RawDesired.FOV;
    if (RawDesired.bHasPostProcess)
    {
        NewPOV.PostProcessSettings = RawDesired.PostProcessSettings;
    }

    // --- 3) Apply transition blend from PreviousTransform -> NewPOV ---
    AdvanceAndApplyTransitionBlend(DeltaTime, NewPOV);

    // --- Safe collision update (sphere sweep from pivot -> desired camera) ---
    if (ActiveMode->bEnableSafeCollisionUpdate)
    {
        UWorld* World = GetWorld();
        if (World)
        {
            const FVector PivotLocation = OwnerPawn->GetActorLocation();
            const float ProbeRadius = (ActiveMode->CameraCollisionProbeSize > 0.f) ? ActiveMode->CameraCollisionProbeSize : 12.f;
            const float MinDistanceFromPivot = 10.f;
            const FCollisionShape Shape = FCollisionShape::MakeSphere(ProbeRadius);

            FHitResult Hit;
            FCollisionQueryParams Params(SCENE_QUERY_STAT(CameraCollision), false, OwnerPawn);
            Params.bReturnPhysicalMaterial = false;

            const FVector DesiredCameraLocation = NewPOV.Location;
            const FVector SweepStart = PivotLocation;
            const FVector SweepEnd = DesiredCameraLocation;
            const FVector SweepDir = (SweepEnd - SweepStart);
            const float SweepLen = SweepDir.Size();

            FVector TargetLocation = DesiredCameraLocation;

            if (SweepLen > KINDA_SMALL_NUMBER)
            {
                const FQuat SweepRot = FQuat::Identity;
                const FVector UnitDir = SweepDir / SweepLen;

                bool bHit = World->SweepSingleByChannel(Hit, SweepStart, SweepEnd, SweepRot, ECC_Camera, Shape, Params);
                if (bHit && Hit.bBlockingHit)
                {
                    const float HitTimeClamped = FMath::Clamp(Hit.Time, 0.0f, 1.0f);
                    const FVector HitPointOnSweep = SweepStart + UnitDir * (HitTimeClamped * SweepLen);

                    TargetLocation = ComputeSafeCollisionTarget(
                        PivotLocation,
                        HitPointOnSweep,
                        Hit.ImpactNormal,
                        UnitDir,
                        MinDistanceFromPivot);

                    if (CVarEnhancedCameraDebug.GetValueOnGameThread() == 1)
                    {
                        DrawDebugLine(World, HitPointOnSweep, HitPointOnSweep + Hit.ImpactNormal * 24.f, FColor::Red, false, 0.f, 0, 1.f);
                    }
                }
            }

            const bool bPullingIn = (FVector::DistSquared(TargetLocation, PivotLocation) + KINDA_SMALL_NUMBER)
                < FVector::DistSquared(LastCollisionLocation, PivotLocation);

            if (!bHasInitializedCollision || bPullingIn)
            {
                // Snap immediately on init or when pulling in toward the pivot so the camera never clips behind walls.
                LastCollisionLocation = TargetLocation;
                bHasInitializedCollision = true;
            }
            else if (DeltaTime > KINDA_SMALL_NUMBER)
            {
                const float CollisionInterpSpeed = (ActiveMode->CameraCollisionInterpSpeed > 0.f) ? ActiveMode->CameraCollisionInterpSpeed : 12.f;
                LastCollisionLocation = FMath::VInterpTo(LastCollisionLocation, TargetLocation, DeltaTime, CollisionInterpSpeed);
            }
            else
            {
                LastCollisionLocation = TargetLocation;
            }

            const float DesiredDist = FVector::Dist(DesiredCameraLocation, PivotLocation);
            const float FinalDist = FVector::Dist(LastCollisionLocation, PivotLocation);
            if (FinalDist > DesiredDist)
            {
                const FVector DirFromPivot = (LastCollisionLocation - PivotLocation).GetSafeNormal();
                LastCollisionLocation = PivotLocation + DirFromPivot * DesiredDist;
            }

            NewPOV.Location = LastCollisionLocation;
        }
    }

    // --- Debug drawing & on-screen message (controlled by console var: 0/1) ---
    if (CVarEnhancedCameraDebug.GetValueOnGameThread() == 1)
    {
        UWorld* World = GetWorld();
        if (World)
        {
            constexpr float DisplayTime = 0.f;
            constexpr float SphereRadius = 8.f;
            constexpr int32 SphereSegments = 12;
            constexpr float LineThickness = 1.f;

            const FVector Pivot = OwnerPawn->GetActorLocation();
            const FVector CameraLoc = NewPOV.Location;
            const FRotator CameraRot = NewPOV.Rotation;
            const FVector CameraForward = CameraRot.Vector();
            const FVector ForwardEnd = CameraLoc + (CameraForward * FMath::Clamp(ArmLength * 0.5f, 50.f, 300.f));

            DrawDebugSphere(World, Pivot, SphereRadius, SphereSegments, FColor::Red, false, DisplayTime, 0, LineThickness);
            DrawDebugSphere(World, ForwardEnd, SphereRadius / 2, SphereSegments, FColor::Green, false, DisplayTime, 0, LineThickness);
            DrawDebugLine(World, Pivot, ForwardEnd, FColor::Blue, false, DisplayTime, 0, LineThickness);

            const FString ModeName = ActiveModeTag.IsValid() ? ActiveModeTag.ToString() : FString(TEXT("None"));
            const FString Msg = FString::Printf(
                TEXT("[EnhancedCameraSystem] Debug ON\n")
                TEXT("Mode: %s\n")
                TEXT("FOV: %.1f\n")
                TEXT("CamLoc: X=%.1f Y=%.1f Z=%.1f\n")
                TEXT("Pivot:  X=%.1f Y=%.1f Z=%.1f"),
                *ModeName,
                NewPOV.FOV,
                CameraLoc.X, CameraLoc.Y, CameraLoc.Z,
                Pivot.X, Pivot.Y, Pivot.Z
            );

            const FVector RightVec = FRotationMatrix(CameraRot).GetScaledAxis(EAxis::Y);
            const FVector TextPosLeft = ForwardEnd - (RightVec * 30.f) + FVector(0.f, 0.f, 10.f);
            DrawDebugString(World, TextPosLeft, Msg, nullptr, FColor::Yellow, DisplayTime, true);
        }
    }

    ApplyCameraModifiers(DeltaTime, NewPOV);
    SetCameraCachePOV(NewPOV);
}
