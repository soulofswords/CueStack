#include "AgentController.h"

#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "LevelBuilder.h"
#include "LevelSpec.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "PlaytestCharacter.h"
#include "PlaytestSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogAgent, Log, All);

namespace
{
	FString ArgValue(const TCHAR* Key, const FString& Default)
	{
		FString Value;
		return FParse::Value(FCommandLine::Get(), Key, Value) ? Value : Default;
	}

	FString Quote(const FString& In)
	{
		return FString::Printf(TEXT("\"%s\""), *In.Replace(TEXT("\\"), TEXT("\\\\")).Replace(TEXT("\""), TEXT("\\\"")));
	}

	FString BlockJson(const FLevelBlock& Block)
	{
		return FString::Printf(TEXT("{\"min\":[%.0f,%.0f,%.0f],\"max\":[%.0f,%.0f,%.0f]}"),
			Block.Min.X, Block.Min.Y, Block.Min.Z, Block.Max.X, Block.Max.Y, Block.Max.Z);
	}

	/** Distance before a hazard where speedrunner starts its jump. */
	constexpr float SpeedrunnerJumpLead = 300.f;

	/** Lateral reach of the capsule when checking whether a hazard is in the agent's lane. */
	constexpr float SpeedrunnerLaneMargin = 60.f;

	/** True when a hazard block lies ahead of the agent on the same lane. */
	bool HazardInJumpRange(UWorld* World, const FVector& Position)
	{
		for (TActorIterator<ALevelBuilder> It(World); It; ++It)
		{
			if (!It->Spec)
			{
				continue;
			}

			const FTransform Transform = It->GetActorTransform();
			for (const FLevelBlock& Block : It->Spec->Blocks)
			{
				if (!Block.bHazard)
				{
					continue;
				}

				const FVector Min = Transform.TransformPosition(Block.Min);
				const FVector Max = Transform.TransformPosition(Block.Max);
				const float Lead = Min.X - Position.X;
				if (Max.X > Position.X && Lead <= SpeedrunnerJumpLead
					&& Position.Y >= Min.Y - SpeedrunnerLaneMargin && Position.Y <= Max.Y + SpeedrunnerLaneMargin
					&& Position.Z >= Max.Z)
				{
					return true;
				}
			}
		}

		return false;
	}
}

void UAgentController::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FParse::Value(FCommandLine::Get(), TEXT("PlaytestDecisionInterval="), DecisionInterval);
	FParse::Value(FCommandLine::Get(), TEXT("PlaytestTurnSeconds="), TurnSeconds);

	// The run is a fixed number of sim frames, not wall clock: same run on any machine, any frame rate.
	FParse::Value(FCommandLine::Get(), TEXT("PlaytestFrames="), MaxFrames);

	Configure(ArgValue(TEXT("Persona="), TEXT("speedrunner")));

	UE_LOG(LogAgent, Warning, TEXT("Agent ready: persona=%s frames=%d interval=%.2f"), *Persona, MaxFrames, DecisionInterval);
}

void UAgentController::Configure(const FString& InPersona)
{
	Persona = InPersona;
	TranscriptPath = FString::Printf(TEXT("%s/Playtests/%s.transcript.jsonl"), *FPaths::ProjectSavedDir(), *Persona);
	IFileManager::Get().Delete(*TranscriptPath, false, true, true);
}

bool UAgentController::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UAgentController::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UAgentController, STATGROUP_Tickables);
}

void UAgentController::WriteTextFile(const FString& RelativePath, const FString& Contents) const
{
	const FString FullPath = FPaths::ProjectSavedDir() / RelativePath;
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	PlatformFile.CreateDirectoryTree(*FPaths::GetPath(FullPath));
	FFileHelper::SaveStringToFile(Contents, *FullPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void UAgentController::Perceive(FAgentStep& OutStep, const APawn* Agent)
{
	// What the agent knows about itself; a player would see all of this.
	OutStep.Position = Agent->GetActorLocation();
	OutStep.bOnGround = Agent->GetVelocity().Z <= 1.f;
	OutStep.RestartsSinceStart = 0;
	OutStep.FallsSinceStart = 0;
}

bool UAgentController::Plan(FAgentStep& OutStep)
{
	// What one planner turn decides, in world terms: which way to face (degrees, 0 is +X) and whether to hop.
	// A planner with better eyesight can answer the same three numbers; nothing else is asked of it.
	const bool bGoalAhead = Goal.Max.X > OutStep.Position.X;

	if (Persona == TEXT("chaos-monkey"))
	{
		// Mashes and spins: the usability faceplant.
		OutStep.Turn = 45.f * static_cast<float>(Turn % 8);
		OutStep.Forward = (Turn % 3) == 0 ? 0 : 1;
		OutStep.bJump = (Turn % 2) == 0;
		return true;
	}

	if (Persona == TEXT("completionist"))
	{
		// Sightsees to the left before going right, and keeps hopping: wanders off the first platform.
		OutStep.Turn = Turn < 2 ? 90.f : (Turn < 3 ? 45.f : 0.f);
		OutStep.Forward = 1;
		OutStep.bJump = (Turn % 2) == 1;
		return true;
	}

	OutStep.Turn = bGoalAhead ? 0.f : 180.f;
	OutStep.Forward = 1;

	if (Persona == TEXT("pace-keeper"))
	{
		// Flat out, hopping on a two-turn rhythm whether or not there is a gap.
		OutStep.bJump = (Turn % 2) == 0;
		return true;
	}

	// speedrunner, the benchmark: walks at the goal, looks ahead, and jumps when the trap is close.
	OutStep.bJump = false;
	return true;
}
void UAgentController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UWorld* World = GetWorld();
	UPlaytestSubsystem* Playtest = World ? World->GetSubsystem<UPlaytestSubsystem>() : nullptr;
	APlaytestCharacter* Agent = nullptr;
	for (TActorIterator<APlaytestCharacter> It(World); It; ++It)
	{
		Agent = *It;
		break;
	}

	if (!Playtest || Playtest->IsRunOver())
	{
		return;
	}

	if (!Agent)
	{
		static int32 NoBodyTicks = 0;
		if ((NoBodyTicks++ % 120) == 0)
		{
			UE_LOG(LogAgent, Warning, TEXT("no agent body in world (controller pawn=%s)"),
				*GetNameSafe(UGameplayStatics::GetPlayerController(World, 0) ? UGameplayStatics::GetPlayerController(World, 0)->GetPawn() : nullptr));
		}
		return;
	}

	if (!bLoaded)
	{
		bLoaded = true;
		RestartsAtStart = Playtest->GetRestarts();
		FallsAtStart = Playtest->GetFalls();

		// The observation an agent is given once per run: its goal plus the whole level.
		for (TActorIterator<ALevelBuilder> It(World); It; ++It)
		{
			if (It->Spec)
			{
				Goal = It->Spec->ExitBox;
			}
			if (!It->Spec)
			{
				continue;
			}

			TArray<FString> Blocks;
			for (const FLevelBlock& Block : It->Spec->Blocks)
			{
				Blocks.Add(BlockJson(Block));
			}

			WriteTextFile(FString::Printf(TEXT("Playtests/%s.goal.json"), *Persona),
				FString::Printf(TEXT("{\"persona\":%s,\"rule\":%s,\"level\":%s,\"blocks\":[%s]}"),
					*Quote(Persona), *Quote(TEXT("Reach the exit box.")), *Quote(It->Spec->LevelName),
					*FString::Join(Blocks, TEXT(","))));
		}
	}

	RunElapsed += DeltaTime;

	// The referee's clock, not ours: one decision per step the agent was actually given.
	++RunFrame;

	const int32 Restarts = Playtest->GetRestarts() - RestartsAtStart;
	const int32 Falls = Playtest->GetFalls() - FallsAtStart;
	const FVector Position = Agent->GetActorLocation();

	const auto Finish = [&](const TCHAR* Outcome)
	{
		UE_LOG(LogAgent, Warning, TEXT("PLAYTEST_RESULT persona=%s outcome=%s frames=%d seconds=%.1f restarts=%d falls=%d"),
			*Persona, Outcome, Playtest->GetFrameCount(), RunElapsed, Restarts, Falls);

		WriteTextFile(FString::Printf(TEXT("Playtests/%s.result.json"), *Persona),
			FString::Printf(TEXT("{\"persona\":%s,\"outcome\":%s,\"frames\":%d,\"seconds\":%.2f,\"restarts\":%d,\"falls\":%d,\"lastPos\":[%.0f,%.0f,%.0f]}"),
				*Quote(Persona), *Quote(Outcome), Playtest->GetFrameCount(), RunElapsed, Restarts, Falls,
				Position.X, Position.Y, Position.Z));

		// The referee and game mode take it from here: end the session, then the process.
		Playtest->MarkRunOver();
	};

	if (Playtest->IsVictory())
	{
		Finish(TEXT("victory"));
		return;
	}

	if (Playtest->GetFrameCount() >= MaxFrames)
	{
		Finish(TEXT("timeout"));
		return;
	}

	// A jump takes time to clear the trap, so the benchmark checks the distance every frame, not just on a turn.
	const bool bJumpHazard = Persona == TEXT("speedrunner")
		&& Agent->GetCharacterMovement()->IsMovingOnGround()
		&& HazardInJumpRange(World, Position);
	if (Persona == TEXT("speedrunner"))
	{
		Agent->SetJumpLatch(bJumpHazard);
	}

	DecisionElapsed += DeltaTime;
	if (DecisionElapsed < TurnSeconds)
	{
		return;
	}
	DecisionElapsed -= TurnSeconds;

	FAgentStep Step;
	Perceive(Step, Agent);
	if (!Plan(Step))
	{
		return;
	}

	// Would the walk the agent just asked for end on its feet? That is the one thing it predicts, and the
	// difference between a robot that wanders and one that plays like a person.
	FCollisionQueryParams Query(TEXT("agent-look-ahead"), false, Agent);
	const FVector Start = Agent->GetActorLocation();
	const FVector Heading = FRotator(0.f, Step.Turn, 0.f).Vector();
	const bool bGroundAhead = Heading.X == 0.f ? true : World->LineTraceTestByChannel(
		Start, Start + Heading * (Step.Forward > 0 ? 260.f : -260.f) + FVector(0.f, 0.f, -Start.Z * 2.f), ECC_WorldStatic, Query);
	Step.bGroundAhead = bGroundAhead;
	if (Persona == TEXT("speedrunner") && !bGroundAhead)
	{
		Step.Forward = 0;
		Step.bJump = false;
		Step.Turn = 45.f;
	}
	else if (Persona == TEXT("speedrunner"))
	{
		Step.bJump = bJumpHazard;
	}

	// The body holds what the planner asked for; it acts on it every frame until the next decision.
	Agent->SetAgentTurn(Step.Turn);
	Agent->SetAgentInput(Step.Forward, Step.Right);
	Agent->SetJumpLatch(Step.bJump);
	FFileHelper::SaveStringToFile(
		FString::Printf(TEXT("{\"t\":%.2f,\"frame\":%d,\"decision\":{\"f\":%d,\"r\":%d,\"jump\":%s},\"pos\":[%.0f,%.0f,%.0f],\"restarts\":%d,\"falls\":%d}\n"),
			RunElapsed, Playtest->GetFrameCount(), Step.Forward, Step.Right, Step.bJump ? TEXT("true") : TEXT("false"),
			Position.X, Position.Y, Position.Z, Restarts, Falls),
		*TranscriptPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), EFileWrite::FILEWRITE_Append);
	++Turn;
}