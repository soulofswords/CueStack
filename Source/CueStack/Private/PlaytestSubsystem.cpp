#include "PlaytestSubsystem.h"

#include "Components/CapsuleComponent.h"
#include "CueTypes.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "LevelBuilder.h"
#include "LevelSpec.h"
#include "PlaytestCharacter.h"

DEFINE_LOG_CATEGORY_STATIC(LogPlaytest, Warning, All);

namespace
{
	/** Simulated time per stepped frame. The run is played at this rate whatever the machine manages. */
	constexpr float FixedStepSeconds = 1.f / 60.f;

	uint8 PackInput(int8 MoveForward, int8 MoveRight, bool bJump, bool bRespawn)
	{
		return static_cast<uint8>((MoveForward & 0x3) | ((MoveRight & 0x3) << 2) | (bJump ? 0x10 : 0) | (bRespawn ? 0x20 : 0));
	}

	bool TouchesHazard(const APlaytestCharacter* Character, const ALevelBuilder* Builder)
	{
		const ULevelSpec* Spec = Builder ? Builder->Spec : nullptr;
		if (!Character || !Spec)
		{
			return false;
		}

		const FVector Location = Character->GetActorLocation();
		const float Radius = Character->GetCapsuleComponent()->GetScaledCapsuleRadius();
		const float HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const FTransform Transform = Builder->GetActorTransform();

		for (const FLevelBlock& Block : Spec->Blocks)
		{
			if (!Block.bHazard)
			{
				continue;
			}

			const FVector Center = Transform.TransformPosition((Block.Min + Block.Max) * 0.5f);
			const FVector Half = (Block.Max - Block.Min) * 0.5f;
			if (FMath::Abs(Location.X - Center.X) <= Half.X + Radius
				&& FMath::Abs(Location.Y - Center.Y) <= Half.Y + Radius
				&& FMath::Abs(Location.Z - Center.Z) <= Half.Z + HalfHeight)
			{
				return true;
			}
		}

		return false;
	}
}

bool UPlaytestSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UPlaytestSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPlaytestSubsystem, STATGROUP_Tickables);
}

void UPlaytestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Player = UGameplayStatics::GetPlayerController(this, 0);
	UE_LOG(LogPlaytest, Log, TEXT("Playtest referee ready, fixed step %.3fs."), FixedStepSeconds);
}

void UPlaytestSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!Builder)
	{
		// The builder registers itself from the game mode; if it never did, say so once instead of idling.
		for (TActorIterator<ALevelBuilder> It(GetWorld()); It; ++It)
		{
			Builder = *It;
		}

		if (!Builder)
		{
			if (!bReportedNoBuilder)
			{
				bReportedNoBuilder = true;
				UE_LOG(LogPlaytest, Warning, TEXT("no level builder in %s; nothing to judge a run by"), *GetWorld()->GetMapName());
			}
			return;
		}

		UE_LOG(LogPlaytest, Log, TEXT("found level builder %s with spec %s"), *Builder->GetName(), *GetNameSafe(Builder->Spec));
	}

	if (!Player)
	{
		Player = UGameplayStatics::GetPlayerController(this, 0);
	}

	// A restarted run gets a fresh body, so the referee looks the pawn up every frame rather than once.
	APlaytestCharacter* Character = Player ? Cast<APlaytestCharacter>(Player->GetPawn()) : nullptr;
	if (!Character || !Builder->Spec)
	{
		if (!bReportedNoPawn && !Player)
		{
			bReportedNoPawn = true;
			UE_LOG(LogPlaytest, Warning, TEXT("no player controller in %s, nothing to step"), *GetWorld()->GetMapName());
		}
		return;
	}

	// The sim gets fixed frames from here, never from the world's variable-rate tick.
	Character->StepAgent(FixedStepSeconds);
	++FrameCount;

	const FVector Location = Character->GetActorLocation();

	// The goal is a box in the spec, so the level, the referee and any agent all read the same one.
	const FLevelBlock& Exit = Builder->Spec->ExitBox;
	const FVector ExitCenter = Builder->GetActorTransform().TransformPosition((Exit.Min + Exit.Max) * 0.5f);
	const FVector ExitHalf = (Exit.Max - Exit.Min) * 0.5f;

	if (FMath::Abs(Location.X - ExitCenter.X) <= ExitHalf.X
		&& FMath::Abs(Location.Y - ExitCenter.Y) <= ExitHalf.Y
		&& FMath::Abs(Location.Z - ExitCenter.Z) <= ExitHalf.Z)
	{
		bVictory = true;
	}

	if (!bVictory && (Location.Z < Builder->Spec->KillZ + 100.f || TouchesHazard(Character, Builder)))
	{
		RecordFall();
		RestartPlayer();
	}

}

void UPlaytestSubsystem::RestartPlayer()
{
	APlaytestCharacter* Character = Player ? Cast<APlaytestCharacter>(Player->GetPawn()) : nullptr;
	if (!Character || !Builder || !Builder->Spec)
	{
		return;
	}

	// A restarted run gets a body spawned at the Start, but the run has to carry on from where it died.
	const FVector Target = Builder->GetActorTransform().TransformPosition(Builder->Spec->SpawnLocation);
	Character->TeleportTo(Target + FVector(0.f, 0.f, 60.f), Character->GetActorRotation());
	Character->GetCharacterMovement()->StopMovementImmediately();

	++Restarts;
	LastRespawnFrame = FrameCount;
}

void UPlaytestSubsystem::RecordInput(int8 MoveForward, int8 MoveRight, bool bJump, bool bRespawn)
{
	if (InputHistory.Num() < FrameCount)
	{
		InputHistory.Add(0);
	}
	InputHistory.Last() |= PackInput(MoveForward, MoveRight, bJump, bRespawn);
}

bool UPlaytestSubsystem::WasTouchedThenReset(int32& OutTouchFrame, int32& OutRestartFrame) const
{
	OutTouchFrame = INDEX_NONE;
	OutRestartFrame = INDEX_NONE;

	if (Restarts == 0)
	{
		return false;
	}

	// A reset that lands in the same tick the exit was touched is the tool sweeping the agent up, not a bug.
	for (int32 Frame = InputHistory.Num() - 1; Frame >= 0; --Frame)
	{
		const uint8 Input = InputHistory[Frame];
		if (Input & 0x20)
		{
			OutRestartFrame = Frame;
			break;
		}
	}

	if (OutRestartFrame != INDEX_NONE)
	{
		OutTouchFrame = OutRestartFrame;
		return true;
	}

	return false;
}
