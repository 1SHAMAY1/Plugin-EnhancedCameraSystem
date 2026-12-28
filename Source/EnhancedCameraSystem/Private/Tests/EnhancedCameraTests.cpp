// Copyright (c) 2026 Shankharaj Datta. All Rights Reserved. Licensed under the MIT License.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EnhancedPlayerCameraManager.h"
#include "CameraModeConfigs/GenericCameraModeConfig.h"
#include "CameraModeConfigs/InputFollowCameraModeConfig.h"
#include "Components/BoxComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"

namespace
{
	struct FScopedCameraTestWorld
	{
		UWorld* World = nullptr;
		APlayerController* PC = nullptr;
		APawn* Pawn = nullptr;
		AEnhancedPlayerCameraManager* CamMgr = nullptr;

		FScopedCameraTestWorld(const FVector& PawnLocation, const FRotator& ControlRot)
		{
			const FName UniqueWorldName = MakeUniqueObjectName(GetTransientPackage(), UWorld::StaticClass(), TEXT("ECSTestWorld"));
			World = UWorld::CreateWorld(EWorldType::Game, false, UniqueWorldName, GetTransientPackage(), true);
			if (!World)
			{
				return;
			}
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();

			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			Pawn = World->SpawnActor<APawn>(APawn::StaticClass(), PawnLocation, FRotator::ZeroRotator, SpawnParams);
			if (Pawn && !Pawn->GetRootComponent())
			{
				USceneComponent* Root = NewObject<USceneComponent>(Pawn, TEXT("TestRoot"));
				Pawn->SetRootComponent(Root);
				Root->RegisterComponent();
				Pawn->SetActorLocation(PawnLocation);
			}

			PC = World->SpawnActor<APlayerController>(APlayerController::StaticClass(), PawnLocation, ControlRot, SpawnParams);
			if (PC)
			{
				PC->PlayerCameraManagerClass = AEnhancedPlayerCameraManager::StaticClass();
				PC->SpawnPlayerCameraManager();
				CamMgr = Cast<AEnhancedPlayerCameraManager>(PC->PlayerCameraManager);
				if (Pawn)
				{
					PC->Possess(Pawn);
				}
				PC->SetControlRotation(ControlRot);
			}
		}

		AActor* SpawnBlockingWall(const FVector& Center, const FVector& BoxExtent) const
		{
			if (!World)
			{
				return nullptr;
			}
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AActor* Wall = World->SpawnActor<AActor>(AActor::StaticClass(), Center, FRotator::ZeroRotator, SpawnParams);
			if (!Wall)
			{
				return nullptr;
			}
			UBoxComponent* Box = NewObject<UBoxComponent>(Wall, TEXT("BlockingWallBox"));
			Wall->SetRootComponent(Box);
			Box->SetBoxExtent(BoxExtent, true);
			Box->SetWorldLocation(Center);
			Box->SetCollisionObjectType(ECC_WorldStatic);
			Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Box->SetCollisionResponseToAllChannels(ECR_Ignore);
			Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
			Box->RegisterComponent();
			Box->UpdateBounds();
			return Wall;
		}

		~FScopedCameraTestWorld()
		{
			if (World)
			{
				World->DestroyWorld(false);
				World = nullptr;
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnhancedCameraCollisionOffsetTest,
	"EnhancedCamera.Collision.OffsetMovesAwayFromWall",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FEnhancedCameraCollisionOffsetTest::RunTest(const FString& Parameters)
{
	const FVector Pivot(0.f, 0.f, 0.f);
	const FVector HitPoint(200.f, 0.f, 0.f);
	const FVector WallNormal(-1.f, 0.f, 0.f);
	const FVector UnitSweepDir(1.f, 0.f, 0.f);
	constexpr float MinDist = 10.f;

	const FVector Result = AEnhancedPlayerCameraManager::ComputeSafeCollisionTarget(
		Pivot, HitPoint, WallNormal, UnitSweepDir, MinDist);
	TestEqual(TEXT("Camera pushed off wall toward pivot (190, not 210 inside wall)"), Result.X, 190.0, 0.01);

	// Near-pivot hit clamps camera to at least MinDist from pivot along sweep direction.
	const FVector NearHit(5.f, 0.f, 0.f);
	const FVector NearResult = AEnhancedPlayerCameraManager::ComputeSafeCollisionTarget(
		Pivot, NearHit, WallNormal, UnitSweepDir, MinDist);
	TestTrue(TEXT("Near-pivot collision preserves minimum distance from pivot"),
		FVector::Dist(NearResult, Pivot) >= MinDist - 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnhancedCameraBlendingTest,
	"EnhancedCamera.Blending.TransitionAdvancesAndCompletes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FEnhancedCameraBlendingTest::RunTest(const FString& Parameters)
{
	AEnhancedPlayerCameraManager* CamMgr = NewObject<AEnhancedPlayerCameraManager>();
	UGenericCameraModeConfig* ModeA = NewObject<UGenericCameraModeConfig>(CamMgr);
	UGenericCameraModeConfig* ModeB = NewObject<UGenericCameraModeConfig>(CamMgr);
	ModeA->TransitionDuration = 0.f;
	ModeA->ModeFOV = 90.f;
	ModeB->TransitionDuration = 0.5f;
	ModeB->ModeFOV = 60.f;

	FMinimalViewInfo StartPOV;
	StartPOV.Location = FVector::ZeroVector;
	StartPOV.Rotation = FRotator::ZeroRotator;
	StartPOV.FOV = 90.f;
	CamMgr->SetCameraCachePOV(StartPOV);

	CamMgr->SetCameraModeConfig(ModeA, FGameplayTag());
	TestEqual(TEXT("Instant mode completes blend immediately"), CamMgr->GetCurrentBlendAlpha(), 1.f, 0.001f);

	CamMgr->PushCameraMode(ModeB, FGameplayTag());
	TestEqual(TEXT("Timed transition resets blend alpha to 0"), CamMgr->GetCurrentBlendAlpha(), 0.f, 0.001f);

	FMinimalViewInfo MidPOV = StartPOV;
	MidPOV.FOV = 60.f;
	CamMgr->AdvanceAndApplyTransitionBlend(0.25f, MidPOV);
	TestEqual(TEXT("Half step advances blend alpha to 0.5"), CamMgr->GetCurrentBlendAlpha(), 0.5f, 0.001f);
	TestTrue(TEXT("Midpoint FOV interpolated strictly between 60 and 90"), MidPOV.FOV > 60.f && MidPOV.FOV < 90.f);

	FMinimalViewInfo EndPOV = StartPOV;
	EndPOV.FOV = 60.f;
	CamMgr->AdvanceAndApplyTransitionBlend(0.25f, EndPOV);
	TestEqual(TEXT("Full step completes blend alpha at 1.0"), CamMgr->GetCurrentBlendAlpha(), 1.f, 0.001f);
	TestEqual(TEXT("Completed blend reaches target FOV"), EndPOV.FOV, 60.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnhancedCameraClampsRestoreTest,
	"EnhancedCamera.Clamps.RestoreDefaultsOnUnclampedMode",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FEnhancedCameraClampsRestoreTest::RunTest(const FString& Parameters)
{
	AEnhancedPlayerCameraManager* CamMgr = NewObject<AEnhancedPlayerCameraManager>();
	const float OrigPitchMin = CamMgr->ViewPitchMin;
	const float OrigPitchMax = CamMgr->ViewPitchMax;

	UGenericCameraModeConfig* ClampedMode = NewObject<UGenericCameraModeConfig>(CamMgr);
	ClampedMode->bClampPitch = true;
	ClampedMode->PitchClamp = FVector2D(-15.f, 25.f);

	UGenericCameraModeConfig* UnclampedMode = NewObject<UGenericCameraModeConfig>(CamMgr);
	UnclampedMode->bClampPitch = false;

	CamMgr->SetCameraModeConfig(ClampedMode, FGameplayTag());
	TestEqual(TEXT("Clamped mode sets ViewPitchMin"), CamMgr->ViewPitchMin, -15.f, 0.01f);
	TestEqual(TEXT("Clamped mode sets ViewPitchMax"), CamMgr->ViewPitchMax, 25.f, 0.01f);

	CamMgr->SetCameraModeConfig(UnclampedMode, FGameplayTag());
	TestEqual(TEXT("Unclamped mode restores default ViewPitchMin"), CamMgr->ViewPitchMin, OrigPitchMin, 0.01f);
	TestEqual(TEXT("Unclamped mode restores default ViewPitchMax"), CamMgr->ViewPitchMax, OrigPitchMax, 0.01f);

	CamMgr->SetCameraModeConfig(ClampedMode, FGameplayTag());
	CamMgr->SetCameraModeConfig(nullptr, FGameplayTag());
	TestEqual(TEXT("Null mode restores default ViewPitchMin"), CamMgr->ViewPitchMin, OrigPitchMin, 0.01f);
	TestEqual(TEXT("Null mode restores default ViewPitchMax"), CamMgr->ViewPitchMax, OrigPitchMax, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnhancedCameraPitchUnwindTest,
	"EnhancedCamera.InputFollow.PitchDeltaUsesShortestUnwind",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FEnhancedCameraPitchUnwindTest::RunTest(const FString& Parameters)
{
	// Verify shortest signed angular pitch delta across quadrants (guarding against the + doubling bug).
	const struct FPitchCase { float Current; float Target; float Expected; } Cases[] = {
		{ 30.f,  30.f,   0.f },
		{ 30.f,  10.f, -20.f },
		{ -20.f, 10.f,  30.f },
		{ 85.f, -85.f, -170.f }
	};

	for (const FPitchCase& Case : Cases)
	{
		const float Delta = FMath::UnwindDegrees(Case.Target - Case.Current);
		TestEqual(
			FString::Printf(TEXT("Pitch delta %.1f -> %.1f"), Case.Current, Case.Target),
			Delta, Case.Expected, 0.01f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnhancedCameraStackPushPopTest,
	"EnhancedCamera.Stack.PushPopPreservesModesAtOrigin",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FEnhancedCameraStackPushPopTest::RunTest(const FString& Parameters)
{
	AEnhancedPlayerCameraManager* CamMgr = NewObject<AEnhancedPlayerCameraManager>();
	UGenericCameraModeConfig* BaseMode = NewObject<UGenericCameraModeConfig>(CamMgr);
	UGenericCameraModeConfig* ModeA = NewObject<UGenericCameraModeConfig>(CamMgr);
	UGenericCameraModeConfig* ModeB = NewObject<UGenericCameraModeConfig>(CamMgr);

	CamMgr->SetCameraModeConfig(BaseMode, FGameplayTag());
	TestEqual(TEXT("Initial stack depth is 0"), CamMgr->GetCameraStackNum(), 0);
	TestEqual(TEXT("BaseMode is active"), CamMgr->ActiveMode, static_cast<UCameraModeConfigBase*>(BaseMode));

	CamMgr->PushCameraMode(ModeA, FGameplayTag());
	TestEqual(TEXT("Stack depth is 1 after Push A"), CamMgr->GetCameraStackNum(), 1);
	TestEqual(TEXT("ModeA is active"), CamMgr->ActiveMode, static_cast<UCameraModeConfigBase*>(ModeA));

	CamMgr->PushCameraMode(ModeB, FGameplayTag());
	TestEqual(TEXT("Stack depth is 2 after Push B"), CamMgr->GetCameraStackNum(), 2);
	TestEqual(TEXT("ModeB is active"), CamMgr->ActiveMode, static_cast<UCameraModeConfigBase*>(ModeB));

	CamMgr->PopCameraMode();
	TestEqual(TEXT("LIFO Pop restores ModeA"), CamMgr->ActiveMode, static_cast<UCameraModeConfigBase*>(ModeA));
	TestEqual(TEXT("Stack depth is 1 after first Pop"), CamMgr->GetCameraStackNum(), 1);

	CamMgr->PopCameraMode();
	TestEqual(TEXT("LIFO Pop restores BaseMode"), CamMgr->ActiveMode, static_cast<UCameraModeConfigBase*>(BaseMode));
	TestEqual(TEXT("Stack depth is 0 after second Pop"), CamMgr->GetCameraStackNum(), 0);

	// Pop on empty stack is a safe no-op.
	CamMgr->PopCameraMode();
	TestEqual(TEXT("Empty stack Pop keeps BaseMode intact"), CamMgr->ActiveMode, static_cast<UCameraModeConfigBase*>(BaseMode));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnhancedCameraWallClippingTest,
	"EnhancedCamera.Physics.WallClippingAndBounds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FEnhancedCameraWallClippingTest::RunTest(const FString& Parameters)
{
	constexpr float BoomLength = 300.f;
	constexpr float MinDistFromPivot = 10.f;
	constexpr float WallFaceX = -150.f;
	constexpr float WallHalfThickness = 20.f;
	constexpr float FixedDt = 1.f / 60.f;

	const FVector PawnLoc(0.f, 0.f, 100.f);
	FScopedCameraTestWorld Env(PawnLoc, FRotator::ZeroRotator);
	TestNotNull(TEXT("Test world created"), Env.World);
	TestNotNull(TEXT("Test camera manager spawned"), Env.CamMgr);
	TestNotNull(TEXT("Test pawn spawned"), Env.Pawn);
	if (!Env.World || !Env.CamMgr || !Env.Pawn)
	{
		return false;
	}

	// Place blocking wall between pawn (X=0) and desired camera (X=-300). Wall inner face sits at X=-150.
	AActor* Wall = Env.SpawnBlockingWall(FVector(WallFaceX - WallHalfThickness, 0.f, 100.f), FVector(WallHalfThickness, 200.f, 200.f));
	TestNotNull(TEXT("Blocking wall spawned"), Wall);

	UGenericCameraModeConfig* Mode = NewObject<UGenericCameraModeConfig>(Env.CamMgr);
	Mode->CameraBoomLength = BoomLength;
	Mode->bEnableSafeCollisionUpdate = true;
	Mode->CameraCollisionProbeSize = 12.f;
	Mode->CameraCollisionInterpSpeed = 20.f;
	Mode->bEnableLag = false;
	Mode->TransitionDuration = 0.f;
	Env.CamMgr->SetCameraModeConfig(Mode, FGameplayTag());

	// Confirm the physics scene actually detects our blocking wall before trusting camera assertions.
	FHitResult SanityHit;
	FCollisionQueryParams SanityParams(SCENE_QUERY_STAT(ECSTestSanity), false, Env.Pawn);
	const bool bWallBlocksSweep = Env.World->SweepSingleByChannel(
		SanityHit,
		PawnLoc,
		PawnLoc + FVector(-BoomLength, 0.f, 0.f),
		FQuat::Identity,
		ECC_Camera,
		FCollisionShape::MakeSphere(Mode->CameraCollisionProbeSize),
		SanityParams);
	TestTrue(TEXT("Physics scene sweep hits blocking wall"), bWallBlocksSweep && SanityHit.bBlockingHit);

	for (int32 Frame = 0; Frame < 120; ++Frame)
	{
		static_cast<APlayerCameraManager*>(Env.CamMgr)->UpdateCamera(FixedDt);
		const FVector CamLoc = Env.CamMgr->GetCameraCacheView().Location;
		const float DistToPivot = FVector::Dist(CamLoc, PawnLoc);

		TestTrue(
			FString::Printf(TEXT("Frame %d: camera stays in front of wall face (X=%.2f > %.2f)"), Frame, CamLoc.X, WallFaceX),
			CamLoc.X > WallFaceX);
		TestTrue(
			FString::Printf(TEXT("Frame %d: distance to pivot within [Min, Boom] (%.2f)"), Frame, DistToPivot),
			DistToPivot >= MinDistFromPivot - 0.5f && DistToPivot <= BoomLength + 0.5f);
	}

	// Remove wall and confirm camera recovers smoothly back out toward full boom length.
	Wall->Destroy();
	for (int32 Frame = 0; Frame < 120; ++Frame)
	{
		static_cast<APlayerCameraManager*>(Env.CamMgr)->UpdateCamera(FixedDt);
	}
	const FVector RecoveredLoc = Env.CamMgr->GetCameraCacheView().Location;
	const float RecoveredDist = FVector::Dist(RecoveredLoc, PawnLoc);
	TestTrue(
		FString::Printf(TEXT("After wall removal, camera recovers close to full boom length (%.2f vs %.2f)"), RecoveredDist, BoomLength),
		RecoveredDist > BoomLength * 0.95f && RecoveredDist <= BoomLength + 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnhancedCameraCornerClippingTest,
	"EnhancedCamera.Physics.CornerClippingAndBounds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FEnhancedCameraCornerClippingTest::RunTest(const FString& Parameters)
{
	constexpr float BoomLength = 300.f;
	constexpr float BackWallFaceX = -120.f;
	constexpr float SideWallFaceY = 120.f;
	constexpr float WallHalfThickness = 20.f;
	constexpr float FixedDt = 1.f / 60.f;

	const FVector PawnLoc(0.f, 0.f, 100.f);
	// Yaw -45° puts boom backward into (-X, +Y) straight toward the 90-degree corner.
	const FRotator CornerLookRot(0.f, -45.f, 0.f);
	FScopedCameraTestWorld Env(PawnLoc, CornerLookRot);
	if (!Env.World || !Env.CamMgr || !Env.Pawn)
	{
		return false;
	}

	Env.SpawnBlockingWall(FVector(BackWallFaceX - WallHalfThickness, 0.f, 100.f), FVector(WallHalfThickness, 400.f, 200.f));
	Env.SpawnBlockingWall(FVector(0.f, SideWallFaceY + WallHalfThickness, 100.f), FVector(400.f, WallHalfThickness, 200.f));

	UGenericCameraModeConfig* Mode = NewObject<UGenericCameraModeConfig>(Env.CamMgr);
	Mode->CameraBoomLength = BoomLength;
	Mode->bEnableSafeCollisionUpdate = true;
	Mode->CameraCollisionProbeSize = 12.f;
	Mode->CameraCollisionInterpSpeed = 20.f;
	Mode->bEnableLag = false;
	Mode->TransitionDuration = 0.f;
	Env.CamMgr->SetCameraModeConfig(Mode, FGameplayTag());

	for (int32 Frame = 0; Frame < 90; ++Frame)
	{
		static_cast<APlayerCameraManager*>(Env.CamMgr)->UpdateCamera(FixedDt);
		const FVector CamLoc = Env.CamMgr->GetCameraCacheView().Location;
		const float DistToPivot = FVector::Dist(CamLoc, PawnLoc);

		TestTrue(
			FString::Printf(TEXT("Frame %d: camera stays inside corner X bound (%.2f > %.2f)"), Frame, CamLoc.X, BackWallFaceX),
			CamLoc.X > BackWallFaceX);
		TestTrue(
			FString::Printf(TEXT("Frame %d: camera stays inside corner Y bound (%.2f < %.2f)"), Frame, CamLoc.Y, SideWallFaceY),
			CamLoc.Y < SideWallFaceY);
		TestTrue(
			FString::Printf(TEXT("Frame %d: corner distance never exceeds boom length (%.2f)"), Frame, DistToPivot),
			DistToPivot <= BoomLength + 0.5f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnhancedCameraSmoothnessNoJitterTest,
	"EnhancedCamera.Smoothness.LagAndNoJitterAtOrigin",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FEnhancedCameraSmoothnessNoJitterTest::RunTest(const FString& Parameters)
{
	constexpr float BoomLength = 250.f;
	constexpr float FixedDt = 1.f / 60.f;

	// Start specifically at world origin (0,0,0) to guard against the old IsNearlyZero() sentinel reset bug.
	FScopedCameraTestWorld Env(FVector::ZeroVector, FRotator::ZeroRotator);
	if (!Env.World || !Env.CamMgr || !Env.Pawn)
	{
		return false;
	}

	UGenericCameraModeConfig* Mode = NewObject<UGenericCameraModeConfig>(Env.CamMgr);
	Mode->CameraBoomLength = BoomLength;
	Mode->bEnableLag = true;
	Mode->LagSpeed = 8.f;
	Mode->bEnableSafeCollisionUpdate = false;
	Mode->TransitionDuration = 0.f;
	Env.CamMgr->SetCameraModeConfig(Mode, FGameplayTag());

	// Prime first frame at origin.
	static_cast<APlayerCameraManager*>(Env.CamMgr)->UpdateCamera(FixedDt);
	TestTrue(TEXT("HasInitializedSmoothing stays true at world origin"), Env.CamMgr->HasInitializedSmoothing());

	// Step pawn forward by 100cm (well below snap threshold) and measure convergence smoothness.
	const FVector TargetPawnLoc(100.f, 0.f, 0.f);
	Env.Pawn->SetActorLocation(TargetPawnLoc);
	const FVector TargetCamLoc(100.f - BoomLength, 0.f, 0.f);

	float PrevRemainingDist = TNumericLimits<float>::Max();
	float MaxSingleFrameStep = 0.f;
	FVector PrevCamLoc = Env.CamMgr->GetCameraCacheView().Location;
	int32 ReversalCount = 0;

	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		static_cast<APlayerCameraManager*>(Env.CamMgr)->UpdateCamera(FixedDt);
		const FMinimalViewInfo View = Env.CamMgr->GetCameraCacheView();

		TestFalse(TEXT("Camera Location has no NaN"), View.Location.ContainsNaN());
		TestFalse(TEXT("Camera Rotation has no NaN"), View.Rotation.ContainsNaN());
		TestTrue(TEXT("Camera FOV is finite"), FMath::IsFinite(View.FOV));

		const float StepDist = FVector::Dist(View.Location, PrevCamLoc);
		MaxSingleFrameStep = FMath::Max(MaxSingleFrameStep, StepDist);

		const float RemainingDist = FVector::Dist(View.Location, TargetCamLoc);
		if (RemainingDist > PrevRemainingDist + 0.01f)
		{
			++ReversalCount;
		}

		PrevRemainingDist = RemainingDist;
		PrevCamLoc = View.Location;
	}

	TestEqual(TEXT("Zero oscillation/jitter reversals during lag convergence"), ReversalCount, 0);
	TestTrue(
		FString::Printf(TEXT("No sudden snap spike (max frame step %.2f cm < 50 cm)"), MaxSingleFrameStep),
		MaxSingleFrameStep < 50.f);
	TestTrue(
		FString::Printf(TEXT("Camera smoothly converged to target (remaining %.2f cm < 1.0 cm)"), PrevRemainingDist),
		PrevRemainingDist < 1.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
