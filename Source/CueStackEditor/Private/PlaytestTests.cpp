#include "CueTypes.h"
#include "LevelSpec.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	// Mirrors APlaytestCharacter and the gravity settings in its Movement component.
	constexpr float GJumpZVelocity = 700.f;
	constexpr float GGravityScale = 1.75f;

	/** Highest step a jump from standing still can clear: v^2 / 2g, with a little room for the capsule. */
	float JumpHeight()
	{
		const float Gravity = 980.f * GGravityScale;
		return GJumpZVelocity * GJumpZVelocity / (2.f * Gravity);
	}

	/** True if the two boxes touch or overlap on every axis, with a tolerance for standing on an edge. */
	bool BoxesTouch(const FLevelBlock& A, const FLevelBlock& B, const float Tolerance = 2.f)
	{
		return A.Min.X <= B.Max.X + Tolerance && A.Max.X >= B.Min.X - Tolerance
			&& A.Min.Y <= B.Max.Y + Tolerance && A.Max.Y >= B.Min.Y - Tolerance
			&& A.Min.Z <= B.Max.Z + Tolerance && A.Max.Z >= B.Min.Z - Tolerance;
	}
}

/**
 * The level has to be beatable by a player: every step up the stairs is one a jump can clear, and the exit
 * stands on solid ground. If this fails, the personas failing proves nothing.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelBlueprintTest, "CueStack.PlaytestLevelIsClearable", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLevelBlueprintTest::RunTest(const FString& Parameters)
{
	const ULevelSpec* Spec = LoadObject<ULevelSpec>(nullptr, TEXT("/Game/Playtest/LevelSpec_Playtest"));
	if (!TestNotNull(TEXT("Playtest level spec exists"), Spec))
	{
		return false;
	}

	TestTrue(TEXT("The level has geometry"), Spec->Blocks.Num() > 0);

	const float MaxStep = JumpHeight() - 10.f;

	// Anything you can stand on, above the floor, is a step: it must be reachable from something else.
	TArray<const FLevelBlock*> Steps;
	for (const FLevelBlock& Block : Spec->Blocks)
	{
		if (!Block.bHazard && Block.Min.Z > 1.f && Block.Min.Z <= 400.f)
		{
			Steps.Add(&Block);
		}
	}

	for (const FLevelBlock* Step : Steps)
	{
		bool bReachable = Step->Min.Z < 60.f;
		for (const FLevelBlock* Other : Steps)
		{
			if (Other == Step)
			{
				continue;
			}

			const float StepUp = Step->Min.Z - Other->Max.Z;
			if (StepUp >= -1.f && StepUp <= MaxStep && BoxesTouch(*Other, *Step, 150.f))
			{
				bReachable = true;
				break;
			}
		}

		TestTrue(FString::Printf(TEXT("Step at Z=%.0f (X=%.0f) can be climbed onto"), Step->Min.Z, Step->Min.X), bReachable);
	}

	// The exit has to be a place you can stand, and further along than the spawn.
	bool bExitOnGround = false;
	for (const FLevelBlock& Block : Spec->Blocks)
	{
		if (!Block.bHazard && FMath::IsNearlyEqual(Block.Max.Z, Spec->ExitBox.Min.Z, 1.f)
			&& BoxesTouch(Block, Spec->ExitBox, 0.f))
		{
			bExitOnGround = true;
			break;
		}
	}

	TestTrue(TEXT("The exit stands on solid ground"), bExitOnGround);
	TestTrue(TEXT("The exit is beyond the spawn"), Spec->ExitBox.Max.X > Spec->SpawnLocation.X);
	TestTrue(TEXT("The exit box is not a hazard"), !Spec->ExitBox.bHazard);

	// Hazards exist to punish a careless jump: they must be low enough to clear.
	for (const FLevelBlock& Block : Spec->Blocks)
	{
		if (Block.bHazard)
		{
			TestTrue(TEXT("Hazards are low enough to jump over"), (Block.Max.Z - Block.Min.Z) < JumpHeight() - 10.f);
			TestTrue(TEXT("Hazards never reach the ceiling of the play space"), Block.Max.Z < 800.f);
		}
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
