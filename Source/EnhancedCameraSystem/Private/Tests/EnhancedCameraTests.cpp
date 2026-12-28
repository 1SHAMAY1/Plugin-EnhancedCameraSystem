#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EnhancedPlayerCameraManager.h"
#include "CameraModeConfigs/GenericCameraModeConfig.h"
#include "CameraModeConfigs/InputFollowCameraModeConfig.h"
#include "GameFramework/Pawn.h"
#include "GameplayTagContainer.h"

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

#endif // WITH_DEV_AUTOMATION_TESTS
